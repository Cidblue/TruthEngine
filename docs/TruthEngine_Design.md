# TruthEngine Design — Data Series Engine

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2027-01-01 (Target 3 claim atom schema; Target 4 extraction template v2; Target 5 C atom matching; Target 6 word re-baseline)


_Aug 28, 2026. Design doc for the Truth Algorithm program (Phase 0). Feasibility
basis: [Truth_Algorithm_Feasibility.md](Truth_Algorithm_Feasibility.md). Program
record: [../evals/current/TruthEngine_Program.md](../evals/current/TruthEngine_Program.md)._

---

## 1. Purpose

A structural truth auditor: formalize the Data Series outpoints (Skill 1) as
computable checks over a fact knowledge base, using the Tensor Logic framework
as the engine. Positioned as the structural layer UNDER semantic hallucination
detectors (complementary, not competitive).

## 2. Layer Architecture & Dependency Rule

```
Layer 3  Ingestion & tooling      tools/truth_*.py   (Python, stdlib-only)
         ---------------------------------------------
Layer 2  Truth Engine             include/truth_engine.h, src/truth_*.c
         ---------------------------------------------
Layer 1  TL Framework             include/tl_lang.h -> include/tensor_logic.h
```

**Binding dependency rule:**

- Layer 2 may include ONLY `tl_lang.h` (which brings `tensor_logic.h`) + C
  stdlib. NEVER holovec.h, NN.h, raylib, slot_arena, holo_bam.
- Layer 1 never knows Layer 2 exists. Layer 1 MAY be extended (e.g., negation)
  but only with general framework features, never truth-engine-specific ones.
- Layer 3 communicates with Layer 2 ONLY through `.tl` text files and CSV/JSON
  data files. No Python bindings, no FFI.
- Any violation fails review. This rule is what makes the eventual move to a
  minimized standalone folder mechanical (see Manifest).

## 3. File Map

| File                              | Layer | Status                                |
| --------------------------------- | ----- | ------------------------------------- |
| `include/tensor_logic.h`          | 1     | exists                                |
| `include/tl_lang.h`               | 1     | exists; Phase B1 adds negation        |
| `include/truth_engine.h`          | 2     | Phase B2                              |
| `include/sem_synonymy.h`          | 2     | **E2 v2** — semantic-synonymy service |
| `src/truth_bench.c`               | 2     | Phase A (standalone binary)           |
| `src/truth_engine_test.c`         | 2     | Phase B3 (standalone binary)          |
| `src/sem_synonymy.c`              | 2     | E2 v2 — implementation                |
| `src/sem_synonymy_test.c`         | 2     | E2 v2 — standalone tests              |
| `tools/gen_sem_synonymy_data.py`  | 3     | E2 v2 — training-data generator       |
| `tools/truth_ingest.py`           | 3     | Phase C1 — DONE Aug 30, 2026          |
| `tools/truth_extract_template.py` | 3     | Phase C2 — DONE Aug 30, 2026          |
| `tools/truth_extract_validate.py` | 3     | Phase C2 — DONE Aug 30, 2026          |
| `tools/truth_fever.py`            | 3     | Phase D                               |
| `evals/truth/`                    | —     | benchmark outputs (machine-generated) |
| `docs/TruthEngine_Manifest.md`    | —     | portable file set (living)            |

## 4. KB Conventions (no engine change needed)

### 4.1 Provenance table ("tagged facts")

Every corpus assertion is stored twice: once as a natural domain fact (for
domain rules), once as a row in a uniform-schema provenance table (for audit
rules). The Prov table has FIXED arity — no variable-arity meta-relations:

```
% Natural domain fact (with time):
ParentAt(Alice, Bob, T01).

% Provenance row for the same assertion:
Prov(p1).               % p1 = minted provenance-record entity
ProvSrc(p1, S1).        % which source asserted it
ProvRel(p1, ParentAt).  % relation name as entity
ProvArg1(p1, Alice).
ProvArg2(p1, Bob).
ProvTime(p1, T01).      % omitted when the time was dropped (outpoint)
ProvNeg(p1).            % present ONLY for explicitly negated assertions
```

Rationale: uniform schema keeps audit rules readable and arity-safe; the
generator mints IDs so nothing is hand-written; absence-checks (dropped time)
are C-side completeness scans over Prov records (§4.4).

**Source-standing conventions (E3.5 v2, scope a, Sep 2, 2026):** the Wrong
Source check (row #10) keys on two declaration-level conventions emitted
alongside the Prov table (convention facts carry `src=0`, no ProvSrc):

```
% Authority of source S, L1 = highest (official .. L5 = rumor):
SourceRank(S1, L1).  SourceRank(S5, L5).
% Asserting rel requires a source of level <= Lm:
RelReq(KnowsAt, L3).
```

These are data, declared per corpus by extraction/tooling (conventions are
ours; E5 per-source track records are a future `SourceRank` source). A corpus
that does not declare them is "not yet producible" for Wrong Source, and the
detector declines rather than invents findings.

**Schema conventions (E3.5 scope c, Sep 3, 2026):** the shared emitter
(`tools/truth_ingest.py emit_tl`) additionally emits DECLARED per-relation
schemas and entity classes so Omitted Data / Dropped Time key on
declarations instead of only intra-corpus heuristics; Incorrectly Included
Datum (and Assumed "Similarities") key on the `SlotClass(rel, slot, Class)`
declaration (design §4.18, Oct 12, 2026 — `SchemaArg1` is its Arg1 alias):

```
SchemaArg2(rel).          % the relation takes a second argument
SchemaTime(rel).          % the relation's assertions carry a time
EntityClass(E00, entity). % class of every minted id: entity|time|source
SlotClass(rel, Arg2, Person). % a slot's required class (§4.18)
```

Declaration source: the extraction step's own records (the extractor is the
authority on relation semantics — arity from its widest record of the
relation, time-bearing if any record carries a time). These are DECLARATIONS,
not evidence: they carry NO Prov rows (the Prov table stays 1:1 with
evidence assertions — note this differs from the bench's `src=0` convention
assertions, which do get Prov rows there). Detector semantics
(`rel_declared_1arg` in `include/truth_engine.h`): a declared expectation
takes precedence over the v1 intra-corpus majority heuristic; a relation with
no declaration never gains one from the detector (no invented signal).
`SourceRank`/`RelReq` remain declared upstream (bench corpus; E5 later).

**Provenance-level times (E3.5 scope c part 2, Sep 3, 2026):** dates mined
from evidence text (e.g. FEVER sentence pools) date the ASSERTION, not the
relation's argument list — they ride the Prov table only:

```
% 2-arg natural fact keeps its extraction arity:
EstablishedOn(E00, E01).
% ...but the Prov row carries the mined date:
Prov(p1). ProvRel(p1, EstablishedOn). ProvArg1(p1, E00). ProvArg2(p1, E01).
ProvTime(p1, T00).          % T00 minted from a mined "YYYY" / "YYYY-MM" /
                            % "YYYY-MM-DD" / "Month D, YYYY" date token
```

The emitter flag is `time_prov_only`: the time still mints a T-id, joins the
timeline (Before chain), and derives `SchemaTime(rel)`, but is NOT appended
to the natural fact. This differs from bench-style relations
(`ParentAt(x, y, T)` where time IS an argument) and keeps 2-arg manifest
queries matching. Attribution rule for mined dates: a record sourced to a
page is dated iff that claim's evidence sentence pool from the page contains
EXACTLY ONE distinct date token; ambiguous pools decline (a mined date is a
claim about the event's time — OC-001 discipline).

**Relation + modifier pair schema (Target 13, 2027-01-01):** extraction
records carry `relation` (single-word base, e.g. `Born`) and an optional
`modifier` (preposition/role phrase, e.g. `in`, `at school`). Emit writes the
canonical predicate key `base + "__" + modifier_atom` (lowercase; non-alnum
runs → `_`): `Born` + `in` → `Born__in`. Legacy fused names with no modifier
field split at their first CamelCase preposition token (`BornIn` → `Born`/`in`,
`BornAt` → `Born`/`at`); names with no preposition stay unchanged as aliases.
The manifest carries the pair as separate `rel` and `modifier` columns (named
header; legacy manifests without a modifier column read as `rel` = whole
name). `truth_verify.c` builds the pair key and matches only when base AND
modifier agree; the E2 synonymy/similarity kernel compares the modifier
structurally (exact match) and runs on the base relation only. `ProvRel`,
`RelReq`, `SlotClass` and claim-side findings use the pair key as the
relation identifier.

### 4.1a Provenance-chain ruling (memo §2 — user-ruled, Oct 6, 2026)

**The question.** Should `time_prov_only` (record-level) dates create a
`SchemaTime` time expectation? (TIME extraction review §2: t005's
prov-only date — which dates *Trump's statement*, not the effort —
declares `SchemaTime(CoordinatedEffort)`, which fires Dropped Time ×69
on the undated alliance record P0004.)

**The ruling, as a model:**

1. **Two kinds of time; `SchemaTime` is an expectation, not a time.**
   *Fact-time* = the time of the fact's content (`ParentAt(x, y, T)`;
   "the murder occurred at 10pm"). Whether a fact-time is EXPECTED is a
   property of the fact's kind and its context — event facts are
   datable, state facts ("grass is green") are not, and *the logical
   place to cut the question off is where the context ends*. That
   expectation is keyed per relation and declarable today; the fact-time
   AUDIT does not exist yet (backlog D2). *Provenance time* = the time
   of the record ("when was this claim made/said"), `ProvTime` in the
   current schema. `SchemaTime(rel)` = the record-time expectation keyed
   on a relation — the thing Dropped Time consumes (its simple model,
   confirmed: expectation of a time + time missing → finding).
2. **Provenance is a chain of layers; each layer answers its own "when
   did it happen?"** — *acquisition floor* (the dataset file + its
   release date: "we can't really go further up the chain… we just note
   what we have" — the Q-style operating point, design §12.4) →
   *document layer* (the article's date is the article's own
   claiming-time) → *embedded statement layers* ("the Time author wrote
   on D1 that Trump said on D2" — two layers, two times).
3. **No inheritance.** A layer's time never fills a lower layer's
   question. "Trump said grass is green" (no date) = the inner claim
   with NO date (missing-time finding), while the outer claim is
   sourced to its own author and its own time; with "…in January 2023"
   both layers are explicit and different. A source's date is the time
   of *the source's act of claiming* — never a default for what it
   talks about. Corollary: **`time_prov_only` dates are the primary
   currency of the provenance layer** (they date the record's own
   asserting) — they legitimately carry expectation semantics; what was
   rejected is the *single-record commit* as a permanent rule.
4. **Findings ≠ falsity.** A missing layer time is a finding to note;
   the determination comes later from the tally (findings-first
   derivation §4.9a, confidence tiers). A source with no time is likewise
   a finding — the chain's floor guarantees the question is answerable
   (a file has a date), so "cannot answer" never masks as "decline".
5. **Interim gating (no detector behavior change in this slice).**
   Dropped Time's current keys — relation-level `SchemaTime` (any dated
   record declares) or the intra-relation majority — are INTERIM
   approximations of the chain question, kept unchanged for receipt
   stability; superseded by backlog item D.

**Shipped now (the cheap data layer):**

