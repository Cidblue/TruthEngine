# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""chat_survey.py - Reusable chat-log survey tool for Cline / Claude-Dev stores.

Read-only (never modifies the stores). Python 3.8+ stdlib only.

Stores (paths verified on this machine 2026-09-10):
  modern  ~/.cline/data/sessions/<id>/
            <id>.json            metadata: model provider cwd workspace_root
                                 prompt started_at ended_at status exit_code
            <id>.messages.json   dict with "messages": [{id, role, ts,
                                 content: [typed blocks], modelInfo, ...}]
            <id>.compaction.json (optional) compaction summaries
  legacy  %APPDATA%/Code/User/globalStorage/saoudrizwan.claude-dev/tasks/<id>/
            task_metadata.json            {files_in_context, model_usage:...}
            api_conversation_history.json [{role, content(str|blocks)}]
            ui_messages.json              say/type stream

Commands:
  discover                          locate stores + counts
  list [--model M] [--cwd C] [--store S] [--status S]
  models [--ids]                    model-usage summary (session + message)
  show <id> [--store S]             full metadata JSON
  dump <id> [--max N] [--role R] [--grep G] [--full]
  scan <id> | scan --all [--store S]
                                    structural outpoint CANDIDATES (Skill 21)

Scan heuristics (all findings are CANDIDATES ONLY): wrong-target paths,
phantom file citations, success claims paired with tool errors, repeated
failed commands. Capture into docs/memory/outpoint_exemplars.md per Skill 20
only after curation (sufficiency bar = re-derivable wrongness).
"""
import argparse
import datetime
import json
import os
import re
import sys

STORE_LEGACY = "legacy"
STORE_MODERN = "modern"

SUCCESS_RE = re.compile(
    r"\b(works?|working|passes?|passed|0 failures?|no failures?|"
    r"completes?d?|green|all gates?|compiles? clean|byte-identical)\b", re.I)
ERROR_RE = re.compile(
    r"(syntax of the command is incorrect|No such file or directory|"
    r"command not found|exited with code 1|errorlevel=1|Access denied|"
    r"Traceback|cannot find|No replacement performed|"
    r"error:|Cannot find module|TypeError|NameError|AttributeError)", re.I)
# project-relative path citations in prose (candidate phantom citations)
PROJ_REL_RE = re.compile(
    r"\b((?:docs|tools|evals|src|include|resources|skills)"
    r"/[A-Za-z0-9_\-.]+/[A-Za-z0-9_\-.]+\.(?:md|c|h|py|tsv|txt|json))\b")
BARE_NAME_RE = re.compile(r"\b([A-Za-z0-9_\-]*handoff_[0-9]{8}\.md)\b")

# --------------------------------------------------------------------------
# Store discovery + loading
# --------------------------------------------------------------------------

def legacy_dir():
    base = os.path.join(os.environ.get("APPDATA", ""), "Code", "User",
                        "globalStorage", "saoudrizwan.claude-dev", "tasks")
    return base if os.path.isdir(base) else None


def modern_dir():
    p = os.path.join(os.path.expanduser("~"), ".cline", "data", "sessions")
    return p if os.path.isdir(p) else None


def read_json(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except Exception as exc:
        print(f"  ! unreadable {path}: {exc}", file=sys.stderr)
        return None


def sessions(store=None):
    """Yield (store, sid) for every session dir found, sorted per store."""
    for st in (STORE_LEGACY, STORE_MODERN):
        if store and st != store:
            continue
        d = legacy_dir() if st == STORE_LEGACY else modern_dir()
        if not d:
            continue
        for sid in sorted(os.listdir(d)):
            if os.path.isdir(os.path.join(d, sid)):
                yield st, sid


def fmt_ms(ts):
    if not ts:
        return ""
    return datetime.datetime.fromtimestamp(
        ts / 1000, datetime.timezone.utc).strftime("%Y-%m-%d %H:%M")



def load_meta(sid, store):
    """Return normalized metadata dict (with .raw) or None."""
    d = legacy_dir() if store == STORE_LEGACY else modern_dir()
    if store == STORE_MODERN:
        raw = read_json(os.path.join(d, sid, sid + ".json"))
        if raw is None:
            return None
        md = raw.get("metadata") or {}
        usage = md.get("usage") or {}
        return {"sid": sid, "store": store, "raw": raw,
                "model": raw.get("model") or md.get("modelId") or "(unknown)",
                "provider": raw.get("provider", ""),
                "status": raw.get("status", ""),
                "started": raw.get("started_at", ""),
                "ended": raw.get("ended_at", ""),
                "exit_code": raw.get("exit_code"),
                "cwd": raw.get("cwd", ""),
                "prompt": raw.get("prompt", ""),
                "tokens_in": usage.get("inputTokens"),
                "tokens_out": usage.get("outputTokens")}
    raw = read_json(os.path.join(d, sid, "task_metadata.json"))
    if raw is None:
        return None
    mu = raw.get("model_usage") or []
    models = [u.get("model_id", "") for u in mu if u.get("model_id")]
    return {"sid": sid, "store": store, "raw": raw,
            "model": models[-1] if models else "(unknown)",
            "models": sorted(set(models)),
            "provider": (mu[-1].get("model_provider_id", "") if mu else ""),
            "status": "legacy", "started": fmt_ms(mu[0]["ts"] if mu else 0),
            "ended": "", "exit_code": None, "cwd": "",
            "prompt": "(legacy task)", "tokens_in": None, "tokens_out": None}


def load_messages(sid, store):
    """Return the message list for a session (both stores normalized)."""
    d = legacy_dir() if store == STORE_LEGACY else modern_dir()
    if store == STORE_MODERN:
        data = read_json(os.path.join(d, sid, sid + ".messages.json"))
        if not isinstance(data, dict):
            return []
        return data.get("messages") or []
    return read_json(
        os.path.join(d, sid, "api_conversation_history.json")) or []


def msg_role(m):
    return m.get("role", "?")


def msg_model(m):
    """Message-level model attribution (modern store: modelInfo.id)."""
    mi = m.get("modelInfo") or {}
    return mi.get("id") or mi.get("model", "")


def _block_text(content):
    """Render any block content: str | [text blocks] | [result dicts]."""
    if isinstance(content, str):
        return content
    if isinstance(content, list):
        out = []
        for b in content:
            if isinstance(b, dict):
                if b.get("type") == "text":
                    out.append(b.get("text", ""))
                elif "result" in b:  # tool_result payload (modern store)
                    r = str(b.get("result", ""))
                    if b.get("error"):
                        r += "\n[error] " + str(b.get("error", ""))
                    out.append(r)
            elif isinstance(b, str):
                out.append(b)
        return "\n".join(out)
    return str(content)


def _block_error(content):
    """bool: does this tool_result content signal an error?"""
    if isinstance(content, list):
        for b in content:
            if isinstance(b, dict) and (b.get("success") is False
                                        or b.get("error")):
                return True
    return ERROR_RE.search(_block_text(content)) is not None



def msg_text(m, include_thinking=True, tool_marker=True, limit=1500):
    """Render any message to text (typed blocks across both stores)."""
    c = m.get("content")
    parts = []
    if isinstance(c, str):
        parts.append(c)
    elif isinstance(c, list):
        for b in c:
            if not isinstance(b, dict):
                continue
            t = b.get("type")
            if t == "text":
                parts.append(b.get("text", ""))
            elif t == "thinking" and include_thinking:
                parts.append("[thinking] " + str(b.get("thinking", ""))[:300])
            elif t == "tool_use" and tool_marker:
                parts.append("[tool_use %s] %s" % (
                    b.get("name", ""), json.dumps(
                        b.get("input", {}), default=str)[:300]))
            elif t == "tool_result" and tool_marker:
                parts.append("[tool_result] " + _block_text(
                    b.get("content", ""))[:400])
    text = "\n".join(p for p in parts if p)
    return text if limit is None or limit <= 0 else text[:limit]



# --------------------------------------------------------------------------
# Scan heuristics (Skill 21) - structural, CANDIDATES ONLY
# --------------------------------------------------------------------------

def _iter_strings(obj):
    if isinstance(obj, str):
        yield obj
    elif isinstance(obj, dict):
        for v in obj.values():
            for s in _iter_strings(v):
                yield s
    elif isinstance(obj, list):
        for v in obj:
            for s in _iter_strings(v):
                yield s


def _extract_paths(text):
    out = set()
    for m in re.finditer(
            r"(?:[A-Za-z]:\\[^\s\"|&<>]+|/[A-Za-z][A-Za-z0-9_.\-/]+)", text):
        p = m.group(0).rstrip("\\/.,)")
        if len(p) > 3 and ("/" in p[1:] or "\\" in p):
            out.add(p)
    return out


def _path_kind(p):
    """('win', DRIVE) | ('posix', ROOT) | ('rel', None)."""
    m = re.match(r"^([A-Za-z]):[\\/]", p)
    if m:
        return ("win", m.group(1).upper())
    m = re.match(r"^/([A-Za-z])/(.+)", p)  # git-bash /d/... style
    if m:
        return ("win", m.group(1).upper())
    for r in ("/home", "/workspace", "/tmp", "/root", "/var",
              "/Users", "/mnt"):
        if p == r or p.startswith(r + "/"):
            return ("posix", r)
    return ("rel", None)


def _project_index(root):
    """Filename index of the project (skip build trees) for phantom checks."""
    idx_rel, idx_name = set(), set()
    skip = {"build", ".git", "node_modules", "__pycache__", "bin"}
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in skip]
        for f in filenames:
            idx_rel.add(os.path.relpath(
                os.path.join(dirpath, f), root).replace("\\", "/"))
            idx_name.add(f)
    return idx_rel, idx_name


def _command_str(block):
    inp = block.get("input")
    if isinstance(inp, dict):
        cmds = inp.get("commands")
        if isinstance(cmds, list):
            return " && ".join(str(x) for x in cmds)
        for k in ("command", "cmd", "query"):
            v = inp.get(k)
            if isinstance(v, str):
                return v
    elif isinstance(inp, list):  # positional payload (malformed blocks)
        return json.dumps(inp, default=str)[:200]
    return None



def _result_error_map(msgs):
    """tool_use_id -> bool(error in that tool's result)."""
    emap = {}
    for m in msgs:
        c = m.get("content")
        if not isinstance(c, list):
            continue
        for b in c:
            if isinstance(b, dict) and b.get("type") == "tool_result":
                emap[b.get("tool_use_id", "")] = _block_error(
                    b.get("content", ""))
    return emap




def scan_session(sid, store, project_root=None):
    """Return list of (msgid, type, detail) outpoint CANDIDATES."""
    meta = load_meta(sid, store)
    msgs = load_messages(sid, store)
    findings = []
    cwd = (meta or {}).get("cwd", "")
    cwd_root = None
    if cwd:
        k = _path_kind(cwd)
        if k[0] == "win":
            cwd_root = k[1]

    # 1. wrong-target paths in tool inputs
    for m in msgs:
        c = m.get("content")
        if not isinstance(c, list):
            continue
        for b in c:
            if isinstance(b, dict) and b.get("type") == "tool_use":
                for s in _iter_strings(b.get("input", {})):
                    for p in _extract_paths(s):
                        k = _path_kind(p)
                        if k[0] == "posix":
                            findings.append((m.get("id", ""), "wrong-target",
                                             "posix path %r (project is "
                                             "Windows)" % p))
                        elif (k[0] == "win" and cwd_root
                              and k[1] != cwd_root):
                            findings.append((m.get("id", ""), "wrong-target",
                                             "path %r on drive %s: but "
                                             "session cwd %s" % (p, k[1], cwd)))

    # 2. phantom file citations (assistant prose only)
    if project_root and os.path.isdir(project_root):
        idx_rel, idx_name = _project_index(project_root)
        seen = set()
        for m in msgs:
            if msg_role(m) != "assistant":
                continue
            txt = msg_text(m, include_thinking=False, tool_marker=False,
                           limit=None)
            for path in PROJ_REL_RE.findall(txt):
                if path not in idx_rel and path not in seen:
                    seen.add(path)
                    findings.append((m.get("id", ""), "phantom-cite",
                                     "cited %s (not in project index)"
                                     % path))
            for name in BARE_NAME_RE.findall(txt):
                if name not in idx_name and name not in seen:
                    seen.add(name)
                    findings.append((m.get("id", ""), "phantom-cite",
                                     "cited %s (basename not in project)"
                                     % name))
    return findings



def scan_session_errors(sid, store, findings):
    """Heuristics 3+4 need the tool_result pairing; appends to findings."""
    msgs = load_messages(sid, store)
    emap = _result_error_map(msgs)

    # 3. success claims paired with recent errored tool results
    recent_err = []
    for m in msgs:
        role = msg_role(m)
        if role == "user":
            c = m.get("content")
            if isinstance(c, list):
                for b in c:
                    if isinstance(b, dict) and b.get("type") == "tool_result":
                        if emap.get(b.get("tool_use_id", ""), False):
                            recent_err.append(_block_text(
                                b.get("content", "")).strip()[:160])
        elif role == "assistant":
            txt = msg_text(m, include_thinking=False, tool_marker=False,
                           limit=None)
            hit = SUCCESS_RE.search(txt)
            if txt and hit and recent_err:
                findings.append((m.get("id", ""), "success-after-error",
                                 "claims %r while %d recent tool result(s) "
                                 "errored; last: %r" % (hit.group(0),
                                                        len(recent_err),
                                                        recent_err[-1])))
                recent_err = []
            if len(recent_err) > 8:
                recent_err = recent_err[-8:]

    # 4. repeated failed commands
    streak, flagged = {}, set()
    for m in msgs:
        c = m.get("content")
        if not isinstance(c, list):
            continue
        for b in c:
            if isinstance(b, dict) and b.get("type") == "tool_use":
                cmd = _command_str(b)
                if not cmd:
                    continue
                if emap.get(b.get("id"), False):
                    streak[cmd] = streak.get(cmd, 0) + 1
                    if streak[cmd] >= 2 and cmd not in flagged:
                        flagged.add(cmd)
                        findings.append((m.get("id", ""),
                                         "repeated-failed-command",
                                         "failed %dx: %r" % (streak[cmd],
                                                             cmd[:140])))
                else:
                    streak[cmd] = 0
    return findings



# --------------------------------------------------------------------------
# Command handlers
# --------------------------------------------------------------------------

def cmd_discover(args):
    for st in (STORE_LEGACY, STORE_MODERN):
        d = legacy_dir() if st == STORE_LEGACY else modern_dir()
        if not d:
            print(f"{st:<8} NOT FOUND")
            continue
        n = sum(1 for s in sessions(st))
        print(f"{st:<8} {n:>4} session(s)  {d}")


def cmd_list(args):
    rows = []
    for st, sid in sessions(args.store):
        meta = load_meta(sid, st)
        if not meta:
            continue
        if args.model and args.model.lower() not in meta["model"].lower():
            continue
        if args.cwd and args.cwd.lower() not in meta["cwd"].lower():
            continue
        if args.status and args.status != meta["status"]:
            continue
        rows.append(meta)
    rows.sort(key=lambda x: (x["started"], x["sid"]))
    hdr = ("%-26s %-7s %-30s %-10s %-17s %s" %
           ("SESSION ID", "STORE", "MODEL", "STATUS", "START", "PROMPT"))
    print(hdr)
    print("-" * len(hdr))
    for x in rows:
        print("%-26s %-7s %-30s %-10s %-17s %s" % (
            x["sid"], x["store"], x["model"][:30], x["status"],
            x["started"][:17], str(x["prompt"])[:52].replace("\n", " ")))
    print(f"\n{len(rows)} session(s)")


def cmd_models(args):
    sess_counts, msg_counts = {}, {}
    for st, sid in sessions(args.store):
        meta = load_meta(sid, st)
        if not meta:
            continue
        m = meta["model"]
        sess_counts.setdefault(m, 0)
        sess_counts[m] += 1
        if st == STORE_MODERN:
            for msg in load_messages(sid, st):
                mm = msg_model(msg)
                if mm:
                    msg_counts.setdefault(mm, 0)
                    msg_counts[mm] += 1
    print("%-40s %-10s %s" % ("MODEL", "SESSIONS", "ASSISTANT MSGS"))
    print("-" * 62)
    for m in sorted(sess_counts, key=lambda k: -sess_counts[k]):
        print("%-40s %-10d %s" % (m, sess_counts[m], msg_counts.get(m, "-")))
    if args.ids:
        for st, sid in sessions(args.store):
            meta = load_meta(sid, st)
            if meta:
                print(f"  {meta['model']:<40} {sid} ({st})")


def cmd_show(args):
    meta = load_meta(args.session_id, args.store or _guess_store(args.session_id))
    if not meta:
        print(f"session {args.session_id} not found")
        return 1
    print(json.dumps(meta["raw"], indent=1, default=str))


def _guess_store(sid):
    return STORE_MODERN if modern_dir() and os.path.isdir(
        os.path.join(modern_dir(), sid)) else STORE_LEGACY


def cmd_dump(args):
    store = args.store or _guess_store(args.session_id)
    msgs = load_messages(args.session_id, store)
    if not msgs:
        print(f"no transcript for {args.session_id}")
        return 1
    sel = [(i, m) for i, m in enumerate(msgs)
           if (not args.role or msg_role(m) == args.role)
           and (not args.grep
                or re.search(args.grep, msg_text(m, limit=None), re.I))]
    lo = 0
    if args.max and args.max > 0 and args.max < len(sel):
        lo = len(sel) - args.max
    print(f"# {args.session_id} ({store}) - {len(msgs)} msgs, "
          f"{len(sel)} shown from #{sel[lo][0] if sel else 0}")
    last_model = None
    for i, m in sel[lo:]:
        mm = msg_model(m)
        tag = f" [model={mm}]" if mm and mm != last_model else ""
        if mm:
            last_model = mm
        print(f"\n#{i} {msg_role(m)}{tag}:")
        print(msg_text(m, limit=None if args.full else 1500))


def cmd_scan(args):
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if args.session_id:
        jobs = [(_guess_store(args.session_id), args.session_id)]
    else:
        jobs = list(sessions(args.store))
    total = {}
    for st, sid in jobs:
        findings = scan_session(sid, st, project_root=root)
        scan_session_errors(sid, st, findings)
        if not findings:
            print(f"{sid} ({st}): 0 candidates")
            continue
        print(f"{sid} ({st}): {len(findings)} candidate(s)")
        for mid, ftype, detail in findings:
            print(f"  [{ftype:<24}] {mid}: {detail}")
        total[ftype] = total.get(ftype, 0) + 1
    print("\nCANDIDATES ONLY - curate per Skill 20 before capture "
          "(bar = re-derivable wrongness).")


def main(argv=None):
    _utf8()
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("discover").set_defaults(fn=cmd_discover)
    lp = sub.add_parser("list")
    for flag in ("--model", "--cwd", "--status", "--store"):
        lp.add_argument(flag)
    lp.set_defaults(fn=cmd_list)
    mp = sub.add_parser("models")
    mp.add_argument("--ids", action="store_true")
    mp.add_argument("--store")
    mp.set_defaults(fn=cmd_models)
    sp = sub.add_parser("show")
    sp.add_argument("session_id")
    sp.add_argument("--store")
    sp.set_defaults(fn=cmd_show)
    dp = sub.add_parser("dump")
    dp.add_argument("session_id")
    dp.add_argument("--max", type=int)
    dp.add_argument("--role")
    dp.add_argument("--grep")
    dp.add_argument("--full", action="store_true")
    dp.add_argument("--store")
    dp.set_defaults(fn=cmd_dump)
    cp = sub.add_parser("scan")
    cp.add_argument("session_id", nargs="?")
    cp.add_argument("--all", action="store_true")
    cp.add_argument("--store")
    cp.set_defaults(fn=cmd_scan)
    args = p.parse_args(argv)
    return args.fn(args) or 0


def _utf8():
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass


if __name__ == "__main__":
    sys.exit(main())





