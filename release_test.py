"""1420MHz Drift Scan Studio - release test (V7.1, 091226; audit F25 and A09).
The GNU Radio edition and the small-blocks edition must give identical results, and both must give the RIGHT
results, checked against values that do not come from the program itself:
  1. the same synthetic observation through the code taken from each .grc file (synthetic ezCol drift scan ->
     ezCol -> IF Average converter -> Drift Scan processing, radio convention, LSRK frame) and a Graph3D formula
     surface: every product must be present in both editions and equal - shape, gaps (NaN) and values;
  2. the LSRK correction against reference values worked out once with astropy 8.0.2 (an independent library;
     the program's own built-in method is tested), and the injected line found at its true velocity;
  3. the faults found by the independent audit of V6.4 (A01, A02, A03, A04, A08, A13, A15) must stay fixed.
Anything missing is a FAIL, never "not compared". The program window itself is tested separately (whole-program
tests with the Standalone engine). Usage: python3 release_test.py main.grc small_blocks.grc report.txt"""
import sys, os, types, tempfile, hashlib, json, zipfile, datetime as _d
import numpy as np
import yaml

# LSRK velocity correction (km/s) of the synthetic scan below (51.48 N, 0.0 E, 100 m; az 180, el 60; the 60 IF Average
# files from 2026-12-03 20:00:30 UTC every 120 s), from astropy 8.0.2: barycentric radial_velocity_correction plus
# the radial velocity in the LSRK frame of a point at rest in ICRS (SkyCoord.transform_to(LSRK())).
GOLD_LSRK = [-22.557, -22.575, -22.591, -22.605, -22.617, -22.627, -22.634, -22.64, -22.644, -22.645, -22.644, -22.641,
             -22.636, -22.629, -22.62, -22.609, -22.595, -22.58, -22.562, -22.543, -22.521, -22.497, -22.471, -22.443,
             -22.413, -22.38, -22.346, -22.309, -22.271, -22.23, -22.188, -22.143, -22.096, -22.047, -21.996, -21.943,
             -21.888, -21.831, -21.772, -21.71, -21.647, -21.582, -21.514, -21.445, -21.374, -21.3, -21.225, -21.147,
             -21.068, -20.986, -20.903, -20.818, -20.73, -20.641, -20.55, -20.457, -20.361, -20.264, -20.165, -20.064]
T0 = _d.datetime(2026, 12, 3, 20, 0, tzinfo=_d.timezone.utc)


def _qt_stub():
    for n in ['PyQt5', 'PyQt5.QtCore', 'PyQt5.QtGui', 'PyQt5.QtWidgets', 'PyQt5.QtPrintSupport']:
        sys.modules.setdefault(n, types.ModuleType(n))

    class Any(object):
        def __getattr__(s, k):
            return Any()

        def __call__(s, *a, **k):
            return Any()

        def __mro_entries__(s, b):
            return (object,)
    for n in ['QtCore', 'QtGui', 'QtWidgets', 'QtPrintSupport']:
        m = sys.modules['PyQt5.' + n]
        m.__getattr__ = lambda k: Any()
        setattr(sys.modules['PyQt5'], n, m)


def module_from(grc, names):
    d = yaml.safe_load(open(grc, encoding='utf-8'))
    for name in names:
        for b in d['blocks']:
            p = b['parameters']
            src = p.get('source_code') or p.get('_source_code') or ''
            if b['name'] == name and src:
                m = types.ModuleType('rt_' + b['name'])
                m.__dict__['__name__'] = 'rt_' + b['name']
                try:
                    exec(compile(src, b['name'], 'exec'), m.__dict__)
                except SystemExit:
                    pass
                return m, hashlib.sha256(src.encode('utf-8')).hexdigest()
    raise KeyError('none of the blocks %s in %s' % (names, os.path.basename(grc)))


