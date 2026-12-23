#!/usr/bin/env python3
"""
Erdős #475: one-shot verifier.  Thomas Sevc's project; written by Claude (Anthropic), with ChatGPT (OpenAI)
and Gemini (Google) as collaborators.  December 23, 2026.

Reruns the checks behind every claim in the project and prints one line per claim:
    PASS     the check ran and agreed with the claim
    FAIL     the check ran and disagreed (or a file is missing / changed)
    SKIPPED  not checked in this mode, with the reason (cited result, proof only, too long for this mode, no network)
A PASS on a claim labelled [proved] means its computational spot check passed; it does not verify the proof.

Usage (normally through verify_all.sh, which compiles the C sources first):
    python3 verify.py [--quick | --full] [--heavy] [--only ID[,ID...]] [--list] [--root DIR] [--build DIR] [--jobs N]
"""
import argparse, concurrent.futures as cf, hashlib, json, os, re, subprocess, sys, time, urllib.request, gzip

HERE = os.path.dirname(os.path.abspath(__file__))

# ----------------------------------------------------------------------------------------------------------------
# helpers
class Ctx: pass
C = Ctx()

def run(cmd, timeout=3600, cwd=None, shell=False, stdout_only=False):
    t0 = time.time()
    try:
        r = subprocess.run(cmd, shell=shell, cwd=cwd or C.build, capture_output=True, text=True, timeout=timeout)
        out = r.stdout if stdout_only else r.stdout + r.stderr
        return r.returncode, out, time.time() - t0
    except subprocess.TimeoutExpired:
        return -9, f'TIMEOUT after {timeout}s', time.time() - t0

def B(name): return os.path.join(C.build, name)
def R(*p): return os.path.join(C.root, *p)
def need(*paths):
    miss = [p for p in paths if not os.path.exists(p)]
    if miss: raise Missing('missing file(s): ' + ', '.join(os.path.relpath(m, C.root) for m in miss))
class Missing(Exception): pass
class Skip(Exception): pass

def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for blk in iter(lambda: f.read(1 << 20), b''): h.update(blk)
    return h.hexdigest()

def field(text, key):
    m = re.search(r'\b' + re.escape(key) + r'=(-?\d+)', text)
    return int(m.group(1)) if m else None

def isprime(n): return n > 1 and all(n % d for d in range(2, int(n ** .5) + 1))
def primes(a, b): return [q for q in range(a, b + 1) if isprime(q)]

def py(script, *args, timeout=3600):
    return run([sys.executable, '-I', B(script)] + [str(a) for a in args], timeout=timeout)

def ok(msg): return ('PASS', msg)
def bad(msg): return ('FAIL', msg)

# ----------------------------------------------------------------------------------------------------------------
# V: bundle integrity
def v_hashes():
    man = os.path.join(HERE, 'data_sha256.txt'); need(man)
    rows = [l.split(None, 1) for l in open(man) if l.strip() and not l.startswith('#')]
    if C.layout == 'repo':   # only the folders the public repo carries; its README is edited on GitHub
        rows = [(h, rel) for h, rel in rows if rel.strip().split('/')[0] in ('certificates', 'code', 'logs') and os.path.exists(R(rel.strip()))]
    changed, missing = [], []
    for h, rel in rows:
        rel = rel.strip(); p = os.path.normpath(os.path.join(C.root, rel))
        if not os.path.exists(p): missing.append(rel); continue
        if sha256(p) != h: changed.append(rel)
    if changed or missing:
        return bad(f'{len(changed)} changed, {len(missing)} missing of {len(rows)} recorded files; changed: {changed[:6]} missing: {missing[:6]}')
    return ok(f'all {len(rows)} recorded result, log, certificate and code files match their Dec 23 SHA256' + (' (public-repo subset: certificates, code, logs)' if C.layout == 'repo' else ''))

def v_vendored():
    orig = os.path.join(HERE, 'src', 'ORIGINS.txt'); need(orig)
    diff, gone, n = [], [], 0
    for line in open(orig):
        if not line.strip() or line.startswith('#'): continue
        name, rel = line.split()
        p = os.path.normpath(os.path.join(C.root, rel))
        n += 1
        if not os.path.exists(p): gone.append(rel); continue
        if sha256(p) != sha256(os.path.join(HERE, 'src', name)): diff.append(name)
    if diff: return bad(f'vendored copies differ from project originals: {diff}')
    msg = f'{n - len(gone)} of {n} vendored sources identical to the project originals'
    if gone: msg += f' ({len(gone)} originals not present under --root: {gone[:4]})'
    return ok(msg)

# ----------------------------------------------------------------------------------------------------------------
# R: computer check of all subsets (public repo github.com/Sevcheck/erdos-475)
def r_certs_small():
    sums = R('release', 'erdos475', 'SHA256SUMS')
    if not os.path.exists(sums): sums = R('SHA256SUMS')   # public repo keeps it at the top
    need(sums)
    exp = {l.split()[1]: l.split()[0] for l in open(sums) if l.strip()}
    msgs = []
    for rel, h in exp.items():
        if not rel.startswith('certificates/'): continue
        need(R(rel))
        if sha256(R(rel)) != h: return bad(f'{rel} SHA256 differs from release SHA256SUMS')
    for p in [3, 5, 7, 11, 13, 17, 19, 23]:
        f = R('certificates', f'orderings_p{p}.txt.gz'); need(f)
        rc, out, _ = run(f'zcat "{f}" | "{B("check_certs")}" {p}', shell=True)
        if rc != 0 or 'PASS' not in out: return bad(f'check_certs.c p={p}: {out.strip()[:200]}')
    tmp = os.path.join(C.build, 'tmp_certs'); os.makedirs(tmp, exist_ok=True)
    for p in [3, 5, 7, 11, 13, 17]:
        f = R('certificates', f'orderings_p{p}.txt.gz'); u = os.path.join(tmp, f'p{p}.txt')
        open(u, 'wb').write(gzip.open(f).read())
        rc, out, _ = py('check_certs.py', p, u)
        if rc != 0: return bad(f'check_certs.py p={p}: {out.strip()[-200:]}')
    return ok('SHA256 of 8 certificate files match SHA256SUMS; C checker PASS for p = 3..23; independent Python checker PASS for p = 3..17')

def r_certs_big():
    sums = R('release', 'assets', 'SHA256SUMS'); need(sums)
    exp = {l.split()[1]: l.split()[0] for l in open(sums) if l.strip()}
    for name, h in exp.items():
        for loc in [R('release', 'assets', name), R('certificates', name)]:
            if os.path.exists(loc) and sha256(loc) != h: return bad(f'{os.path.relpath(loc, C.root)} SHA256 differs from release v1.0 SHA256SUMS')
    out_all = []
    for p in [29, 31]:
        f = R('certificates', f'orderings_p{p}.txt.gz')
        if not os.path.exists(f): f = R('release', 'assets', f'orderings_p{p}.txt.gz')
        need(f)
        rc, out, dt = run(f'zcat "{f}" | "{B("check_certs")}" {p}', shell=True, timeout=7200)
        if rc != 0 or 'PASS' not in out: return bad(f'check_certs.c p={p}: {out.strip()[:200]}')
        out_all.append(f'p={p} {field(out, "lines"):,} orderings cover all {2**(p-1)-1:,} subsets ({dt:.0f}s)')
    return ok('release v1.0 SHA256 match; ' + '; '.join(out_all))

