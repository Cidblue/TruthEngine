# Truth Algorithm Feasibility & Market Niche Research

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


_Aug 28, 2026. Research note answering: (1) is a "Truth Algorithm" using the Data
Series feasible with the Tensor Logic framework? (2) what tests/benchmarks exist
for truth algorithms? (3) what ML/AI market niches are underserved?_

---

## 1. Executive Summary

A **general** truth algorithm (arbitrary claim → true/false) is NOT feasible —
that is the entire open problem of fact verification and even SOTA systems fail
on long-form, multi-document grounding. But a **structural** truth auditor —
formalizing the Data Series outpoints (omitted data, altered sequence, dropped
time, added falsehood, wrong source, mixed scopes...) as computable checks over
a fact knowledge base — IS feasible, is genuinely differentiated (no one is
doing it), and maps directly onto the TL framework we just finished
(`tl_lang.h` Datalog KB + forward/backward chaining + `TlSparseRel` exact
relations + dense embedding layer).

**The market evidence says the crowded part is semantic hallucination detection
(short-form RAG); the open part is structural consistency (long-form,
multi-document, temporal, cross-source).** The Data Series is precisely a
structural taxonomy.

## 2. State of the Art (verified Aug 28, 2026)

### Benchmarks that DO exist (the user asked; there are many)

| Benchmark                        | Task                                      | Notes                                                                                    |
| -------------------------------- | ----------------------------------------- | ---------------------------------------------------------------------------------------- |
| TruthfulQA                       | Imitative falsehoods (closed-book)        | Still the standard truthfulness eval; used by 2026 papers                                |
| HaluEval 2.0                     | Hallucination in QA/summarization         | Active in 2026 papers                                                                    |
| FaithDial                        | Faithful dialogue                         | Standard grounding eval                                                                  |
| FEVER / FEVEROUS                 | Claim vs. Wikipedia evidence              | Fact verification w/ structured+text evidence (FEVEROUS)                                 |
| SciFact / LIAR                   | Scientific / political claim verification | Domain-specific                                                                          |
| **HalluMix** (2025, Quotient AI) | Real-world hallucination detection        | 6,500 examples, long-form + multi-document; **found even the best detectors fail there** |
| RuleWeaver (EMNLP 2026)          | Rule-centered scenario reasoning          | LLMs weak on rule application — relevant to outpoint rules                               |

### The competitive landscape (crowded = avoid head-on)

OSS/commercial hallucination detectors: Vectara HHEM-2.1, Patronus Lynx,
Aimon HDM-1, CVS UQLM, LettuceDetect v2, Dingo, plus activation-geometry
approaches (SAE-based, Fisher-spectral). Enterprises cite hallucinations as the
#1 blocker to RAG production deployment (Vectara's stated motivation). All of
these are **semantic**: NLI / consistency scoring / internal-activation probes.
**None check structural integrity** (completeness, sequence, time, source
consistency, contradiction graphs).

### The documented gap

HalluMix authors: "Most existing benchmarks focus on synthetic or short-form QA
data... even the best struggled with long-form content and multi-document
grounding — precisely where hallucinations tend to be most harmful." Long-form
and multi-document failures are largely STRUCTURAL (missing context, shuffled
order, dropped provenance, cross-document contradiction) — exactly outpoint
territory.

## 3. Feasibility: Applying the Data Series

### What is computable today (with the existing TL framework)

| Outpoint (Skill 1)          | Computable check                                                | TL mechanism                                                |
| --------------------------- | --------------------------------------------------------------- | ----------------------------------------------------------- |
| Added falsehood             | Claim contradicts or is absent from KB                          | `tl_kb_query` backward chaining; `TlSparseRel.has`          |
| Omitted data                | Expected fields/relations missing vs. schema or closure         | Forward-chaining closure vs. observed facts (missing = gap) |
| Dropped time                | Timestamp fields absent where required                          | KB field-presence rules                                     |
| Altered sequence            | Event order violates timestamp/dependency order                 | Temporal ordering rules in the KB                           |
| Wrong source                | Source credibility inconsistent with track record               | Source-credibility relation + Skill 10 factors as KB rules  |
| Mixed scopes                | Category confusion across a relation                            | Relation-typing rules                                       |
| Cross-check failure         | Two sources assert conflicting facts                            | Contradiction query over multi-source KB                    |
| Fixed ideas / assumed truth | Claim derivable ONLY from a single source with no corroboration | Provenance-counting rules                                   |

