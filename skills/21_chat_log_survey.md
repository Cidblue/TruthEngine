# Skill 21: Chat-Log Survey (Multi-Model Session Analysis)

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** user directive (Sep 10, 2026): chats are saved on this machine and
must remain reusable for outpoint/pluspoint harvesting and any other analysis.
Tool: `tools/chat_survey.py` (owns the store access; do not re-probe the store
ad hoc — extend the tool instead).

## Purpose

Mine the Cline / Claude-Dev chat stores for model attribution, session
continuity, outpoint CANDIDATES, and pluspoint candidates — read-only, never
modifying the stores.

## The Stores (verified 2026-09-10)

| store | path | per-session files |
|---|---|---|
| modern | `~/.cline/data/sessions/<id>/` | `<id>.json` (metadata incl. model, status, cwd, exit_code), `<id>.messages.json` (typed blocks; `modelInfo.id` = per-message model), optional `<id>.compaction.json` |
| legacy | `%APPDATA%/Code/User/globalStorage/saoudrizwan.claude-dev/tasks/<id>/` | `task_metadata.json` (model_usage[]), `api_conversation_history.json`, `ui_messages.json` |

Known format quirks (already handled by the tool — keep handling them):
- tool_result blocks: `content` is `[ {query, result, error, success} ]`
  dicts, NOT text blocks.
- model id lives at `modelInfo.id` (session level: metadata `model`).
- Some tool_use blocks have `input` as a LIST (positional payload) — never
  assume dict.
- One legacy dir (`1763010499136`) has no `task_metadata.json` — skip with a
  stderr warning, don't crash.
- "solar pro 4" appears in NO logged session (KU: provider alias or different
  tool — do not attribute until verified).

## Workflow

1. **Survey:** `python tools/chat_survey.py discover` then
   `list [--model M] [--cwd C] [--status S]`. Map which models worked the
   project (`--cwd HoloVecSumMem`) and when (START column).
2. **Attribute:** `models --ids` — session-level counts; message-level model
   appears in `dump` output as `[model=...]` (catches mid-session model
   switches the session metadata cannot show).
3. **Read:** `dump <id> [--role assistant] [--max N] [--grep G] [--full]`
   to pull the relevant stretch of transcript.
4. **Scan for candidates:** `scan <id>` or `scan --all`. Four structural
   heuristics, all CANDIDATES ONLY: wrong-target paths (posix paths / wrong
   drive vs session cwd), phantom file citations (cited path not in project
   index), success-after-error (success claim right after errored tool
   results), repeated-failed-command (same command failed 2+ times).
5. **Curate:** each candidate needs the surrounding transcript (`dump` around
   the cited msg) plus project-state verification (does the file exist? did
   the gate actually pass?) BEFORE capture per Skill 20. Known false-positive
   modes: cmd.exe quote-mangling produces benign "Cannot open" errors;
   findstr/fc "errors" may be legitimate diff exits. A candidate that is only
   a quoting artifact is NOT an outpoint.
6. **Capture:** qualified cases go into `docs/memory/outpoint_exemplars.md`
   (OC-NNN, template per Skill 20). Pluspoints: per Skill 20 rules — one line
   in the eval record, no corpus yet.

## Rules

- Tool is read-only. Never write to the store paths.
- Cite receipts as `session_id + msg_id` (modern) or `task id + command
  sequence` (legacy) so cases stay re-derivable.
- Model attribution must come from the store, never from chat narrative.
  If the user names a model that is not in the store, record a KU — do not
  guess.
- Extend `chat_survey.py` rather than writing one-off store probes; keep the
  format-quirk handling in one place.
- Continuity rule (from OC-021): sessions by different models are different
  agents. When resuming across a model switch, re-derive load-bearing claims
  from project artifacts (Skill 19), not from the prior model's narrative.

## Verification

- `python tools/chat_survey.py discover` reports both stores (27 legacy + 10
  modern as of 2026-09-10; counts will grow).
- `scan --all` completes without a traceback (guarded against list-typed
  inputs; re-verify after any store-format update).
- `dump <id> --max 2` shows tool_result text rendered (empty `[tool_result]`
  means a format regression — check `_block_text`).
- `models --store modern` shows nonzero ASSISTANT MSGS per model (zeroes mean
  `msg_model` is reading the wrong key).