def r_verify():
    log = R('logs', 'verify_runs.txt'); need(log)
    exp = {int(m[1]): m[0] for m in re.finditer(r'verify p=(\d+) subsets=\d+ verified=\d+ via_dfs=\d+ unresolved=\d+', open(log).read())}
    res = []
    for p in sorted(exp):
        rc, out, _ = run([B('verify'), str(p), str(C.threads)], timeout=1800)
        m = re.search(r'verify p=\d+ subsets=\d+ verified=\d+ via_dfs=\d+ unresolved=\d+', out)
        if rc != 0 or not m or m[0] != exp[p] or 'NO VALID' in out: return bad(f'verify.c p={p}: got "{m[0] if m else out[:120]}", log "{exp[p]}"')
        res.append(p)
    return ok(f'verify.c (no symmetry, every subset) reproduces verify_runs.txt exactly for p = {",".join(map(str,res))}: all subsets verified, 0 unresolved')

def r_solve():
    log = R('logs', 'solve_runs.txt'); need(log)
    txt = open(log).read()
    done = []
    for p in [3, 5, 7, 11, 13, 17, 19, 23, 29]:
        m = re.search(rf'^p={p} g=\d+ orbits=(\d+) .*FAIL=0.*$\n(orbits by size:.*)$', txt, re.M)
        if not m: return bad(f'no p={p} line in solve_runs.txt')
        rc, out, _ = run([B('solve'), str(p), str(C.threads)], timeout=1800)
        o = re.search(r'orbits=(\d+) .*FAIL=(\d+)', out); s = re.search(r'orbits by size:.*', out)
        if rc != 0 or not o or o[1] != m[1] or o[2] != '0' or not s or s[0].strip() != m[2].strip():
            return bad(f'solve.c p={p} differs from solve_runs.txt')
        done.append(p)
    return ok(f'solve.c rerun reproduces class counts (total and per size) with FAIL=0 for p = {",".join(map(str,done))}')

def r_runs_log():
    need(R('logs', 'solve_runs.txt'))
    rc, out, _ = py('loginteg.py', 'runs', R('logs', 'solve_runs.txt'))
    return ok(out.strip()[5:]) if rc == 0 else bad(out.strip())

def r_ckpt(p):
    def f():
        need(R('logs', f'checkpoint_p{p}.txt.gz'), R('logs', 'solve_runs.txt'))
        rc, out, _ = py('loginteg.py', 'ckpt', R('logs', f'checkpoint_p{p}.txt.gz'), R('logs', 'solve_runs.txt'))
        return ok(out.strip()[5:] + ' [log check, not a rerun]') if rc == 0 else bad(out.strip())
    return f

def r_rerun(p, est):
    def f():
        need(R('logs', 'solve_runs.txt'))
        m = [x for x in re.finditer(rf'^p={p} g=\d+ orbits=(\d+) .*FAIL=0', open(R('logs', 'solve_runs.txt')).read(), re.M)]
        if not m: return bad(f'no p={p} line in solve_runs.txt')
        ck = os.path.join(C.build, f'rerun_ckpt_p{p}.txt')
        if os.path.exists(ck) and not C.resume: os.remove(ck)
        rc, out, dt = run([B('solve_ckpt'), str(p), str(C.threads), ck], timeout=2_000_000)
        o = re.search(r'orbits=(\d+) .*?FAIL=(\d+)(?: badcheck=(\d+))?', out)
        if rc != 0 or not o or o[1] != m[-1][1] or o[2] != '0' or (o[3] or '0') != '0' or 'COUNTEREXAMPLE' in out:
            return bad(f'solve_ckpt p={p} rerun: {out.strip()[-300:]}')
        return ok(f'solve_ckpt rerun p={p}: {int(o[1]):,} classes, FAIL=0, badcheck=0, matches solve_runs.txt ({dt/60:.0f} min)')
    return f

PUBLIC_RELEASE_SUMS = """a73e8cc5f13afdeaba376447b1e2e319c48d5d0da59b89cb65e06abfc2b0f129  orderings_p29.txt.gz
7999a73e7754574f36e8500edda220902b6bcb7a5df589f092f959c20ceea85a  orderings_p31.txt.gz"""
# The public v1.0 assets were regenerated on Thomas's own machine (Dec 7, 2026), so their bytes and hashes differ from
# the project copies of the Nov 28 run (release/assets/). Both are complete certificates: R2 checks the project copies,
# R10 (full mode) downloads and checks the public ones. The hashes above are the published SHA256SUMS, read Dec 23.

def _get(u, timeout=60):
    req = urllib.request.Request(u, headers={'User-Agent': 'erdos475-verifier'})
    return urllib.request.urlopen(req, timeout=timeout).read()

def r_github():
    try:
        repo_sums = _get('https://raw.githubusercontent.com/Sevcheck/erdos-475/main/SHA256SUMS').decode()
        rel_sums = _get('https://github.com/Sevcheck/erdos-475/releases/download/v1.0/SHA256SUMS').decode()
    except Exception as e:
        raise Skip(f'network unavailable ({type(e).__name__}); rerun with internet access')
    loc1 = open(R('release', 'erdos475', 'SHA256SUMS') if os.path.exists(R('release', 'erdos475', 'SHA256SUMS')) else R('SHA256SUMS')).read()
    norm = lambda s: sorted(l.split() for l in s.splitlines() if l.strip())
    if norm(repo_sums) != norm(loc1): return bad('public repo SHA256SUMS differs from the project copy')
    if norm(rel_sums) != norm(PUBLIC_RELEASE_SUMS): return bad('public release v1.0 SHA256SUMS has changed since Dec 23, 2026')
    codes = []
    for name in ['check_certs.c', 'check_certs.py', 'solve.c', 'solve_ckpt.c', 'solve_emit.c', 'verify.c']:
        remote = _get(f'https://raw.githubusercontent.com/Sevcheck/erdos-475/main/code/{name}')
        if hashlib.sha256(remote).hexdigest() != sha256(R('code', name)): codes.append(name)
    if codes: return bad(f'public code differs from project copy: {codes}')
    return ok('public repo SHA256SUMS (certificates p <= 23) and the 6 code files are identical to the project copies; '
              'release v1.0 SHA256SUMS unchanged since Dec 23 (its p29/p31 assets are a separate regeneration, checked in R10)')

def r_public_assets():
    d = os.path.join(C.build, 'public_release'); os.makedirs(d, exist_ok=True)
    res = []
    for line in PUBLIC_RELEASE_SUMS.splitlines():
        h, name = line.split(); f = os.path.join(d, name)
        if not (os.path.exists(f) and sha256(f) == h):
            try:
                with open(f, 'wb') as fh: fh.write(_get(f'https://github.com/Sevcheck/erdos-475/releases/download/v1.0/{name}', timeout=3600))
            except Exception as e:
                raise Skip(f'could not download {name} ({type(e).__name__})')
        if sha256(f) != h: return bad(f'{name}: downloaded file does not match the published SHA256SUMS')
        p = int(re.search(r'p(\d+)', name)[1])
        rc, out, dt = run(f'zcat "{f}" | "{B("check_certs")}" {p}', shell=True, timeout=7200)
        if rc != 0 or 'PASS' not in out: return bad(f'public {name}: {out.strip()[:200]}')
        res.append(f'p={p} {field(out, "lines"):,} orderings PASS')
    return ok('public release v1.0 assets downloaded, SHA256 match the published SHA256SUMS, check_certs: ' + '; '.join(res))

# ----------------------------------------------------------------------------------------------------------------
# K: forced vertices / prescribed first element (theory/k4-claude, board T5 and T11)
def arr(m, p, timeout=7200):
    rc, out, dt = run([B('arr2'), str(m), str(p)], timeout=timeout)
    if rc != 0: raise RuntimeError(f'arr2 {m} {p}: {out[-200:]}')
    return out

def witness(out):
    m = re.search(r'witness primes:([\d ]*)', out); return [int(x) for x in m[1].split()] if m else []