- `SourceTime(source, T)` — a 2-arg DECLARATION. Registered the OC-054
  same-change way: `RESERVED_RELATIONS` + `DECL_RELATIONS` +
  `resolve_declarations` (both intakes) + `is_meta_rel` + the engine's
  declarative-relation skip list (truth_engine.h:2620) — the grade-check
  belt parses `meta[]` from the C source and covers it automatically.
  Ordinary relations would REPRESENT it (user's question on record),
  but any record-describing relation must pay the meta-registration tax
  the moment it exists — else it pollutes the E2 domain pool.
- **TIME document floor:** the article's own date `2021-02-04`
  (`docs/SampleInputs/Time_article_text.txt` line 5 — "By Molly Ball
  February 4, 2021 5:40 AM EST") enters the template TIMES list, mints
  chronologically last (`T16`), joins the Before chain, and is claimed
  by `SourceTime(S1, T16)` in the DECLARATIONS section.
- **Acquisition floors:** `SourceTime(AcqFEVER, T2018_06)` appended to
  all 60 FEVER KBs (FEVER released NAACL-HLT 2018, June 2018 — Thorne
  et al., N18-1074) and `SourceTime(AcqHalluMix, T2025_05)` to all 12
  HalluMix KBs (HalluMix, arXiv:2505.00506, May 2025), each with
  `EntityClass(..., source/time)` rows and a citation comment.
  **Presence-only:** these T-ids are NOT joined to any Before chain (we
  assert presence, not order-vs-content — "note what we have"); the
  calendar value rides the id (`T2018_06`) and the comment, because the
  dialect stores time ORDER only — bare date numerals don't tokenize
  (OC-025) — first-class date values are backlog E. Floor ids are shared
  across a corpus's KBs, so §13 merges of same-corpus files require
  `--merge-shared-ids` (documented, by design).

**Backlog (ordered):** (D) chain-aware per-claim "when did it happen?"
audit — **SHIPPED Nov 13, 2026** via `audit_provenance_chain()` (truth_engine.h),
traces fact → ProvSrc → SourceTime → timeline ordinal with per-layer basis
annotation; (D2) fact-time audit — **SHIPPED Nov 13, 2026** via
`audit_fact_time()` — SchemaTime-declared records with unorderable ProvTime;
distinct from Dropped Time (#3) which checks missing ProvTime; (D3) nested
provenance — **SHIPPED Nov 13, 2026** via `audit_nested_provenance()` —
flags fact time preceding source's active time (SourceTime). All three run
in `truth_engine_audit()` and `truth_engine_audit_claim()`; engine tests
251/0; receipts unchanged (no live corpus has the trigger overlap today).
(E) first-class date-value representation remains open — deferred; it is
not needed for benchmark testing and would add schema complexity.
(F) SameAs skip-list gap — **FIXED** (OC-068, same session).
(T) user-requested full machinery tutorial once the D-family ships —
retained.

**Receipts (`archive/scratch_20261004/_SR_*`):** regeneration audit —
time.tl delta = exactly the header counts (times 16→17, declarations
31→32, classes 57→58) + `Before(T15, T16)` + `EntityClass(T16, time)` +
`SourceTime(S1, T16)`; FEVER 60/60 + HalluMix 12/12 KBs delta = the
floor block only; both manifests byte-identical; **20/20 receipts
(results + summary + grades across all 7 corpora incl. the ordering
twins) byte-identical** vs the pre-slice snapshots (`_SR_byte.txt`;
three snapshots picked up a stray `^Z` from a `for`-loop `copy` quirk —
snapshot-side only, proven by test, live files never carried it —
**OC-056**); grade checks **5177/0** with the belt parsing 24 meta names
incl. `SourceTime` (`_SR_belt.txt`, `_SR_gc.txt`); engine **282/282**;
build warnings identical modulo line numbers (`_warnnorm.txt`).

### 4.1b Claim atom schema and interpretation triple (program Target 3, 2027-01-01)

A claim is a ground predicate atom `P(t1, ..., tn)` plus optional modifier
conditions. This is the word-level claim structure of Ideal Scene point 13.

**Atom shape.**

- **Predicate `P`** is one word (its lemma), for example `Born`, `Work`,
  `Actress`. `P` is one predicate symbol with a fixed arity; a fused
  CamelCase name (`IsActress`, `BornIn`, `StudentNumber`) is rejected.
- **Arity `n`** is the number of named slots in the predicate's frame. A
  frame's arity equals its slot count; an arity mismatch is declined.
- **Named slots** are the ordered argument positions with labels: `subject`,
  `object`, and preposition labels (`in`, `at`, `with`, `for`, `of`, `on`).
  A preposition labels a slot or relation; it is not part of a predicate name.
- **`time` slot**: a time-varying predicate has a fixed arity that includes a
  final slot labelled `time`; a timeless predicate declares no `time` slot.
  Time is an argument, not a tense operator and not part of the predicate
  name. A time point is an entity in `D` (`T00..Tnn` in the KB). The claim's
  `time` value (a tense word such as `past`/`present`, or a time entity such
  as `december`) fills the `time` slot. The fact's record time is `ProvTime`;
  the verifier compares the claim time with the record time through `Before`
  and `ExpectedWindow`. A frame that needs a `time` slot and has no time
  value gives the named decline `time absent` and UNKNOWN, not false; a
  mismatch gives `time conflict`.
- **Modifier conditions** are separate predicates conjoined to the main atom
  (for example `Film(subject)` for "film actor"). A modifier word becomes
  its own single-word predicate with its own arity. `former` is a temporal
  condition (`past_not_now`): the property held at some past time `t'` and
  does not hold at the claim reference time. Modifiers stay in the claim
  structure, not in the KB.
- **Copula and tense rule**: `is`, `are`, `was`, `were`, `be`, `been` are
  copula/auxiliary words and add no predicate. The content word gives the
  predicate (`Janet Leigh was an actress` -> `Actress(subject, time)`); the
  tense fills the `time` slot. Auxiliary/perfect aspect is noted as a KU
  where it needs an interval (`has been nominated`).

**Interpretation triple `I = <D, phi, pi>`.**

- `D` is the domain of entities (things in the world, or the output of a
  perceptual system).
- `phi` maps name words to entities in `D`, many-to-one (synonyms and
  co-reference map to the same entity; `phi` is non-injective). `phi` also
  fixes, for each predicate word, the single-word predicate symbol and its
  arity.
- `pi` is the predicate mapping. For each n-ary predicate `P`, `pi(P)` is a
  relation on `D^n` (equivalently a truth function `D^n -> {true, false}`).
  Arity must match. A 0-ary predicate is a proposition. `pi(P)` evaluates on
  entities (through `phi`), not on the constant symbols themselves.
- **Three-valued logic (open world)**: the KB records only part of `pi`. A
  present tuple supports the claim; an absent tuple gives UNKNOWN, not
  false. The lecture's closed-world rule is not the verdict rule here.

**Ingest and manifest schema.** A claim record and manifest row carry:

| Field | Meaning |
|-------|---------|
| `pred` | single-word predicate symbol (lemma), e.g. `Born` |
| `arity` | integer slot count, including `time` when the frame has one |
| `slots` | ordered named non-time slots as `label=value` pairs joined by `;`; `-` value = explicitly absent slot; a repeated label lists coordinated constants |
| `time` | time-slot value/tense/date; `-` = absent |
| `mods` | modifier conditions as `PRED@slot=value` joined by `;`; `-` = none |

The Python intake also accepts equivalent mapping/list forms for `slots` and `mods`; the
manifest always stores the canonical string. The existing `rel`, `modifier`, `arg1`, `arg2` manifest columns remain for
backward compatibility with the Target 13 flow. The new columns sit after
`claim_text`; Target 5 extends the C manifest with `pred`, `arity`, `slots`, `time`, `mods`, `sense` (optional; legacy rows omit them and keep the old path)
(legacy manifests stay readable). In an atom record the `time` field is the atom
time value; legacy records keep their ISO record time. Validators reject: a predicate or constant that is a fused CamelCase
name; a slot count that does not match `arity` (distinct slot labels plus
the time slot); a `TIME` frame row with no `time` value (and an `arity` that
does not match the lexicon frame); a `time` entry inside `slots`; a multi-word
slot value. Implemented in `tools/truth_ingest.py`
(`normalize_atom_predicate`, `normalize_atom_constant`, `parse_atom_slots`,
`parse_atom_mods`, `validate_atom_record`, `emit_atom_manifest_file`, CLI
`--atom-manifest`). The sample manifest for the 12 Target 1 claims is
`evals/truth/words_sample/manifest.tsv` (source `claims.json`).

**Target 13 pair key mapping.** A pair key `Base__slot_phrase` maps to the
predicate `Base` with the slot label and value from the slot phrase:
`Born__in` -> predicate `Born` with slot `in` (value from the row's
argument); `Studied__at_school` -> slot `at` with value `school`. Nothing is
dropped. The canonical atom key is the predicate plus `__` plus the first
named slot label that is not a core slot (`subject`, `object`, `time`); with
no non-core slot the key is the predicate alone. Thus `Born` + slot `in` ->
`Born__in`, so Target 13's pair keys stay stable. The function is
`atom_key()` in `tools/truth_ingest.py` and `truth_atom_key()` in
`include/truth_engine.h` / `src/truth_engine.c` (one algorithm, same
atomizer: lowercase, non-alphanumeric runs -> `_`; `truth_verify.c`
delegates `rel_pair_key()` to it).

### 4.2 Temporality

- Timestamps are entities `T00..Tnn` on a total order.
- `Before(Ta, Tb).` facts are generated from the timeline (transitively
  closed by the existing forward chainer if desired).
- Altered-sequence detection = domain dependency rules violated by a Prov
  row's time (e.g., a parent's birth time must be `Before` the child's).
- **Ordering rules (E3.5 scope c part 2, Sep 3, 2026; carried by BOTH intakes
  since C3):** the template's optional ORDERING section and the C1 intake's
  `--ordering` flag (the same `BEFORE | arg1 | arg2` rows) emit entity-class
  sequencing facts `Before(e1, e2).` — the SAME relation name as the
  timeline, disambiguated by arguments' classes: time-id pairs are the
  timeline, entity-id pairs are ingestion-level sequencing RULES. Rules are
  declarations, not evidence: no Prov rows (Prov stays 1:1 with evidence
  assertions). Altered Sequence pass 2 checks an entity `Before(a, b)`
  against the evidence's own dating — if EVERY timed provenance record
  mentioning `a` is dated after EVERY one mentioning `b`, the ingested
  sequence is contradicted (two ordering sources disagree); it declines
  when either side is untimed, when any pairing agrees, or when the pair is
  unordered.

### 4.3 Source credibility (Skill 10 as KB rules)

Sources `S1..Sn` with a track-record relation. **Wrong Source (DS #10, v2):
DECLARED standing is the evidence** — `SourceRank(S, Ln)` x `RelReq(rel, Lm)`
conventions (§4.1); detection = an assertion cited from a source whose level
exceeds the relation's requirement. Contrary/consistency-based suspicion
(\"a source whose claims contradict the majority is Unreliable\") is DS #11's
prime-suspect heuristic — a separate, weaker signal that must NOT be emitted
as Wrong Source; e.g. consistency-derived `Credible(S)`/`Unreliable(S)` rules
remain future work as E5 track records.

### 4.4 Outpoint → mechanism map (EXACT Data Series names, skills/01)

Terminology rule: the reasoning layer uses the 14 outpoint names EXACTLY as
worded in the Data Series. Friendlier user-facing labels may come later, but
never inside the engine, benchmark, or learned-rule layer.

| #   | Outpoint (exact DS name)            | Mechanism                                                                          | Phase A injector              |
| --- | ----------------------------------- | ---------------------------------------------------------------------------------- | ----------------------------- |
| 1   | Omitted Data                        | C-side completeness scan: expected Prov fields/relations missing vs. corpus schema | yes                           |
| 2   | Altered Sequence                    | TL dependency rules over `Before` + ProvTime                                       | yes                           |
| 3   | Dropped Time                        | C-side scan: Prov record with no `ProvTime` where the relation requires one        | yes                           |
| 4   | Falsehood                           | Backward-chain the claim against the KB; explicit-negation conflict scan (§5)      | yes (added-falsehood variant) |
| 5   | Altered Importance                  | Importance-weight distortion checks                                                | yes (E3.5 scope g, Sep 9, 2026) |
| 6   | Assumed "Identities" Not Identical  | `SameAs(a,b)` declarations — flags when both ids used as distinct arg0 (entity-equivalence collapse). Honest decline: no `SameAs` convention. Path: extraction emits `SameAs` when source text equates two mentions. | yes (honest-decline; fires only with `SameAs` convention) |
| 7   | Assumed "Similarities" Not Similar  | `EntityClass(e,class)` + `SlotClass(rel, Arg1, class)` (or its alias `SchemaArg1(rel,class)`) — flags when an entity's class mismatches the relation's arg0 constraint; #7 is the ARG0 authority (§4.18, Oct 12, 2026 — guard relaxed: any resolvable-class subject, T/S ids too). Honest decline: needs both class membership and class constraints. Path: extraction emits `EntityClass`/`SlotClass` declarations. | yes (honest-decline; fires only with class conventions) |
| 8   | Assumed "Differences" Not Different | Duplicate/identity-collapse checks (E3.5 scope f slice 3)                          | yes (mention-similarity, Dice≥0.85) |
| 9   | Wrong Target                        | `Target(rel,entity)` — the declared objective per relation; a judged record whose subject entity is not one of the declared objectives is directed at the wrong entity (§4.11). Honest decline: no well-formed `Target` declaration. Path to real-data firing: extraction emits `Target` for goal-directed relations. | yes (judging logic shipped Sep 18, 2026; fires only with a `Target` convention) |
| 10  | Wrong Source                        | Standing model (E3.5 v2): `SourceRank(S,Ln)` × `RelReq(rel,Lm)` — assertion cited from a source whose level exceeds the relation's requirement; DECLINES when conventions absent | yes (rank-conflict: S5 negates an official fact vs RelReq L3) |
| 11  | Contrary Facts                      | Two Prov rows, same (Rel, Args), conflicting truth values / different sources      | yes (two variants)            |
| 12  | Added Time                          | Feasibility window: `ProvEnd − ProvTime` vs declared `ExpectedWindow(rel, Wmin, Wmax)` (identifier-token bounds); corpus median band `[med/2, med×2]` fallback (declines <3 dated spans); end-before-start check (no declaration needed). | yes (P3, Sep 15, 2026)          |
| 13  | Added Inapplicable Data             | Relevance-to-scene checks (corpus-text grounding, E3.5 scope f)                     | detector yes (real-data firing); no bench scene yet |
| 14  | Incorrectly Included Datum          | Class-constraint checks on the non-arg0 slots (e.g., a time entity in a person's Arg2/Time slot) via `SlotClass(rel, Arg2/Time, class)` — #14 is the ARG2/TIME authority, declaration-driven, declines on an undeclared slot or untyped id (§4.18, Oct 12, 2026) | yes |

Phase A injects **9 of the 14** (the Phase A subset: Falsehood, Contrary Facts,
Omitted Data, Dropped Time, Altered Sequence, Wrong Source, Incorrectly Included
Datum, Altered Importance, Added Time). Detector coverage is **14/14
implemented** — P3 (Sep 15, 2026) closed the set with #12 Added Time. Real-data
firing is **6/14** (#1 Omitted Data, #3 Dropped Time — TIME 69/69 findings (Oct 1)
and crossdoc ×11 (Oct 15); the Sep 13 count of 5 omitted it, corrected Oct 19,
2026 — #4 Falsehood, #8 Assumed Differences Not
Different, #11 Contrary Facts, #13 Added Inapplicable Data); #12 fires on its own
bench scene only — it judges real corpora since Oct 8 (TIME 207/207/0) but fires
0 there (honest); the rest decline honestly, awaiting prerequisite-structure
emission (SourceRank/RelReq, Importance(rel,L), Target, SameAs, EntityClass,
`SlotClass` (§4.18 — the #7/#14 class conventions), ingested ORDERING,
`ExpectedWindow(rel, Wmin, Wmax)`) — the emission backlog is
the binding constraint, not the detector layer (design §4.14, program record).
Target 11 measured FEVER + HalluMix (2027-01-01) with a leave-one-out mask: 5 of 14 outpoints fire (#1, #4, #8, #9 on HalluMix only, #13) and only #13 changes accuracy (HalluMix 11/12 -> 10/12 when disabled); 9 are parked, none cut — see `docs/memory/eval_target11_detectors_20270101.md`.
Single-source
corroboration is NOT a separate outpoint — it is a Wrong Source / Skill 10
credibility heuristic. Human-judgment aspects (importance, seniority, motive)
stay human-in-the-loop; the report flags them as "manual review" items.

### 4.5 Outpoint fact layer & implication rules (design decision, Aug 28)

**Added Time is NOT the reverse of Dropped Time** (user correction): Dropped
Time = a time that should be noted and isn't (absence). Added Time = a
duration/feasibility violation — an event takes impossibly long (1-minute rice
cooked for an hour) or impossibly short (a 3-hour game over in 15 minutes).
Formally: `Duration(event) = Tend - Tstart` compared against a feasible range
for that event class; a difference far outside the looseness tolerance
("about an hour") is the outpoint. Its check needs per-relation feasible-
duration knowledge + tolerance bands — a Phase B2+ detector, not a mirror of
Dropped Time. The true opposite of Dropped Time is the pluspoint "Time Noted";
each outpoint/pluspoint pair forms its OWN scale, not a global mirror.

**Outpoint facts + implication rules (the user's label-propagation insight):**

1. The detector ASSERTS its direct, high-precision findings as KB facts keyed
   per datum (prov id): `Outpoint(p7, DroppedTime).` — per-datum granularity
   falls out of the Prov-table convention naturally; the datum↔outpoint link
   IS a Datalog relation.
2. The taxonomy's logical structure becomes Datalog RULES over those facts,
   e.g. subsumption (`Outpoint(p, OmittedData) <- Outpoint(p, DroppedTime).`)
   and co-occurrence (`Outpoint(p, Falsehood) <- Outpoint(p, ContraryFacts).`
   — one of two contrary facts must be false). `tl_kb_forward` then DERIVES
   the implied outpoints.
3. Why this matters: initial labels are imperfect, and patterns cannot be
   learned from faulty data. But only DIRECTLY detected outpoints enter as
   base facts (high-precision checks); everything else is derived by logic —
   so label noise never enters the derived set. The forward chainer becomes
   the outpoint inference engine, and the later learning step (§3.3) can be
   validated against the hand-coded implication rules.

Confidence stays in the C report layer (Boolean KB for now); graded
outpoint facts (strong/weak) are a possible later extension if learning
needs them.

### 4.6 Claim-side audit contract (E3.5 scope d, Sep 4, 2026)

The claim enters the audit view as a **distinct participant** (source = "the
claim") via `TruthClaim` (`include/truth_engine.h:69`). The claim is NOT
asserted into the KB — it is the datum being checked, examined against the
evidence by two claim-side detectors. Evidence-side detectors do NOT see the
claim, so adding it never pollutes Wrong Source / Dropped Time / schema checks.

**`truth_engine_audit_claim()`** (`include/truth_engine.h:1223`) runs:
1. The 14 evidence-side detectors over the KB unchanged.
2. The 2 claim-side detectors over the `TruthClaim`:

- **`audit_claim_contrary_facts`** (#11): the claim asserts a value for a
  **single-valued** (functional) attribute of a subject; the evidence asserts
  a *different* value for the same subject; neither side is validated as true
  → **unresolved coexistence** (the finding). Canon: "two statements made on
  one subject which are contrary... one cannot offhand distinguish which is
  the false fact." Gates: multi-valued relations are NOT contrary; different
  time/context is NOT contrary; different subject is NOT contrary.
- **`audit_claim_falsehood`** (#4): the claim's exact tuple is contradicted
  by an **explicit negation** in evidence (`!rel(A,C)` matching the claim's
  `rel(A,C)`), OR (functional value-mismatch) the conflicting value is
  **corroborated by 2+ independent sources** (validated reference).
  Canon: "falsehood detection requires a reference point." Declines
  honestly when neither holds — unresolved coexistence stays Contrary Facts.
- **`audit_claim_omitted_data`** (#1, E3.5 scope e, Sep 6, 2026): NEI made
  constructive — when NO record in the evidence KB decides the claim (no
  exact positive match, no exact negation witness), the finding NAMES the
  missing datum: tier 1 — no record bears on `Rel(arg1)` at all; tier 2 —
  `k` records bear on `Rel(arg1)` but none addresses the claimed
  value/witness. Runs AFTER the other two claim-side detectors and declines
  when either fired (the datum exists when it contradicts). It measures
  evidence-pool COVERAGE for the claim tuple (deterministic set membership
  — why the verdict is UNKNOWN, made inspectable); it changes no verdicts
  and never claims the corpus SHOULD contain the datum.

**Real-data result (FEVER):** 12 Contrary Facts + 16 Falsehood findings
(verified per-claim: every Falsehood is an exact-tuple negation witness,
every Contrary Facts is functional same-subject different-value). This is
the first legitimate real-data firing of any outpoint detector in the
program. HalluMix correctly reports 0 (its negations are negated rules, not
claim-matching negated facts). [CORRECTED Sep 6, 2026 — OC-009: HalluMix
yields 2 claim-side Falsehood findings (h007/h008): its negated RULES
forward-chain into negated facts that exactly match the claim tuples; the
static-text check missed derivations and the receipt was stale. Verdicts
unchanged.] **Scope (e) result (Sep 6, 2026):** FEVER Omitted Data=21 (the
20 NEI claims + the 43042 semantic-fallback flip); HalluMix Omitted Data=4;
verdicts unchanged everywhere (59/60, 11/12); bench seed 20260829
byte-identical.

### 4.7 Outpoint-first classification flow (user directive, Sep 6, 2026)

The production flow is: **ingested data → all outpoint detectors → findings →
downstream categorization.** Detectors run on the data's own content only
(provenance, negations, relation kernels, object tests) — nothing derived from
benchmark/gold labels may pre-organize, feed, or steer detection. Outpoint
findings are the HIGH-RESOLUTION classification; downstream categories
(SUPPORTS/NEI/REFUTES, faithful/hallucinated, report groupings) are
LOWER-RESOLUTION aggregations derived FROM the findings by logic or learned
sorting. Benchmark labels are evaluation data only: they may validate detectors
and the downstream mapping during development, never serve as production
inputs. Architecture implication: verdict derivation moves DOWNSTREAM of the
findings (findings → verdict). **Shipped Sep 20–21, 2026 (§4.9a):**
`truth_engine_derive_verdict_ex()` derives the verdict from the audit's
findings and records a per-claim basis — including the honest
"detectors declined, evidence geometry decided" bases; the parallel
computation survives only as the PROPOSAL handed to the derivation.

### 4.8 Corpus text layer + grounding (E3.5 scope f, Sep 6, 2026)

The corpus's own source text is part of the KB — the attested scene the
detectors compare assertions against.

**Convention (declarations, NO Prov rows — emitted by `tools/truth_ingest.py
emit_tl`, passed through `tools/truth_hallumix.py emit`):**
- `DocText(D<i>, atom)` — one row per document chunk, atom = tokenized text
  (lowercase; camelCase and non-alphanumerics become `_`; 512-char cap).
- `MentionText(E.., atom)` — every minted entity's raw surface form(s),
  same mangling (camelCase split so `StreetMusic` → `street_music` and the
  tokenizer can match the doc's space-separated words).
- A corpus that cannot supply its text simply omits these rows; the detector
  for that KB declines honestly (no invented signal).

`truth_hallumix.py emit` fetches each claim's document chunks from the parquet
by matching the claim text against the row's answer (normalized, punctuation-
stripped; containment either direction; ambiguous/trivial matches → warn and
use first / none). The `hallucination_label` column is NEVER read here.

**Detector — `audit_ungrounded_assertion`, outpoint "Added Inapplicable Data"
(#13, DS 29):**
- For each Prov-backed assertion (ProvNeg and `Mention` bookkeeping excluded):
  content tokens = tokens(relation name) ∪ tokens(each arg's MentionText
  surface). Doc tokens = tokens of all DocText rows.
- coverage = |content ∩ doc| / |content|, with morphological tolerance
  (exact or 3+-char prefix overlap: `music` ~ `musicians`). Fires when
  coverage < **0.50**; confidence = 1 − coverage.
- Story: an assertion whose content concepts are largely absent from the
  corpus's own text is DATA ADDED to a scene it does not apply to (the
  extraction echoed content into the evidence without the scene attesting
  it — the h009 defect, OC-010). Declines on no-DocText KBs (FEVER reports
  0 honestly until its extractor emits text), and on assertions with no
  surface (unknowable content is not a firing signal).
- Known residual (KU): cross-word paraphrase (`popular with` vs `appealing
  to`) is only partially absorbed by prefix tolerance; the full fix is the
  learned symmetric-equivalence layer (TlDB3 bilinear, the E2 machinery) —
  the labeled-pairs work of the remaining (f) slices.
- Real-data receipt (Sep 6, 2026): HalluMix 6 findings / 4 claims — h003
  P0005 `HasColor` (0/4), h008 P0002 `Has` + P0003 `Action` (1/4, 1/3),
  h009 P0002 `BestReached` + P0003 `BestTraveled` (1/4, 1/4 — the latter is
  the claim's own SUPPORT row), h012 P0003 `Wrote` (1/5). Every finding was
  verified against the raw document chunks. FEVER 59/60 unchanged
  (declines: no DocText); ordering demo unchanged; bench seed 20260829
  byte-identical; unit tests 68/68.

### 4.9 Findings → verdict derivation (E3.5 scope f slice 2, Sep 7, 2026)

§4.7's flow contract made concrete: the structural verdict computed from the
KB is the PROPOSAL; `truth_engine_derive_verdict()` (in `truth_engine.h`,
called by `truth_verify.c` after the audit) amends it FROM the findings.
Rule 1 — **attested support**:

- Fires when the verdict is SUPPORT and EVERY provenance row backing the
  exact claim tuple (ProvRel/ProvArg1/ProvArg2 shape-matched to the claim's
  arity) is flagged "Added Inapplicable Data" by the grounding detector.
- Meaning: the only support for the claim is an assertion whose content the
  corpus's own text does not attest — circular support (OC-010: the
  extraction echoed the claim into its own evidence, and the exact-match
  verifier confirmed the echo with itself). The attested-evidence
  requirement demotes it to **UNKNOWN** (never REFUTES: absence of
  attestation is not contradiction).
- Honest declines: no Prov backing for the tuple (rule-derived support is
  not attestability-checkable in v1); any unflagged backing row; negated
  claims (grounding v1 exempts ProvNeg rows, so negated supports can never
  be flagged); non-SUPPORT verdicts.
- Real-data receipt (Sep 7, 2026): exactly ONE demotion — HalluMix h009
  SUPPORT → UNKNOWN (its support row `BestTraveled(E01, E03)` is 1/4-token
  attested). Gold (hallucinated) agrees: **HalluMix 12/12 (100%)**, the
  first perfect score, produced by the findings→verdict flow rather than
  the parallel structural verdict. FEVER 59/60 unchanged (0 demotions — no
  DocText → no flags → rule inert); ordering demo unchanged; bench seed
  20260829 byte-identical; unit tests 78/78 (10 new, each satisfiable only
  by the derivation rule: demote / attested-keep / derived-decline /
  refutes-keep / negated-keep). CSV carries a `demoted` column; the summary
  lists every demotion with its rule.
- Labels role check (flow contract): gold agreed with the demoted verdict —
  validation, not input. The rule's trigger is the label-free grounding
  finding; h009's label was consulted only AFTER the verdict changed.

### 4.9a Findings-first derivation v2 (Sep 20–21, 2026 — the §4.7 work item)

The v1 amendment above left the verdict on a PARALLEL track: `truth_verify.c`
computed SUPPORTS/REFUTES/UNKNOWN from raw KB matches, and the findings could
only amend it (rule 1). v2 inverts the direction: the verdict is DERIVED from
the audit's findings, and every verdict carries the BASIS that decided it —
including the honest statement that the claim-side detectors declined and the
verdict rests on the evidence geometry the runner measured.

**API — `TruthVerdictDerivation` + `truth_engine_derive_verdict_ex()`**
(`include/truth_engine.h`). Pass 1 (findings decide): a claim-side Falsehood
finding → REFUTES (`claim_falsehood`); a claim-side Contrary Facts finding →
REFUTES (`claim_contrary_facts` — unresolved coexistence is the canon's
signal); a claim-side Omitted Data finding → UNKNOWN (`no_record_decides`).
Pass 2 (detectors declined — the basis NAMES the geometry): a SUPPORTS
proposal resolves to `attestation_gap_support` (rule 1, OC-010 → UNKNOWN),
`attested_support` (corpus text present, tuple unflagged), `structural_support`
(grounding not judged: no corpus text) or `rule_derived_support` (no Prov row
for the exact tuple); a REFUTES proposal to `structural_refutes` (the caller's
reason is carried into `detail`); an UNKNOWN proposal to `structural_absent`.
The E2 semantic fallback runs AFTER the derivation and records its own basis
(`semantic_fallback`) — it can only fire on a derived UNKNOWN, and only for
positive claims (unchanged gating).

**Confidence-weighted Pass 1 — rule precedence (Target 7, 2026-12-31).**
Pass 1 checks every claim-side finding (`source == "the claim"`) that matches
any rule and lets the HIGHEST `confidence` decide. Rule precedence
Falsehood (`claim_falsehood`) > Contrary Facts (`claim_contrary_facts`) >
Omitted Data (`no_record_decides`) breaks exact ties only. Claim-side finding
confidences: Falsehood 0.9, Contrary Facts 0.9, Omitted Data 1.0. The earlier
first-match-by-rule-order behavior ignored `finding.confidence`, so a 0.9
Falsehood beat a 1.0 Omitted Data.

**Entity-name buffers (Target 7).** `TruthFinding` / `TruthClaim` fields `id`,
`args[4]`, `time`, `source` hold 64 chars; Layer 2 locals that hold entity
names, relation names, provenance ids, times and sources also hold 64 chars.
The claim participant copies claim args in full and prints a WARN when an arg
exceeds 63 chars (no silent truncation).

**Historical receipts (2026-12-31; 340/340 engine tests at that time).** Bench all 9 injection types
hit; sem_synonymy 0 failures. FEVER 23/60 unchanged, per-claim verdicts
identical. One new finding: claim 126963 now carries "Assumed Differences Not
Different" (E01 `rich_manhattan_socialite_who_falls_on_hard_times` vs E02
`rich_bostonian_socialite_who_falls_on_hard_times`) — the surfaces were
previously cut at 23 chars and fell below the 0.85 similarity boundary.
Verdict unchanged (REFUTES via `claim_falsehood`).

**Per-claim trace.** The results CSV gains a `basis` column (append-only
schema change); the summary reports (a) how many verdicts were decided by the
findings layer vs by evidence geometry with the detectors declining, and (b)
the basis distribution. `changed` keeps the `demoted` column's meaning (the
derived verdict differs from the structural proposal); for current claim
shapes only rule-1-style demotions can occur — the claim-side findings never
UPGRADE a verdict.

**Receipts (Sep 20–21, 2026).** HalluMix **12/12 with zero differing rows** vs
r35 (every pre-existing CSV column identical; `basis` appended). FEVER
**59/60** with per-claim verdicts identical — the only differences vs r35 are
the two negated claims (72654 `PopRankAsia`, 12691 `Founded`) whose evidence
asserts the POSITIVE tuple: the polarity fix makes their claim-side Falsehood
fire (Falsehood 16 → 18 findings; both claims' confidence tier MEDIUM → LOW
per the rubric). Bench seed 20260829 results CSV **byte-identical** (the bench
does not use the verdict path). Engine tests **275/275** (+40: 10 v2 scenes,
each basis + both polarity guards). The r36 receipts are kept as the
intermediate run in which the E2 fallback — ordered after the derivation
without a guard — flipped HalluMix h009 back to SUPPORTS (11/12); the guard
below is the fix.

**Fallback gating rule.** The E2 semantic fallback fires only on a derived
UNKNOWN that the findings layer did NOT decide (`basis !=
attestation_gap_support`), positive claims only. It is an analogical reading
of the evidence geometry — never an appeal against an attestation finding: a
rule-1 demotion says the tuple IS addressed and its support is circular
(OC-010), so re-supporting it by analogy would undo the judgment.

**Polarity fix (same session, OC-036).** `audit_claim_falsehood`'s
contradiction-witness probe was hard-wired to `want_neg=1`, so a NEGATED claim
(asserting ¬P) whose negation the evidence confirms would have been reported
as contradicted — inverted polarity, latent because no corpus exercised the
scene. The probe now asks for the OPPOSITE polarity of what the claim asserts
(positive claim → ¬P witness; negated claim → P witness); unit-tested both
ways.

### 4.10 Mention-similarity layer + Assumed Differences (E3.5 scope f slice 3, Sep 7, 2026)

The first similarity-family detector ships on a SHARED similarity service.

**Service — `mention_sim_dice` (include/truth_engine.h):** character-bigram
Dice coefficient over lowercased surfaces, presence sets (each bigram counted
once). This is the ONE similarity implementation the family shares —
`truth_verify.c`'s relation kernel now delegates here (the E2 fallback's
`rel_sim_dice` was its doppelgänger; deleted). Works on any mangled
identifier/surface; <2-char strings score 0.

**Detector — `audit_assumed_difference`, outpoint "Assumed Differences Not
Different" (#8, DS 1R/2-1):**
- Scans the KB's `MentionText` declarations (data's own content — no labels):
  every pair of DIFFERENT entity ids whose surfaces are identical or
  near-identical (Dice >= **0.85** — transcription/plural-only variants;
  short distinct words sit well below by construction: "man"/"map" = 0.5)
  fires, naming both ids + surfaces; confidence = the Dice score.
- Story (standing rule): an extraction that mints a per-surface entity id
  turns the same referent into two entities — "things treated as different
  when they are the same" (skills/01 #8). The finding FLAGS the pair
  (high-resolution classification); merging is downstream categorization.
- Honest declines: <2 mention surfaces in the KB; no `MentionText` rows at
  all (FEVER reports 0 until its extractor emits a text layer). Same-id
  multi-surfaces (aliases) are legal bookkeeping, not findings.
- Real-data receipt (Sep 7, 2026): exactly ONE finding — HalluMix **h003**
  `E08 ('flower') ~ E09 ('flowers')` (sim 0.91) in the same provenance record
  `HasColor(E08, E09)`. Gold=faithful validates the FINDING (the extraction
  did split one flower into flower+flowers); h003's verdict is unchanged
  (SUPPORTS). FEVER 59/60 unchanged; bench seed 20260829 byte-identical;
  unit tests **88/88** (10 new, each satisfiable only by the new branch).
- Known residual (KU, open): SEMANTIC synonymy (h006's person/man,
  tool/sledgehammer) is not a surface duplicate — 0 findings there by design;
  detecting it needs the learned equivalence layer (TlDB3 bilinear over
  labeled pairs; design doc §4.8 KU), the same dependency that blocks FEVER
  text emission. **RESOLVED Sep 8, 2026** — §4.12 ships a general
  SemSynonymy layer (contrastive loss on unit-sphere embeddings) trained on
  89 synonym + 151 non-synonym pairs; integrated into E2 v2 relation
  similarity as `max(bigram_dice, semantic_sim)`. h006 now fires with
  sim=0.9987 (was 0.4000 from Dice alone). Full synonym-coverage scale-up
  (WordNet) COMPLETE Sep 10, 2026 — see §4.12; PPDB remains a future-data
  option.

### 4.12 Semantic-Synonymy Layer (E2 v2, Sep 8, 2026)

**Problem:** the E2 relation-similarity kernel (§4.10) uses bigram-Dice —
surface character overlap. It cannot see semantic synonymy (e.g. `Holding`
≈ `Using`, person/man vs tool/sledgehammer). The design doc §4.8 KU
explicitly called this out as the dependency that blocks both the semantic
equivalence detector and FEVER text emission.

**Solution:** a general learned semantic-synonymy layer, `SemSynonymy`
(`include/sem_synonymy.h`, `src/sem_synonymy.c`) — a standalone service that
trains term embeddings from labeled synonym pairs via contrastive loss
(pull synonyms together, push non-synonyms past a margin) with projected
gradient descent on the unit sphere. Similarity = cosine of trained embeddings.

- **General by construction:** training data is a TSV dataset
  (`evals/truth/sem_synonymy_data.tsv`: 146 positive + 179 negative pairs, 202 terms),
  not hardcoded pairs. Adding synonyms = appending rows. The examples
  (person/man, tool/sledgehammer, Holding/Using) are training instances,
  not the whole set.
- **No label leakage:** training uses only term pairs and their synonym
  labels — nothing from benchmark gold verdicts. The layer provides a
  general semantic signal; its threshold (`tsyn`) is set independently.
- **Integration (E2 v2):** in `sem_fallback()` (truth_verify.c:349),
  relation similarity is `max(bigram_dice, semantic_sim)` — bigram-Dice
  still catches surface overlap (EstablishedIn/EstablishedOn), while the
  semantic layer catches true semantic equivalence (Holding/Using).
- **Model lifecycle:** trained at startup from the TSV (500 epochs, D=128,
  lr=0.10, margin=0.20, seed=20260908). Persisted via `sem_synonymy_save`
  / `sem_synonymy_load` (binary format with index-keyed term table).
- **Layer rule compliance:** `sem_synonymy.h` includes only C stdlib;
  no dependency on tl_lang.h, tensor_logic.h, truth_engine.h, or any
  project-specific header. Truth_verify.c (Layer 2) may include it freely.

**FEVER-mined pairs (Sep 8, 2026, same day):** `tools/truth_fever_mine_pairs.py`
mines paraphrase candidates from the extraction's own provenance — LABEL-FREE
(never reads `gold`/`label`). Two miners: (A) co-extraction — within one
claim the QUERY predicate and EVIDENCE predicates are two namings of the same
state of affairs; (B) connective-phrase words — anchor the camel-split args
in the claim text; the text between them is the predicate's natural surface
(e.g. StudentCount ↔ "student number totaled"). Curation (recorded in the
miner's docstring; pairs live in `gen_sem_synonymy_data.py`, the corpus of
record): +7 accepted word positives (`aired~ran`, `count~number`, `count~totaled`,
`birth~born`, `spoken~speakers`, `compete~competes`, `release~released`;
`is~are` still only a miner-listed candidate, not ingested),
+1 whole-name positive (`StudiedAtSchool~StudiedAt`), +5 negatives that the
extraction itself proves non-equivalent (the composition pairs it decomposes
into separate records: `AllMaleCast~CastMember`, `NarratedComputerGame~Narrated`,
`AmericanMusician~American`, `AmericanMusician~Rapper`; plus
`FilmActor~WonOscarFor`). **Rejected heuristic (recorded):** "two predicates
share a connective phrase" across claims — Occupation/"was an",
Profession/"is a", IsA/"are a" share copulas, and the same evidence would
justify the FALSE pair Occupation~IsA. Copulas are not paraphrase evidence.
Receipt: all mined positives train to 0.996-0.999, mined negatives to ~0.20
(9 new checks in `src/sem_synonymy_test.c`); FEVER 59/60 + HalluMix 12/12
unchanged with identical flip receipts (h006 sim=0.9987, 43042 sim=0.9978);
bench seed 20260829 byte-identical; 113/113.

**Real-data receipt (Sep 8, 2026):** HalluMix **h006** (`Holding` vs `Using`)
now fires via the semantic layer with sim=0.9987 (was 0.4000 from bigram-
Dice alone — the FN that motivated the KU3 threshold analysis). FEVER **59/60**
unchanged (the 43042 flip now confirmed by sim=0.9978); HalluMix **12/12**
unchanged (h006 was already correct, just more confident). Unit tests
**113/113** (100 original + 13 new SemSynonymy tests: train, vocab, synonyms
high, non-synonyms low, edge cases, save/load round-trip).

**Attestation hook SHIPPED (Sep 8–9, 2026):** the grounding detector (#13)
consults the semantic layer for token attestation via the `truth_tok_sim`
callback (`truth_engine_set_tok_sim` — Layer 2 stays standalone: the signal
is passed IN, truth_engine.h never includes sem_synonymy.h; with no
callback registered the grounding check falls back to pure bigram-Dice).
`truth_verify.c` registers the wrapper at train time; the hook is what
rescued the two Sep 8 FEVER demotions (22195, 20694) after the
WordNet/PPDB scale-up. Naive word-level compositionality inside the
service was analyzed and
REJECTED for now: averaging camel-split word sims makes the composition
pairs fire (NarratedComputerGame~Narrated = 0.33 > tsyn 0.30) — the mined
negatives are the data-side guard; a compositional kernel would need its
own decision rule. **WordNet/PPDB scale-up COMPLETE (Sep 10, 2026)** — see
below. PPDB ingestion (different paraphrase granularity) remains a future-data
option. Evidence-sentence alignment
SHIPPED (miner B2 in `tools/truth_fever_mine_pairs.py`, Sep 9, 2026):
anchors each 2-arg evidence record in its source-page sentences via the
SAME `_sentence_pool` page matching the emitter uses (one implementation,
no drift); honest LOW yield (9 anchored records — evidence spans are
appositive-dominated: dates, wiki markup, proper nouns) → +1 pair
`count~stood` (100038 "student body stood at", the evidence-side sibling
of count~totaled, quoting the DocText the attestation reads) + 3
in-class negatives; the claim-text miner B remains the high-signal
variant (curation record in the miner docstring).

**WordNet/PPDB scale-up COMPLETE (Sep 10, 2026):** the generator now MERGES
a machine-extracted WordNet scale-up file (`evals/truth/_wordnet_scaleup.tsv`,
generated by `tools/_scale_up.py`) into the curated+FEVER-mined corpus. The
merged TSV is **4199 positive + 101692 negative rows** (1865 terms, ~10× the
original 265-term vocabulary). Extraction: within-synset lemma pairs from NLTK
WordNet 3.0 (single-word, lowercase, alphabetic, length 3-20, synsets of size
2-5), antonym/substring-trap filtered, scored by lemma frequency. Negative
generation: three seeded phases (per-class random, coverage pass guaranteeing
≥2 negatives/term, dense sphere-balancing random negatives to tile the
hypersphere). The scale-up exposed and fixed two geometry pathologies:

1. **Hub collapse (fixed):** terms with zero negative pairs never separate in
   the contrastive geometry — they become "hubs" whose direction drifts
   arbitrarily, falsely attesting anything (observed: cast~born=0.76 flipped
   FEVER Added-Inapplicable-Data findings 5→3; flower~trail=0.69, train~driving=0.67
   flipped HalluMix findings 6→4). Fixed by the coverage pass (≥2 negatives/term)
   + sphere-balancing block (48000 random negatives, ~27/term), which collapsed
   the unseen-pair distribution from mean cos 0.32 (12.8% ≥ 0.50) to mean cos
   0.086 (1.8% ≥ 0.50). True synonym pairs stay strong (person~man=0.94).

2. **Attestation integrity:** with dense negatives, false attestations are
   suppressed (cast~born=0.08, flower~trail=0.08) while true synonyms remain
   above threshold. Model separation 1.0304 (synonym avg 0.9662, non-synonym
   avg -0.0642).

**Receipt (all gates green, Sep 10, 2026):** sem test 0 failures; engine test
**126/126**; FEVER **59/60** (Added-Inapplicable-Data **5/4** — restored to
pre-change); HalluMix **12/12** (Added-Inapplicable-Data **6/4** — restored to
pre-change; h006 sim=0.9983, h009 demotion intact); tl_lang_test 0 failures; bench
seed 20260829 byte-identical. **Honest note:** the scale-up's value is general
term-equivalence coverage (1865 terms), not benchmark scores — those were
already correct and are unchanged. PPDB ingestion remains a future-data option
(paraphrase pairs at a different granularity than WordNet synsets).

### 4.11 Honest-decline detectors — #6/#7/#9 (E3.5 scope f slice 4, Sep 8, 2026)

Three more outpoint detectors ship as **honest-decline** implementations: they
check the data's own content for their signal and return 0 findings when the
KB lacks the prerequisite structures. On current benchmarks they fire 0 times —
the design doc entry names the extraction convention that would make them fire.

**`audit_assumed_identities` — "Assumed Identities Not Identical" (#6, DS 1R/2-2):**
- Prerequisite: `SameAs(a, b)` declarations (the identity-equivalence convention).
- Detection: for each `SameAs` pair, count domain-relation arg0 occurrences of
  each id across all non-convention relations; if BOTH appear as arg0, the same
  entity has been minted twice — fire naming both ids + occurrence counts.
- Honest decline: no `SameAs` facts in the KB (current FEVER/HalluMix/bench
  extractors don't emit identity-equivalence conventions).
- Path to detectability: extraction emits `SameAs(e1, e2)` when the source text
  equates two mentions ("the doctor... she... the physician").

**`audit_assumed_similarities` — "Assumed Similarities Not Similar" (#7, DS 1R/2-3):**
- Prerequisites: `EntityClass(e, class)` declarations AND `SchemaArg1(rel, class)`
  class constraints.
- Detection: for each `SchemaArg1(rel, class)` constraint, find all facts of
  relation `rel` whose arg0 entity has a DIFFERENT class — fire naming the
  entity, its class, and the required class.
- Honest decline: no `EntityClass` or `SchemaArg1` declarations (current
  extractors don't emit class membership or class constraints).
- Path to detectability: extraction emits `EntityClass`/`SchemaArg1` when the
  source text constrains relation arguments by entity type.

**`audit_wrong_target` — "Wrong Target" (#9, DS 15) — judging logic Sep 18, 2026:**
- Canonical (skills/01 #9, DS 15): "An incorrect selection of an objective to
  attempt or attack. Mistaken identity, mistaken purposes or goals." Contains
  the element of injustice (the window breaks; mother spanks Josie Ann; but
  Oscar threw the ball).
- Convention: `Target(rel, entity)` — for each declared relation, the entity its
  records are DIRECTED AT (the objective). Several declarations for one relation
  are that relation's objective SET.
- Story (what is measured, and why the signal means that): a judged record whose
  subject entity (its arg0 — the entity the assertion is predicated of) is not
  one of the declared objectives has its act or property laid at the wrong door:
  the assertion is directed at an entity the objective does not name, which is
  exactly the mistake #9 names — and the injustice follows, since the wrong
  party takes the consequence.
- Judged cover: every Prov-backed record whose relation carries a declaration
  and whose subject is an entity id (E), plus any subject a declaration names
  natively (e.g. a declared `T` time id). Records of UNDECLARED relations, and
  non-entity subjects no declaration names, are NOT judged (no scope mark).
- Honest decline: with no well-formed `Target(rel, entity)` in the KB (a 1-arg
  `Target(rel)` row is malformed and skipped) the detector returns 0 findings
  AND emits 0 marks, so "Correct Target" is reported not-judged, never present.
- Scope limit (honest): the convention is per relation, so a multi-objective
  relation must declare its full objective set — a partial declaration produces
  findings that are declaration gaps, not detector errors. The 3-arg
  `Attribution(source, target, relation)` form from the earlier sketch is NOT
  accepted (the source dimension is not needed to judge directedness, and an
  un-exercised branch would break the every-branch-testable rule, OC-007).
- Path to real-data firing: extraction emits `Target(rel, entity)` for
  goal-directed relations (an order, an investigation, a blame/punishment) when
  the source text names the intended objective.
- Receipt (Sep 18, 2026): engine tests **202/202** (20 new #9 checks — decline /
  malformed-only decline / fire + satisfied / undeclared-relation no-mark /
  non-entity-subject no-mark / declared non-entity objective / objective set);
  bench label CSV **byte-identical** and FEVER + HalluMix CSVs and summaries
  **byte-identical** (no corpus declares `Target`, so real-data firing stays 0 —
  honest, not a defect).

**Receipt (Sep 8, 2026):** FEVER 59/60 + HalluMix 12/12 unchanged (0 findings
from #6/#7/#9 — honest decline on current KBs); bench seed 20260829
byte-identical; unit tests **100/100** (12 new, each satisfiable only by its
new branch: fire / decline / no-prerequisite for each of #6/#7/#9).

### 4.13 Altered Importance (#5) — prominence vs actual significance (E3.5 scope g, Sep 9, 2026)

**Canonical (skills/01 #5):** "an importance shifted from its actual relative
importance, up or down. A number of things of different importances assigned a
monotone of importance." The E3.5 audit §6 sketch adds the reference: "weighted
above/below its **corpus-typical importance**; monotone weighting of unlike
things; structural proxies (evidence position/coverage)."

**Correction of the standing record (Skill 19 re-derivation, Sep 9, 2026):**
the program record + handoff_20260908 claimed "(g)'s remaining blocker =
source-standing convention extraction (OC-008)". OC-008 is the **Contrary
Facts vs Falsehood attribution-gate case** — it has nothing to do with source
standing. The actual reference for Altered Importance per the audit sketch is
the corpus-typical prominence baseline, which is producible from the
repetition and coverage machinery that already shipped. **(g) was not blocked.**
The OC-008 citation is itself a record-level outpoint (a case cited for a claim
the case does not support — #10 Wrong Source flavor); corrected here and in the
program record.

**Convention:** `Importance(rel, L)` — an upstream-declared significance level
for a relation (L1 highest, L5 lowest), the same family as `SourceRank`/
`RelReq` (src=0 declarations; reserved in `tools/truth_ingest.py`; excluded
from the E2 fallback's domain-evidence pool in `truth_verify.c`). Declared by
the corpus owner / a future E5 track-record source; the bench injector declares
it. Without the declaration the detector still works — its reference is
corpus-typical.

**Detector — `audit_altered_importance`, outpoint "Altered Importance" (#5),**
two measured prominence channels, three firing paths, all label-free:

- **Channel R (repetition)** — the number of provenance rows citing the EXACT
  same `(rel, arg1, arg2)` tuple FROM THE SAME SOURCE. A source repeating its
  own assertion is the report giving the datum prominence. Cross-source
  repetition is CORROBORATION (a Desirable-quality signal), never prominence.
- **Channel C (coverage)** — how much of the corpus's own text (`DocText`)
  attests the datum's content tokens — the SAME token machinery as grounding
  (#13, §4.8), used RELATIVELY (vs the datum's siblings) instead of against an
  absolute threshold.
- **Path U — up-shift (hype):** `p(t) >= 3 AND p(t) >= 3 * T(rel)`, where
  `T(rel)` = the relation's median same-source repetition (>= 1). The report
  repeats this datum far more than it gives its siblings. Confidence rises
  with the ratio (0.6 floor per canon: Medium — weighting is subjective).
- **Path D — down-shift (buried):** DocText present AND (declared
  `Importance(rel, L<=L2)` OR >= 2 covered siblings) AND
  `coverage(t) < 0.5 AND coverage(t) <= 0.5 * cov_typ AND cov_typ >= 0.5`.
  A significant datum gets terse/no text while the report covers its siblings.
  The sibling gates are the attribution gate that SEPARATES this from grounding
  (#13 = absolute absence; Path D = relative under-representation; if the
  report covers NOTHING, #13 fires and Path D declines).
- **Path M — monotone flattening:** declared `Importance` on >= 2 relations
  with level span >= 2 whose median same-source repetition is indistinguishable
  (`|dT| <= 1`) and >= 3 within the pair — the report gives different
  importances equal weight. Fires ONE finding naming the flattened pair.

**Honest declines:** no source-attributed asserted facts (rows without
`ProvSrc` are conventions, excluded); no DocText (Path D); no baseline
(single-tuple relation; no declared Importance AND no covered siblings for
Path D); uniform prominence. Missing prerequisites are a corpus gap, not a
signal (standing rule) — each finding names the datum + the numbers measured;
the `Importance(rel, L)` convention is the datum that would make more corpora
detectable.

**Bench:** new `INJ_ALTERED_IMPORTANCE` (4.x): the injector declares
`Importance(ParentAt, L1)`, `Importance(KnowsAt, L2)`, `Importance(LikesAt, L4)`
and repeats one LikesAt tuple 3 additional times BY THE SAME SOURCE (S1) —
the canonical DS #5 up-shift scene. Receipt (Sep 9, 2026): bench seed 20260829
— clean corpus unchanged (0 findings), every pre-existing per-type row
byte-identical to the 20260909_171755 baseline, new row
`altered_importance 1 1 0 1.000 1.000`, 0 cross-type findings. Paths D/M are
unit-tested only (the bench corpus has no DocText by design).

**Unit tests (Sep 9, 2026):** **126/126** (115 + 11 new, each satisfiable ONLY
by the new branch — OC-007 discipline): Path U fires with claim content /
proportionate repetition silent; Path D declared-major fires / sibling-variance
fires / no-DocText declines / no-covered-siblings declines; Path M flattening
fires / narrow-span declines / no-repetition declines.

**Real-data receipt (Sep 9, 2026):** FEVER **59/60** + HalluMix **12/12**,
both summaries byte-identical to their pre-change receipts, **0 Altered
Importance findings** — honest decline verified on h006: all 4 domain facts
single-mention (Path U: uniform repetition) with DocText coverage >= 0.67 each
(Path D: nothing buried). The extraction conventions that would make it fire on
real data: (a) emit what already exists — repeated same-source extractions of
one tuple (Path U needs no new extraction); (b) declare `Importance(rel, L)`
and/or emit document position so a "buries the main finding" scene becomes
separable (Path D).

### 4.14 E5: source track records + calibrated confidence (P4 slice 1, Sep 15, 2026)

**Layer:** report layer in `src/truth_verify.c` (no engine change; no new
detector). Both computations are **label-free** — they read the KB's own
provenance and the audit's own findings; gold labels appear only in the
calibration table as EVALUATION data.

**Track records (Skill 10).** Every `ProvSrc`-attributed prov row is an
assertion by that source. A finding whose `location` leads with that prov id
(`"P0001 ..."`) is flagged against the source; mention-family findings (entity
ids) and claim-side findings (`"claim ..."`) stay unattributed. Track key is
`(claim, source)` — sources are per-claim KB ids. The summary reports a corpus
rollup (sources, attributed assertions, flagged rate, sources with ≥1 flagged
assertion) and the flagged rows with their outpoint types. Receipts (Sep 15):
FEVER 43 sources, 5/67 assertions flagged (all Added Inapplicable Data);
HalluMix 28 sources, 6/45 flagged.

**Calibrated confidence (Skill 12).** One tier per verdict:
- **LOW** — UNKNOWN verdict, a rule-1 demotion, or an evidence-integrity
  outpoint (Falsehood, Contrary Facts, Omitted Data, Added Inapplicable Data,
  Wrong Source, Incorrectly Included Datum, Altered Sequence, Added Time):
  the verdict rests on flagged data.
- **MEDIUM** — minor findings (mention/importance/time-gap families), a
  semantic-fallback flip, or a clean structural verdict with a metadata gap
  (untimed or single-source corroboration).
- **HIGH** — clean structural verdict, zero findings, ≥2 distinct sources,
  provenance dating present.

The rubric is printed in every summary; the CSV carries a `confidence`
column. **Calibration validation:** the tier × gold table shows accuracy per
tier — Sep 15 receipts: FEVER HIGH 1/1 · MEDIUM 21/22 (the wrong verdict,
212317, is the MEDIUM error and was already tracked as gold-error OC-013) ·
LOW 37/37; HalluMix MEDIUM 4/4 · LOW 8/8 with all 6 hallucinated claims in
LOW. No HIGH-tier errors on either corpus.

**Re-derived (Sep 16, 2026, Skill 19):** rebuilt from the current sources
(`truth_engine.h` had been doc-comment-touched after the P4 binary was built) →
the fresh FEVER/HalluMix receipts are **byte-identical** to the P4 receipts
(`verify_*_20260916_p4b.*` vs `verify_*_20260915_p4.*`), and the r19→p4b
comparison shows **0 differing pre-existing-column rows** with `confidence` the
only added column.

**Convention-emission survey (the P4 gate re-derived).** The only
content-derivable standing convention (proximity: participant page = L1,
witness = L3; RelReq = best level over the relation's attestation population)
produces **0 violations on FEVER (0/60) and HalluMix (0/12)** — the single raw
hit (FEVER 212317, `FormerChildActress` asserted by the twins' JOINT page) is
a matcher artifact, not a violation. The extractions carry no
standing/Importance/Target/SameAs/ExpectedWindow/ORDERING metadata
(claim keys: id/gold/query/evidence/rules; evidence keys:
relation/args/source; zero convention mentions in rules). Wrong Source on
real data is therefore **not yet producible from these corpora's own
content**; the path is extraction-metadata fields (Layer-3 upgrade) or
corpora whose content carries those structures. Per the honest-decline
contract nothing was emitted and no detector was tuned to force firing.

### 4.15 Pluspoint layer: the dual-of-decline (P5, Sep 17, 2026)

**Purpose.** The program's outpoint layer answers "what is wrong with this data".
The pluspoint layer answers the paired positive question ("the time IS noted",
"the source IS correct", "the sequence IS consistent") over the SAME evidence —
so the engine reports the good state as a measured quantity, not as an
unexamined silence.

**Contract.**

- A pluspoint is **not a separate rule**: it is the same detector, judged the
  other way — its prerequisite structures PRESENT and the violation ABSENT on
  that datum. The 14 pluspoints pair 1:1 with the 14 outpoints (skills/02;
  `docs/TruthEngine_Outpoint_Pluspoint_Nuance.md`); **#11 Contrary Facts shares
  "Data Proven Factual" with #4** (the canon pairs it so: "see outpoint 4").
- **Mechanism — scope marks, not probe functions.** Each detector emits a mark
  at the point of its OWN decision, through an ambient sink
  (`truth_engine_set_scope_mark`, mirroring `truth_engine_set_tok_sim`, default
  NULL → pre-P5 callers behave exactly as before): `satisfied=1` for a datum it
  judged and did not flag, `satisfied=0` for one it flagged. This was chosen
  over 14 companion "prerequisite probe" functions because a probe re-derives
  gate logic that can drift from the detector it mirrors (the OC-002 class:
  an audit that certifies the system must itself be audited).
- **The decline contract extends to pluspoints.** A datum outside the
  detector's prerequisite cover is **never marked**. "Not judged" is therefore
  **not** a pluspoint, and the absence of findings is **never** evidence of a
  pluspoint (skill 20's frame-dependence caution). Reporting always prints the
  not-judged pluspoints by name.
- **Row semantics.** `judged` = marks emitted; `satisfied` / `violated` split;
  a pluspoint is **PRESENT** only when `judged >= 1 AND violated == 0` (per
  claim and corpus-level). A violation is **decisive per datum**
  (`truth_scope_is_satisfied`): a datum judged into one shared pluspoint by two
  detectors counts as absent if either flagged it.
- **Gate invariant (unit-tested):** an outpoint finding on a datum ⇒ that
  datum's corresponding pluspoint absent. Marks are emitted next to the
  `add_finding` call that produced the finding, so the two cannot disagree.
- **Capacity honesty:** the caller-owned log counts marks beyond its cap in a
  `dropped` field rather than losing them — a truncated log would understate
  violations and inflate a pluspoint. Receipts assert `dropped: 0`. The cap is
  **2048** (raised from 512 on Sep 19, 2026, B2): a detector's judged cover is
  corpus-sized and #8's is quadratic in mentions, so the cap has to hold the
  largest single-corpus judgment set, not the record count. Raising it is safe
  only because the over-cap marks stay COUNTED — `dropped` is what keeps a
  larger cap from becoming a silent promise.

**Detector → pluspoint map (what is judged, and what a mark means).**

| # | Pluspoint | Emitted by | Satisfied marks when | Notes |
|---|---|---|---|---|
| 1 | Related Facts Known | `audit_omitted_data` | relation has an arg2 expectation (declared `SchemaArg2` or intra-corpus majority) and the record carries it | no expectation ⇒ decline ⇒ **no mark** |
| 2 | Events in Correct Sequence | `audit_altered_sequence` (2 passes) | pass 1: the chain edge's times are ordered (datum = the T1>T2 pair); pass 2: ingested `Before(a,b)` agrees with the dating (datum = the rule) | every pair unordered ⇒ no mark; violations mark the offending Prov row / the rule |
| 3 | Time Noted | `audit_dropped_time` | same expectation rule as #1, on `SchemaTime` | |
| 4 | Data Proven Factual | #13 grounding (satisfied side) + #4 / #11 / claim-side (violated side) | assertion content is attested by the corpus text | see #13; **emission B3 (Sep 19, 2026):** one `DocText` atom per assertion (relation words + arg surfaces) judges the clean corpus — 118/118 satisfied |
| 5 | Correct Relative Importance | `audit_altered_importance` U/D paths | U: prominent but within the relation's norm; D: coverage real or comparable to siblings | M (flattening) emits violated marks only; its gate IS the violation precondition |
| 6 | Identities Are Identical | `audit_assumed_identities` | `SameAs(a,b)` declared and neither id is used as a distinct subject | per-pair datum. **not emittable on the bench corpus (OC-034, Sep 19, 2026):** its 32 entities are genuinely distinct — a declared identity would be false and would fire #6 on the clean corpus |
| 7 | Similarities Are Similar | `audit_assumed_similarities` | `EntityClass` + `SchemaArg1` present and the entity's class matches the slot's | **emission shipped Sep 18, 2026** (B1): the bench emitter declares 32 `EntityClass(e, Person)` rows + `SchemaArg1(rel, Person)` for all three relations, so the detector judges on the clean corpus — 79/79 satisfied, pluspoint present; marks 385 → 464. Real-data path: extraction emits both conventions |
| 8 | Differences Are Different | `audit_assumed_difference` | the two mentions' surfaces genuinely differ (Dice < 0.85) | per-pair datum; **emission shipped Sep 19, 2026** (B2): the bench emitter declares 32 distinct `MentionText(e, surface)` rows, so #8 judges the clean corpus — 496/496 satisfied. The cover is PAIRWISE (n mentions ⇒ C(n,2) marks), which is what forced the mark-log capacity raise below |
| 9 | Correct Target | `audit_wrong_target` | the judged record's subject entity is one of the declared `Target(rel, entity)` objectives | no well-formed declaration ⇒ decline ⇒ no mark. **Judging logic shipped Sep 18, 2026** (before that: no judging logic at all, so the pluspoint was not producible); **emission B4 (Sep 19, 2026):** the bench declares the subject-directed objective set (63 `Target` rows) → Correct Target 79/79/0 judged on the clean corpus |
| 10 | Correct Source | `audit_wrong_source` | both standing conventions exist and the source's level is within `RelReq` | malformed conventions ⇒ decline ⇒ no mark |
| 11 | Data Proven Factual | `audit_contrary_facts` (violated only) | — | two live statements conflict ⇒ the datum is not proven factual |
| 12 | Expected Time Period | `audit_added_time` | a feasible window exists (declared `ExpectedWindow` or ≥3 corpus spans) and the span is inside it | negative span fires with no window; **emission B5 (Sep 19, 2026):** the bench declares `ExpectedWindow(ParentAt, W1, W2)` = [1,2] + a dynamic 1-step `ProvEnd` per ParentAt record (derived from the record's own start, so #2 ordering and #12 duration stay cleanly separated) → Expected Time Period 31/31/0 judged on the clean corpus; **path 2 durations (Oct 8, 2026):** first REAL-corpus judgments — TIME **207/207/0** and extclaim **72/72/0** (69/24 claim rows × 3 windowed spans), both pluspoints present (TIME 9→10 of 14, extclaim 7→8 of 14); #12 fires **0** — honest (no infeasible span exists in the source) |
| 13 | Applicable Data + Data Proven Factual | `audit_ungrounded_assertion` | assertion content IS attested (≥ `GROUND_THRESH` token coverage) | no `DocText` ⇒ decline ⇒ no marks; **emission B3 (Sep 19, 2026):** the bench declares 118 DocText atoms → Applicable Data 118/118 + Data Proven Factual 118/118 satisfied (marks 960 → 1196, 9 of 14); 41–43 unique doc tokens per scene vs `GROUND_TOK_CAP` 128 |
| 14 | Data in Same Classification | `audit_incorrectly_included_datum` | the record's Arg2/Time slot carries a class requirement (`SlotClass`) that resolves for both the slot and the id — §4.18: judged once per record with at least one judged slot, silent when a judged slot holds a foreign-class id; **declarations (Oct 12, 2026):** the bench/demo declare `SlotClass(Arg2/Time)` → clean corpus 79/79/0, demo 8/8/0; an undeclared slot or untyped id declines (no mark) | |
| — | Adequate Data (claim-side) | `audit_claim_omitted_data` | the evidence addresses the claim's tuple, or a claim-side Contrary/Falsehood already fired | the constructive dual of NEI |
| — | Data Proven Factual (claim-side) | claim-side #11 / #4 (violated only) | — | datum = the claim id |

**Numbering axes (recorded at the B4/B5 closeout, Sep 19, 2026).** The `#` in
this table and in session records is the canonical outpoint number (`skills/02`):
`#9` Correct Target, `#12` Expected Time Period. The bench summary's `n` column
prints the pluspoint registry index (`TruthPluspointId + 1`,
`include/truth_engine.h`) — a different axis that coincides only for
`#1`/`#12`/`#13`/`#14` (the summary's 9 is Differences Are Different, while
`#9` Correct Target prints as 10). Match a cited `#N` against the axis, not
just the number (OC-035).

**Receipts and result (Sep 17, 2026).**

- **Tests:** `bin_truth_engine_test.exe` **182/182** (was 148; +34 P5 checks:
  machinery incl. over-cap accounting, the decline-emits-no-mark contract, the
  fire⇒absent / clean⇒satisfied gate invariant on the detecting path, and the
  claim-side Adequate Data path fire+decline+no-bearing).
  Receipt `archive/scratch_20260916/_gate_engine_r25_p5tests.txt`.
- **Bench clean corpus** (seed 20260829, 118 assertions,
  `evals/truth/truth_bench_summary_20260917_115759.txt`): **385 marks, 385
  satisfied, 0 violated, density 1.0000, 5 of 14 pluspoints present**; 9 not
  judged (Adequate Data, Data Proven Factual, Correct Relative Importance,
  Identities Are Identical, Similarities Are Similar, Differences Are Different,
  Correct Target, Expected Time Period, Applicable Data). The label CSV is
  **byte-identical** (`fc /b`) to the P3/P4 receipt — every injector row and the
  clean corpus's 0 findings are unchanged.
- **FEVER** (`verify_summary_20260917_p5.txt`): 363 marks, 304 satisfied, 59
  violated, mean per-claim density 0.7546, **3 of 14 present** (Related Facts
  Known, Time Noted, Differences Are Different). **HalluMix**
  (`verify_summary_20260917_p5.txt`): 292 marks, 273 satisfied, 19 violated,
  density 0.8908, **1 of 14 present**. Both: **0 differing CSV rows** vs the
  p4b receipts and 0 stale summary lines — verdicts, tiers and the pre-existing
  summary sections are untouched (`archive/scratch_20260916/_cmp_p5.py`).
- **Internal consistency — the layer's numbers are recomputable from the
  findings** (this is the real validation): FEVER "Data Proven Factual"
  violated = **33** = 16 Falsehood + 12 Contrary Facts + 5 Added Inapplicable
  findings exactly; "Adequate Data" violated = **21** = the 21 Omitted Data
  findings on NEI claims; "Applicable Data" violated = **5** = the AID findings;
  "Time Noted" judged = **21** = the 21 ProvTime rows. Nothing was tuned to make
  these agree.
- **Density feeds confidence as MEASURED CONTEXT, not as a re-tuning:** FEVER
  density by existing tier = HIGH 1.0000 (n=1), MEDIUM 1.0000 (n=22), LOW
  0.6021 (n=37) — the signal separates the LOW tier, which is exactly the
  hypothesis a future calibration pass would test. P5 therefore reports the
  table and leaves the tiers/verdicts identical to P4 (measure before tuning;
  the P4 tier receipts stay byte-comparable).
- **P5 gate — reported honestly, not met:** the gate was "clean corpus = 14/14
  pluspoints". Measured: **5/14**, for two documented reasons: (a) 9 pluspoints
  are not judged on the synthetic clean corpus because its content does not
  declare their prerequisite structures (Importance, EntityClass/SchemaArg1,
  SameAs, Target/Attribution, ExpectedWindow, DocText) — the same emission
  backlog the outpoint rows carry; (b) **#9 Correct Target has no judging logic
  at all** (the detector declines even with `Target` declarations), so its
  pluspoint is not yet producible **[reason (b) CLOSED Sep 18, 2026 — see the
  update bullet below]**. No detector was tuned, no prerequisite was
  fabricated, and no unjudged pluspoint was counted as present.
- **Sep 18, 2026 — #9 Correct Target became producible (reason (b) closed).**
  `audit_wrong_target` now has judging logic (§4.11): `Target(rel, entity)`
  declares each relation's objective; a judged record whose subject entity is
  not among the declared objectives fires "Wrong Target" and marks "Correct
  Target" violated on that datum, while an on-objective record marks it
  satisfied. Reason (a) stands: the clean corpus declares no `Target`, so #9's
  pluspoint is still *not judged* there — the honest state, not a defect.
  Gates re-derived Sep 18: engine **202/202** (20 new #9 checks), bench label
  CSV **byte-identical**, FEVER/HalluMix CSVs and summaries **byte-identical**.
- **Sep 18, 2026 — the emission backlog begins: #7 Similarities Are Similar
  became producible (B1, first of the 8 declines).** The bench emitter
  (`src/truth_bench.c`) now declares what #7 needs: 32 `EntityClass(e, Person)`
  rows (E00–E31) + `SchemaArg1(rel, Person)` for `ParentAt`/`KnowsAt`/`LikesAt`.
  `audit_assumed_similarities` unchanged (its P5 marks were already shipped);
  with the prerequisites present it judges all asserted person-slot records and
  the clean corpus reports **79 judged / 79 satisfied / 0 violated, pluspoint
  present — 6 of 14**, marks 385 → 464. Every receipt re-derived fresh (Skill
  19): engine tests **208/208** (6 new #7 mark tests incl. the fire⇒absent gate
  invariant and decline⇒no-marks), bench label CSV **row-identical** to both the
  r30 and the P3 receipts (no injection drift), FEVER/HalluMix summaries
  **byte-identical** to the r26 receipts (`fc /b`). The other 7 declines stand
  (SameAs, Importance, Target, SourceRank/RelReq beyond #10's semantics gap,
  ExpectedWindow, DocText — some need new scenes, not more declarations on the
  clean scene). Path for the remaining backlog: more convention declarations on
  the clean scene where the scene's own semantics support them (e.g. SameAs)
  or dedicated scenes (e.g. ExpectedWindow already has one — `added_time` —
  and #12 fires there 3/3).
- **Sep 19, 2026 — B2: the mark-log cap had become the binding constraint, and
  the first pairwise emission closed it.** Fresh re-derivation (Skill 19) showed
  the emission backlog was not only content-gated: `TRUTH_SCOPE_MARKS_CAP` was
  512 while the bench clean corpus already emitted 464 marks, so every remaining
  emission slice (Target +79, DocText +118, MentionText +496, ExpectedWindow
  +10) either exceeded the cap or left no headroom — a mechanism limit recorded
  nowhere in the plan, which had described the backlog purely as missing corpus
  conventions. Fix: cap 512 → **2048** (`include/truth_engine.h`), the `dropped`
  counter unchanged, so a corpus beyond the cap is still reported as truncated
  rather than as a pluspoint. Emission: the bench emitter now declares
  `MentionText(e, surface)` for its 32 entities (distinct surfaces,
  extraction-style bookkeeping with NO Prov rows), so #8 judges the clean corpus
  pairwise. Result: **960 marks / 960 satisfied / 0 violated / density 1.0000 /
  dropped 0 / 7 of 14 pluspoints present** (was 464 / 6 of 14), with
  "Differences Are Different" at 496/496/0. No detector was tuned and no datum
  was counted as a pluspoint without being judged.
- **Receipts (Sep 19, 2026):** engine tests **221/221** (was 208; +13 checks on
  #8's pair path — decline ⇒ no marks, C(3,2) ⇒ 3 satisfied, duplicate pair ⇒
  violated + finding with the gate invariant, pluspoint absent); bench seed
  20260829 label CSV **byte-identical** to BOTH the r32 and the P3 receipts
  (`fc /b`), clean corpus 0 findings, sanity gates intact; FEVER **59/60** and
  HalluMix **12/12** with per-claim CSVs AND summaries **byte-identical** to the
  r32 receipts (`fc /b`) — the cap raise changed no count on either corpus (363
  and 292 marks, both `dropped: 0`).
- **Sep 19, 2026 — B3 (same day, later session): the corpus-text layer closed
  the grounding declines.** `src/truth_bench.c`'s emitter now declares one
  `DocText(D<i>, <mangled>)` atom per assertion — the shape an extraction
  pipeline emits for the report text (`tools/truth_ingest.py` doc_texts):
  relation words + the mention surfaces of args that have one. Args without a
  surface contribute nothing to grounding content either, so the src=0
  convention rows (`SourceRank` / `RelReq` / `Before` / `Importance` /
  `ExpectedWindow`) are attested by their relation words. Result: #13 judges
  the clean corpus's 118 Prov rows → **Applicable Data 118/118 and Data Proven
  Factual 118/118 satisfied; marks 960 → 1196; 7 → 9 of 14 pluspoints
  present**; not-judged drops to 5 (Adequate Data [claim-side only — the bench
  runs no claim], Correct Relative Importance [needs same-source repetition
  ≥ 3 or the Path-D/`Importance` scene], Identities Are Identical, Correct
  Target, Expected Time Period). Path D stays quiet (coverage uniform at 1.0
  ≥ `IMP_COV_FLR`); Paths U/M are repetition-based and unchanged. Emitted with
  NO Prov rows — assertion/prov counts and every injection's provenance id are
  unchanged, and the results CSV is **byte-identical** to the B2/Sep-18/P3
  receipts. Ground-bag margin measured, not assumed: 41–43 unique doc tokens
  per scene vs `GROUND_TOK_CAP` 128 (`archive/scratch_20260919/_doc_tokens.py`).
- **Receipts (B3, Sep 19, 2026):** engine tests **235/235** (was 221; +14
  checks on #13's satisfied / violated / decline paths incl. the gate
  invariant) — `archive/scratch_20260919/_gate_engine_b3.txt`; bench seed
  20260829 clean corpus **1196 / 1196 / 0, density 1.0000, dropped 0, 9 of
  14** (`truth_bench_summary_20260919_162015.txt`), results CSV byte-identical
  to the B2 receipt (`fc /b`); label CSVs unchanged (injector + RNG untouched;
  archived `archive/scratch_20260919/_labels_b3/`); FEVER/HalluMix re-run r34 —
  see the handoff.
- **Emission B4/B5 (Sep 19, 2026):** the bench emitter declares (a) the
  subject-directed objective set per relation — 63 `Target` rows, no Prov rows
  (ParentAt E00–E30, KnowsAt/LikesAt E00–E15) — and (b)
  `ExpectedWindow(ParentAt, W1, W2)` = [1,2] with a DYNAMIC 1-step `ProvEnd`
  per ParentAt record, derived from the record’s own — possibly altered —
  start at emit time: a time swap stays duration-consistent (span 1), so #2
  Altered Sequence owns ordering and #12 Added Time owns duration (a static
  stamp would have made the altered-sequence swap produce span 0 → a
  cross-type Added Time FP breaking the receipts). `inj_add_time` lost its
  scene-local substrate and now only over-stamps its 3 records’ ends
  (explicit end wins; span 5; labels byte-identical). Result: #9 + #12 judge
  the clean corpus — **Correct Target 79/79/0 + Expected Time Period 31/31/0;
  marks 1196 → 1306; 9 → 11 of 14 present**; not-judged drops to 3 (Adequate
  Data + Correct Relative Importance [claim-side only, OC-033]; Identities
  Are Identical — a true `SameAs` is NOT emittable on this corpus: its 32
  entities are genuinely distinct, so a declared identity would be false and
  would fire #6 on the clean corpus — OC-034). Emission adds no Prov rows —
  assertion/prov counts and every injection’s provenance id unchanged.
  Receipts: engine tests 235/235 (engine untouched,
  `archive/scratch_20260919/_gate_engine_b4.txt`); bench seed 20260829 clean
  corpus 1306 / 1306 / 0, density 1.0000, dropped 0, 11 of 14
  (`truth_bench_summary_20260919_235516.txt`), results CSV byte-identical to
  the B3 receipt (`fc /b`); FEVER/HalluMix re-run r35 — per-claim CSVs AND
  summaries byte-identical.

### 4.16 Delivery formats: the per-claim grading export (Phase 3, Sep 23, 2026)

**Why.** Per claim, the engine's knowledge was delivered as a flat CSV row plus
a human summary. Enough for a reader and for the byte-comparison gates — but a
CONSUMER (a downstream sorter, a report generator, an external grader) had to
parse prose to learn WHICH findings fired, WHY the verdict came out as it did
(the basis), and WHAT was not judged. Phase 3 adds the machine-readable
per-claim delivery: `truth_verify.exe --grades <path.jsonl>`.

**Shape (schema `truth-grades/1`, JSONL — one JSON object per line):**

| record | contents |
| ------ | -------- |
| `header` | schema id, generator, manifest, mode (`three_way`/`binary`), tsyn/objw, dim, seed |
| `claim` (one per manifest line) | claim_id, kb, `query` {rel, optional modifier when present, arg1, arg2, arity, functional, negated}, gold, `proposal` {verdict, reason}, verdict, basis, `derivation` {findings_judged, changed, detail}, confidence tier, correct, `findings[...]`, `fallback` {scored, fired, sim, tlq, score, mass, matched_rel}, `pluspoints` {judged, satisfied, violated, dropped, not_judged[], violated_names[]} |
| `summary` | the corpus aggregates the text summary reports: per-gold table, per-outpoint findings/claims-with, findings-decided vs geometry-carried, basis distribution, demotions, fallback scored/flips, tiers + tier×gold, the 14-row pluspoint table, source track-record totals |

Each finding carries outpoint name, confidence, relation, args, time, source,
negated, location — the self-describing content E3.5 scope b put into the
finding struct, now available to machines. `gold` and `correct` are evaluation
fields carried for the caller; nothing in the detection path reads them.

**Why JSONL, not a JSON array.** The project's receipts are line-diffed and
byte-compared; one record per line keeps that discipline (a diff names the
claim), streams without loading the corpus, and localizes any corruption to a
single line. **Why opt-in.** Without `--grades` nothing changes: the results
CSV and the summary text are byte-identical to a plain run (proved on the demo,
FEVER and HalluMix receipts), so every pre-existing receipt stays valid and
comparable. **Declines are first class:** `not_judged` / `violated_names` name
the pluspoints per claim, so §4.15's honest-decline contract is delivered as
data, not as an absence. **`fallback.scored`** records that the analogical
fallback RAN (gate passed) even when it did not fire — without it the trailer's
"scored" count would not be recomputable from the claim records.

**CSV field escaping (fixed here, OC-041).** The results CSV's `findings` field
is quoted, but embedded double quotes were emitted RAW, so the first corpus
whose outpoint names contain quotes (the demo's
`Assumed "Identities" Not Identical`) made the row mis-parse in any
standards-compliant CSV reader — found by the new validator's cross-artifact
check, not by eye. The writer now doubles embedded quotes per RFC 4180
(`cesc()` in `src/truth_verify.c`). Only the demo receipt changed;
FEVER/HalluMix/bench CSVs are byte-identical. KU: the CSV's `; ` assembly of
the findings list stays ambiguous if an outpoint name ever contains `; ` — the
JSONL is the unambiguous carrier; the CSV remains a convenience view.

**Verification.** `tools/truth_grade_check.py <grades.jsonl> [--csv <results.csv>]
[--manifest <manifest.tsv>]` is the format's gate: parses every line, enforces
the schema and the enums (verdict / basis / confidence, pluspoint coverage,
`judged == satisfied + violated`), RECOMPUTES the trailer's aggregates from the
claim records, and cross-checks every claim against the results CSV (verdict /
basis / confidence / correct / n_findings / findings / demoted) — the CSV is
the independent artifact, so the two deliveries cannot drift silently (the
OC-040 discipline applied to formats). Receipts (Sep 23, 2026): demo **88
checks**, FEVER **1590**, HalluMix **362**, 0 failures each; FEVER/HalluMix
results CSV + summary byte-identical to r38/r37
(`evals/truth/{fever,hallumix}/verify_grades_20260923_s23.jsonl`); the demo's
export is committed as `evals/truth/demo/conventions_demo_grades.jsonl` (the
three-record reference example).

**KU / v2 candidates.** Claim records carry per-claim pluspoint totals and the
not-judged / violated NAMES, not per-pluspoint counts (the trailer's table
carries those and is checked for internal consistency and column sums); the
`summary` record does not repeat the per-source track-record rows (they remain
in the text summary). Both are additions, not corrections — the schema id is
versioned, so a v2 can extend without breaking a consumer.

### 4.17 Named-tier level order — RelReq expansion (memo §4 path 3, Oct 11, 2026)

**Why.** The rank axis (`SourceRank` / `RelReq` / `Importance`) was a fixed
`L1..L5` scalar ordinal (intake `LEVEL_RE`) parsed as single-digit `L1..L9`
by the engine (`level_of`). The Qs frame (§12.4 — "it does not say there is no
higher point") wants the axis to be **open-ended and stackable**: a new top
can be inserted above the current highest without renumbering, and the order
can extend indefinitely. Design §12.3 path 2 (named tiers + declared
`TierAbove` edges, order by transitivity) is the principled migration and the
door to partial orders; this ships it.

**What shipped (additive; every all-scalar corpus is byte-identical).**

- **Engine (`include/truth_engine.h`):** `tier_above(kb, x, y)` — BFS from `x`
  over explicit `TierAbove(x, *)` edges PLUS the implicit scalar chain
  (`L<n>` is above `L<n+1>`, so a tier stacked above `L1` dominates every
  scalar); bounded (queue cap 64, monotone head). `tier_cmp(kb, a, b)` —
  two scalars compare numerically via `level_of` (the pre-tier path,
  unchanged), otherwise by reachability; returns `TIER_LT/EQ/GT` or `TIER_NA`
  for an **incomparable** pair. `audit_wrong_source` now keys on `tier_cmp`:
  a source strictly below the relation's requirement fires; the scalar case
  keeps the EXACT prior message (byte-identical receipts); a named tier emits
  a "at tier X … requires tier Y or higher" message; an incomparable pair
  (a typo'd or unordered tier) **declines** — never fires (an undefined order
  is a corpus gap, not a signal). `TierAbove` registered in the
  `audit_assumed_identities` declarative-relation skip list.
- **Intake (`tools/truth_ingest.py`):** `TierAbove` added to
  `RESERVED_RELATIONS` + `DECL_RELATIONS` (arity 2); a resolver branch
  validates both args as level tokens and **rejects the self-edge**
  `TierAbove(x, x)` (reflexivity — OC-044 discipline; a tier is not above
  itself). `level()` relaxed: a level token is a scalar `L1..L5` (unchanged)
  OR a named-tier identifier that is not itself a scalar-looking `L1..L9`
  (bare numerals still rejected — OC-025; `L6..L9` stay engine-side, not an
  intake policy). No reachability/cycle check at intake — an undeclared or
  unordered pair declines at the detector.
- **Template (`tools/truth_extract_template.py`):** the DECLARATIONS
  instructions document `TierAbove | <tier> | <tier>` (transitivity,
  stack-on-top, incomparable ⇒ decline).
- **Belt (`src/truth_verify.c`):** `TierAbove` added to `is_meta_rel`'s
  `meta[]` (OC-054 same-change discipline — `truth_grade_check.py` parses the
  array at check time and fails any grades file whose `fallback.matched_rel`
  is a meta name).
- **Tests (`src/truth_engine_test.c`):** `test_named_tiers` — 10 checks
  (transitive above ⇒ 0 Wrong Source; named below ⇒ fires with the named
  message; incomparable ⇒ decline; stack-on-top with no renumbering; mixed
  scalar-below-named). Engine **282 → 293** green.

**Receipts** (`archive/scratch_20261004/_tier_*`): engine **293/293**; the six
live corpora (constitution / extclaim / hallumix / time / fever) re-ran
**byte-identical** results + summary vs the committed receipts (all use only
scalar levels — the tier path is provably additive); demo results+summary+
grades byte-identical and belt **90/0**; the named-tier probe
(`_tier_e2e.py` → `_tier_claims.tl` → verify) fires Wrong Source for a
low-tier source (`S2 at tier Gossip … requires tier L3 or higher`) and not
for a high-tier source, belt **78/0**; self-edge rejected (exit 1, no output).

**Honest KUs.** Corpus-median / partial-order semantics are NOT yet exercised
on a real corpus (no live corpus declares `TierAbove` yet — this is the
capability + intake + tests; adoption is a convention revision with
before/after receipts when a corpus demands a 6th distinction or an in-between
insertion, per §12 stance). The BFS queue cap (64) bounds pathological tier
graphs; a corpus exceeding it would silently truncate (documented, not hit).
Altered Importance (#5) was migrated to the same tier order in memo §4 path 5
(design §4.19, Oct 13, 2026) — the rank axis is now uniformly tier-order.

### 4.18 Slot-class vocabulary — SlotClass and the #7/#14 split (memo §4 path 4 scope B, Oct 12, 2026)

**Why.** #14 Incorrectly Included Datum judged its slots with a hardcoded
`E`/`T`/`S`-prefix heuristic over a fixed relation set, and #7 Assumed
"Similarities" Not Similar also looked at arg0 — so one physical defect (a
foreign-class id in a relation) fired BOTH detectors, and a corpus whose
relation was outside the hardcoded set was never judged at all. Both defects
follow from the same root: the class requirement of a slot was implicit
(prefix shape + relation name) instead of declared.

**The convention.** One uniform, declaration-driven vocabulary:

```
SlotClass(rel, slot, Class).    % the relation's `slot` requires class `Class`
                                % slot ∈ {Arg1, Arg2, Time}
SchemaArg1(rel, Class).         % ALIAS for SlotClass(rel, Arg1, Class)
```

`Arg1` is the subject (the relation's arg0), `Arg2` the object, `Time` the
temporal slot. `SchemaArg1` stays a supported alias so every pre-§4.18 corpus
keeps working unchanged — one physical standard, not two.

**The split (one physical defect → exactly one outpoint).**

- #7 Assumed "Similarities" Not Similar is the **arg0 authority**: it judges
  the subject against `SlotClass(rel, Arg1, C)` ∪ `SchemaArg1(rel, C)`. The
  guard is RELAXED: any subject whose class resolves is judged (a T-id or
  S-id in a subject slot is judged too, not just E-ids).
- #14 Incorrectly Included Datum is the **Arg2/Time authority**: it judges a
  record's object slot against `SlotClass(rel, Arg2, C)` and its time slot
  against `SlotClass(rel, Time, C)`, and no longer looks at arg0 at all.

**Honest decline.** #14 judges a slot only when the record CARRIES it
(`ProvArg2` / `ProvTime`) AND a `SlotClass` names its required class AND the
id's class resolves (`EntityClass`, or the structural T/S minting). Any gap —
undeclared slot, untyped id — declines: no finding, no mark. The P5 mark
("Data in Same Classification") is emitted once per record, only when the
record was judged. Corpora without `SlotClass` declarations (TIME, FEVER,
HalluMix, constitution, extclaim) honestly decline #14 until declarations are
ingested — that is the design, not a regression.

**Structural class spelling.** The engine's structural classes are lowercase
(`time` from a T-id, `source` from an S-id; `slot_id_class` returns these and
the emitter writes `EntityClass(T00, time)`). The intake's `normalize_class`
therefore PRESERVES `entity`/`time`/`source` in canonical lowercase and
UpperFirst-normalizes every other class name — capitalizing them would emit
`SlotClass(rel, Time, "Time")` that never string-matches the structural
`"time"` and would false-fire #14 on every well-typed timed record.

**Intake + registration.** `SlotClass` is a reserved relation everywhere a
declaration relation must be: `is_meta_rel` (excluded from the E2 domain
pool), `RESERVED_RELATIONS`/`DECL_RELATIONS` (arity 3) + the intake resolver
(valid slot token, normalized class), and the engine's identity-skip list.
An ill-formed slot token is rejected at intake; the engine declines on an
undeclared slot (nothing is invented).

**Receipts (Oct 12, 2026).** Engine tests **313/313** (+20 over the 293
baseline, each satisfiable ONLY by its new branch: fire/match/decline/untyped/
time-slot/arg0-handoff for #14; guard-relaxation + SlotClass-canonical-form
for #7). Bench (seed 20260829) byte-identical to the canonical receipt (CSV
0 diffs, summary only the filename line) after adding
`SlotClass(ParentAt|KnowsAt|LikesAt, Arg2, Person)` + `SlotClass(…, Time,
time)`: clean corpus 0 findings, ICD injector 3/3 type-matched. All six live
corpora re-certified with the rebuilt verify: FEVER/HalluMix/TIME/
constitution/extclaim results CSV + summary **byte-identical**; the demo
gained the five `SlotClass` declarations (both intakes, twin fact bodies
byte-identical at 123 lines) so #14 is present there again (8/8/0 marks,
per-record), results CSV byte-identical. Grade-check belt: demo 90 /
fever 1651 / hallumix 375 / time 1910 / constitution 392 / extclaim 759,
0 failures; intake negative suites 15/15 (C2) + 16/16 (C3). Receipts
`archive/scratch_20261004/_sc_*`.

### 4.19 Altered Importance on the named-tier order (memo §4 path 5, Oct 13, 2026)

**Why.** `audit_altered_importance` (#5) resolved its declared `Importance`
axis with the scalar `level_of` path only: Path D's attribution gate tested
`L1..L2` ("major") and Path M's monotone-flattening gate tested a numeric
level span `>= 2`. So a corpus that scaled past `L1..L5` on the Importance
axis — or wanted to insert a tier above the current top — had no way to
declare it; #5 silently declined. Path 3 (§4.17) already generalized
`SourceRank`/`RelReq` to the named-tier order; path 5 finishes the rank axis
by migrating the third and last consumer, `Importance`.

**What shipped (additive; every all-scalar corpus is byte-identical).**

- **Engine (`include/truth_engine.h`):**
  - `imp_is_major(kb, lv)` — the Path D attribution gate, now tier-aware.
    Scalar `L<n>` keeps `L1..L2` (IMP_LEVEL_MAJOR) verbatim. A named tier is
    "major" iff it stands **at or above the top scalar band `L1`** in the
    declared order (`tier_cmp` GT/EQ). Below `L1`, or incomparable with it,
    is NOT major — an open-ended order has no fixed "top 2 bands", so the
    one absolute reference the scale defines (L1) is the anchor rather than
    an invented band count.
  - `imp_tier_valid(lv)` — the Path M collection gate: accepts a scalar OR a
    letter/underscore-led named-tier identifier (the intake's token domain);
    a bare numeral or symbol-led token is malformed and skipped (preserves
    the pre-tier `level_of(lv) <= 0 ⇒ skip`).
  - **Path M** now resolves "clearly different importance" two ways: two
    scalars keep the numeric `span >= 2` gate and the EXACT prior message
    (byte-identical); at least one named tier orders the pair by `tier_cmp`
    — a strictly-ordered pair (LT/GT) fires with a "…(tier) and …(tier)…
    despite declared importances" message, an EQUAL or INCOMPARABLE pair
    declines (an undefined order is a corpus gap, not a signal).
- **Intake / template / belt: NO CHANGE.** Path 3 already relaxed the intake
  `level()` to accept named-tier identifiers and registered `Importance` +
  `TierAbove` in `DECL_RELATIONS`/`RESERVED_RELATIONS`/`is_meta_rel`. Path 5
  is a pure engine migration onto machinery that already exists.
- **Tests (`src/truth_engine_test.c`):** `test_altered_importance_tiers` — 13
  checks, each satisfiable ONLY by its new tier branch (OC-007): named
  flattening fires + names the tiers; incomparable declines; equal declines;
  stack-on-top (named above L1 vs scalar L4) fires; named declared-major
  burial fires; named tier below L1 is not major (declines attribution).
  Engine **313 → 326**.

**Receipts (`archive/scratch_20261004/_ai_*`).** Engine tests **326/326**
(+13). Demo corpus (the only live corpus that declares `Importance`, scalar
`ParentAt L1` / `KnowsAt L3`) re-run with the rebuilt verify: results CSV,
summary, and grades JSONL **byte-identical** to the committed receipts
(`fc /b` exit 0). The other five live corpora (fever / hallumix / time /
constitution / extclaim) re-run byte-identical (none declares `Importance`
or `TierAbove`, so the tier path is provably inert there).

**Honest KUs.** No live corpus declares a named-tier `Importance` yet (as
with path 3's `TierAbove`): this ships the capability + engine + tests;
adoption is a convention revision with before/after receipts when a corpus
demands a 6th/in-between Importance distinction or a stack-on-top tier
(design §12 stance). The "major" threshold for a named tier is anchored to
`L1`; a corpus wanting a different cutoff declares the `TierAbove` edges
that place its tiers relative to `L1`. This closes memo §4 path 5 — the rank
axis (`SourceRank`/`RelReq`/`Importance`) is now uniformly tier-order.


## 5. Negation Extension (Phase B1, in `tl_lang.h`)

Two sub-features, in order:

### 5.1 Explicit negation (strong negation) — FIRST

- Syntax: `!ParentAt(Alice, Bob, T01).` as an assertable fact; `!` also allowed
  prefixing an atom in a rule HEAD (deriving a negated fact).
- KB representation: negated facts stored alongside positive facts with a neg
  flag (or parallel list). `TL_TOK_BANG` already exists in the tokenizer — the
  parser just never consumes it in fact/rule position.
- Semantics: explicit negation is TRUE only when asserted/derived — it is NOT
  negation-as-failure. `P` and `!P` may coexist; that coexistence IS the
  contradiction signal the truth engine needs (distinguishes "false" from
  "unknown").
- Forward chaining: negated facts derive exactly like positive ones.
- Backward chaining: a `!P(x)` subgoal succeeds iff a negated fact for `P(x)`
  is derivable (same tabling machinery, neg-flag-aware).
- Acceptance: parse/store/derive `!P`; contradiction primitive reports
  (P, !P) coexistence; all 256 existing tests stay green.

### 5.2 Stratified negation-as-failure — SECOND, deferrable

- Syntax: `!atom` in a rule BODY = negation-as-failure (succeeds iff atom not
  provable at evaluation time).
- Restriction: stratified use only — no rule may recursively depend on itself
  through a negated subgoal. Enforced by a load-time check where feasible;
  otherwise documented as a program-author restriction (fail-loudly pattern per
  lessons_standard.md).
- Deferral criterion: if the Phase A/B benchmark shows explicit negation +
  C-side completeness scans cover all injected outpoints, NAF slips to a
  follow-up.

**Regression gate:** every `tl_lang.h` change must keep `tl_lang_test.c`
256/256 green BEFORE new tests are added; `docs/tl_lang_api.md` updated in the
same pass (LIVING API contract).

## 6. Phase A Benchmark Design (`src/truth_bench.c`)

- **Clean corpus generator** (seeded, reproducible): N=32 entities, timeline
  T00..T31, sources S1..S5 with distinct credibility profiles, relations
  ParentAt / KnowsAt / LikesAt (Exp 12 shape + time + provenance). Emits the
  corpus as a `.tl` file (natural facts + Prov table + Before facts).
- **Injector:** per outpoint type (exact DS names), seeded: add a falsehood,
  negate an existing fact / create cross-source conflicts (Contrary Facts, two
  variants), omit a field (Omitted Data), drop a time (Dropped Time), swap two
  event times (Altered Sequence), assert from an unreliable source (Wrong
  Source), insert a cross-class datum (Incorrectly Included Datum). Each
  injection recorded to a ground-truth label file (CSV: outpoint type,
  location, expected detection).
- **Detector interface (stub in Phase A):** a C struct + function pointer the
  harness calls; Phase A stub detects nothing (0% baseline). Phase B plugs the
  real audit in — per-outpoint detection rates become the scorecard.
- **Outputs:** `evals/truth/truth_bench_<timestamp>.csv` + summary; corpus +
  labels written to `evals/truth/` for reuse.
- Build: own premake project block + `removefiles` entry (per
  lessons_critical.md standalone-binary rule).

## 7. Phase C Ingestion Design

- **C1 `tools/truth_ingest.py`:** CSV/JSON → `.tl` (natural facts + Prov rows
  minted automatically). Stdlib only.
- **C1 Phase 2 — the intake carries DECLARED CONVENTIONS (Sep 21, 2026):**
  `--declarations` (`SourceRank`/`RelReq`/`Importance`/`Target`/`SchemaArg1`/
  `SlotClass` (§4.18, Oct 12, 2026)/`ExpectedWindow`/`SameAs`/`TierAbove`/
  `SourceTime`), `--classes` (EntityClass membership), `--doc-texts`
  (DocText), plus record columns `end` (ProvEnd → #12 Expected Time Period) and
  `time_prov_only` (date the RECORD, not the relation's arguments, so 2-arg
  claims keep matching). Every declaration is emitted with NO Prov row (the
  Prov table stays 1:1 with evidence assertions), and the emitter validates
  strictly and refuses to mangle — L/W tokens or nothing, no reversed windows,
  no self-identities, no non-identifier class names, no `end` without `time` —
  because an intake that invented or mangled a standard the caller did not
  state would turn typos into findings. No detector changed: this slice only
  lets a corpus that KNOWS these facts be audited on the dimensions they govern
  (FEVER/HalluMix cannot carry them — the P4 survey). Receipt: the demo corpus
  `evals/truth/demo/conventions_demo.*` audits with **12 of 14 pluspoints
  judged** (vs 6 judged on FEVER / 5 judged on HalluMix) and five convention-dependent outpoint
  types firing on honest defects; negative-path receipt
  `archive/scratch_20260920/_neg_cases_receipt.txt` (9/9).
- **C2 Extraction-template workflow (LLM-agnostic contract):**
  - `truth_extract_template.py <textfile>` → emits a fill-in template
    (entities / relations / times / sources / confidence) with instructions.
  - Any LLM fills it — Cline models, Dolphin via copy-paste, future backends.
  - `truth_extract_validate.py <filled-template> [--doc-texts <file.txt>]` →
    validates (unknown entities, arity mismatches, missing times) → emits
    `.tl` + a rejection report.
  - The template format IS the interface. A later `--backend ollama|openai`
    HTTP client automates the identical flow with zero upstream changes.
- **C2 carries the Phase 2 declarations (Sep 23, 2026):** the template gains
  optional `DECLARATIONS` (`RELATION | arg1 | arg2 [| arg3]` — SourceRank /
  RelReq / Importance / Target / SchemaArg1 / SlotClass / ExpectedWindow /
  SameAs / TierAbove / SourceTime) and
  `CLASSES` (`name | class`) sections; claims gain the optional 8th/9th
  fields `END_REF` (window close → `ProvEnd`) and `time_prov_only`; the
  validator gains `--doc-texts` (one chunk per line → `DocText`). Declaration
  rows go through the SAME resolver as the C1 intake
  (`truth_ingest.resolve_declarations`), so both intakes accept and reject
  identically (L/W tokens, no reversed windows, no self-identities, no
  non-identifier class names, empty fields rejected, no `end` without
  `time`) — nothing is invented or repaired. Receipts: the filled template
  `evals/truth/demo/conventions_demo_template_filled.txt` emits a corpus
  whose fact body is **byte-identical** to the C1 path's
  `conventions_demo.tl` (123 fact lines after the five `SlotClass` rows were
  added Oct 12, 2026) and audits identically (SUPPORTS on
  basis `attested_support`, 5 findings, 91 marks / 86 satisfied / 5 violated
  / density 0.9451, 7 of 14 pluspoints present, 2 not judged); negative-path
  suite **15/15** (`archive/scratch_20260923/_c2_neg_cases_receipt.txt`);
  both pre-C2 filled templates re-emit byte-identical `.tl`. The template's
  own instructions were corrected in the same pass (ids follow CLAIM
  first-mention order for entities/sources and chronology for parseable
  times, NOT list order — the A/B loop check proves it,
  `archive/scratch_20260923/_c2_loop_receipt.txt`; **OC-042**).
- **C3 ordering rules reach BOTH intakes (Sep 28, 2026):** the C1 intake gains
  `--ordering <file.txt|csv|json>` — `.txt` rows are the template's own
  `BEFORE | arg1 | arg2` shape (the SAME rows work in both intakes), `.csv`
  uses a `before,after` header, `.json` a `[{"before": ..., "after": ...}]`
  list. Rows resolve through the SHARED `truth_ingest.resolve_ordering`, and
  the block is emitted by the shared `emit_tl` (one code path, one comment
  for both paths) — so the template path and the C1 path produce the same
  corpus for the same content. Receipts: `evals/truth/demo/_ordering_demo.tl`
  (template) vs `_ordering_demo_ingest.tl` (C1, new fixtures
  `_ordering_demo.csv` + `_ordering_demo_ordering.txt`) — bodies
  **byte-identical** (87 fact lines) and results CSVs **byte-identical**
  (Altered Sequence findings=1 on the contradicted rule; pluspoint #3
  judged 3/1/2 on both; refreshed receipts `*_s23.*`). The resolver REJECTS
  what the engine could never check: a name no CLAIM uses (never minted —
  the check would decline forever), a self-rule `Before(x, x)`, and any
  row-level shape error; an exact duplicate row is collapsed with a warning
  (the rule set is a set — and the KB stores duplicate facts once anyway,
  verified rather than assumed). New warning when ordering rules are
  supplied with no timed records at all. Negative-path suite **16/16**
  (`archive/scratch_20260923/_c3_neg_cases_receipt.txt`); every pre-C3
  artifact regenerates byte-identically except `_ordering_demo.tl` itself
  (ordering block comment/placement moved into the shared emitter; line
  diff receipt `_c3_ordering_demo_before.tl` vs the regenerated file).
  **KU / decision — ordering rules stay entity-pair:** the detector compares
  per-entity dated record SETS; occurrence-level ordering
  (`Before(record, record)`) is NOT YET PRODUCIBLE — it needs a detector
  pass comparing the two records' ProvTime directly plus a row shape naming
  records; deferred until a corpus demands it. Both intakes reject
  non-entity names, so the gap is explicit, never silently accepted.
- **C2 Target 6 — word-level FEVER re-baseline (Jan 1, 2027):** `tools/truth_fever.py words-manifest` re-emits the 60 FEVER claims to `evals/truth/fever/manifest_words.tsv`: the 12 Target 1 sample claims carry atom columns (`conversion=converted`), the 48 others stay legacy (`conversion=not_yet_converted`). Legacy FEVER is 23/60 (38.33%); the word manifest is 22/60 (36.67%) because the 12 atom rows decline on the legacy evidence KBs (11 `predicate absent`, 1 `slot absent`). Converted rows have 0 fused relation keys and 0 multi-word modifiers; 18 fused keys and 3 multi-word modifiers remain on unconverted rows. HalluMix is 11/12; the Target 12 complementary eval is unchanged. Report: `docs/memory/eval_target14_words_20270101.md`.
- **C2 Target 5 — C verifier word-level atom matching (Jan 1, 2027):** `TruthAtom`, `truth_atom_parse_fields()` and `truth_atom_match()` in `include/truth_engine.h` / `src/truth_engine.c` match predicate lemma, arity, named slots, slot values as entities (direct constant, `MentionText`, `SameAs`), modifier predicates, and time through `ProvTime` / `Before` / `ExpectedWindow`. Named declines: `unknown word`, `no sense`, `no frame fit`, `slot absent`, `predicate absent`, `time absent`, `time conflict`, `modifier absent`, `fused name rejected`. `truth_verify.c` loads the lexicon and uses this matcher only for rows with atom columns; declined atom rows stay UNKNOWN and skip E2 / cross-vocabulary bridging; legacy rows keep the original path. Engine 370/370; legacy FEVER/HalluMix CSV receipts unchanged. The `.tl` emitter still accepts two non-time slot values per record; the matcher handles up to 8 named slots when the evidence carries them.
- **C2 Target 4 — word-level atom template contract (Jan 1, 2027):**
  the template gains an optional `ATOMS` section alongside legacy `CLAIMS`:
  `PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT`.
  `PRED` is one lemma word; fused CamelCase names are rejected. `SLOTS`
  carries preposition/role labels plus one-word values (`label=value;...`),
  `TIME` is the atom time value/tense/date, `MODS` are modifier conditions
  (`PRED@slot=value;...`), `SENSE` is an optional word-sense id, and
  `CONTEXT` keeps the source sentence with the record (emitted as a comment
  beside the assertion). The validator reuses the Target 3 atom checks
  (`validate_atom_record`) and rejects fused predicates, multi-word slot
  values, arity/slot-count mismatches, and missing time on `TIME` frames.
  Legacy `CLAIMS` rows remain valid, so old templates re-validate unchanged.
  Senses are data-driven for any word: optional `SENSES` rows
  `WORD | SENSE_ID | GLOSS` declare one or more meanings per word, with no
  fixed homonym list. When SENSES is present, an atom SENSE must resolve to
  a declared sense whose WORD matches PRED; a word with more than one
  declared sense must choose one; duplicate sense ids, unknown senses, and
  wrong-word senses are rejected. Without SENSES, SENSE stays free-form.
  The LLM role is lexicographer: it proposes tokens, lemmas, classes, senses,
  and roles from context; it never outputs a verdict and never sees gold
  labels. Worked homonym example (minute/read is one case, not a fixed list):
  `evals/truth/atom_template/homonym_example_{source,filled}.txt` ->
  `homonym_example.tl`; regression tests: `tools/test_atom_inputs.py`
  (including arbitrary bank/spring senses).
  The legacy `.tl` emitter still accepts up to two non-time slot values per
  record; full multi-slot verifier matching is handled by Target 5 in the C matcher (the `.tl` emitter keeps the two-non-time-value record limit).
- Free-text extraction quality is the known ceiling (feasibility doc §3);
  templates make the human/LLM loop explicit and auditable.

## 8. Phase D External Benchmarks

- `tools/truth_fever.py`: FEVER JSONL → `.tl` claims + evidence facts (Prov
  rows keyed by source = the evidence Wikipedia article). Run the audit,
  report per-outpoint findings vs. FEVER labels (SUPPORTS / REFUTES /
  NOT ENOUGH INFO — the last maps naturally to "unknown", which explicit
  negation semantics preserve).
- `tools/truth_hallumix.py`: HalluMix parquet → `.tl` claims + evidence
  facts, binary mode (`src/truth_verify.c --binary`). Faithful / hallucinated
  labels.
- TruthfulQA deprioritized (closed-book; structural checks need an evidence
  corpus).
- **Full pipeline documentation:** [TruthEngine_Pipelines.md](TruthEngine_Pipelines.md)
  documents every pipeline (synthetic benchmark, direct ingestion, template
  ingestion, FEVER, HalluMix) stage-by-stage with the why, inputs, outputs,
  and known limitations.

## 9. Verification

- `tl_lang_test.c` 280/280 green after every Layer 1 change (regression gate).
- `truth_engine_test.c`: **282/282 green** (Oct 1, 2026 run,
  `archive/scratch_20260930/_engine_h.txt`; prior 275/275 green Sep 23/28, 2026
  re-derivation, `archive/scratch_20260923/_c3_gate_engine.txt`) — the
  original outpoint checks plus the SemSynonymy service tests, the P3/P4/P5
  layers (Added Time windows, E5 source track records, pluspoint
  dual-of-decline), B2–B5's grounding/target/window judging, and the
  claim-content / findings-first derivation checks. (The count and its
  per-section breakdown live in `src/AGENTS.md` — the `truth_engine_test.c`
  entry — and the program record;
  the binary's own report is the receipt — quote the RUN, not a remembered
  total. A stale `148/148` sat on this line until Sep 23, 2026, **OC-043**.)
- `truth_bench.c` deterministic given seed; outputs land in `evals/truth/`.
- Layer rule audit: `#include` scan — Layer 2 files include only
  tl_lang/truth_engine/sem_synonymy/stdlib.
- Manifest (`docs/TruthEngine_Manifest.md`) updated every DOX pass.

## 10. Open Items

_Status per bullet: items marked SHIPPED / RESOLVED / FIXED / DEFERRED are
closed (dated, with receipts); unmarked bullets are genuinely open. Section
last reconciled against code and receipts Oct 19, 2026 (status audit)._

- Stratified NAF: **DEFERRED — decision recorded Oct 19, 2026.** The §5.2
  deferral criterion is met: no rule corpus consumes body-`!` (explicit
  negation + C-side completeness scans covered every injected outpoint
  through the P5/B5 receipts; HalluMix's negated rules use negated HEADS,
  §5.1). Revisit when a rule corpus needs negation-as-failure.
- Confidence scoring model (Skill 12): RESOLVED — Skill-12 calibrated-confidence
  tiers shipped as a label-free report layer in P4 slice 1 (Sep 15, 2026,
  design doc §4.14). LOW/MEDIUM/HIGH per verdict; tier × gold calibration table
  (gold = evaluation only). Receipts: FEVER HIGH 1/1 · MEDIUM 21/22 (the one
  error is gold-error OC-013, already tracked) · LOW 37/37; HalluMix MEDIUM 4/4
  · LOW 8/8. No HIGH-tier errors on either corpus.
- FEVER scale (185k claims): sparse path is O(#tuples) — expected fine;
  verify at Phase D. **Folded into Target E4** (the ≥10k-facts sparse check,
  KU5).
- OC-005 falsehood-row closure: **SHIPPED (Sep 14, 2026, P2).** The
  falsehood injector now asserts a single-valued `ParentAt` falsehood held
  FALSE by the corpus's own exclusion rules, with a `ProvNeg` reference
  witness (`inj_add_falsehood`, src/truth_bench.c:534 — "OC-005 closure,
  Sep 14, 2026"); `audit_contrary_facts` declines on reference-only
  negations. Receipts: bench falsehood 0/3 → **3/3 (recall 1.000)**, every
  other row byte-identical, clean 0 FP preserved (program log Sep 14, 2026;
  re-verified in the Sep 23 s23 re-derivation — all 9 injector types recall
  1.000, `truth_bench_20260925_091515.csv`). This
  bullet stayed stale-open until the Oct 19, 2026 status audit caught it —
  the program record was always the accurate source.
- HalluMix h006 E2-fallback `tlq`/`mass` vary slightly across identical runs
  (tlq −0.0633 vs −0.0699; mass 0.1390 vs 0.0870) while `score` and verdict
  are stable — suspected embedding-path nondeterminism, verdict-irrelevant.
  **IMPROVED Sep 8, 2026:** h006 now flips via the semantic layer (sim=0.9987)
  instead of relying on the low bigram-Dice score (0.4000) that was sensitive
  to the KU3 threshold. Still investigate `tlq`/`mass` variance for precision
  reporting.
- Delivery formats: the machine-readable per-claim grading export SHIPPED
  (Phase 3, §4.16 — `--grades`, schema truth-grades/1, gated by
  `tools/truth_grade_check.py`), so the engine's per-claim knowledge is
  consumable without parsing prose. The conversational / output layer itself
  is still not started by design — see §11 (sketch only).

- Multi-KB verification (3b): SHIPPED as **§13** — `kb_path` `;`-lists merge
  into one evidence pool with a shared-identity refusal + `--merge-shared-ids`
  assertion; byte-identical single-path receipts. Tooling emit support for
  `;`-lists — SHIPPED Oct 18, 2026: `tools/truth_ingest.py` merge mode
  (`--merge-dir <dir>` + `--kb <csv> <ns> ...`) emits namespaced .tl files
  plus a manifest.tsv whose `kb_path` is a `;`-list of all emitted KBs,
  enabling cross-document verification through the intake tooling. **Shipped
  since:** intake namespace declarations (open item 4, Oct 13, 2026), the
  startup KB pre-pass with a parse-once cache (open item 2, Oct 14, 2026 —
  refusals now precede any output open, so incumbent receipts survive),
  honest-scope item 1 (Oct 17, 2026), and per-KB verdict provenance
  (honest-scope item 2, Oct 17, 2026):
  - **DECL_RELATIONS exemption** — `constset_collect()` skips arguments of
    declaration relations (`SourceRank`, `RelReq`, `Importance`, `Target`,
    `SchemaArg1`, `ExpectedWindow`, `SameAs`, `SourceTime`, `TierAbove`,
    `SlotClass`, `EntityClass`, `Namespace`, `MentionText`, `DocText`) so
    shared vocabulary (`Thing`, `L1`, `Place`) across distinct namespaces no
    longer triggers a false shared-identity refusal; entity ids remain
    protected. Mirrors `tools/truth_ingest.py`'s `DECL_RELATIONS`.
  - **`kb_vocab_align()`** — dbg-channel-only consistency report over the
    merged pool: entities used as fact/rule args with NO `MentionText(entity,
    surface)` declaration anywhere (vocabulary gap), and surfaces shared by
    two different entities (surface collision). Never a refusal. Called from
    `kb_startup_prepass`. Verified: crossdoc corpus runs without
    `--merge-shared-ids` (10/11 correct, cx11 = documented known-gap flip);
    TIME corpus 69/69 unchanged; engine tests 332/332 untouched; build 0
    errors / 27 baseline warnings / 0 in truth_verify.c.
  - **per-KB verdict provenance (`kb_file_verdict`, honest-scope item 2, Oct
    17, 2026)** — a MULTI-path row's claim is also run against EACH `kb_path`
    file alone: the cached program is loaded into a private KB,
    forward-chained, and given the exact has_neg/has_pos/has_conflict test +
    decision order of the main loop's structural proposal. The dbg log
    carries `kbprov <claim>: rawpath=VERDICT;…` per claim; the grades export
    carries `kb_provenance` (a parallel `;`-list of `rawpath=VERDICT` pairs)
    ONLY on multi-path rows — every single-path receipt stays byte-identical
    (re-verified: TIME CSV+summary+grades 3/3 byte-identical, crossdoc
    results+summary byte-identical, crossdoc grades differ ONLY by the 11 new
    fields — strip-equality proved; grade checks time 1910/0 + crossdoc
    368/0 in the full `--csv --manifest` form). Per-file STRUCTURAL verdicts
    only: demotion / E2-fallback / findings-derived changes are
    claim-vs-pool properties, never per-file ones. On crossdoc every one of
    the 11 claims reports UNKNOWN from every single file — no document alone
    decides any bridge claim, the `_cx_nec.py` cross-file-necessity result
    reproduced at attribution level.
- External claims (memo §4 path 1): the FIRST external-claims corpus
  SHIPPED — `evals/truth/extclaim/` (Oct 6, 2026; readme in the corpus
  dir): 24 claims that are NOT the KB's own facts over `time.tl` plus a
  byte-verified rule sidecar (the §13 no-flag path — sidecar carries only
  lowercase-variable rules, so no identity tokens); the claim-side trio
  fires for the first time on a real-document corpus (Falsehood 6 /
  Contrary Facts 3 / Omitted Data 7), verdicts 23/24 with the single miss
  a documented known-gap probe (ec024, non-functional value-deny —
  "not yet producible" path recorded in the readme, NOT tuned).
  Cross-document claims (TIME × Constitution) SHIPPED Oct 15, 2026 as
  `evals/truth/crossdoc/` (namespace declarations + bridge-rule sidecar;
  10/11 with cx11 the known-gap probe). Still open: MentionText/id-map
  bridging for claims written in a foreign vocabulary (§13 honest-scope
  item 1 — only the `kb_vocab_align()` diagnostic report shipped Oct 17;
  cross-vocabulary claim matching itself is undesigned).
- Durations (memo §4 path 2): the FIRST real-world span slice SHIPPED
  — the TIME stack regenerated with honest `ProvEnd` spans +
  source-stated windows (Oct 8, 2026; receipts
  `archive/scratch_20261004/_dur_*`, pre-state `_preDur/`): four span
  records mined from the article — `SentBallotApplications` ×2 (Aug→Sep,
  article line 67), a new `ConductedFocusGroups` row (Apr→May, line 67),
  `NovelLegalClaims` now dated Nov 3→the article's present (line 22,
  `time_prov_only`, arity kept) — plus `2020-09` minted chronologically
  (T-ids ≥2020-11 shift by one, alpha-equivalence: both results CSVs
  byte-identical) and `ExpectedWindow(rel, W1, W2)` on the two
  adjacent-month relations (the source's own bounds; the litigation span
  gets NO window — the median path needs ≥3 same-relation spans and
  declines honestly). Pluspoint #12 **judged on a real corpus for the
  first time**: TIME 207/207/0 (9→10 of 14 present), extclaim 72/72/0
  (7→8 of 14); outpoint #12 fires **0** (honest — no infeasible span
  exists in the source); summary deltas exactly the expected classes
  (assertions +1 record per row; E5 assessed 59→60; extclaim E2 `mass`
  0.1226→0.1155 reporting-only); sidecar regen 7/7 (reassembly
  byte-identical), preflight 10/10, grade checks time **1909/0** +
  extclaim **758/0**, the other four corpora 12/12 byte-identical,
  engine **282/282**. Honest KUs: the corpus-median window path still
  has no real-world exercise (needs ≥3 same-relation spans); the
  article's "more than a year" coalition span (line 18) and the
  quarter-century tenure (line 35) have no citable start/end pair on
  the existing timeline — recorded, not invented.
- `is_meta_rel` drift: **FIXED Oct 6, 2026 (OC-054).** The E2 meta list
  (`src/truth_verify.c`) now includes `DocText`, `MentionText`,
  `SchemaArg1`, `SameAs`, `ProvEnd` — re-derived against
  `truth_ingest.RESERVED_RELATIONS`, every emitter, and a full relation
  inventory of all 109 `.tl` corpora — with the same-change diff rule in
  the contract comment. Permanent detector: `tools/truth_grade_check.py`
  parses `meta[]` FROM this source at check time and fails any grades
  file whose `fallback.matched_rel` is a meta name (read/parse failure =
  loud error; pre-fix receipts such as the `20260923_s23` grades fail by
  design). Receipts (`archive/scratch_20261004/_054_*`): verdict
  invariance — 0 non-reporting diffs across all 6 corpora; grade checks
  **5177/0** with the belt active; engine 282/282; build warnings
  fc-identical; ordering twins byte-identical to s23 (their unsuffixed
  live pair was stale-vintage and got modernized by the re-run).
- SameAs domain-count skip-list gap (found during the §4.1a slice — §4.1a
  backlog F): `audit_assumed_identities`' convention skip list
  (truth_engine.h:2775) now matches `is_meta_rel()` — extended with
  `Importance`/`Target`/`ExpectedWindow`/`ProvEnd`/`Mention`/`Before`/`BeforeC`/`RelationEq`/`ValueExclusive`
  so SameAs pairs overlapping declaration relations' arg0 no longer count
  convention rows as "domain use" and misfire Assumed Identities. FIXED
  Nov 13, 2026 — same-change list extension + re-cert (engine tests pass,
  no corpus triggers the overlap today so receipts unchanged).
- Provenance-chain audit family (§4.1a backlog, ruled Oct 6): (D)
  per-claim "when did it happen?" with per-layer basis annotation,
  (D2) fact-time audit, (D3) nested provenance, (E) date-value
  representation — the §4.1a slice shipped the DATA layer only
  (`SourceTime` + floor rows, receipts byte-identical); the detectors
  are staged work.
- Rank vocabulary scale: levels are declared conventions (`SourceRank` /
  `RelReq` / `Importance`), today restricted to `L1..L5` at the intake
  (`LEVEL_RE`) with the engine parsing single-digit `L1..L9`; the
  extensibility question and migration paths are recorded in §12. Migrate
  only when a corpus demands (see §12 stance).

## 11. Output & Conversational Layer — Direction Sketch (non-binding)

Recorded Sep 17, 2026 from a user/architect discussion (an external LLM review
of the same idea converged on the same shape). **Status: a direction sketch,
NOT a committed target and NOT in the build order.** The emission backlog
(§4.x declines) and #9 target semantics stay strictly ahead of any output
work. User directive: keep the UI simple and do not let it distract from the
main functionality — the meat of the problem is solved first.

The shape (consistent with what already exists):

1. **The engine is the only source of truth.** LLMs sit at the edges, never in
   the middle. This is the same inversion the standing rule (Sep 2) and the
   outpoint-first flow (Sep 6) already enforce for detectors: the model may
   propose and extract; the engine judges.
2. **Input edge (largely built):** synonymy layer + LLM extraction → typed
   candidates → validator → `.tl` (P1; D4 template workflow). Lesson carried
   from the emission backlog: extraction must be designed around the
   detectors' prerequisite sets, not merely around well-formedness —
   structurally valid input that lacks Standing/Importance/Target/etc.
   systematically yields honest declines.
3. **Core (built):** deterministic TL evaluation + provenance + the 14
   detectors + scope marks (§4.15). No change contemplated.
4. **Output edge (sketch):** the honest version of "AI decides which functions
   are called" is a **closed, typed, versioned library of engine-owned query
   functions** (the queries `truth_verify.c` already computes: verdict
   derivation, per-source track records, scope queries, confidence tiers). The
   LLM may only select/parameterize these; every call and its result join the
   provenance graph. No free-form generation in the factual path.
5. **Verbalizer (last, templates first):** the report layer already emits the
   deterministic dual-mode output (machine CSV + human summary). A
   conversational layer, if ever built, verbalizes the trace — and must
   verbalize declines and not-judged as first-class output ("not judged: no
   standing declared"), because grounding ≠ correctness: a fluent answer that
   cites everything can still omit, over-assume, or over-include. Confidence
   words come only from the engine's tiers, with their calibration caveats
   (n=1 HIGH tier KU) attached.

6. **Fast typed decision models as edge-proposers (candidate, not committed):**
   A new model class now exists that returns typed, calibrated judgments
   instead of generated text (TypeSafe's "System One" model JEV, launched
   Sep 15, 2026; paid, closed-weights, early access). Assessed Sep 18, 2026
   against the emission backlog and the downstream sorter: **not an engine
   replacement** — one judgment per call, no rule chaining, no provenance, no
   time/ordering reasoning, no honest-decline semantics (all four are the
   engine's core, documented JEV failure modes: unreliable dates/sequences,
   indirection costs accuracy, adversarial state steering, typed output ≠
   correct routing). Genuinely useful FUTURE slots, both already sanctioned by
   standing rules: (a) the extraction/proposal edge — emitting
   `EntityClass`/`Target`/`Importance`/`ExpectedWindow`-style conventions at
   corpus scale; (b) the downstream learned sorter mapping outpoint findings →
   verdicts (findings in, verdict out — never the reverse). **Non-binding:**
   noted as a candidate only; no build-order change. The standing zero-cost
   constraint prefers deterministic emitters (the B1 pattern, shipped Sep 18)
   and free local models where judgment is needed; JEV is a possible paid
   convenience if cost constraints ever change. Anything such a model produces
   remains a proposal validated by the engine like any other data; call
   recipes must be version-pinned to preserve byte-identical receipt
   discipline.

Nothing here authorizes tuning, label leakage, or skipping the outpoint-first
flow for conversational input — dialogue-derived facts go through the same
detectors as any other data.

## 12. Rank Vocabularies — Scaling & the Operating Point (design notes, non-binding)

Recorded Oct 3, 2026 from a user/architect discussion (the Step-3a level
review) plus user-supplied conceptual material. Status: design notes — the
current `L1..L5` scheme is the OPERATING POINT and stays until a corpus
demands otherwise; nothing here is implemented.

### 12.1 The mechanism today (facts)

- One shared rank vocabulary across three declaration families: `SourceRank`
  (source standing), `RelReq` (a relation's required source standing),
  `Importance` (a relation's importance). All resolve through
  `truth_ingest.resolve_declarations`.
- Token domain: the intake enforces `L1..L5` (`LEVEL_RE`,
  tools/truth_ingest.py); the engine parses single-digit `L1..L9`
  (`level_of()`, truth_engine.h — anything else is "malformed" and the
  detector declines). Smaller = higher authority.
- Wrong Source fires on `level_of(SourceRank) > level_of(RelReq)`. Levels are
  declared per corpus (no global registry), so "changing a level" means
  regenerating that corpus — a convention revision with before/after
  receipts (the first one executed the same day: 3a, see
  evals/truth/constitution/constitution_grounding.md).

### 12.2 The scaling question (user, Oct 3, 2026)

- `L1..L5` may run out; inserting a higher authority ("lower number") should
  not force renumbering of unrelated declarations; and the same concern
  applies to the other rank axes (`Importance`) and to future
  derivation/dependency relations ("more basic data underlying a datum").

### 12.3 Candidate paths (choose when a corpus demands; not now)

1. Sparse ordinal bands (`L10, L20, ...`): widening the token domain at BOTH
   gates (intake regex + `level_of`) makes insertion gap-based; existing rows
   keep their values; numeric compare unchanged. Mechanical — but it IS an
   engine change (Layer 2) and needs its own tests.
2. Named tiers plus declared order (`TierAbove(a, b)` edges, order by
   transitivity): insertion adds a name and edges, never renumbers; the
   natural door to partial orders (some pairs incomparable — the detector
   policy must then decline honestly for incomparable pairs rather than
   guess).
3. Partial order on sources directly (`Outranks` edges): most general, loses
   the scalar's total comparability.
Stance: keep `L1..L5` as the operating point for scalars; **path 2 (named
tiers + `TierAbove`) is now SHIPPED (Oct 11, 2026 — design §4.17)** as an
additive, open-ended, stackable order that coexists with the scalar `L1..L5`
path (all-scalar corpora byte-identical); path 1 (sparse bands `L10, L20`) is
the ready minimal scalar-only migration, path 3 (Outranks partial order) the
most general. Trigger for scalar adoption = the first corpus that needs a
sixth scalar distinction or an in-between scalar insertion. A renumbering, if
ever chosen, is a convention revision with before/after receipts — never a
silent edit.

### 12.4 The Q frame (user-supplied; design lens only)

User-supplied material ("The Qs", Nov 1952; "The Prelogics", Sep 1955;
L. Ron Hubbard): a "common denominator" (Q) that "sums all other data" and is
"the point from which we are operating" — explicitly not claimed as the
highest possible point ("It does not say there is no higher point"). Mappings
that earn their keep here:

- **Q ≈ the DECLARATIONS layer.** Conventions carry no evidence rows of their
  own; they evaluate every assertion below (SourceRank evaluates all
  sources, RelReq all instances of a relation). Findings carry their basis
  precisely so the evaluating common denominator stays reconstructible (the
  `basis` column, the location strings).
- **"Operating point, satisfactory for now" ≈ the project's deferral
  discipline** (E4/P6; level migration; 3b/3c): the hierarchy is open-ended;
  migrate when the corpus demands.
- **The pyramid's top-down recognizability ≈ derivation depth** (a design
  seed for 3c ground-truth promotion: assertions derivable from
  declared-top material vs merely attested). Recorded, not scheduled.
Rule kept: the frame guides design thinking; no frame text becomes corpus
data, detector input, or KB content.

## 13. Multi-KB Verification (item 3b) — shipped v1, Oct 4, 2026

**Motivation (from the coverage/fidelity review, `evals/truth/time/time_extraction_review.md`
§4 path 1).** The claim-side trio (Falsehood / Contrary Facts / Omitted
Data) is silent on TIME by corpus shape: claims ≡ KB facts (internal
attestation cannot contradict itself). Lighting it up at scale needs
claims checked against evidence that is SPREAD ACROSS files — a document's
own KB plus an authority corpus (e.g. the Constitution as
authority/evidence), or one corpus split across several `.tl` files. The
manifest carried exactly one `kb_path` per row, so the runner could never
assemble such a pool. 3b is the machinery item; the corpus-shape change
(external claims) rides on top of it.

**Mechanics (what shipped in `src/truth_verify.c`).**

- A row's `kb_path` may be a **`;`-separated list of up to 8 `.tl` files**
  (`;` because `:` is a Windows drive letter). `load_kb_list()` reads and
  parses every file FIRST, runs the identity guard, then loads them into
  ONE `TlKB` — `tl_kb_load` accumulates (facts dedup via
  `tl_fact_add_unique`, rules append) — and forward-chains **once**. One
  merged evidence pool, **one verdict per claim**: the results/summary/
  grades schemas are untouched (the grades `kb` field carries the raw
  list), so every incumbent receipt stays byte-comparable. Per-KB verdict
  provenance (which file carried the support) is deliberately NOT in v1 —
  it shipped Oct 17, 2026 (`kb_file_verdict()`; per-file STRUCTURAL verdicts
  on MULTI-path rows only — see §10 and the crossdoc readme).
- Single-path rows execute the same read → parse → load → forward
  sequence as before: FEVER/HalluMix/TIME/Constitution re-runs are
  **byte-identical 12/12** vs the live receipts, grade checks
  **1590/362/1840/376 PASS**, engine **282/282** (receipts
  `archive/scratch_20261004/`).

**Identity contract (the guard).** Relations are the shared language of
every corpus (§4 conventions — `Prov`, `SourceRank`, `EntityClass`, ...):
overlap there is expected and fine. CONSTANTS are the identity namespace —
`E00`, `T01`, `D00`, and the lowercase Prov statement ids `p0001`, all of
which are ground strings inside facts. Two files that both define a
constant would silently conflate identities in the merged pool, so v1
REFUSES the run whenever a row's files share any identity token (ALL fact
args regardless of case — fact args are ground strings; and uppercase rule
args only, since a lowercase rule arg is a VARIABLE and `x`/`y`/`z` are not
identity). The
refusal is belt-style: shared `refuse_run()` removes this run's results +
grades, never opens the summary, exits 1 — a partial receipt over a
mis-merged pool is as wrong as a vacuous one (OC-049 discipline). A
duplicate path or empty segment refuses the same way. Escape hatch:
**`--merge-shared-ids`** asserts the overlap is intentional.

**The tension the build surfaced (why the flag is required, not
advisory).** String equality cannot distinguish a CONFLATION (TIME's `E00`
vs the Constitution's `E00` = different entities) from a JOIN (a chain
`Parent(Alice, Bob)` in file A + `Parent(Bob, Carol)` in file B shares
`Bob` BY CONSTRUCTION — that is what joining means; the first 3b demo
fixture was refused by its own guard for exactly this reason). Heuristics
that try to classify tokens (prefix patterns, declaration allowlists)
would be tuning without ground truth. v1 therefore makes every
shared-token merge an **explicit human assertion** (`--merge-shared-ids`)
rather than a guess; the refusal message names the offending token so the
assertion is informed. The mechanical future — intake-side namespace
declarations (per-corpus id prefixes) that let the guard accept namespaced
merges without the flag — is now **SHIPPED** (Oct 13, 2026; see open item 4
below). The declaration is a STRUCTURAL assertion, not a token-shape
heuristic: `Namespace(ns)` + prefix-disjoint ids is verified (a bare
minted-shaped id inside a declared file is refused), so the guard's trust is
earned, not guessed. `--merge-shared-ids` remains the escape hatch for an
intentional same-namespace / overlap merge.

**Honest scope (what 3b v1 does NOT deliver).**

1. **Vocabulary alignment — SHIPPED (Nov 2, 2026; §10 open edge closed).**
   A claim written in corpus A's id space now matches corpus B's facts via
   the cross-vocabulary claim bridging layer in `include/truth_engine.h`.
   `truth_claim_bridge()` resolves claim argument surfaces (natural-language
   strings) to KB entity ids through `MentionText(e, surface)` declarations,
   using the shared `mention_sim_dice` bigram-Dice kernel (threshold 0.85,
   same as #8 Assumed Differences). Honest-decline contract: no `MentionText`
   declarations → decline; no match ≥ threshold → decline; ambiguous top score
   (tie between two+ entities) → decline; bare minted-id surfaces are skipped
   (already resolved). Wired into `src/truth_verify.c` after the E2 semantic
   fallback: if the verdict is still UNKNOWN and the claim's args are
   natural-language surfaces, bridging runs and re-checks the structural match
   against bridged entity ids — a match flips the verdict to SUPPORTS with
   basis `cross_vocab_bridge`. 5 unit tests in `src/truth_engine_test.c`
   (`test_cross_vocab_bridge_*`) cover the decline contract and positive
   resolve. The diagnostic `kb_vocab_align()` (shipped Oct 17, 2026) remains
   as a dbg-only consistency report over the merged pool.
2. **Startup validation — SHIPPED (Oct 14, 2026; §13 open item 2 closed).**
   `src/truth_verify.c` runs a startup KB pre-pass BEFORE any output is
   opened: every countable row's `kb_path` is split, duplicate-checked, and
   resolved through a `KbCache` (every DISTINCT `.tl` file read + parsed
   exactly once per run — the per-row re-parse cost on shared-KB corpora is
   gone; the dbg log's `kb parse:` lines make the count observable: TIME 69
   rows → 1 parse) and guarded by the SAME `kb_row_guard` the per-row load
   uses (shared `row_countable`-style discipline: pre-pass and loop can never
   disagree). Stated semantics change: a §13 structural refusal (empty
   segment / duplicate path / shared constants without `--merge-shared-ids` /
   false|same|malformed namespace) is now a clean exit 1 that creates NO
   artifact — and therefore a PREVIOUS receipt at the output paths SURVIVES
   (v1 truncated it on `fopen` and then removed it). Missing/unparseable
   files stay ROW-SKIPPABLE (rc 0), not refusals; the OC-049 vacuous pre-scan
   still fails first, cheaper. Receipts `archive/scratch_20261004/_pp_*`:
   byte-identity 6/6 vs live (fever/hallumix/time/constitution/extclaim/
   demo results+summary), negative suite 45/45 (7 refusal cases × incumbents
   intact + clean-slate zero-artifacts + message, `--merge-shared-ids` join
   passes, output==manifest collision refused), cache reuse (TIME 1 parse
   for 69 rows, FEVER 60/60 on per-claim KBs), build 0 errors / 27 baseline
   warnings / 0 in truth_verify.c.
3. **Tooling — SHIPPED (Oct 18, 2026).** `tools/truth_ingest.py` merge mode
   (`--merge-dir <dir>` + `--kb <csv> <ns> ...`) emits per-KB namespaced `.tl`
   files plus a `manifest.tsv` whose `kb_path` is the `;`-list, so intake
   tooling writes `;`-lists directly (§10; fixtures:
   `archive/scratch_20261004/_mk_3b_fixtures.py`).
4. **Namespace declarations — SHIPPED (Oct 13, 2026; design §13 open
   item 4 closed).** The §13 "mechanical future": intake-side per-corpus id
   prefixes + a `Namespace(ns)` declaration, so the guard accepts a
   cross-document merge of DISTINCTLY-namespaced files **without**
   `--merge-shared-ids`. `tools/truth_ingest.py` / `truth_extract_validate.py`
   `--namespace <ns>` prefixes every minted id (`ns_E00`, `ns_T01`, `ns_S1`,
   `ns_P0001`, `ns_D00`) and emits `Namespace(ns).`; `validate_namespace`
   rejects non-identifiers, bare-minted-id shapes (`E05`-style), and >16-char
   tokens (so prefixed ids stay inside the engine's 24-byte buffers).
   `load_kb_list()` (src/truth_verify.c): when a row's files **all** declare a
   namespace and the namespaces are **pairwise distinct**, it verifies each
   declaration (no bare minted-shaped id inside — `token_is_bare_minted_id` /
   `prog_find_bare_id`; a false declaration is refused, it would smuggle
   unprefixed identity behind the gate) and **skips the v1 shared-token
   refusal** — a remaining shared token is then shared §4 vocabulary (relation
   / class / tier names), never a conflation. Same namespace in two files,
   mixed declared/undeclared, or no declarations → the v1 loop (and the flag)
   unchanged, byte-for-byte. `Namespace` is registered in `is_meta_rel`
   (never E2 domain evidence) and in #6's declarative-skip list (its arg is
   not an entity). Engine 326 → **332** (+6 `test_namespace_registration`,
   OC-007 discipline). Receipts `archive/scratch_20261004/_ns_*`: the
   council;senate merge (distinct ns) is accepted with **no flag** (mc1
   SUPPORTS, debug log "namespace gate: distinct declarations … shared-token
   check skipped"); false-ns / same-ns / malformed (double decl) each refuse
   with zero artifacts; demo re-ingest without the flag is **byte-identical**;
   FEVER re-run byte-identical; C2 template `--namespace` emits one decl + all
   prefixes + zero bare ids, C2 negative suite 15/15.


**Receipts (all `archive/scratch_20261004/`, Oct 4, 2026).** Cross-file
derivation with NO flag: rule-only KB `;` fact-only KB →
`Grandparent(Alice,Carol)` SUPPORTS, basis `rule_derived_support` (2/2
correct, exit 0) — impossible with either file alone. Refusal without the
flag: chain `a;b` (shared `Bob`) → exit 1, `SHARED IDENTITY ... Bob`,
zero artifacts; duplicate `a;a` → exit 1, zero artifacts. With
`--merge-shared-ids`: the same chain row → SUPPORTS (the join works once
asserted). Byte-identity + grade checks + engine as above; the OC-049
belt now shares `refuse_run()` with the §13 refusals (belt message wording
updated, semantics identical).