def formula_from(grc):
    """The Graph3D formula code of an edition (only that part - the plotting needs Qt)."""
    import re, textwrap
    d = yaml.safe_load(open(grc, encoding='utf-8'))
    for b in d['blocks']:
        src = b['parameters'].get('source_code') or ''
        if isinstance(src, str) and 'def _check_formula' in src:
            i = src.index('_SAFE = {')
            i = src.rindex('\n', 0, i) + 1
            j = src.index('def presets_dir', i)
            j = src.rindex('\n', 0, j) + 1
            code = textwrap.dedent(src[i:j])
            ns = dict(np=np, re=re, Series=lambda *a: a, _grid_series=lambda name, X, Y, Z: Z)
            exec(code, ns)
            return lambda *a: np.array(ns['formula_surface'](*a)[0], float)
    raise KeyError('Graph3D formula code not found')


def pipeline(obs, dss, work):
    ez = os.path.join(work, 'syn.txt')
    obs.synthetic_ezcol(ez, start=T0, minutes=120, step_s=60)
    out = os.path.join(work, 'ifavg')
    w = obs.ezcol_to_ifavg([ez], out, 2)
    s = dss.Session(log=lambda *a: None)
    s.load(out)
    s.set_velocity(0, 2, 51.48, 0.0, 100, 180, 60, method='builtin')
    r = s.run(10, 90, 7, 2)
    return dict(n_ifavg=len(w), corr=np.array(s.corr), mxb=np.array(s.framed(r.db_mxb), float), raw=np.array(r.raw_in),
                vel=np.array(s.velocities), rawf=np.array(s.framed(r.raw_in), float), epochs=np.array(s.epochs, float))


def same(a, b):
    a, b = np.asarray(a), np.asarray(b)
    if a.shape != b.shape:
        return False, 'shapes %s and %s' % (a.shape, b.shape)
    if a.dtype.kind == 'f' or b.dtype.kind == 'f':
        if not np.array_equal(np.isnan(a.astype(float)), np.isnan(b.astype(float))):
            return False, 'gaps (NaN) differ'
        return bool(np.array_equal(a, b, equal_nan=True)), ''
    return bool(np.array_equal(a, b)), ''