def brute(*a, timeout=1800):
    rc, out, _ = run([B('brute')] + [str(x) for x in a], timeout=timeout)
    return rc, out.strip().splitlines()[-1] if out.strip() else out

def k_size3():
    q = arr(3, 0)
    if field(q, 'leaves') != 6 or field(q, 'real_failure_leaves') != 6: return bad('arr2 3 0: expected 6 leaves')
    for p in [5, 7, 101]:
        o = arr(3, p)
        if field(o, 'real_failure_leaves') != 6: return bad(f'arr2 3 {p}: expected 6 real failure leaves')
    msgs = []
    for p in [7, 11, 13, 17, 19, 23]:
        rc, line = brute('forced', p, 3)
        if rc != 0 or field(line, 'unexpected') != 0 or field(line, 'forced') != p - 1:
            return bad(f'brute force p={p}: {line}')
    return ok('exact search over Q: 6 leaves (the labelings of {x,2x,-x}, y=x), witness primes ' + str(witness(q)) +
              '; F_p searches at 5, 7, 101 give the same 6; brute force at p = 7..23: forced cases are exactly {x,2x,-x}, y=x (p-1 per prime)')

def k_sizes(ms, bp):
    def f():
        info = []
        for m in ms:
            q = arr(m, 0)
            if field(q, 'leaves') != 0: return bad(f'arr2 {m} 0: leaves={field(q, "leaves")}')
            wp = [w for w in witness(q) if w >= m + 2]
            for w in wp:
                o = arr(m, w)
                if field(o, 'leaves') != 0: return bad(f'arr2 {m} {w}: leaves={field(o, "leaves")}')
            info.append(f'm={m}: Q {field(q, "nodes"):,} nodes 0 leaves, witness primes >= m+2 {wp} all 0 leaves')
            for p in bp:
                if p - 1 < m: continue
                rc, line = brute('forced', p, m)
                if rc != 0 or field(line, 'forced') != 0: return bad(f'brute force p={p} m={m}: {line}')
        return ok('; '.join(info) + f'; brute force (no linear algebra) at p = {",".join(map(str,bp))}: 0 forced vertices')
    return f

def k_size7():
    q = arr(7, 0)
    if field(q, 'leaves') != 0: return bad('arr2 7 0: leaves != 0')
    wp = [w for w in witness(q) if w >= 9]
    with cf.ThreadPoolExecutor(C.threads) as ex:
        outs = list(ex.map(lambda w: (w, arr(7, w)), wp))
    badp = [w for w, o in outs if field(o, 'leaves') != 0]
    if badp: return bad(f'size 7 leaves at {badp}')
    for p in [11, 13, 17, 19]:
        rc, line = brute('forced', p, 7)
        if rc != 0 or field(line, 'forced') != 0: return bad(f'brute force p={p} m=7: {line}')
    return ok(f'Q search {field(q, "nodes"):,} nodes, 0 leaves (log: 647,659); witness primes {witness(q)}; F_p at {wp}: 0 leaves; brute force p = 11..19: 0 forced')

def k_size8_log():
    d = R('theory', 'k4-claude', 'logs', 'm8'); need(d)
    rc, out, _ = py('loginteg.py', 'size8', d)
    if rc != 0: return bad(out.strip())
    for p in [11, 13, 17, 19]:
        rc2, line = brute('forced', p, 8)
        if rc2 != 0 or field(line, 'forced') != 0: return bad(f'brute force p={p} m=8: {line}')
    return ok(out.strip()[5:] + ' [log check]; brute force p = 11..19, m = 8: 0 forced')

def k_size8_rerun():
    tbl = R('theory', 'k4-claude', 'logs', 'm8', 'size8_all_runs_table.txt'); need(tbl)
    exp = {}
    for L in open(tbl):
        name, levels = L.split('|')[0].strip(), L.split('|')[1]
        exp[name] = levels.split(':')[1].split()
    res = []
    wp = None
    for name in ['lv8_q'] + [k for k in exp if k != 'lv8_q']:
        p = 0 if name == 'lv8_q' else int(name[5:])
        d = os.path.join(C.build, 'size8', name)
        if os.path.exists(d) and not C.resume: subprocess.run(['rm', '-rf', d])
        rc, out, dt = run(['bash', B('size8_run.sh'), '8', str(p), d, str(C.threads), B('lvl')], timeout=10 ** 6)
        prog = open(os.path.join(d, 'progress.log')).read() if os.path.exists(os.path.join(d, 'progress.log')) else ''
        lv = re.findall(r'^\d\d:\d\d:\d\d level \d+: (\d+) nodes', prog, re.M)
        summ = open(os.path.join(d, 'summary.txt')).read() if os.path.exists(os.path.join(d, 'summary.txt')) else ''
        leaves = sum(int(x) for x in re.findall(r'\bleaves=(\d+)', summ))
        if 'FINISHED' not in prog or lv != exp[name] or leaves != 0:
            return bad(f'size 8 rerun {name}: levels {lv} vs log {exp[name]}, leaves {leaves}')
        res.append(f'{name} {sum(map(int, lv)):,} nodes ({dt/60:.0f} min)')
    return ok('size 8 rerun: every run matches the logged level counts with 0 leaves: ' + '; '.join(res))

def k_startany():
    out = []
    for p in [5, 7, 11, 13, 17, 19]:
        rc, line = brute('startany', p, 9)
        if rc != 0 or field(line, 'failures') != 0: return bad(f'p={p}: {line}')
        out.append(f'p={p}: {field(line, "cases(B,b)") or line.split("cases(B,b)=")[1].split()[0]} cases')
    return ok('brute force, every B with |B| <= 9 and sum B != 0, every first element b != sum B: a strong ordering starting with b exists; ' + ', '.join(out))

def k_thmC():
    rc, out, _ = py('ct_coeff.py', 8)
    vals = dict((int(a), int(b)) for a, b in re.findall(r't=(\d+) C_t=(-?\d+)', out))
    if rc != 0 or vals.get(2) != -1 or any(vals.get(t) != 0 for t in range(3, 9)): return bad(f'ct_coeff.py: {vals}')
    return ok('Nullstellensatz coefficient C_t computed exactly: C_2 = -1, C_3 .. C_8 = 0 (matches parity/ct_coeff.log through t = 8)')

def k_propD():
    rc, out, _ = py('signed_count.py', 8, timeout=1800)
    cs = dict((int(a), int(b)) for a, b in re.findall(r'm=(\d+):.*?c_m = (-?\d+)', out))
    zW = re.findall(r'Alt\[V\(0,s\)\] zero at random points: (\w+)', out)
    zG = re.findall(r'Alt\[V\(s\)\] \(old C_t\) zero: (\w+)', out)
    want = {2: -1, 3: 1, 4: 1, 5: 4, 6: 28, 7: -966, 8: -366468}
    if rc != 0 or cs != want or any(z != 'True' for z in zW) or zG[1:] != ['True'] * 6:
        return bad(f'signed_count.py: c_m={cs}, W zero {zW}, G zero {zG}')
    return ok('c_2..c_8 = -1, 1, 1, 4, 28, -966, -366468 (CRT over 8 primes); Alt[V(0,s)] = 0 for m = 2..8 and Alt[V(s)] = 0 for m = 3..8 at random points')

def k_nodes():
    pairs = [(4, 7, 88), (4, 59, 88), (5, 11, 1100), (5, 223, 1100), (5, 7, 1035)]
    res = []
    for m, p, expn in pairs:
        rc1, o1, _ = run([B('arrangement'), str(m), '1', str(p)], timeout=600)
        o2 = arr(m, p)
        n1, n2 = field(o1, 'nodes'), field(o2, 'nodes')
        if n1 != n2 or n1 != expn or field(o1, 'leaves') != 0: return bad(f'm={m} p={p}: arrangement.c {n1}, arr2 {n2}, expected {expn}')
        res.append(f'm={m},p={p}:{n1}')
    return ok('arrangement.c and arr2.c give identical node counts and 0 leaves: ' + ', '.join(res))

