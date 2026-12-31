# SPDX-License-Identifier: AGPL-3.0-only
# Part of the 1420MHz Drift Scan Studio (from RadioScope) - Copyright (C) 2026 Andrew Thornett. GNU AGPL-3.0: see LICENSE.txt and LICENSING.txt.
"""RadioScope V9.3: find, and if the user agrees close, other programs that may be holding an SDR receiver.

A USB receiver (RTL-SDR, Airspy, HackRF, SDRplay ...) can be opened by only one program at a time. This module
lists the running programs known to use receivers - SDR#, SDR++, HDSDR, SDRangel, SDR Console, SDRuno, the
rtl_* tools, GNU Radio Companion and other copies of 1420MHz Drift Scan Studio - and closes the ones the user chooses: first
politely (as if their window were closed, so they can save their work), then, only if the user asks again, by
force. Nothing is closed without asking. Used by Check_1420MHz_Drift_Scan_Studio (console) and at 1420MHz Drift Scan Studio start-up (dialog).

The SDRplay API service (sdrplay_apiService) is never closed: SDRplay receivers need it running.
"""
import os
import sys
import json
import time
import subprocess

# executable name (lower case, without .exe) -> what it is
KNOWN = {
    'sdrsharp': 'SDR# (SDRSharp)', 'sdrpp': 'SDR++', 'hdsdr': 'HDSDR', 'sdrangel': 'SDRangel',
    'sdrangelsrv': 'SDRangel server', 'sdrconsole': 'SDR Console', 'sdr-console': 'SDR Console',
    'sdruno': 'SDRuno', 'cubicsdr': 'CubicSDR', 'gqrx': 'Gqrx', 'spectrumspy': 'Airspy SpectrumSpy',
    'rtl_tcp': 'rtl_tcp server', 'rtl_sdr': 'rtl_sdr', 'rtl_fm': 'rtl_fm', 'rtl_power': 'rtl_power',
    'rtl_test': 'rtl_test', 'rtl_433': 'rtl_433', 'rtl_adsb': 'rtl_adsb', 'rtl_eeprom': 'rtl_eeprom',
    'dump1090': 'dump1090', 'airspy_rx': 'airspy_rx', 'airspyhf_rx': 'airspyhf_rx',
    'hackrf_transfer': 'hackrf_transfer', 'hackrf_sweep': 'hackrf_sweep', 'soapysdrserver': 'SoapySDR server',
    'soapysdrutil': 'SoapySDRUtil', 'gnuradio-companion': 'GNU Radio Companion', 'radio_astro': 'radio_astro',
    'sdrtouch': 'SDR Touch', 'websdr': 'WebSDR', 'openwebrx': 'OpenWebRX', 'satdump': 'SatDump',
    'sdrtrunk': 'SDRTrunk', 'urh': 'Universal Radio Hacker', 'inspectrum': 'inspectrum',
}
NEVER = ('sdrplay_apiservice', 'sdrplayapiservice')      # needed by SDRplay receivers - never closed
PYTHONS = ('python', 'pythonw', 'python3', 'pythonw3')
# a Python program is listed when its command line contains one of these
PY_MARKERS = (('ezra_gui.py', 'another 1420MHz Drift Scan Studio'),
              ('galaxy_studio.py', '1420MHz Galaxy Studio'), ('gnuradio-companion', 'GNU Radio Companion'),
              ('grcc', 'GNU Radio flowgraph'), ('gnuradio', 'GNU Radio program'), ('ezcol', 'ezRA ezCol'),
              ('sdr_guard', None))


def _base(name):
    n = os.path.basename(name or '').lower()
    for ext in ('.exe', '.bin', '.appimage'):
        if n.endswith(ext):
            n = n[:-len(ext)]
    return n


def _own_family():
    """This process and its parents, which must never be closed."""
    ids = {os.getpid()}
    try:
        ids.add(os.getppid())
    except Exception:
        pass
    return ids


def _list_windows():
    # V8.5: errors='replace', here and below: Windows answers in the code page of the console, not in UTF-8. One degree sign in the list
    # stopped the reading, and only names without command lines were left: Python programs were missed.
    procs = []
    ps = ('Get-CimInstance Win32_Process | Select-Object ProcessId,ParentProcessId,Name,CommandLine | '
          'ConvertTo-Json -Compress')
    try:
        out = subprocess.run(['powershell', '-NoProfile', '-NonInteractive', '-Command', ps], capture_output=True,
                             text=True, errors='replace', timeout=30, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0)).stdout
        data = json.loads(out or '[]')
        if isinstance(data, dict):
            data = [data]
        for p in data:
            procs.append((int(p.get('ProcessId') or 0), int(p.get('ParentProcessId') or 0),
                          p.get('Name') or '', p.get('CommandLine') or ''))
        if procs:
            return procs
    except Exception:
        pass
    try:                                  # fallback: no command lines, so Python programs cannot be told apart
        out = subprocess.run(['tasklist', '/FO', 'CSV', '/NH'], capture_output=True, text=True, errors='replace', timeout=30,
                             creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0)).stdout
        import csv
        for row in csv.reader(out.splitlines()):
            if len(row) >= 2 and row[1].isdigit():
                procs.append((int(row[1]), 0, row[0], ''))
    except Exception:
        pass
    return procs