def audit_cases(obs, dss, g3d, work):
    """The audit's faults, each tried on this edition's code. Returns [(name, ok, detail)]."""
    out = []

    def case(name, fn):
        try:
            ok, det = fn()
        except Exception as e:
            ok, det = False, 'error: %s' % e
        out.append((name, bool(ok), det))

    def ifa(folder, name, stamp, f0=1420.0, n=64, step=0.001):
        os.makedirs(folder, exist_ok=True)
        with open(os.path.join(folder, name), 'w') as fh:
            fh.write(stamp + '\n' + ''.join('%.9f  1.0\n' % (f0 + k * step) for k in range(n)))

    def a01():
        f = os.path.join(work, 'a01')
        ifa(f, 'a.txt', '3/11/2025 1:00:00 PM  Counts:1', 1420.0)
        ifa(f, 'b.txt', '3/11/2025 1:01:00 PM  Counts:1', 1420.01)
        try:
            dss.Session(log=lambda *a: None).load(f)
            return False, 'files 10 kHz apart were averaged together'
        except ValueError:
            return True, 'refused'
    case('A01 IF Average files 10 kHz apart (1 kHz channels) are refused', a01)

    def a02():
        r = obs.ds_rebin(np.array([1., 2, 3]), np.array([[10., 20, 30]]), np.array([0., 1, 2, 3, 4]))[0]
        return bool(np.isnan(r[0]) and np.isnan(r[4]) and list(r[1:4]) == [10, 20, 30]), str(r.tolist())
    case('A02 regridding makes no channels up outside the measured band', a02)

    def a03():
        f = os.path.join(work, 'a03', 'LTO_A180_E045_200503_000005')
        for i, st in enumerate(['5/3/2020 0:00:05 AM  Counts:451000', '5/3/2020 12:14:01 AM  Counts:451000',
                                '5/3/2020 13:05:00 PM  Counts:451000']):
            ifa(f, 'LTO_A180_E045_200503_%04d.txt' % (i + 1), st)
        s = dss.Session(log=lambda *a: None)
        s.load(f)
        want = [_d.datetime(2020, 5, 3, h, m, sec, tzinfo=_d.timezone.utc).timestamp() for h, m, sec in
                ((0, 0, 5), (12, 14, 1), (13, 5, 0))]
        g = os.path.join(work, 'a03b')
        ifa(g, 'a.txt', '3/11/2025 11:59:00 PM  Counts:902000')
        ifa(g, 'b.txt', '3/12/2025 12:00:30 AM  Counts:451000')
        s2 = dss.Session(log=lambda *a: None)
        s2.load(g, zone='UTC')
        mid = _d.datetime(2025, 3, 12, 0, 0, 30, tzinfo=_d.timezone.utc).timestamp()
        return list(s.epochs) == want and s2.epochs[1] == mid, 'ifAvgEzCol %s; SDR# 12:00:30 AM -> %s' % (
            list(map(int, s.epochs)) == list(map(int, want)), _d.datetime.fromtimestamp(s2.epochs[1], _d.timezone.utc))
    case('A03 time stamps: ifAvgEzCol 24-hour UTC; SDR# 12 AM = just after midnight', a03)

    def a04():
        p = os.path.join(work, 'a04.csv')
        open(p, 'w').write('time,A,B\n2026-12-01 12:00:00,1,2\n2026-12-01 12:01:00,,3\n')
        t, V, names, u = g3d.read_vlf(p)
        return bool(names == ['A', 'B'] and V[0].tolist() == [1, 2] and np.isnan(V[1, 0]) and V[1, 1] == 3), str(V.tolist())
    case('A04 a blank VLF cell stays under its own station', a04)

    def a08():
        p = os.path.join(work, 'a08.csv')
        open(p, 'w').write('time,A,B\n2026-12-01 12:00:00,1,2\n2026-12-01 12:01:00,3,4\n')
        return g3d.vlf_kind(p) == 'timeseries', str(g3d.vlf_kind(p))
    case('A08 a time-series CSV with a heading line is recognised', a08)

    def a13():
        p = os.path.join(work, 'a13.txt')
        open(p, 'w').write('from ezCol\nlat 52 long -1 amsl 1 name T\nfreqMin 1419.2 freqMax 1421.61 freqBinQty 256\n'
                           '# freqBinCentres 1419.205000 1421.595625\n2026-12-09T00:00:00 ' + ' '.join(['1'] * 256) + '\n')
        f1 = obs.read_ezcol(p)['freqs']
        f2 = dss.read_ezcol_rows(p)[0]
        return abs(f1[-1] - 1421.595625) < 1e-9 and abs(f2[-1] - 1421.595625) < 1e-9, '%.6f / %.6f' % (f1[-1], f2[-1])
    case('A13 the ezCol channel centres (# freqBinCentres) are used', a13)

    def a15():
        z = os.path.join(work, 'a15.zip')
        with zipfile.ZipFile(z, 'w') as zf:
            zf.writestr('data/a.txt', 'x')
            zf.writestr('data/A.txt', 'y')
        try:
            dss.check_archive(z)
            return False, 'accepted'
        except ValueError as e:
            return True, str(e)[:60]
    case('A15 an archive with names differing only in capitals is refused', a15)
    return out