def k_int(Rr, tmax):
    def f():
        rc, out, _ = py('int_forced.py', Rr, tmax, timeout=7200)
        if rc != 0: return bad(out[-200:])
        lines = re.findall(r't=(\d+) R=\d+: sets=(\d+) no_strong=(\d+) with_forced=(\d+)', out)
        forced = re.findall(r'\(\((.*?)\), \[(.*?)\]\)', out)
        ok_shape = all(sorted(map(int, c.split(','))) in ([-2, -1, 1], [-1, 1, 2]) for c, y in forced)
        if any(int(ns) for _, _, ns, _ in lines) or not ok_shape or not lines:
            return bad(f'int_forced: {lines} forced {forced[:4]}')
        return ok(f'integer sets in [-{Rr},{Rr}], size <= {tmax}, gcd 1: every set has a strong ordering; forced vertices only for {{-1,1,2}} and its negative')
    return f

# ----------------------------------------------------------------------------------------------------------------
# C3: complement size 3 (theory/complement3, board T13)
def c_thmA():
    rc, out, _ = run([B('walecki_pm1'), '7', '20001'], timeout=600)
    if rc != 0 or 'checked 9998, failures 0' not in out: return bad(f'walecki_pm1: {out.strip()[-200:]}')
    rc, out2, _ = py('constructions.py', 'thmA', 3001)
    if rc != 0: return bad(out2.strip())
    return ok('walecki_pm1.c: 9,998 odd n in [7, 20001], 0 failures; independent Python check of the displayed formula: ' + out2.strip()[5:])

def c_thmB(nmax, nmax2):
    def f():
        rc, out, _ = py('thmB_short.py', 7, nmax, timeout=7200)
        m = re.search(r'(\d+) deletions checked, failures (\d+)', out)
        if rc != 0 or not m or m[2] != '0': return bad(f'thmB_short.py: {out.strip()[-200:]}')
        rc, out2, _ = py('constructions.py', 'thmB', nmax2)
        if rc != 0: return bad(out2.strip())
        return ok(f'thmB_short.py: {int(m[1]):,} deletions over odd n in [7,{nmax}], 0 failures; independent: ' + out2.strip()[5:])
    return f

def c_thmB_construction():
    ref = R('theory', 'complement3', 'logs', 'thmB_construction_p19_251.log'); need(ref)
    rc, out, dt = run([B('thmB_check'), '19', '113'], timeout=2_000_000)
    got = [l for l in out.splitlines() if l.strip()]
    want = [l for l in open(ref).read().splitlines() if l.strip()]
    if rc != 0 or got != want: return bad(f'thmB_check.c 19..113 output differs from thmB_construction_p19_251.log ({len(got)} vs {len(want)} lines)')
    rows = re.findall(r'p=(\d+) r=\d+: graceful perms found for (\d+) of (\d+) .*?missing (\d+)\); \+-pair classes \{1,-1,w\}: (\d+), strong orderings built and verified (\d+)', out)
    gaps = [int(p) for p, f, n, mis, cl, ver in rows if int(mis)]
    if any(int(ver) != int(cl) - 2 * int(mis) for p, f, n, mis, cl, ver in rows): return bad('a built ordering failed verification')
    return ok(f'thmB_check.c rerun identical to its log for {len(rows)} primes 19..113 ({dt/60:.0f} min): every ordering built was verified; '
              f'the heuristic found no graceful permutation for one or two last differences at p = {gaps} (search limits; those classes are inside C6\'s range)')

def c_lemmas():
    rc, out, _ = py('constructions.py', 'lemmas', 61)
    return ok(out.strip()[5:]) if rc == 0 else bad(out.strip())

def c_families():
    rc, out, _ = py('famcheck.py')
    return ok('famcheck.py: every explicit family window in NOTES section 6 checked, failures 0') if rc == 0 and 'failures: 0' in out else bad(out.strip()[-200:])

def c_c3(plist, solve3_ref):
    def f():
        tot = {'G': 0, 'S': 0}
        for p in plist:
            for mode in 'GS':
                o = os.path.join(C.build, f'c3_p{p}_{mode}.txt')
                with open(o, 'w') as fh:
                    r = subprocess.run([B('c3check'), str(p), mode], stdout=fh, stderr=subprocess.PIPE, text=True, cwd=C.build, timeout=7200)
                rc, out, _ = py('c3verify.py', p, mode, o)
                if r.returncode != 0 or rc != 0: return bad(f'p={p} {mode}: {r.stderr.strip()} {out.strip()}')
                tot[mode] += field(r.stderr, 'classes')
        msg = f'independent solver + independent checker (c3check.c, c3verify.py): every class at primes {plist[0]}..{plist[-1]} has a Graham ordering ({tot["G"]:,} classes) and every nonzero-sum class a strong ordering'
        if solve3_ref:
            for mode, lg in [('G', 'G_p7_61.log'), ('S', 'S_p7_61.log')]:
                ref = R('theory', 'complement3', 'logs', lg); need(ref)
                rc, out, _ = run([B('solve3'), '7', '61', mode], timeout=3600)
                got = [re.sub(r' \(max restarts.*', '', l) for l in out.splitlines() if l.startswith('p=')]
                want = [re.sub(r' \(max restarts.*', '', l) for l in open(ref).read().splitlines() if l.startswith('p=')]
                got = [re.sub(r'dfs=\d+ ', '', re.sub(r'anneal=\d+ ', '', g)) for g in got]
                want = [re.sub(r'dfs=\d+ ', '', re.sub(r'anneal=\d+ ', '', w)) for w in want]
                if got != want: return bad(f'solve3 {mode} rerun differs from {lg}')
            msg += '; solve3.c rerun matches G_p7_61.log and S_p7_61.log (classes, NOT_FOUND=0)'
        return ok(msg)
    return f

def c_c3_big():
    # regenerates the runs whose raw log files were lost (Graham p = 67..137, strong p = 67..113) with solve3b.c
    out_dir = os.path.join(C.outdir, 'complement3_reruns'); os.makedirs(out_dir, exist_ok=True)
    res = []
    for mode, lo, hi in [('G', 67, 137), ('S', 67, 113)]:
        lg = os.path.join(out_dir, f'{mode}_p{lo}_{hi}_rerun.log')
        rc, out, dt = run([B('solve3b'), str(lo), str(hi), mode, '41'], timeout=10 ** 6)
        open(lg, 'w').write(out)
        lines = [l for l in out.splitlines() if l.startswith('p=')]
        nf = [l for l in lines if 'NOT_FOUND=0' not in l]
        ps = [int(re.match(r'p=(\d+)', l)[1]) for l in lines]
        want = [q for q in primes(lo, hi) if q != 131 or mode == 'S']
        if nf or not set(want) <= set(ps): return bad(f'solve3b {mode}: missing {sorted(set(want)-set(ps))} or NOT_FOUND lines {nf[:2]}')
        res.append(f'{mode}: primes {lo}..{hi} all found ({dt/60:.0f} min)')
    return ok('solve3b.c rerun, log files rewritten under results/complement3_reruns/: ' + '; '.join(res))

