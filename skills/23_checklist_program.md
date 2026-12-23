# Skill: /checklist-program (Data Series Operational Skill 23)

## Purpose

Turn any approved plan of action into a structured program checklist, keep it updated as work proceeds, and work through that sequence of actions without getting distracted by tangents. Each top-level action item can expand into granular substeps (e.g., "buy milk" → find car keys → get in car → start car → drive to store → park car → get out of car → go inside store → move to dairy section → grab milk → take to cashier → pay for milk → take milk outside → put milk in car → drive home → take milk from car → put milk in house). The level of detail per step is determined at expansion time.

This skill runs **alongside** any other Program being worked on. It can create new mini-Programs as needed for individual checklist items. It may use the concept-cycle-mapper skill when a mapping is needed to decompose a step.

**Standard:** Every outpoint found while executing the checklist is captured per Skill 20 into `docs/memory/outpoint_exemplars.md` (append-only; sufficiency bar = re-derivable wrongness).

## The Program Checklist Framework

### Step 1 — Approve the Plan

Before creating a checklist, the plan must be **approved**. Approval means the owner has reviewed the plan and confirmed: "Yes, do this." Without approval, no checklist is created.

| Input | What it looks like |
|-------|-------------------|
| Approved plan | A list of actions, a program document, a set of targets, or a verbal go-ahead from the owner |
| Not yet a plan | An idea, a wish list, an unconfirmed request → do not create a checklist until approved |

### Step 2 — Detail the Checklist

Break the approved plan into top-level checklist items. Each item becomes a checkbox:

| Checklist Item | Done? | Evidence |
|---------------|-------|----------|
| Run `build.bat` | ☐ | All 4 binaries produced |
| Verify engine tests | ☐ | `bin_truth_engine_test.exe` passes (340/340) |
| Capture outpoints | ☐ | Cases appended to `outpoint_exemplars.md` |

Rules:
- Each item must be **checkable** — there must be a clear yes/no criterion for "done"
- Each item must reference **evidence** — what proves it was done
- Items are ordered by dependency where one item's output feeds the next

### Step 3 — Expand Substeps (as needed)

A top-level item can be expanded into granular substeps when the operator needs more detail. Example expansion of "buy milk":

1. Find car keys
2. Get in car
3. Start car
4. Drive to store
5. Park car
6. Get out of car
7. Go inside store
8. Move to dairy section
9. Grab milk
10. Take to cashier
11. Pay for milk
12. Take milk outside
13. Put milk in car
14. Drive home
15. Take milk from car
16. Put milk in house

The level of detail is determined at expansion time — expand only as much as needed to execute reliably. Not every item needs substep expansion.


## When to Use vs Related Skills

| Skill | Purpose | When to Use |
|-------|---------|-------------|
| Skill 20 | Outpoint Case Capture | Capture outpoints found during checklist execution into `outpoint_exemplars.md` |
| Skill 21 | Chat Log Survey | Mine chat stores for outpoint/pluspoint candidates (discovery surface for Skill 20) |
| Skill 23 | **Program Checklist** | Track execution of an approved plan of action — the "do" layer |

## Verification

- [ ] Plan is approved before any checklist item is created
- [ ] Each checklist item has a clear yes/no "done" criterion
- [ ] Each checklist item references verifiable evidence (file, binary output, test result, etc.)
- [ ] Items are worked through in order; no skipped items
- [ ] Allowed continuations (troubleshooting, debugging, expansion) are noted and the checklist is resumed after
- [ ] Outpoints found during execution are captured per Skill 20 into `outpoint_exemplars.md`
- [ ] Completed items are marked done; blockers are recorded; new items are added as needed
- [ ] When all items are done, the Program is complete

## Revision History

| Date | Change |
|------|--------|
| 2026-12-03 | Created Skill 23 — Program Checklist operational skill; turns approved plans into updated checklists; runs alongside other Programs; supports mini-Program creation; uses concept-cycle-mapper for step decomposition |

**Relationship:** Skill 23 is the execution layer. Skills 20–21 support it by capturing outpoints discovered during execution. The Concept Cycle Mapper supports it by decomposing complex steps into mappable sub-cycles.

**NOT part of the Data Series evaluation sequence** (Skills 1–8). It is an operational/meta skill, like Skills 14–22.

### Step 4 — Execute Through the Sequence

Work through checklist items in order. Do not skip ahead. Do not get distracted by tangents.

**Allowed continuations** (when they arise during execution):
- **Troubleshooting** — something fails; diagnose and fix, then return to the checklist
- **Debugging** — code or process defect; fix it, then return to the checklist
- **Expanding the mapping** — a step needs finer decomposition; use concept-cycle-mapper to map the step to substeps, then continue

All other tangents are deferred: add them as new checklist items if they are legitimate follow-up work.

### Step 5 — Keep Updated

As work proceeds:
- Mark items **done** when their evidence criterion is met
- **Note blockers** — if an item cannot be done, record why and what unblocks it
- **Add new items** — legitimate follow-up work becomes new checklist items
- **Close out** — when all items are done, the Program is complete

