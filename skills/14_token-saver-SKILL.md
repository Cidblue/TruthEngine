---
name: token-saver
description: Reduce AI token consumption and avoid hitting usage limits. Use when the user is running out of tokens, wants to optimize token usage, reduce context bloat, start cleaner chats, or mentions token efficiency, reused input, prompt caching, or desk-cleaning habits for AI.
---

# Token Saver

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


Minimize token burn by keeping context lean. Every reply re-sends the full conversation history (reused input). The user's latest message is usually a tiny fraction of the total cost.

Core principle: treat the conversation like a desk. Only keep what the current job needs.

## Level 1 — Habits (apply on every turn)

1. **Edit mistakes instead of arguing**
   - If the previous request was unclear or wrong, edit and resend it. Do not append "that was wrong, try again."

2. **Batch related questions**
   - Put related questions from the same sources into one message.
   - State the desired output shape up front (bullets, 150 words, JSON, one-pager, etc.).

3. **Start a clean task when the job changes**
   - Long threads are fine for one focused problem.
   - New problem or major topic shift → new thread. Do not carry irrelevant history.

4. **Carry the accepted answer, not the argument**
   - After a multi-step stage (research → draft → critique), forward only the final accepted artifact.
   - Drop rejected drafts, intermediate reasoning, and rejected sources.

5. **Ask only for the answer needed**
   - Request the shortest useful form (paragraph, 5 bullets, JSON schema, etc.).
   - Long outputs become expensive reused input on every later turn.

6. **Search files yourself when possible**
   - Prefer extracting the relevant passages and pasting them.
   - Avoid asking the model to scan large files unless necessary.

7. **Send the lightest useful form of sources**
   - Prefer plain text or markdown over PDF, screenshots, or heavy binary formats when layout is irrelevant.

8. **Keep reusable answers in a retrievable store**
   - Store stable facts, accepted decisions, and prior results somewhere searchable (notes, OpenBrain, local DB).
   - Retrieve instead of regenerating.

9. **Prefer the dumbest model that still finishes the job**
   - Use smaller / cheaper models for routine or well-scoped work.

## Level 2 — Automated behaviors (when this skill is active)

When the user invokes this skill or asks to save tokens:

- Search or extract relevant passages before opening whole large sources.
- Prefer selected excerpts over full files.
- Prefer exact code / deterministic steps over open-ended generation when the task allows.
- After the user accepts a result, build the next request from that accepted result + the new change only.
- Enforce the length or format the user requested; do not expand unprompted.
- Avoid pointless retries; if the same failure pattern appears, stop and ask for a clarified request or a clean restart.
- Suggest starting a fresh thread when context has grown large relative to the current sub-task.
- Offer a first-pass recommendation on whether a smaller model would suffice.

## Level 3 — Advanced levers (mention when relevant)

These go beyond what a skill inside the chat can fully control:

- **Tool loading**: every connected tool ships its description into the prompt. Load only tools the current job needs.
- **Compaction / context editing**: use native provider features (OpenAI compaction, Anthropic context editing) to drop old tool results and thinking blocks on long-running threads.
- **Prompt caching**: valuable for repeated API-style work with stable system/prompt prefixes; less relevant for one-off interactive desk work.
- **Intermediary (e.g. Ringer-style)**: a local layer in front of the model provider can:
  - answer from cache / local recipe with no model call
  - select only useful passages
  - enforce hard input/output size limits
  - short-circuit when a known accepted answer already exists

Hard packet-size limits and full short-circuiting require an intermediary; a skill alone cannot shrink the envelope that has already been sent.

## Quick decision guide

| Situation                        | Action                                      |
|----------------------------------|---------------------------------------------|
| Typo / unclear prior request     | Edit + resend                               |
| New topic or stage               | New thread + carry only the accepted artifact |
| Large file / PDF                 | Extract text or relevant passages first     |
| Want short answer                | Specify length/format explicitly            |
| Repeated facts across chats      | Store + retrieve instead of re-asking       |
| Context already huge             | Compact, or start clean                     |
| Routine / narrow task            | Prefer smaller model                        |

## What not to do

- Do not keep stacking corrections, rejected drafts, and full tool traces into the next turn.
- Do not send whole PDFs or screenshots when plain text suffices.
- Do not assume bigger context windows or more agents will clean the desk for you — more capability often creates more cleanup.
- Do not rely on the labs to optimize your token use; ownership sits with the user (and the workflows they install).