def c_cover(pmax):
    def f():
        ref = R('theory', 'complement3', 'logs', 'cover_p11_31.log'); need(ref)
        rc, out, dt = run([B('cover'), '11', str(pmax)], timeout=10 ** 5)
        got = [l for l in out.splitlines() if l.strip()]
        want = [l for l in open(ref).read().splitlines() if l.strip() and (not l.startswith('p=') or int(re.match(r'p=(\d+)', l)[1]) <= pmax)]
        if rc != 0 or got != want: return bad(f'cover.c 11..{pmax} output differs from cover_p11_31.log')
        L = {int(a): (int(b), int(c), int(d)) for a, b, c, d in re.findall(r'p=(\d+) r=\d+ graceful=\d+ classes=(\d+) \| strong 3-window: L=(\d+) .*?Graham 4-window: L=(\d+)', out)}
        e4 = all(L[p][2] == L[p][0] for p in L if p >= 13)
        Dm = {int(a): b.strip() for a, b in re.findall(r'p=(\d+) .*first-diff D missing:(.*)', out)}
        hos = all((Dm[p] == '2') if p in (11, 17) else (Dm[p] == '') for p in Dm)
        if not (e4 and hos): return bad('Conjecture E data or HOS 4.5 pattern not as stated')
        return ok(f'cover.c output identical to cover_p11_31.log for p = 11..{pmax}: every class in a 4-window (L) for 13 <= p <= {pmax}; '
                  f'first difference D missing only D=2 at r = 5, 8 (HOS 4.5) ({dt:.0f}s)')
    return f

def c_gp(rmax):
    def f():
        rc, out, _ = run([B('gp'), '5', str(rmax)], timeout=7200)
        blocks = re.findall(r'r=(\d+) graceful=\d+\n  missing unordered \{A,B\}: (.*?)\((\d+)\)', out)
        if rc != 0 or not blocks: return bad(out[-200:])
        msgs = []; okk = True
        for r, lst, cnt in blocks:
            r, cnt = int(r), int(cnt)
            if not 4 <= cnt <= 12: okk = False
            if 7 <= r <= 13 and f'{{1,{r-1}}}' not in lst: okk = False
            msgs.append(f'r={r}:{cnt}')
        if not okk: return bad('table differs from NOTES section 6: ' + ' '.join(msgs))
        return ok(f'last two absolute differences of graceful permutations, r = 5..{rmax}: missing unordered pairs per r {", ".join(msgs)} (all 4 to 12); {{1, r-1}} missing for every 7 <= r <= {min(13, rmax)}')
    return f

# ----------------------------------------------------------------------------------------------------------------
# L: geometry lab observations (erdos-475-lab/SUMMARY.md)
def l_visits(pmax):
    def f():
        res = []
        for p in primes(5, pmax):
            rc, out, _ = run([B('visits'), str(p)], timeout=3600)
            m = re.search(r'classes=(\d+) .*avoid-fail (\d+) unresolved (\d+) \| reach mismatches (\d+) unresolved (\d+)', out)
            if rc != 0 or not m or any(int(x) for x in m.groups()[1:]): return bad(f'visits p={p}: {out.strip()[-200:]}')
            res.append(p)
        ref = os.path.join(C.lab, 'checks', 'visits23.log')
        if pmax >= 23 and os.path.exists(ref) and open(ref).read().strip() not in out: return bad('p=23 line differs from visits23.log')
        return ok(f'visits.c, every dilation class, p = {res[0]}..{res[-1]}: avoid-fail 0, reach mismatches 0, unresolved 0' + (' (p=23 line identical to visits23.log)' if pmax >= 23 else ''))
    return f

def l_mid(pmax):
    def f():
        for p in primes(5, pmax):
            rc, out, _ = run([B('mid'), str(p)], timeout=3600)
            m = re.search(r'no-strong=(\d+) unresolved=(\d+) \| forced: none \d+, exactly \{T/2\} (\d+), T/2 plus others (\d+), without T/2 (\d+) \| reflection violations (\d+)', out)
            if rc != 0 or not m: return bad(f'mid p={p}: {out[-200:]}')
            ns, un, ex, plus, wo, rv = map(int, m.groups())
            if ns or un or plus or wo or rv or ex != 1 or 'k=3:1/' not in out: return bad(f'mid p={p}: {m[0]}')
        return ok(f'mid.c p = 5..{pmax}: every C with sum != 0 has a strong ordering; the only forced vertex is T/2, in exactly one class per prime, of size 3 ({{x,2x,-x}}); 0 reflection violations')
    return f

# ----------------------------------------------------------------------------------------------------------------
# M: minimal-counterexample notes;  P: parity notes;  S: sampler
def m_check1():
    rc, out, _ = py('check1.py')
    if rc == 0 and 'tests 561944 mismatches 0' in out and 'cheap-obstruction instances 13088 failures 0' in out:
        return ok('check1.py: 561,944 (tau, a, slot) cases, 0 mismatches with Lemma 1.1; 13,088 cheap certificates (Lemma 1.2), 0 failures')
    return bad(out.strip()[-300:])

def m_lemmas():
    rc, out, _ = py('lemmas.py')
    need_ = ['rotation-closure failures 0', 'absorption: tests 1816 failures 0', 'tests 287368 non-admitting 0', 'visits sum before -b yet admits: 0']
    return ok('lemmas.py: rotation closure 0 failures; absorption 1,816 tests 0 failures; strong insertion 287,368 cases 0 exceptions') if rc == 0 and all(s in out for s in need_) else bad(out.strip()[-300:])

def m_stats(pmax):
    def f():
        for p in primes(5, pmax):
            rc, out, _ = run([B('stats2'), str(p)], timeout=7200)
            v = re.findall(r'p=\d+ k=(\d+) .* viol=(\d+)  \(a,A\) pairs with a outside U: (\d+)', out)
            if rc != 0 or 'VIOL2' in out or any(int(vv) for k, vv, _ in v if int(k) >= 2) or any(int(u) for _, _, u in v): return bad(f'stats2 p={p}')
        return ok(f'stats2.c p = 5..{pmax}, every class, k >= 2: R(A minus a) > 0 for every a != sum A, and every element unblocked (the k = 1 line is the empty-set convention)')
    return f

def p_exact(plist):
    def f():
        for p, args in plist:
            ref = R('theory', 'parity', f'exact_p{p}.log'); need(ref)
            rc, out, _ = run([B('exact')] + [str(a) for a in args], timeout=3600, stdout_only=True)
            if rc != 0 or out.strip() != open(ref).read().strip(): return bad(f'exact p={p} output differs from exact_p{p}.log')
        return ok('exact.c output identical to the logs for p = ' + ','.join(str(p) for p, _ in plist) + ' (every split: a shuffle-valid ordering exists; 4 runs suffice; parity tallies)')
    return f

def p_exist(plist):
    def f():
        for p, parts in plist:
            for part in range(parts):
                ref = R('theory', 'parity', f'exist_p{p}.log' if parts == 1 else f'exist_p{p}_part{part}.log'); need(ref)
                rc, out, _ = run([B('exist'), str(p), str(part), str(parts)], timeout=10 ** 5, stdout_only=True)
                if rc != 0 or out.strip() != open(ref).read().strip(): return bad(f'exist p={p} part {part} differs from its log')
                if 'Q1fail=0 unresolved=0' not in out: return bad(f'exist p={p}: Q1 failure or unresolved')
        return ok('exist.c output identical to the logs for p = ' + ','.join(str(p) for p, _ in plist) + ': Q1fail=0, unresolved=0, MINSHUF 4 for every split')
    return f

