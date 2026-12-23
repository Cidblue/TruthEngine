#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""truth_crossdoc.py — cross-document claim evaluation (design §13).

Entry point for evaluating claims whose evidence is spread across multiple
.documents (`.tl` KBs) merged into one pool through intake namespace
declarations (`Namespace(ns).`). Distinctly-namespaced files merge without
`--merge-shared-ids`; the multi-KB guard (`load_kb_list` in src/truth_verify.c)
skips the shared-identity refusal when every file declares a pairwise-distinct
namespace.

Subcommands:
  manifest  — write a manifest.tsv whose kb_path is a ';'-list of KBs
              (optionally including a bridge-rules sidecar .tl), validating
              that every segment declares a distinct namespace.
  verify    — run bin_truth_verify.exe on the manifest, then optionally
              run truth_grade_check.py on the grades export.

Run from the PROJECT ROOT:
  python tools/truth_crossdoc.py manifest --kbs A.tl B.tl --namespaces nsA nsB \
      --claims claims.tsv --out manifest.tsv
  python tools/truth_crossdoc.py verify --manifest manifest.tsv \
      --results results.csv --summary summary.txt --grades grades.jsonl
"""
import io
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'bin_truth_verify.exe')
GRADE_CHECK = os.path.join(ROOT, 'tools', 'truth_grade_check.py')

MANIFEST_HEADER = ['claim_id', 'kb_path', 'rel', 'arg1', 'arg2',
                   'functional', 'neg', 'gold']
NS_RE = re.compile(r'^Namespace\(([A-Za-z_][A-Za-z0-9_]*)\)\.$')
# A minted id is exactly one capital letter (E/T/S/P/D) followed by digits.
# The engine matches it as a WHOLE token with no identifier characters
# around it (src/truth_verify.c: token_is_bare_minted_id), so `E05` is bare
# but `time_E05` and `E3.5` are not.
MINTED_ID_RE = re.compile(r'^(?:[ETSPD])\d+$')
# An argument list inside a `Rel(a, b, c)` statement.
ARG_RE = re.compile(r'\(([^()]*)\)')


def die(msg, code=1):
    sys.stderr.write('truth_crossdoc: ERROR: %s\n' % msg)
    sys.exit(code)


def ok(msg):
    print('truth_crossdoc: OK: %s' % msg)


def read_tl(path):
    with io.open(path, encoding='utf-8') as f:
        return f.read()


def namespaces_in_file(path):
    """Return the set of Namespace(ns) declarations found in a .tl file."""
    ns = set()
    for line in read_tl(path).splitlines():
        m = NS_RE.match(line.strip())
        if m:
            ns.add(m.group(1))
    return ns


def bare_minted_ids(path):
    """Return the list of unprefixed minted ids (E05-style) used as
    ARGUMENTS in a .tl file.

    Mirrors the engine's own check (src/truth_verify.c:
    token_is_bare_minted_id / prog_find_bare_id): only argument positions
    count, comments are not statements, and the match is on a WHOLE token.
    Scanning the raw text instead would flag an id-shaped string in a
    comment -- which is how a VALID namespaced KB came to be refused.
    """
    found = []
    for line in read_tl(path).splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith('#'):
            continue
        for grp in ARG_RE.findall(stripped):
            for tok in grp.split(','):
                tok = tok.strip()
                if MINTED_ID_RE.match(tok):
                    found.append(tok)
    return found


def cmd_manifest(kbs, namespaces, bridge, claims_path, out_path):
    if len(kbs) < 2:
        die('cross-document needs at least 2 KBs (got %d)' % len(kbs))
    for kb in kbs:
        if not os.path.exists(kb):
            die('KB not found: %s' % kb)
    if bridge and not os.path.exists(bridge):
        die('bridge not found: %s' % bridge)
    if not os.path.exists(claims_path):
        die('claims file not found: %s' % claims_path)
    if namespaces and len(namespaces) != len(kbs):
        die('--namespaces count (%d) must match --kbs count (%d)'
            % (len(namespaces), len(kbs)))
    resolved = []
    for i, kb in enumerate(kbs):
        declared = namespaces_in_file(kb)
        if namespaces:
            ns = namespaces[i]
            if declared and ns not in declared:
                die('%s declares %r but --namespaces says %r'
                    % (kb, sorted(declared), ns))
        elif len(declared) == 1:
            ns = next(iter(declared))
        elif len(declared) == 0:
            die('%s has no Namespace(ns) declaration; cross-document KBs '
                'must each declare one' % kb)
        else:
            die('%s declares multiple namespaces %r; ambiguous'
                % (kb, sorted(declared)))
        resolved.append(ns)
    if len(set(resolved)) != len(resolved):
        die('namespaces must be pairwise distinct; got %r' % resolved)
    for kb in kbs:
        bare = bare_minted_ids(kb)
        if bare:
            die('%s uses an unprefixed minted id (%s); regenerate with '
                '--namespace <ns> first'
                % (kb, ', '.join(sorted(set(bare))[:4])))
    kb_list = list(kbs)
    if bridge:
        b_ns = namespaces_in_file(bridge)
        if b_ns and len(b_ns) != 1:
            die('bridge rules %s declares multiple namespaces %r'
                % (bridge, sorted(b_ns)))
        if bridge in kb_list:
            die('bridge %s is also listed in --kbs; list it once (a '
                'duplicate kb_path segment is refused by the multi-KB '
                'guard)' % bridge)
        kb_list.append(bridge)
    kb_path = ';'.join(kb_list)
    rows = []
    with io.open(claims_path, encoding='utf-8') as f:
        for ln, line in enumerate(f, 1):
            line = line.rstrip('\n').rstrip('\r')
            if not line.strip() or line.startswith('#'):
                continue
            fields = line.split('\t')
            if len(fields) != 7:
                die('%s line %d: expected 7 tab fields, got %d'
                    % (claims_path, ln, len(fields)))
            if not rows and fields[0].strip() == 'claim_id':
                # the claims file's own header -- not a claim row
                continue
            rows.append(fields)
    if not rows:
        die('%s has no claim rows' % claims_path)
    with io.open(out_path, 'w', encoding='utf-8', newline='') as f:
        f.write('\t'.join(MANIFEST_HEADER) + '\n')
        for r in rows:
            f.write('\t'.join([r[0], kb_path, r[1], r[2], r[3],
                               r[4], r[5], r[6]]) + '\n')
    ok('wrote %s (%d claims, %d KBs%s)'
       % (out_path, len(rows), len(kb_list),
          ' + bridge=%s' % bridge if bridge else ''))
    return 0


def cmd_verify(manifest, results, summary, grades, binary, tsyn, objw):
    if not os.path.exists(manifest):
        die('manifest not found: %s' % manifest)
    base = os.path.splitext(manifest)[0]
    if not results:
        results = base + '_results.csv'
    if not summary:
        summary = base + '_summary.txt'
    cmd = [EXE]
    if binary:
        cmd.append('--binary')
    if tsyn is not None:
        cmd += ['--tsyn', str(tsyn)]
    if objw is not None:
        cmd += ['--objw', str(objw)]
    if grades:
        cmd += ['--grades', grades]
    cmd += [manifest, results, summary]
    ok('running: %s' % ' '.join(cmd))
    proc = subprocess.run(cmd, cwd=ROOT)
    if proc.returncode != 0:
        die('bin_truth_verify.exe exited %d' % proc.returncode,
            code=proc.returncode)
    ok('wrote %s and %s' % (results, summary))
    if grades:
        gc_cmd = [sys.executable, GRADE_CHECK, grades,
                  '--csv', results, '--manifest', manifest]
        ok('running: %s' % ' '.join(gc_cmd))
        gc = subprocess.run(gc_cmd, cwd=ROOT)
        if gc.returncode != 0:
            die('truth_grade_check.py exited %d' % gc.returncode,
                code=gc.returncode)
        ok('grade check passed')
    return 0


def main():
    if len(sys.argv) < 2:
        die('usage: truth_crossdoc.py {manifest|verify} ...')

    sub = sys.argv[1]
    rest = sys.argv[2:]

    if sub == 'manifest':
        kbs = []
        namespaces = []
        bridge = None
        claims_path = None
        out_path = None
        i = 0
        while i < len(rest):
            a = rest[i]
            if a == '--kbs':
                i += 1
                while i < len(rest) and not rest[i].startswith('--'):
                    kbs.append(rest[i]); i += 1
            elif a == '--namespaces':
                i += 1
                while i < len(rest) and not rest[i].startswith('--'):
                    namespaces.append(rest[i]); i += 1
            elif a == '--bridge':
                i += 1
                bridge = rest[i]; i += 1
            elif a == '--claims':
                i += 1
                claims_path = rest[i]; i += 1
            elif a == '--out':
                i += 1
                out_path = rest[i]; i += 1
            else:
                die('unknown manifest arg: %s' % a)
        if not claims_path or not out_path:
            die('manifest needs --claims and --out')
        return cmd_manifest(kbs, namespaces, bridge, claims_path, out_path)

    elif sub == 'verify':
        manifest = None; results = None; summary = None; grades = None
        binary = False; tsyn = None; objw = None
        i = 0
        while i < len(rest):
            a = rest[i]
            if a == '--manifest':
                i += 1; manifest = rest[i]; i += 1
            elif a == '--results':
                i += 1; results = rest[i]; i += 1
            elif a == '--summary':
                i += 1; summary = rest[i]; i += 1
            elif a == '--grades':
                i += 1; grades = rest[i]; i += 1
            elif a == '--binary':
                binary = True; i += 1
            elif a == '--tsyn':
                i += 1; tsyn = float(rest[i]); i += 1
            elif a == '--objw':
                i += 1; objw = float(rest[i]); i += 1
            else:
                die('unknown verify arg: %s' % a)
        if not manifest:
            die('verify needs --manifest')
        return cmd_verify(manifest, results, summary, grades,
                          binary, tsyn, objw)

    else:
        die('unknown subcommand: %s (expected manifest|verify)' % sub)


if __name__ == '__main__':
    sys.exit(main())