def _list_posix():
    procs = []
    try:
        out = subprocess.run(['ps', '-A', '-o', 'pid=', '-o', 'ppid=', '-o', 'comm=', '-o', 'args='],
                             capture_output=True, text=True, errors='replace', timeout=30).stdout
        for line in out.splitlines():
            parts = line.split(None, 3)
            if len(parts) >= 3 and parts[0].isdigit():
                procs.append((int(parts[0]), int(parts[1]) if parts[1].isdigit() else 0, parts[2],
                              parts[3] if len(parts) > 3 else ''))
    except Exception:
        pass
    return procs


def find_sdr_programs():
    """Returns [(pid, name, what)] of running programs that may be holding a receiver (not this one)."""
    procs = _list_windows() if sys.platform.startswith('win') else _list_posix()
    mine = _own_family()
    found = []
    for pid, ppid, name, cmd in procs:
        if pid in mine or pid <= 4:
            continue
        b = _base(name)
        if b in NEVER:
            continue
        if b in KNOWN:
            found.append((pid, name, KNOWN[b]))
            continue
        if b.startswith(PYTHONS) and cmd:
            low = cmd.lower().replace('\\', '/')
            for marker, what in PY_MARKERS:
                if marker in low:
                    if what:
                        found.append((pid, name, what))
                    break
    return found


def _running(pid):
    if sys.platform.startswith('win'):
        try:
            out = subprocess.run(['tasklist', '/FI', 'PID eq %d' % pid, '/FO', 'CSV', '/NH'], capture_output=True,
                                 text=True, errors='replace', timeout=15, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0)).stdout
            return ('"%d"' % pid) in out
        except Exception:
            return False
    try:
        os.kill(pid, 0)
        return True
    except Exception:
        return False


def close_programs(progs, force=False, wait=5.0):
    """Asks each program to close (force=False) or ends it (force=True). Returns the ones still running."""
    for pid, name, what in progs:
        try:
            if sys.platform.startswith('win'):
                cmd = ['taskkill', '/PID', str(pid), '/T'] + (['/F'] if force else [])
                subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=15,
                               creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
            else:
                import signal
                os.kill(pid, signal.SIGKILL if force else signal.SIGTERM)
        except Exception:
            pass
    t0 = time.time()
    left = list(progs)
    while left and time.time() - t0 < wait:
        time.sleep(0.5)
        left = [p for p in left if _running(p[0])]
    if not left:
        time.sleep(1.0)                   # V9.3: give USB a moment to release the receiver
    return left


def describe(progs):
    return '\n'.join('    %-28s %s (process %d)' % (what, name, pid) for pid, name, what in progs)


def _ask(q):
    try:
        return input(q).strip().lower().startswith('y')
    except Exception:                     # no console (e.g. started without one): do nothing
        print('n')
        return False


def console_check():
    """Check_1420MHz_Drift_Scan_Studio / installer: lists other SDR programs and offers to close them."""
    progs = find_sdr_programs()
    if not progs:
        print('  Other SDR programs: none running')
        return []
    print('  Other SDR programs running - they may be holding a receiver, which then cannot be opened:')
    print(describe(progs))
    if not _ask('  Close them now? Unsaved work in them may be lost. [y/N] '):
        print('  Left running.')
        return progs
    left = close_programs(progs)
    if left:
        print('  These did not close (they may be asking to save, or need administrator rights):')
        print(describe(left))
        if _ask('  End them by force? [y/N] '):
            left = close_programs(left, force=True)
    print('  Other SDR programs: %s' % ('all closed' if not left else 'still running:\n' + describe(left)))
    return left


def gui_check(parent=None):
    """1420MHz Drift Scan Studio start-up: if other SDR programs are running, offers to close them in a dialog."""
    progs = find_sdr_programs()
    if not progs:
        return []
    from PyQt5 import QtWidgets
    MB = QtWidgets.QMessageBox
    print('1420MHz Drift Scan Studio: other SDR programs running:\n' + describe(progs))
    names = '\n'.join('  - %s  (%s, process %d)' % (what, name, pid) for pid, name, what in progs)
    r = MB.question(parent, '1420MHz Drift Scan Studio - other SDR programs',
                    'These programs are running and may be using a receiver. A receiver can be used by only '
                    'one program at a time, so 1420MHz Drift Scan Studio may not be able to open it:\n\n%s\n\n'
                    'Close them now? Save any work in them first.' % names, MB.Yes | MB.No, MB.No)
    if r != MB.Yes:
        print('1420MHz Drift Scan Studio: left them running')
        return progs
    left = close_programs(progs)
    if left:
        names = '\n'.join('  - %s  (%s, process %d)' % (what, name, pid) for pid, name, what in left)
        r = MB.question(parent, '1420MHz Drift Scan Studio - other SDR programs',
                        'These did not close (they may be asking whether to save, or need administrator '
                        'rights):\n\n%s\n\nEnd them by force? Unsaved work in them will be lost.' % names,
                        MB.Yes | MB.No, MB.No)
        if r == MB.Yes:
            left = close_programs(left, force=True)
        if left:
            MB.warning(parent, '1420MHz Drift Scan Studio', 'Still running:\n\n%s\n\nClose them yourself if 1420MHz Drift Scan Studio cannot '
                       'open a receiver.' % '\n'.join('  - %s' % w for _, _, w in left))
    print('1420MHz Drift Scan Studio: other SDR programs %s' % ('closed' if not left else 'still running'))
    return left


if __name__ == '__main__':                # python sdr_guard.py : the console check on its own
    console_check()