def s_small():
    ref = os.path.join(C.sampler, 'logs', 'small_primes_full_window.txt'); need(ref)
    txt = open(ref).read()
    strip = lambda l: re.sub(r' time=.*', '', l)
    done = []
    for m in re.finditer(r'^TOTAL p=(\d+) .*$', txt, re.M):
        p = int(m[1])
        rc, out, _ = run([B('sample'), str(p), '-s', '1', '-u', '2000', '-q', '300', '-a', '30', '-k', '1', '-K', str(p - 1), '-t', str(C.threads)], timeout=3600)
        t = re.search(r'^TOTAL p=.*$', out, re.M)
        if rc != 0 or not t or strip(t[0]) != strip(m[0]): return bad(f'sample p={p}: "{t[0] if t else out[-150:]}" vs log "{m[0]}"')
        done.append(p)
    rc, out, _ = run([B('sample'), '-T', '13', '1,12', '-z'], timeout=600)
    if 'COUNTEREXAMPLE' not in out: return bad('negative control {1,12} mod 13 with -z not reported as COUNTEREXAMPLE')
    return ok(f'sample.c reproduces every TOTAL line of small_primes_full_window.txt (p = {",".join(map(str,done))}: 0 UNRESOLVED, 0 COUNTEREXAMPLE); negative control flagged as it should be')

def s_hunt():
    res = []
    for p in [53, 59, 61]:
        ref = os.path.join(C.sampler, 'logs', f'hunt_p{p}.txt'); need(ref)
        want = re.search(r'^TOTAL p=.*$', open(ref).read(), re.M)[0]
        h = re.search(r'^sample p=(\d+) g=\d+ seed=(\d+) sizes (\d+)\.\.(\d+) quotas uniform=(\d+) struct=(\d+) adversary=(\d+) .*?maxatt=(\d+) capls=\d+ cap2=(\d+) cap3=(\d+)', open(ref).read(), re.M)
        hp, seed, k0, k1, U, S_, A_, M_, c2, c3 = h.groups()
        rc, out, dt = run([B('sample'), hp, '-s', seed, '-u', U, '-q', S_, '-a', A_, '-k', k0, '-K', k1, '-m', M_, '-r', c2, '-x', c3, '-t', str(C.threads)], timeout=10 ** 5)
        t = re.search(r'^TOTAL p=.*$', out, re.M)
        strip = lambda l: re.sub(r' time=.*', '', l)
        if rc != 0 or not t or strip(t[0]) != strip(want): return bad(f'p={p}: {t[0] if t else out[-150:]}')
        res.append(f'p={p} {field(t[0], "sets"):,} sets ({dt:.0f}s)')
    return ok('sample.c hunt reproduces the TOTAL lines (0 UNRESOLVED, 0 COUNTEREXAMPLE): ' + '; '.join(res))

def lit(src): 
    def f(): raise Skip(f'cited result, not machine-checkable here; source: {src}')
    return f
def proof(where):
    def f(): raise Skip(f'proof only (no computation to rerun); {where}')
    return f

