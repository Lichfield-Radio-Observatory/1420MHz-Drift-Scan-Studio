# SPDX-License-Identifier: AGPL-3.0-only
# Part of the 1420MHz Drift Scan Studio (from RadioScope) - Copyright (C) 2026 Andrew Thornett. GNU AGPL-3.0: see LICENSE.txt and LICENSING.txt.
"""1420MHz Drift Scan Studio Standalone - runs the 1420MHz Drift Scan Studio flowgraph without GNU Radio.

Author: Andrew Thornett. Easy Radio Astronomy (ezRA): https://github.com/tedcline/ezRA
This launcher and the engine (grlite) come from RadioScope Standalone V10.2 (Andrew Thornett).

Usage:
    python ezra_gui.py [flowgraph.grc]      start the program (or another flowgraph)
    python ezra_gui.py --small-blocks       start the small blocks version (V2.6)
    python ezra_gui.py --selftest           check the installation and DSP engine, then exit
    python ezra_gui.py --check              list which optional packages / receivers are available
    python ezra_gui.py --close-sdr          list other programs using SDR receivers and offer to close them
    python ezra_gui.py --no-sdr-check       start without looking for other SDR programs
"""
import os
import sys
import time
import argparse
import datetime
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(HERE, 'grlite', 'compat'))   # gnuradio / pmt / osmosdr stand-ins
sys.path.insert(0, HERE)

DEFAULT_GRC = os.path.join(ROOT, '1420MHz_Drift_Scan_Studio_V8.6.grc')
SMALL_BLOCKS_GRC = os.path.join(ROOT, '1420MHz_Drift_Scan_Studio_V8.6_small_blocks.grc')   # V2.6
VERSION = 'V8.6 BETA (26 Dec 2026)'
os.environ['EZRA_GUI_STANDALONE'] = '1'   # V2.6: the Manuals window opens at the Standalone manual


def log_dir():
    base = os.environ.get('LOCALAPPDATA') or os.path.expanduser('~/.local/share')
    d = os.path.join(base, 'EzRA_GUI')
    os.makedirs(d, exist_ok=True)
    return d


class _Tee(object):
    def __init__(self, *streams):
        self.streams = [s for s in streams if s is not None]

    def write(self, s):
        for st in self.streams:
            try:
                st.write(s)
                st.flush()
            except Exception:
                pass

    def flush(self):
        pass


def setup_logging():
    fn = os.path.join(log_dir(), 'ezra_gui.log')
    fh = open(fn, 'w', encoding='utf-8', buffering=1)
    sys.stdout = _Tee(sys.__stdout__, fh)
    sys.stderr = _Tee(sys.__stderr__, fh)
    print('1420MHz Drift Scan Studio %s  -  %s  -  Python %s' % (VERSION, datetime.datetime.now().isoformat(timespec='seconds'),
                                                sys.version.split()[0]))
    print('Copyright (C) 2026 Andrew Thornett. Free software under the GNU AGPL-3.0, with ABSOLUTELY NO WARRANTY;'
          ' see LICENSE.txt and LICENSING.txt.')
    print('Log file:', fn)
    return fn


def folder_writable(path='.'):
    """RadioScope V6.2: data files (logs, ezCol, FRO, pulsar and meteor files) are written to the folder 1420MHz Drift Scan Studio
    runs from, so it must be writable - which it is not, for example, inside C:\\Program Files."""
    path = os.path.abspath(path)
    test = os.path.join(path, '.ezra_gui_write_test_%d' % os.getpid())
    try:
        with open(test, 'w') as fh:
            fh.write('x')
        os.remove(test)
        return True, path
    except Exception as ex:
        return False, '%s (%s)' % (path, ex)


FOLDER_ADVICE = ('1420MHz Drift Scan Studio saves its data files in this folder, but cannot write to it. Move the 1420MHz Drift Scan Studio '
                 'folder to one you can write to (for example Documents or the Desktop) and start it from there.')


# RadioScope V5.4: 1420MHz Drift Scan Studio cannot start without these; the others only affect the tabs named
ESSENTIAL = ('numpy', 'scipy', 'yaml', 'PyQt5', 'pyqtgraph')