def main(main_grc, sb_grc, report):
    _qt_stub()
    lines = ['1420MHz Drift Scan Studio - release test V7.1 (audit F25, A09)', 'main: %s' % os.path.basename(main_grc),
             'small blocks: %s' % os.path.basename(sb_grc), '']
    ok = True
    res, cases = {}, {}
    for tag, grc in (('main', main_grc), ('small blocks', sb_grc)):
        try:
            obs, h1 = module_from(grc, ['observing_tools'])
            dss, h2 = module_from(grc, ['drift_scan_studio'])
            g3d, h3 = module_from(grc, ['g3d', 'graph3d_data_readers'])
            with tempfile.TemporaryDirectory() as td:
                res[tag] = pipeline(obs, dss, td)
                cases[tag] = audit_cases(obs, dss, g3d, td)
            res[tag]['g3d'] = formula_from(grc)('sin(x)*cos(y)+0.1*x^2', -3, 3, -3, 3, 40)
            lines.append('%-13s observing_tools %s...  drift_scan_studio %s...  VLF readers %s...'
                         % (tag, h1[:12], h2[:12], h3[:12]))
        except Exception as e:
            ok = False
            res.setdefault(tag, {})
            cases.setdefault(tag, [])
            lines.append('%-13s FAIL - could not run: %s' % (tag, e))
    a, b = res.get('main', {}), res.get('small blocks', {})
    lines.append('')
    lines.append('1. Both editions give the same results')
    for k in ('n_ifavg', 'epochs', 'corr', 'vel', 'raw', 'mxb', 'g3d'):
        if k not in a or k not in b:
            ok = False
            lines.append('  %-8s FAIL - missing in %s' % (k, 'main' if k not in a else 'small blocks'))
            continue
        same_, why = same(a[k], b[k])
        ok &= same_
        lines.append('  %-8s identical in both editions: %s %s' % (k, 'YES' if same_ else 'NO - FAIL', why))
    lines.append('')
    lines.append('2. Against values that do not come from the program')
    if 'corr' in a and len(a['corr']) == len(GOLD_LSRK):
        dv = float(np.max(np.abs(a['corr'] - np.array(GOLD_LSRK))))
        good = dv <= 0.05
        ok &= good
        lines.append('  LSRK correction (built-in method) against astropy: largest difference %.3f km/s - %s'
                     % (dv, 'PASS' if good else 'FAIL (more than 0.05 km/s)'))
        e = (a['epochs'] - T0.timestamp())
        good = bool(np.allclose(e, 30 + 120 * np.arange(60)))
        ok &= good
        lines.append('  IF Average time stamps: 60 files every 120 s from 20:00:30 UTC - %s' % ('PASS' if good else 'FAIL'))
        v = a['vel']
        mid = a['rawf'].shape[0] // 2
        row = a['rawf'][mid]
        k = int(np.nanargmax(np.where(np.isfinite(row), row, -np.inf)))
        ph = (a['epochs'][mid] - T0.timestamp()) / (119 * 60.0)
        v_true = -10 + 60 * ph + GOLD_LSRK[mid]           # injected (topocentric, radio) + the astropy LSRK correction
        ch = abs(v[1] - v[0])
        good = abs(v[k] - v_true) <= ch
        ok &= good
        lines.append('  injected line in the middle spectrum: %.2f km/s LSRK; found at %.2f km/s (channel %.2f km/s) - %s'
                     % (v_true, v[k], ch, 'PASS' if good else 'FAIL'))
    else:
        ok = False
        lines.append('  FAIL - the LSRK corrections are missing or of the wrong length')
    lines.append('')
    lines.append('3. Faults found by the audit of V6.4 stay fixed')
    for tag in ('main', 'small blocks'):
        if not cases.get(tag):
            ok = False
            lines.append('  %-13s FAIL - not run' % tag)
        for name, good, det in cases.get(tag, []):
            ok &= good
            lines.append('  %-13s %s - %s (%s)' % (tag, name, 'PASS' if good else 'FAIL', det))
    lines.append('')
    lines.append('RESULT: %s' % ('PASS - both editions give identical and correct results' if ok else 'FAIL'))
    open(report, 'w').write('\n'.join(lines) + '\n')
    print('\n'.join(lines))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main(*sys.argv[1:4]))