# ----------------------------------------------------------------------------------------------------------------
# The claims manifest.  label: proved / proved, computer-assisted / computed / cited / conjecture
Q, F, H = 'quick', 'full', 'heavy'
HASHED = ['README.md', 'certificates', 'checkpoints', 'code', 'handoff', 'logs', 'release', 'theory', '../erdos-475-lab/SUMMARY.md', '../erdos-475-lab/checks', '../erdos-475-sampler']
CLAIMS = [
 # id, group, statement, label, backing, {mode: check}
 ('V1', 'Bundle', 'Result, log, certificate and code files are unchanged since this verifier was built (Dec 23, 2026)', 'integrity',
  'verify/data_sha256.txt', {Q: v_hashes}),
 ('V2', 'Bundle', 'The source copies vendored in verify/src are identical to the project originals', 'integrity',
  'verify/src/ORIGINS.txt', {Q: v_vendored}),

 ('R1', 'All subsets (repo)', 'For every prime p <= 23, every nonempty subset of F_p^* has an ordering with distinct partial sums (saved certificates)', 'computed',
  'certificates/orderings_p3..23.txt.gz, code/check_certs.c, code/check_certs.py', {Q: r_certs_small}),
 ('R2', 'All subsets (repo)', 'Same for p = 29 and p = 31 (release v1.0 certificates, 99.7 MB and 406.7 MB)', 'computed',
  'release v1.0 assets + SHA256SUMS', {Q: r_certs_big}),
 ('R3', 'All subsets (repo)', 'An independent search with no symmetry reduction (verify.c) confirms p <= 23 subset by subset', 'computed',
  'code/verify.c, logs/verify_runs.txt', {Q: r_verify}),
 ('R4', 'All subsets (repo)', 'solve.c class counts (one set per dilation class) are reproducible and FAIL=0, p <= 29', 'computed',
  'code/solve.c, logs/solve_runs.txt', {Q: r_solve}),
 ('R5', 'All subsets (repo)', 'p = 37: every subset has a valid ordering (1,908,881,899 classes; log only)', 'computed',
  'logs/solve_runs.txt', {Q: r_runs_log, F: r_rerun(37, '6 min')}),
 ('R6', 'All subsets (repo)', 'p = 41: no counterexample (27,487,816,991 classes; log only)', 'computed',
  'logs/checkpoint_p41.txt.gz, logs/solve_runs.txt', {Q: r_ckpt(41), F: r_rerun(41, '100 min')}),
 ('R7', 'All subsets (repo)', 'p = 43: no counterexample (104,715,443,851 classes; log only)', 'computed',
  'logs/checkpoint_p43.txt.gz', {Q: r_ckpt(43), H: r_rerun(43, '8 h')}),
 ('R8', 'All subsets (repo)', 'p = 47: no counterexample (1,529,755,490,573 classes; log only)', 'computed',
  'logs/checkpoint_p47.txt.gz', {Q: r_ckpt(47), H: r_rerun(47, '6 days')}),
 ('R9', 'All subsets (repo)', 'The public repo github.com/Sevcheck/erdos-475 matches the project copies (certificates p <= 23, code); release v1.0 SHA256SUMS unchanged', 'integrity',
  'GitHub (network)', {Q: r_github}),
 ('R10', 'All subsets (repo)', 'The public release v1.0 assets (p = 29, 31; regenerated by Thomas on Dec 7) are complete certificates', 'computed',
  'GitHub release v1.0 (network, 515 MB download)', {F: r_public_assets}),

 ('K1', 'Forced vertices (T5)', 'Theorem A, size 3: the only forced configuration is C = {x, 2x, -x} with y = x, at every prime', 'proved, computer-assisted',
  'theory/k4-claude/NOTES.md, arr2.c (exact search over Q)', {Q: k_size3}),
 ('K2', 'Forced vertices (T5)', 'Theorem A, sizes 2, 4, 5, 6: no forced internal vertex at any prime (so the strong form holds there)', 'proved, computer-assisted',
  'NOTES.md Lemmas 2, 3, 3\'; logs/all_m*_y1.log, m3to6_exact_Q.log', {Q: k_sizes([2, 4, 5, 6], [11, 13, 17])}),
 ('K3', 'Forced vertices (T11)', 'Size 7: no forced internal vertex at any prime', 'proved, computer-assisted',
  'SIZE7_8.md section 3, logs/m7_exact_Q.log, m7_witness_primes.log', {Q: k_size7}),
 ('K4', 'Forced vertices (T11)', 'Size 8: no forced internal vertex at any prime (20,372,146-node exact search plus 11 witness primes)', 'proved, computer-assisted',
  'SIZE7_8.md section 4, logs/m8/', {Q: k_size8_log, F: k_size8_rerun}),
 ('K5', 'Forced vertices (T5/T11)', 'Corollary B, B\', B\'\': every B with |B| <= 9 and sum B != 0 has a strong ordering starting at any b != sum B', 'proved (from K1-K4)',
  'NOTES.md Corollary B, SIZE7_8.md', {Q: k_startany}),
 ('K6', 'Forced vertices (T5)', 'Theorem C: the old Nullstellensatz coefficient C_t is 0 for every t >= 3 (C_2 = -1)', 'proved',
  'NOTES.md Theorem C; parity/ct_coeff.py', {Q: k_thmC}),
 ('K7', 'Forced vertices (T5)', 'Proposition D constants c_3..c_8 = 1, 1, 4, 28, -966, -366,468', 'computed',
  'signed_count.py, logs/signed_count.log', {Q: k_propD}),
 ('K8', 'Forced vertices (T5)', 'arr2.c (fast) and arrangement.c (original) run the same search: identical node counts', 'computed',
  'SIZE7_8.md section 1', {Q: k_nodes}),
 ('K9', 'Forced vertices (T5)', 'Characteristic 0: integer sets of size <= 6 in [-9, 9] always have a strong ordering; only {-1, 1, 2} (and negative) has a forced vertex', 'computed',
  'int_forced.py', {Q: k_int(6, 5), F: k_int(9, 6)}),
 ('K10', 'Forced vertices (T5)', 'Lemmas 1, 2, 3 and 3\' (exact search settles every prime; only witness primes need their own run)', 'proved',
  'NOTES.md section 1, SIZE7_8.md section 2 (audited by Gemini, T8)', {Q: proof('NOTES.md section 1 and SIZE7_8.md section 2; Gemini audit PASS (board T8); supporting computations K1-K4, K8')}),
 ('K11', 'Five-element classes (T4)', 'All 12 five-element obstruction classes have strong orderings avoiding every internal y (computer-free proofs)', 'proved',
  'Board T4, T6, T7, T9 (ChatGPT proofs, Gemini audit)', {Q: proof('board rows T4, T6, T7, T9; Gemini audit PASS Dec 22; size 5 is also covered by K2')}),

 ('C1', 'Complement 3 (T13)', 'Theorem A: the explicit Walecki ordering is a Graham ordering of Z_n minus {0, 1, -1} for every odd n >= 7', 'proved',
  'theory/complement3/NOTES.md section 3, code/walecki_pm1.c', {Q: c_thmA}),
 ('C2', 'Complement 3 (T13)', 'Theorem B: Z_p minus {0, u, -u, w} has a strong ordering at every prime p >= 7', 'proved',
  'NOTES.md section 4, code/thmB_short.py', {Q: c_thmB(401, 301), F: c_thmB(801, 601)}),
 ('C3', 'Complement 3 (T13)', 'Theorem B\'s original construction, built and verified prime by prime for 19 <= p <= 113 (a few last differences not reached by its heuristic at p = 101, 107, 113)', 'computed',
  'code/thmB_check.c, logs/thmB_construction_p19_251.log', {F: c_thmB_construction}),
 ('C4', 'Complement 3 (T13)', 'Lemma 1 (window lemma) and Lemma 2 (HOS Lemma 4.1)', 'proved',
  'NOTES.md section 2', {Q: c_lemmas}),
 ('C5', 'Complement 3 (T13)', 'Explicit one-parameter families of triples in windows (primitive root, central zigzag, Walecki)', 'proved',
  'NOTES.md section 6, code/famcheck.py', {Q: c_families}),
 ('C6', 'Complement 3 (T13)', 'Every complement-3 set has a Graham ordering (7 <= p <= 127 and 137) and, with nonzero sum, a strong ordering (p <= 113)', 'computed',
  'NOTES.md section 5.1, logs/G_*, S_*, G_S_v3_recovered.log', {Q: c_c3(primes(7, 61), True), F: c_c3_big}),
 ('C7', 'Complement 3 (T13)', 'Window coverage behind Conjecture E (p <= 31) and the HOS Lemma 4.5 pattern (D = 2 missing only at r = 5, 8)', 'computed',
  'NOTES.md section 5.2, code/cover.c, logs/cover_p11_31.log', {Q: c_cover(23), F: c_cover(31)}),
 ('C8', 'Complement 3 (T13)', 'Barrier data: {1, r-1} never occurs as the last two differences (7 <= r <= 13); 4 to 12 pairs missing per r', 'computed',
  'NOTES.md section 6, code/gp.c', {Q: c_gp(13)}),
 ('C9', 'Complement 3 (T13)', 'Conjecture E: every triple class lies in a short window of a Lemma 2 R-sequencing for every p >= 19', 'conjecture',
  'NOTES.md section 5.2 (now T12, Gemini)', {Q: lambda: (_ for _ in ()).throw(Skip('open conjecture; its data is C7'))}),

 ('L1', 'Geometry lab', 'Observations 1 and 2: only sum A is forced, and the never-visited vertices are exactly the non-subset-sums (p <= 23)', 'computed',
  'erdos-475-lab/SUMMARY.md, checks/visits.c, visits23.log', {Q: l_visits(23)}),
 ('L2', 'Geometry lab', 'Observation 8: for strong orderings the only forced vertex is T/2, only for {x, 2x, -x} (p <= 23)', 'computed',
  'erdos-475-lab/SUMMARY.md, checks/mid.c, mid23.log', {Q: l_mid(23)}),
 ('L3', 'Geometry lab', 'The original lab\'s search agrees with an independent exhaustive search (n <= 13)', 'computed',
  'erdos-475-lab/checks/verify_lab.js', {Q: lambda: (_ for _ in ()).throw(Skip('needs the lab HTML page and Node.js; see erdos-475-lab/checks/README.md'))}),

 ('M1', 'Minimal counterexample', 'Lemma 1.1 (blocked insertion slots) and Lemma 1.2 (cheap certificate), brute-force checked', 'proved',
  'theory/minimal-counterexample.md, scripts/check1.py', {Q: m_check1}),
 ('M2', 'Minimal counterexample', 'Lemmas 3.1, 3.2, 4.1 brute-force checked (rotation, absorption, strong insertion)', 'proved',
  'scripts/lemmas.py', {Q: m_lemmas}),
 ('M3', 'Minimal counterexample', 'R(A minus a) > 0 for every a != sum A, and every element unblocked, all A at p <= 17', 'computed',
  'scripts/stats2.c', {Q: m_stats(13), F: m_stats(17)}),
 ('M4', 'Minimal counterexample', 'Theorem 3.5 and Lemmas 2.1, 3.3-3.7 (a smallest counterexample can be taken zero-sum, never contains its sum, ...)', 'proved',
  'minimal-counterexample.md sections 2-3', {Q: proof('minimal-counterexample.md sections 2-3; spot checks M1, M2')}),

 ('P1', 'Zero-sum splits', 'Every zero-sum split has a shuffle-valid ordering, 4 runs suffice; parity tallies (exact enumeration p <= 13)', 'computed',
  'theory/parity/SUMMARY.md, exact.c', {Q: p_exact([(5, [5, 4, 1]), (7, [7, 6, 1]), (11, [11, 10, 1])]), F: p_exact([(5, [5, 4, 1]), (7, [7, 6, 1]), (11, [11, 10, 1]), (13, [13, 12, 1])])}),
 ('P2', 'Zero-sum splits', 'Same by search for p = 13, 17, 19, 23 (all splits up to dilation)', 'computed',
  'parity/exist.c, exist_p*.log', {Q: p_exist([(13, 1), (17, 1), (19, 1)]), F: p_exist([(13, 1), (17, 1), (19, 1), (23, 4)])}),

 ('S1', 'Sampler', 'Random and structured hunt over all sizes at p <= 41: no unresolved set, no counterexample', 'computed',
  'erdos-475-sampler/sample.c, logs/small_primes_full_window.txt', {Q: s_small}),
 ('S2', 'Sampler', 'Hunt in the open size window at p = 53, 59, 61 (about 50 million sets): no unresolved set, no counterexample', 'computed (evidence, not proof)',
  'erdos-475-sampler/logs/hunt_p53/59/61.txt', {F: s_hunt}),

 ('X1', 'Literature', 'Sizes t <= 12 hold at every prime (Graham form)', 'cited', 'Costa-Pellegrini 2020, Prop. 4.2, arXiv 2003.05939', {Q: lit('Costa-Pellegrini 2020 (theory/proven-ranges.md)')}),
 ('X2', 'Literature', 'Strong form for k <= 10 at primes; k = 11 by private communication (unconfirmed in print)', 'cited', 'Hicks-Ollis-Schmitt 2019, arXiv 1809.02684', {Q: lit('HOS 2019 Thm 2.2; Costa-Pellegrini intro for k = 11')}),
 ('X3', 'Literature', 't = p - 2 (Bode-Harborth) and t = p - 3 with nonzero sum (HOS Thm 4.6)', 'cited', 'HOS 2019 Thms 4.3, 4.6', {Q: lit('HOS 2019')}),
 ('X4', 'Literature', '#475 holds for every sufficiently large prime (no explicit threshold)', 'cited', 'Pham-Sauermann 2026 with Kravitz, Bedert-Kravitz, BBKMM, Muyesser-Pokrovskiy', {Q: lit('theory/proven-ranges.md table')}),
]