def gui_test():
    """Opens and closes a Qt window off-screen, to show that the window can start."""
    try:
        from PyQt5 import QtWidgets
        app = QtWidgets.QApplication.instance() or QtWidgets.QApplication(['ezra-gui-check'])
        w = QtWidgets.QWidget()
        w.resize(10, 10)
        w.show()
        app.processEvents()
        w.close()
        import pyqtgraph  # noqa: F401
        return True, ''
    except Exception as ex:
        return False, str(ex)


def check_packages(verbose=True):
    mods = [('numpy', 'all'), ('scipy', 'filters, ezRA programs'), ('yaml', 'reading the flowgraph (pyyaml)'),
            ('PyQt5', 'the window'), ('pyqtgraph', 'all plots'), ('matplotlib', 'ezRA programs, PNG saving'),
            ('SoapySDR', 'SDR receivers through SoapySDR'), ('rtlsdr', 'RTL-SDR through pyrtlsdr'),
            ('astropy', 'ezRA programs'), ('pandas', 'ezRA programs (some options)'),
            ('seaborn', 'ezRA programs (ezCon, ezGal, ezGLon)'), ('plotly', 'ezPlotly'),
            ('serial', 'serial ports (pyserial, optional)')]
    ok = {}
    for m, use in mods:
        try:
            __import__(m)
            ok[m] = True
        except Exception as e:
            ok[m] = False
        if verbose:
            tag = 'OK' if ok[m] else ('MISSING' if m in ESSENTIAL else '--')
            print('  %-12s %-7s %s' % (m, tag, use))
    if verbose and (ok.get('SoapySDR') or ok.get('rtlsdr')):
        # RadioScope V9.3: other programs holding a receiver are found (and closed if the user agrees) first
        try:
            import sdr_guard
            sdr_guard.console_check()
        except Exception as e:
            print('  Other SDR programs: could not be checked (%s)' % e)
    if verbose and ok.get('SoapySDR'):
        try:
            import SoapySDR
            # RadioScope V9.5: RTL-SDR, Airspy and LimeSDR are opened by 1420MHz Drift Scan Studio's own direct drivers
            for drv, label in (('rtlsdr', 'RTL-SDR (librtlsdr)'), ('airspy', 'Airspy (libairspy)'),
                               ('lime', 'LimeSDR (LimeSuite)')):
                used, info = SoapySDR.direct_drivers().get(drv, (False, '?'))
                print('  Direct driver  : %-20s %s' % (label, ('OK - ' + info) if used else
                                                       ('not used (' + info + ') - SoapySDR is used instead')))
            mods = list(SoapySDR.listModules())
            print('  SoapySDR modules:', ', '.join(mods) or '(none)', '' if SoapySDR.REAL_ERROR == '' else
                  '(SoapySDR itself: %s)' % SoapySDR.REAL_ERROR)
            # V7.9: SDRplay receivers are opened by the direct driver of this program (V2.3); SoapySDRPlay3 is not needed
            if not any('sdrplay' in m.lower() for m in mods):
                print('  SDRplay         : no SoapySDRPlay3 module - SDRplay receivers are opened by the direct driver of this '
                      'program, which needs the SDRplay API (www.sdrplay.com/api) with its service running')
        except Exception as e:
            print('  SoapySDR: could not be checked:', e)
    if verbose and (ok.get('SoapySDR') or ok.get('rtlsdr')):
        # RadioScope V9.5: the receivers are listed and opened in a separate, short-lived program, exactly as
        # 1420MHz Drift Scan Studio opens them, so that the check can neither hold a receiver nor disagree with the program
        import subprocess
        try:
            r = subprocess.run([sys.executable, os.path.abspath(__file__), '--probe-receivers'],
                               capture_output=True, text=True, timeout=180,
                               creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
            for line in (r.stdout + r.stderr).splitlines():
                if line.strip() and 'VID_0A5C' not in line and 'VID_8087' not in line:
                    print(line)
        except subprocess.TimeoutExpired:
            print('  Receivers: the receiver test did not finish within 3 minutes - a receiver may be hanging; '
                  'unplug it and plug it in again.')
        except Exception as e:
            print('  Receivers: could not be tested (%s)' % e)
    return ok


def probe_receivers():
    """RadioScope V9.5: run by the check in a separate program. Lists the receivers and opens each one exactly as
    1420MHz Drift Scan Studio does (grlite.sdr._make_device, through the SoapySDR stand-in and the direct drivers), then reads
    a few thousand samples from it at 1420.405 MHz."""
    import numpy as np
    import SoapySDR
    from grlite import sdr as _sdr
    try:
        devs = [dict(d) for d in SoapySDR.Device.enumerate()]
    except Exception as e:
        print('  Receivers found : listing failed (%s)' % e)
        return 1
    print('  Receivers found :', '; '.join('%s %s' % (d.get('driver'), d.get('label', '')) for d in devs) or 'none')
    counts = {}
    for d in devs:
        counts[d.get('driver')] = counts.get(d.get('driver'), 0) + 1
    for d in devs:
        name = '%s %s' % (d.get('driver'), d.get('label', ''))
        how = 'direct driver' if d.get('driver') in ('rtlsdr', 'airspy', 'lime') and \
            SoapySDR.direct_drivers().get(d.get('driver'), (False,))[0] else 'SoapySDR'
        dev = None
        try:
            dev = _sdr._make_device(SoapySDR, d, only_one=counts.get(d.get('driver')) == 1)
            try:
                rates = sorted(float(x) for x in dev.listSampleRates(SoapySDR.SOAPY_SDR_RX, 0))
            except Exception:
                rates = []
            rate = min(rates, key=lambda x: abs(x - 2.4e6)) if rates else 2.4e6
            got = 0
            try:
                dev.setSampleRate(SoapySDR.SOAPY_SDR_RX, 0, rate)
                dev.setFrequency(SoapySDR.SOAPY_SDR_RX, 0, 1420.405e6)
                st = dev.setupStream(SoapySDR.SOAPY_SDR_RX, SoapySDR.SOAPY_SDR_CF32, [0])
                dev.activateStream(st)
                buf = np.zeros(16384, np.complex64)
                t0 = time.time()
                while got < 16384 and time.time() - t0 < 3:
                    sr = dev.readStream(st, [buf[got:]], 16384 - got, timeoutUs=500000)
                    if sr.ret > 0:
                        got += sr.ret
                dev.deactivateStream(st)
                dev.closeStream(st)
                stream = 'samples received' if got else 'NO SAMPLES received in 3 s'
            except Exception as e:
                stream = 'streaming failed (%s)' % e
            print('    opens OK      : %s - %s, %s (sample rates %s MS/s)'
                  % (name, how, stream, ', '.join('%g' % (x / 1e6) for x in rates) or '?'))
        except Exception as e:
            t = str(e)
            if 'unplug it' not in t:
                t += ('. Close other SDR programs (see "Other SDR programs" above) and any other 1420MHz Drift Scan Studio window, '
                      'unplug it, wait 5 seconds and plug it in again')
            print('    CANNOT OPEN   : %s - %s: %s.' % (name, how, t.rstrip('.')))
        finally:
            if dev is not None:
                try:
                    SoapySDR.Device.unmake(dev)
                except Exception:
                    pass
            time.sleep(0.5)
    if not any(d.get('driver') == 'rtlsdr' for d in devs):
        print('  No RTL-SDR seen. If one is plugged in: on Windows it needs the WinUSB driver - run Zadig '
              '(zadig.akeo.ie), Options > List All Devices, choose "Bulk-In, Interface (Interface 0)", '
              'WinUSB, Replace Driver - and it must not be open in another program.')
    return 0


def selftest():
    """Builds a small flowgraph with the engine (file source -> FFT -> integrate) and
    runs the DSP blocks used by 1420MHz Drift Scan Studio on a test signal, without any window."""
    import numpy as np
    from grlite import engine as eng, blocks_std, sdr, radio_astro
    import tempfile
    print('Self-test: DSP engine')
    # RadioScope V8.3: the test source is not throttled (it runs as fast as the PC can, to measure speed), so the
    # engine drops the data the blocks cannot take, as designed. Its "could not keep up" reports are counted
    # here and explained once, instead of being printed as if the PC could not keep up with a receiver.
    drops = []

    def _log(*a):
        m = ' '.join(str(x) for x in a)
        if 'could not keep up' in m:
            drops.append(m)
        else:
            print(m)
    e = eng.Engine(log=_log)
    rate = 2.4e6
    n = 1 << 18
    t = np.arange(n) / rate
    sig = (0.5 * np.exp(2j * np.pi * 100e3 * t) + 0.01 * (np.random.randn(n) + 1j * np.random.randn(n))).astype(np.complex64)
    fn = os.path.join(tempfile.gettempdir(), 'ezra_gui_selftest.cfile')
    sig.tofile(fn)
    src = sdr.OsmoSource(e, 'src', {'args': 'file=%s,rate=%d,repeat=true,throttle=false' % (fn, rate),
                                    'sample_rate': rate, 'freq0': 1420e6})
    s2v = blocks_std.StreamToVector(e, 's2v', {'type': 'complex', 'num_items': 4096})
    from grlite.filters import window
    fft = blocks_std.FFT(e, 'fft', {'fft_size': 4096, 'forward': True, 'shift': True, 'window': window.blackmanharris(4096)})
    mag = blocks_std.ComplexToMag2(e, 'mag', {'vlen': 4096})
    integ = blocks_std.IntegrateXX(e, 'int', {'decim': 16, 'vlen': 4096, 'type': 'float'})
    xl = blocks_std.FreqXlatingFIR(e, 'xl', {'decim': 50, 'taps': __import__('grlite.filters', fromlist=['x']).firdes.low_pass(1, rate, 10e3, 4e3), 'center_freq': 100e3, 'samp_rate': rate})
    res = {}

    class Grab(eng.Block):
        def __init__(self, e, name, vl, dt):
            eng.Block.__init__(self, e, name, {})
            self.in_ports = [(np.dtype(dt), vl)]
            self.got = []

        def work(self, ins):
            self.got.append(ins[0].copy())
            return [len(ins[0])], []
    g1 = Grab(e, 'g1', 4096, np.float32)
    g2 = Grab(e, 'g2', 1, np.complex64)
    for b in (src, s2v, fft, mag, integ, xl, g1, g2):
        e.add(b)
    e.connect('src', 0, 's2v', 0)
    e.connect('s2v', 0, 'fft', 0)
    e.connect('fft', 0, 'mag', 0)
    e.connect('mag', 0, 'int', 0)
    e.connect('int', 0, 'g1', 0)
    e.connect('src', 0, 'xl', 0)
    e.connect('xl', 0, 'g2', 0)
    e.finalize()
    t0 = time.time()
    e.start()
    time.sleep(3)
    e.stop()
    dt = time.time() - t0
    spec = np.concatenate(g1.got) if g1.got else None
    if spec is None or not len(spec):
        print('  FAILED: no spectra produced')
        return False
    peak = int(np.argmax(spec[-1]))
    f_peak = (peak - 2048) * rate / 4096
    nsamp = sum(len(x) for x in g2.got) * 50
    print('  %d integrated spectra in %.1f s; tone found at %+.1f kHz (expected +100.0)' % (len(spec), dt, f_peak / 1e3))
    print('  decimating filter processed %.1f MS/s (real time needs 2.4)' % (nsamp / dt / 1e6))
    if drops:
        print('  (the test signal is fed as fast as possible, faster than any receiver, so the engine dropped what\n'
              '   the blocks could not take, as designed; this is not data lost from a receiver)')
    ok = abs(f_peak - 100e3) < 2 * rate / 4096
    # RadioScope V8.3: the same chain fed at the real rate of a 2.4 MS/s receiver, to show whether this PC loses
    # data at that rate (the run above measures speed only)
    e2 = eng.Engine(log=lambda *a: None)
    src2 = sdr.OsmoSource(e2, 'src', {'args': 'file=%s,rate=%d,repeat=true,throttle=true' % (fn, rate),
                                      'sample_rate': rate, 'freq0': 1420e6})
    s2 = blocks_std.StreamToVector(e2, 's2v', {'type': 'complex', 'num_items': 4096})
    f2 = blocks_std.FFT(e2, 'fft', {'fft_size': 4096, 'forward': True, 'shift': True,
                                     'window': window.blackmanharris(4096)})
    m2 = blocks_std.ComplexToMag2(e2, 'mag', {'vlen': 4096})
    i2 = blocks_std.IntegrateXX(e2, 'int', {'decim': 16, 'vlen': 4096, 'type': 'float'})
    x2 = blocks_std.FreqXlatingFIR(e2, 'xl', {'decim': 50, 'taps': __import__('grlite.filters', fromlist=['x']).firdes.low_pass(1, rate, 10e3, 4e3), 'center_freq': 100e3, 'samp_rate': rate})
    h1 = Grab(e2, 'g1', 4096, np.float32)
    h2 = Grab(e2, 'g2', 1, np.complex64)
    for b in (src2, s2, f2, m2, i2, x2, h1, h2):
        e2.add(b)
    for a_, b_ in (('src', 's2v'), ('s2v', 'fft'), ('fft', 'mag'), ('mag', 'int'), ('int', 'g1'), ('src', 'xl'),
                   ('xl', 'g2')):
        e2.connect(a_, 0, b_, 0)
    e2.finalize()
    e2.start()
    time.sleep(3)
    lost = sum(buf.dropped for buf in e2.inbuf.values())
    e2.stop()
    got = sum(len(x) for x in h2.got) * 50 / rate
    lost2 = e2.loss_totals()
    rt_ok = not lost and not lost2 and got > 2.0
    print('  real-time run (2.4 MS/s for 3 s): %.1f s of signal processed, %s'
          % (got, 'nothing dropped' if rt_ok else 'data dropped - this PC is too slow for 2.4 MS/s (%s)' % (lost2 or lost)))
    # V3.2 (audit F19): saturation - a source far faster than the blocks; memory must stay bounded and stop prompt
    e3 = eng.Engine(log=lambda *a: None)

    class Flood(eng.Block):
        paced = True

        def __init__(self, e, name):
            eng.Block.__init__(self, e, name, {})
            self.out_ports = [(np.dtype(np.complex64), 1)]
            self.go = False

        def start(self):
            import threading
            self.go = True
            chunk = np.zeros(1 << 16, np.complex64)

            def run():
                while self.go:
                    self.push(0, chunk)
            threading.Thread(target=run, daemon=True).start()

        def stop(self):
            self.go = False

    class Slow(eng.Block):
        def __init__(self, e, name):
            eng.Block.__init__(self, e, name, {})
            self.in_ports = [(np.dtype(np.complex64), 1)]

        def work(self, ins):
            time.sleep(0.01)
            return [min(len(ins[0]), 4096)], []
    fl, sl = Flood(e3, 'flood'), Slow(e3, 'slow')
    e3.add(fl)
    e3.add(sl)
    e3.connect('flood', 0, 'slow', 0)
    e3.finalize()
    e3.start()
    time.sleep(2)
    t1 = time.time()
    e3.stop()
    t_stop = time.time() - t1
    sat_ok = e3.max_queued_items <= eng.SOURCE_QUEUE_CAP_ITEMS and t_stop < 3.5
    lost3 = sum(v[1] for v in e3.loss_totals().values())
    print('  saturation test: queue peak %.1f M samples (limit %.1f M), %.1f M samples counted as lost, stop in '
          '%.2f s - %s' % (e3.max_queued_items / 1e6, eng.SOURCE_QUEUE_CAP_ITEMS / 1e6, lost3 / 1e6, t_stop,
                           'OK' if sat_ok else 'FAILED'))
    print('  DSP engine (correct results):', 'OK' if ok else 'FAILED')
    print('  Real-time throughput at 2.4 MS/s:', 'PASS' if rt_ok else 'FAIL (this PC may lose data at 2.4 MS/s)')
    print('  Bounded memory under overload:', 'PASS' if sat_ok else 'FAIL')
    return ok and sat_ok


def wait_for_previous(timeout=30.0):
    """RadioScope V10.1: a copy started by "Move the receiver here" waits until the copy that started it has
    closed (and released the receiver and its log file). The flowgraph's own check (pkg_start) is then a no-op."""
    pid = os.environ.pop('RS_HANDOVER_WAIT', '')
    if not pid:
        return
    try:
        pid = int(pid)
    except ValueError:
        return

    def alive():
        if os.name == 'nt':
            try:
                import ctypes
                k = ctypes.windll.kernel32
                h = k.OpenProcess(0x1000 | 0x00100000, False, pid)
                if not h:
                    return False
                try:
                    return k.WaitForSingleObject(h, 0) == 0x102
                finally:
                    k.CloseHandle(h)
            except Exception:
                return False
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return False
        except Exception:
            return True
        try:
            with open('/proc/%d/stat' % pid) as fh:
                return fh.read().split(')')[-1].split()[0] != 'Z'
        except Exception:
            return True
    t0 = time.time()
    while time.time() - t0 < timeout and alive():
        time.sleep(0.2)
    time.sleep(1.0)


BUNDLED_GRC_SHA256 = {'1420MHz_Drift_Scan_Studio_V8.6.grc': '8355d60550ee183659bbcbc05a4131f7058e0816891907b17549de457a8220bf', '1420MHz_Drift_Scan_Studio_V8.6_small_blocks.grc': 'd2ddbb5de238fdbc4a30c8e00ffdd7bb7acf8eb8300c1fb1b59b76770dc23d6e'}      # V3.2: written by the package build


def grc_trust(path):
    """(trusted, reason): True only for the flowgraphs shipped with this program, unchanged."""
    import hashlib
    name = os.path.basename(path)
    want = BUNDLED_GRC_SHA256.get(name)
    if not want or os.path.normcase(os.path.dirname(os.path.abspath(path))) != os.path.normcase(ROOT):
        return False, 'This is not one of the flowgraphs shipped with 1420MHz Drift Scan Studio.'
    h = hashlib.sha256()
    with open(path, 'rb') as fh:
        for b in iter(lambda: fh.read(1 << 20), b''):
            h.update(b)
    if h.hexdigest() != want:
        return False, 'This flowgraph has been changed since it was shipped (its SHA-256 differs).'
    return True, ''


def main():
    ap = argparse.ArgumentParser(description='1420MHz Drift Scan Studio Standalone - the program without GNU Radio')
    ap.add_argument('grc', nargs='?', default=DEFAULT_GRC)
    ap.add_argument('--small-blocks', action='store_true', help='start the small blocks version (V2.6)')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--close-sdr', action='store_true', help='list other SDR programs and offer to close them')
    ap.add_argument('--no-sdr-check', action='store_true', help='do not look for other SDR programs at start-up')
    ap.add_argument('--probe-receivers', action='store_true', help=argparse.SUPPRESS)   # V9.5, used by the check
    a = ap.parse_args()
    if a.small_blocks:                    # V2.6: _2_RUN_1420MHZ_DRIFT_SCAN_STUDIO_SMALL_BLOCKS
        a.grc = SMALL_BLOCKS_GRC
    if a.probe_receivers:
        return probe_receivers()
    wait_for_previous()                   # V10.1: after "Move the receiver here" the old copy closes first
    if a.close_sdr:                       # RadioScope V9.3 (no log file, so the last 1420MHz Drift Scan Studio log is kept)
        print('1420MHz Drift Scan Studio %s - other SDR programs' % VERSION)
        import sdr_guard
        sdr_guard.console_check()
        return 0
    setup_logging()
    if a.check or a.selftest:
        # RadioScope V5.4: the exit code says whether 1420MHz Drift Scan Studio can start (0), and the installer checks it
        print('Packages:')
        ok = check_packages()
        missing = [m for m in ESSENTIAL if not ok.get(m)]
        good = not missing
        if missing:
            print('\n  MISSING essential packages: %s - 1420MHz Drift Scan Studio cannot start without them.' % ', '.join(missing))
        if not (ok.get('SoapySDR') or ok.get('rtlsdr')):
            print('  Note: no SDR support (SoapySDR or pyrtlsdr) - only files and test signals can be used.')
        headless = sys.platform.startswith('linux') and not (os.environ.get('DISPLAY') or
                                                             os.environ.get('WAYLAND_DISPLAY') or
                                                             os.environ.get('QT_QPA_PLATFORM'))
        if not missing and headless:          # V5.5: e.g. over ssh - Qt would abort without a display
            print('  Window test : skipped - no display (run the check on the desktop to test the window)')
        elif not missing:
            gok, gerr = gui_test()
            print('  Window test : %s' % ('OK' if gok else 'FAILED - %s' % gerr))
            good = good and gok
        wok, wpath = folder_writable(os.getcwd())
        print('  Data folder : %s - %s' % (wpath, 'writable' if wok else 'NOT WRITABLE. WARNING: ' + FOLDER_ADVICE))
        if a.selftest:
            good = selftest() and good
        print('\nAll done.' if good else '\nThe check FAILED - see the lines marked MISSING or FAILED above.')
        return 0 if good else 1
    if not os.path.exists(a.grc):
        print('Flowgraph not found:', a.grc)
        return 2
    trusted, why = grc_trust(a.grc)
    try:
        import matplotlib
        matplotlib.use('Qt5Agg')
    except Exception:
        pass
    from PyQt5 import Qt, QtCore, QtWidgets
    try:
        QtWidgets.QApplication.setAttribute(QtCore.Qt.AA_EnableHighDpiScaling, True)
    except Exception:
        pass
    app = Qt.QApplication(sys.argv)
    app.setApplicationName('1420MHz Drift Scan Studio')
    app.setStyle('Fusion')
    # RadioScope V9.3: offer to close other programs that may be holding a receiver, before the flowgraph
    # (and its receiver choice) is loaded
    if not a.no_sdr_check and os.environ.get('RADIOSCOPE_NO_SDR_CHECK', '') != '1':
        try:
            import sdr_guard
            sdr_guard.gui_check()
        except Exception as ex:
            print('1420MHz Drift Scan Studio: could not check for other SDR programs:', ex)
    if not trusted:
        # V3.2 (audit F15): a .grc file is a program - its Python blocks and snippets run when it is opened
        r = QtWidgets.QMessageBox.warning(
            None, '1420MHz Drift Scan Studio', '%s\n\n%s\n\nA .grc flowgraph contains Python code that runs when it '
            'is opened, with your permissions. Only open flowgraphs from people you trust.\n\nOpen it?' % (a.grc, why),
            QtWidgets.QMessageBox.Yes | QtWidgets.QMessageBox.No, QtWidgets.QMessageBox.No)
        if r != QtWidgets.QMessageBox.Yes:
            return 0
    from grlite.flowgraph import Flowgraph
    print('Loading', a.grc)
    try:
        fg = Flowgraph(a.grc)
    except SystemExit:
        return 0
    except Exception as ex:
        traceback.print_exc()
        QtWidgets.QMessageBox.critical(None, '1420MHz Drift Scan Studio', 'Could not load the flowgraph:\n\n%s\n\nSee the log file in %s'
                                       % (ex, log_dir()))
        return 1
    fg.setWindowTitle(fg.windowTitle() + '   [1420MHz Drift Scan Studio Standalone]')
    wok, wpath = folder_writable(os.getcwd())
    if not wok:                                   # V6.2
        print('1420MHz Drift Scan Studio: data folder not writable:', wpath)
        QtWidgets.QMessageBox.warning(None, '1420MHz Drift Scan Studio', '%s\n\nFolder: %s' % (FOLDER_ADVICE, wpath))
    fg.start()
    fg.show()
    import signal

    def sig_handler(*args):
        fg.close()
        Qt.QApplication.quit()
    signal.signal(signal.SIGINT, sig_handler)
    timer = Qt.QTimer()
    timer.start(500)
    timer.timeout.connect(lambda: None)
    rc = app.exec_()
    fg.stop()
    try:                                             # V3.2 (audit F19): losses of this run kept beside the data
        rec = fg.engine.write_loss_record(os.getcwd())
        print('Data-loss record:', rec, fg.engine.loss_totals() or 'no samples lost')
    except Exception as ex:
        print('Data-loss record not written:', ex)
    return rc


if __name__ == '__main__':
    sys.exit(main())