Not computable (human-judgment outpoints): evaluation of "importance,"
"seniority," motive — keep as human-in-the-loop outputs, not gates.

### Difficulty ratings

1. **Structural outpoint auditor over STRUCTURED corpora** (records, logs, KGs,
   databases) — **Medium, 2–4 weeks to prototype.** The KB, chaining engines,
   and exact sparse relations already exist and are validated (256/256). Work =
   outpoint rule library in TL syntax + a claim/record ingestion format + a
   report with confidence levels (Skill 12). No ML training needed — this is
   the D1 "no ledger / exact" path.
2. **Synthetic outpoint-injection benchmark** — **Low, 1 week.** Take a clean
   structured corpus, inject each outpoint type programmatically (drop a
   timestamp, swap sequence, add contradiction, omit a field), measure
   detection rate. This is OUR test — none exists anywhere — and it follows the
   project's established eval methodology (cf. the noise-floor work, Test 41).
3. **Free-text front end** (claim extraction from prose) — **Hard.** Needs an
   LLM or trained relation-extraction model; out of scope for pure-TL C, but an
   external LLM can be the front end with TL as the verification back end.
4. **Competing head-on in semantic hallucination detection** — **Hard and
   crowded.** Do not.

### Why the TL framework is the right engine

- Exact Boolean fact store + rule chaining = contradiction and closure checks
  with NO noise floor (sparse path exact at N=256; dense path exact below the
  sqrt(M/D) floor — both documented in lessons_standard.md).
- Dense embedding layer (TlDB3) = the analogical/similarity layer for
  near-duplicate and paraphrase consistency, with the temperature knob for
  crisp-vs-soft verdicts (D2).
- Program-structured learning (§3.3) = the path if we ever LEARN outpoint
  weights from labeled audit data.
- The Data Series skills (1–13) are already a formal taxonomy — the design doc
  work (turning human heuristics into typed rules) is mostly done.

## 4. Market niches (evidence-based)

1. **Structural RAG-corpus / knowledge-base auditing** (OPEN): pre-deployment
   audit of the corpus itself — contradictions, temporal violations, missing
   provenance — before the LLM ever queries it. Dingo touches data quality but
   shallowly; nobody does outpoint-style structural auditing.
2. **Long-form / multi-document grounding verification** (OPEN, documented
   gap): the HalluMix finding. Position as the structural layer UNDER semantic
   detectors (complementary, not competitive).
3. **Claim-level audit trails for regulated industries** (OPEN): compliance
   (finance, health, legal) needs per-claim provenance + consistency evidence,
   not just a hallucination score. Exact symbolic KBs are auditable by design —
   an LLM probe is not.
4. **Temporal-consistency auditing** (OPEN, nobody): dropped time / altered
   sequence detection over event streams and versioned documents.
5. (CROWDED — avoid): short-form RAG answer hallucination scoring; LLM-judge
   evals; activation-probe detectors.

## 5. Recommendation

**Build the "Data Series Engine": a structural truth auditor.**

- Phase A (1 week): synthetic outpoint-injection benchmark over a structured
  demo corpus (reuse the Exp 12 KB shape: entities, relations, timestamps,
  sources).
- Phase B (2–4 weeks): outpoint rule library in TL syntax; detection report
  with per-outpoint type + confidence.
- Phase C (optional): dense-layer analogical consistency + external-LLM front
  end for free text; position under (not against) semantic detectors.
- This is a NEW program (not a reopening of the closed TL Parser Program); it
  consumes the framework as-is. It also gives the framework its first
  real-world application domain — the strongest possible validation.

## 6. Sources

- arXiv cs.CL recent listings (Aug 28, 2026): active hallucination-detection
  papers evaluate on TruthfulQA / HaluEval 2.0 / FaithDial.
- Hacker News (Algolia API, "hallucination detection", 103 stories 2024–2026):
  Vectara HHEM, Patronus Lynx, Aimon HDM-1, CVS UQLM, LettuceDetect, Dingo,
  HalluMix (quotient-ai/hallumix, arXiv:2505.00506), Sphynx fuzz-testing.
- Internal: skills/01–13 (outpoint taxonomy), docs/Tensor_Logic_Research.md,
  docs/Next_Steps.md, evals/current/TL_Parser_Program.md (closed).