# ----------------------------------------------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--full', action='store_true', help='also run the long reruns (hours)')
    ap.add_argument('--quick', action='store_true', help='default: minutes')
    ap.add_argument('--heavy', action='store_true', help='also rerun p = 43 (about 8 h) and p = 47 (about 6 days)')
    ap.add_argument('--only', default='', help='comma-separated claim ids')
    ap.add_argument('--list', action='store_true', help='print the claims manifest as Markdown and exit')
    ap.add_argument('--root', default=os.path.dirname(HERE), help='the erdos-475 project folder (default: parent of verify/)')
    ap.add_argument('--lab', default=None); ap.add_argument('--sampler', default=None)
    ap.add_argument('--build', default=os.path.join(os.path.expanduser('~'), '.cache', 'erdos475-verify'))
    ap.add_argument('--jobs', type=int, default=4); ap.add_argument('--threads', type=int, default=os.cpu_count() or 4)
    ap.add_argument('--resume', action='store_true', help='keep partial checkpoints of long reruns')
    ap.add_argument('--out', default=os.path.join(HERE, 'results'))
    ap.add_argument('--rehash', action='store_true', help='rewrite data_sha256.txt from the current files (after an intended edit) and exit')
    a = ap.parse_args()
    if a.rehash:
        root = os.path.abspath(a.root); rows = []
        for top in HASHED:
            base = os.path.normpath(os.path.join(root, top))
            if os.path.isfile(base): rows.append(os.path.relpath(base, root)); continue
            for dp, dn, fn in os.walk(base):
                dn[:] = [d for d in dn if not d.startswith('.') and os.path.abspath(os.path.join(dp, d)) != HERE]
                rows += [os.path.relpath(os.path.join(dp, f), root) for f in fn if not f.startswith('.')]
        with open(os.path.join(HERE, 'data_sha256.txt'), 'w') as fh:
            fh.write(f'# SHA256 of result, log, certificate and code files, written {time.strftime("%Y-%m-%d %H:%M %Z")}; paths relative to the erdos-475 folder\n')
            for rel in sorted(rows): fh.write(f'{sha256(os.path.join(root, rel))}  {rel}\n')
        print(f'wrote {len(rows)} hashes'); return 0
    if a.list:
        print('| ID | Group | Claim | Label | Backed by | Quick | Full |\n|---|---|---|---|---|---|---|')
        for cid, grp, st, lab, back, chk in CLAIMS:
            qm = 'check' if Q in chk else '-'
            fm = 'rerun' if F in chk else ('heavy rerun' if H in chk else ('same' if Q in chk else '-'))
            print(f'| {cid} | {grp} | {st} | {lab} | {back} | {qm} | {fm} |')
        return 0
    C.root = os.path.abspath(a.root); C.build = os.path.abspath(a.build); C.threads = a.threads; C.resume = a.resume
    C.layout = 'project' if os.path.isdir(R('theory')) else 'repo'
    C.lab = a.lab or os.path.join(os.path.dirname(C.root), 'erdos-475-lab')
    C.sampler = a.sampler or os.path.join(os.path.dirname(C.root), 'erdos-475-sampler')
    mode = 'full' if a.full else 'quick'; C.outdir = os.path.abspath(a.out); os.makedirs(C.outdir, exist_ok=True)
    only = set(x.strip() for x in a.only.split(',') if x.strip())
    stamp = time.strftime('%Y-%m-%d_%H%M%S')
    report = os.path.join(C.outdir, f'run_{stamp}_{mode}.txt')
    lines = []
    def emit(s):
        print(s, flush=True); lines.append(s)
    emit(f'Erdős #475 one-shot verifier, mode={mode}{" +heavy" if a.heavy else ""}, started {time.strftime("%Y-%m-%d %H:%M:%S %Z")}')
    emit(f'root={C.root}  layout={C.layout}  build={C.build}  threads={C.threads}  jobs={a.jobs}')
    if C.layout == 'repo':
        emit('public-repo layout: claims whose files live only in the project working folders are SKIPPED, not FAILed')
    todo = []
    for cid, grp, st, lab, back, chk in CLAIMS:
        if only and cid not in only: continue
        fn = None; why = None
        if mode == 'full' and F in chk: fn = chk[F]
        if a.heavy and H in chk: fn = chk[H]
        if fn is None and Q in chk: fn = chk[Q]
        if fn is None:
            why = 'long rerun, only in --full' if F in chk else 'long rerun, only with --heavy'
        todo.append((cid, grp, st, lab, fn, why, chk))
    def do(item):
        cid, grp, st, lab, fn, why, chk = item
        t0 = time.time()
        if fn is None: return cid, 'SKIPPED', why, 0.0
        try:
            s, msg = fn()
        except Skip as e: s, msg = 'SKIPPED', str(e)
        except Missing as e:
            if C.layout == 'repo': s, msg = 'SKIPPED', 'not in the public repo (project working files): ' + str(e).replace('missing file(s): ', '')
            else: s, msg = 'FAIL', str(e)
        except Exception as e: s, msg = 'FAIL', f'{type(e).__name__}: {e}'
        if s == 'PASS' and mode == 'quick' and (H in chk or F in chk) and fn in (chk.get(Q),):
            msg += '  (longer rerun available in ' + ('--full' if F in chk else '--heavy') + ')'
        return cid, s, msg, time.time() - t0
    results = {}
    heavy_first = sorted(todo, key=lambda x: x[0] not in ('R2', 'K3', 'K4', 'R6', 'R7', 'R8', 'K2', 'R3', 'S2', 'C6', 'C7'))
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for cid, s, msg, dt in ex.map(do, heavy_first):
            results[cid] = (s, msg, dt)
            print(f'  ... {cid} {s} ({dt:.0f}s)', file=sys.stderr, flush=True)
    emit('')
    for cid, grp, st, lab, fn, why, chk in todo:
        s, msg, dt = results[cid]
        emit(f'[{s:7}] {cid:4} [{lab}] {st}')
        emit(f'          {msg}' + (f'  ({dt:.0f}s)' if dt >= 1 else ''))
    n = {k: sum(1 for v in results.values() if v[0] == k) for k in ('PASS', 'FAIL', 'SKIPPED')}
    emit('')
    emit(f'SUMMARY mode={mode}: {n["PASS"]} PASS, {n["FAIL"]} FAIL, {n["SKIPPED"]} SKIPPED of {len(results)} claims; finished {time.strftime("%Y-%m-%d %H:%M:%S %Z")}')
    open(report, 'w').write('\n'.join(lines) + '\n')
    print(f'report written to {report}')
    return 1 if n['FAIL'] else 0

if __name__ == '__main__':
    sys.exit(main())
