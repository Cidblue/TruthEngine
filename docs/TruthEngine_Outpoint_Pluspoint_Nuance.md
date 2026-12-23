# TruthEngine Outpoint & Pluspoint Nuance Reference

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


_Aug 29, 2026. Comprehensive reference for all 14 Data Series outpoints and 14
pluspoints as computable checks over a structured fact KB. Purpose: guide rule
development, ingestion design, and confidence calibration for real-world data._

**Source:** skills/01 (Outpoint Recognition) · skills/02 (Pluspoint Recognition) ·
skills/03-08 (Evaluation Methodology) · Data Series 1R, 2, 2-1, 4, 5, 6, 7, 8,
9, 10, 11, 12, 13, 15, 18, 19, 20, 22, 23, 25, 29, 30, 34, 36, 37, 38, 39,
40, 41, 42, 44, 45, 46, 50

**Related:** [TruthEngine_Design.md](TruthEngine_Design.md) ·
[../evals/current/TruthEngine_Program.md](../evals/current/TruthEngine_Program.md) ·
[skills/01_outpoint_recognition.md](../skills/01_outpoint_recognition.md) ·
[skills/02_pluspoint_recognition.md](../skills/02_pluspoint_recognition.md)

---

## 0. Fundamental Law

**SANITY IS THE ABILITY TO RECOGNIZE DIFFERENCES, SIMILARITIES AND IDENTITIES.**

This law is the foundation of all outpoints and pluspoints. The 3 "Anatomy of
Thought" outpoints (6, 7, 8) are direct violations of this law. Every other
outpoint is a downstream consequence of failing to apply it correctly.

**For the TruthEngine:** This means the KB must be able to represent and compare
entities, relations, and their attributes. The TPR/Tensor Logic foundation
(design doc §1, D4) provides this: embeddings capture similarity/identity, and
the index structure preserves differences.

---

## 1. OMITTED DATA (Opposite: Related Facts Known / Adequate Data)

**Exact DS name:** Omitted Data (Omitted Fact)

**Definition:** An omitted anything — person, terminal, object, energy, space,
time, form, sequence, or entire scene. Anything that should be there and isn't.

**Key nuance — most overlooked outpoint:**

- It isn't there to attract attention (you can't see what's absent).
- When an analysis fails to find a Why, the real clue is usually an omission.
- The biggest "omitted data" is the whole scene itself — if you don't know what
  the scene should look like, you miss most outpoints.
- **"The scene is missing, so data is mis-classifies."** This links Omitted
  Data directly to Incorrectly Included Datum — when the scene is unclear,
  things get put in the wrong place.

**Real-world manifestations:**

- A financial report missing a line item that should be there
- A news article omitting key context (who, when, where)
- A dataset missing required fields (e.g., no timestamp on a transaction)
- An event sequence missing intermediate steps
- A person/entity that should be mentioned but isn't

**Detection approach (structural):**

1. Schema completeness scan: compare Prov records against the expected schema
   for each relation. Missing ProvArg2 where most records have it → omission.
2. Cross-reference scan: if entity A is related to B, check that B's record
   also references A (bidirectional completeness).
3. Temporal gap scan: if events are expected at regular intervals, flag gaps.

**Detection approach (semantic):**

- Corroboration: does the fact appear in other sources? If a major event is
  only reported by one source and all others omit it, that's suspicious.
- Expected content: for known event types, check that expected fields are
  present (a "marriage" record should have two parties, a date, a location).

**Confidence scoring:**

- High (1.0): structural absence (Prov field missing where schema expects it)
- Medium (0.7): semantic omission (field present but content is vague/empty)
- Low (0.3): suspected omission (gap in sequence, but could be legitimate)

**False positive risks:**

- Not all relations have the same arity — a 2-arg relation vs a 3-arg relation
  is not an omission, it's a different relation
- Optional fields: some fields may be legitimately absent (e.g., a person may
  not have a middle name)
- Data may exist but not yet be ingested (staleness vs omission)

**Pluspoint pair — Related Facts Known:** All relevant facts are present. No
sectors of omitted data that would influence the situation. Detection: the
absence of omission findings across all expected dimensions.

**Pluspoint pair — Adequate Data:** Enough data exists to make a decision. This
is slightly different from Related Facts Known — it's about sufficiency, not
completeness.

---

## 2. ALTERED SEQUENCE (Opposite: Events in Correct Sequence)

**Exact DS name:** Altered Sequence

**Definition:** Things, events, objects, sizes in a wrong sequence. Doing step
two before step one. The basic outness is **no sequence at all**.

**Key nuance:**

- Sequence means linear travel through space or time or both.
- Altered sequence leads to fixed ideas and disassociation.
- In investigation, trouble with visualizing sequences leads to wrong answers.

**Real-world manifestations:**

- A news report describing effects before causes
- A process document with steps in wrong order
- A timeline where a response precedes the event it responds to
- A parent's birth year after the child's birth year
- A dependency installed after the program that uses it

**Detection approach (structural):**

1. Temporal ordering: for domain relations with time arguments, check that
   the time ordering respects domain rules (e.g., ParentAt(A,B,T1) +
   ParentAt(B,C,T2) requires Before(T1, T2)).
2. Dependency ordering: if R1 must precede R2 (domain rule), check timestamps.
3. BeforeC transitive closure: use the derived BeforeC relation to verify
   ordering constraints across chains.

**Detection approach (semantic):**

- Physical causality: an effect cannot precede its cause
- Logical prerequisites: a degree cannot be earned before the courses are taken
- Narrative consistency: a story where the resolution appears before the conflict

**Confidence scoring:**

- High (0.9-1.0): explicit temporal contradiction (T2 before T1 when domain
  requires T1 before T2)
- Medium (0.6): inferred sequence violation (based on domain knowledge)
- Low (0.3): possible sequence ambiguity (events could be concurrent)

**False positive risks:**

- Concurrent events: two events at the same time are not altered sequence
- Different timelines: events in different contexts may have different orderings
- Approximate timestamps: "about the same time" doesn't imply ordering
- Circular dependencies: some processes are iterative, not linear

**Pluspoint pair — Events in Correct Sequence:** Events are in actual sequence.
The proper order of actions is maintained. Detection: temporal checks pass,
BeforeC constraints satisfied, no domain rule violations.

---

## 3. DROPPED TIME (Opposite: Time Noted)

**Exact DS name:** Dropped Time

**Definition:** Time that should be noted and isn't. A special case of omitted
datum with a peculiarly ferocious effect.

**Key nuance:**

- A news bulletin from 1814 and one from 1922 read consecutively without time
  assigned produces otherwise undetectable madness.
- The true opposite of Dropped Time is the pluspoint "Time Noted" — NOT "Added
  Time" (which is a different outpoint). Each outpoint/pluspoint pair forms its
  OWN scale.
- Dropped Time = a time that should be noted and isn't (absence).

**Real-world manifestations:**

- A news article reporting "recent riots" without a date
- A data record with no timestamp
- A historical claim without a year ("studies show...")
- A transaction record missing the transaction date
- An event described in present tense that actually happened years ago

**Detection approach (structural):**

1. Schema completeness: ProvTime missing where the relation's schema expects it.
2. Temporal density: if most records of a type have timestamps, flag those
   that don't.
3. Content analysis: temporal references in text ("yesterday", "last year")
   without specific dates.

**Confidence scoring:**

- High (1.0): ProvTime missing where schema requires it
- Medium (0.7): temporal reference is vague ("recently", "soon")
- Low (0.3): timestamp present but imprecise ("2024" instead of "2024-03-15")

**False positive risks:**

- Some relations are inherently atemporal (logical facts, definitions)
- Timestamp may be in a different field (date vs time)
- Real-time data may not have timestamps yet (streaming)
- Privacy redaction: timestamps may be intentionally removed

**Pluspoint pair — Time Noted:** Time is properly noted. Events have their
correct time context. Detection: all temporal relations have appropriate
timestamps, temporal references are specific and accurate.

---

## 4. FALSEHOOD (Opposite: Data Proven Factual)

**Exact DS name:** Falsehood

**Definition:** Data that is not factual. A false being, terminal, act,
intention — anything that seeks to be what it isn't. When you hear two facts
that are contrary, one is a falsehood or both are.

**Key nuance:**

- Fiction that does not pretend to be anything else is NOT a falsehood.
- The test of a falsehood is: "Is this factual?" — not "Is this opinion?"
- Falsehood detection requires a reference point (the Ideal Scene).
- **When two facts are contrary, one must be false.** This links Falsehood
  directly to Contrary Facts.
- Falsehood is the MOST COMMONLY DETECTED outpoint in real-world data because
  it manifests as any claim that doesn't match reality.

**Real-world manifestations:**

- A claim that contradicts established facts
- A statistic that doesn't match the source data
- A quote attributed to someone who never said it
- A description that doesn't match the actual event
- A prediction that was made after the fact (retroactive falsehood)

**Detection approach (structural):**

1. Contradiction scan: use `tl_kb_contradictions` to find (P, !P) coexistence.
2. Cross-source corroboration: a fact asserted by one source but contradicted
   by multiple others.
3. Domain constraint violation: a claim that violates physical laws or
   established domain knowledge.

**Detection approach (semantic):**

- Fact-checking against authoritative sources
- Internal consistency: does the claim contradict other claims in the same
  document?
- Plausibility: does the claim fall within expected ranges?

**Confidence scoring:**

- High (1.0): explicit contradiction (P and !P both in KB)
- High (0.9): contradicts multiple authoritative sources
- Medium (0.7): contradicts a single source
- Low (0.4): implausible but not directly contradicted

**False positive risks:**

- Perspective differences: "The glass is half full" vs "half empty" — same
  fact, different framing
- Outdated information: a fact that was true but is no longer true
- Measurement error: different instruments give different results
- Semantic ambiguity: same words, different meanings

**Pluspoint pair — Data Proven Factual:** Data is true and valid. Not falsehoods.
Also covers Contrary Facts (two contradictory statements mean one is not
factual). Detection: claims are supported by evidence, no contradictions found,
sources corroborate.

---

## 5. ALTERED IMPORTANCE (Opposite: Correct Relative Importance)

**Exact DS name:** Altered Importance

**Definition:** An importance shifted from its actual relative importance, up or
down. Something assigned an importance greater or less than it has. A number
of things of different importances assigned a monotone of importance.

**Key nuance:**

- Up-shifting: making something more important than it is (hype, panic)
- Down-shifting: making something less important than it is (minimization,
  dismissal)
- Monotone: treating all things as equally important (flattening)

**Real-world manifestations:**

- A news headline that overstates a finding ("X causes cancer" when the study
  shows a weak correlation)
- A risk assessment that underestimates a known threat
- A document that gives equal weight to a major finding and a trivial detail
- An executive summary that emphasizes minor points and buries the main finding
- Social media amplification of a minor event to appear major

**Detection approach (structural):**

1. Importance-weight analysis: compare the prominence given to a fact (position
   in document, frequency of mention) against its actual significance.
2. Source credibility weighting: a claim from a low-credibility source given
   high prominence.
3. Comparative weight: check that major events get more coverage than minor
   ones.

**Detection approach (semantic):**

- Proportionality: does the response match the magnitude of the event?
- Contextual importance: is this fact important in the current context?

**Confidence scoring:**

- Medium (0.6): importance weighting is subjective
- Low (0.3): requires domain knowledge to assess relative importance

**False positive risks:**

- Importance is often subjective and audience-dependent
- Editorial judgment: some emphasis is legitimate
- Cultural differences: what's important varies by culture
- Temporal shifts: importance changes over time

**Pluspoint pair — Correct Relative Importance:** The important and unimportant
are correctly sorted out. Detection: prominence matches significance, major
events get appropriate coverage.

---

## 6. ASSUMED "IDENTITIES" NOT IDENTICAL (Opposite: Identities Are Identical)

**Exact DS name:** Assumed "Identities" Are Not Identical

**Definition:** Things treated as the same when they are not. Two or more facts
or things that are merely similar are treated as identical.

**Key nuance:**

- This is a violation of the Fundamental Law: failing to recognize that things
  that look similar are actually different.
- "Merely similar" ≠ "identical" — conflating them is the outpoint.
- In data: treating two distinct entities as the same because they share some
  attributes.

**Real-world manifestations:**

- Two people with the same name treated as one person
- Two companies with similar names conflated
- A nickname and a formal name not recognized as the same entity
- Merge errors in data integration (duplicate records not merged, or
  non-duplicates incorrectly merged)

**Detection approach (structural):**

1. Entity disambiguation: check that entities with shared attributes are
   correctly distinguished.
2. Identity resolution: verify that references to the same entity use
   consistent identifiers.
3. Deduplication scan: find records that might be duplicates but aren't
   merged.

**Confidence scoring:**

- High (0.8): same name, different attributes (birth dates, locations)
- Medium (0.5): similar names, similar attributes (needs disambiguation)
- Low (0.3): possible alias or nickname variation

**False positive risks:**

- Legitimate aliases: one person, multiple names
- Name changes: marriage, legal name changes
- Transliteration variants: same name in different scripts
- Data entry variations: typos, abbreviations

**Pluspoint pair — Identities Are Identical:** Things with all characteristics
in common are recognized as identical. Detection: duplicate detection and
merging works correctly, same entities use consistent identifiers.

---

## 7. ASSUMED "SIMILARITIES" NOT SIMILAR (Opposite: Similarities Are Similar)

**Exact DS name:** Assumed "Similarities" Are Not Similar or Same Class of Thing

**Definition:** Things treated as similar when they are not. Two or more facts
or things that are different are treated as being of the same class.

**Key nuance:**

- This is the reverse of outpoint 6 — lumping different things together.
- In data: treating distinct categories as the same, misclassification.
- "Same class" errors: putting a time entity in a person slot.

**Real-world manifestations:**

- Categorizing a fish as a mammal because it lives in water
- Treating two different diseases with the same symptoms as the same disease
- Grouping incompatible data types (dates as numbers)
- A taxonomy that puts unrelated things in the same category

**Detection approach (structural):**

1. Class-constraint check: verify that entities in a relation's arguments
   match the expected class (E-type for person slots, T-type for time slots).
2. Type consistency: check that values in a field are of the expected type.
3. Taxonomy validation: verify that class membership is consistent with
   the classification hierarchy.

**Confidence scoring:**

- High (0.9): clear class mismatch (time entity in person slot)
- Medium (0.6): type inconsistency (string where number expected)
- Low (0.3): borderline classification (entity could belong to multiple classes)

**Pluspoint pair — Similarities Are Similar:** Things with something in common
are recognized as similar, not forced to be identical or different. Detection:
classification is consistent, similar things are correctly grouped.

---

## 8. ASSUMED "DIFFERENCES" NOT DIFFERENT (Opposite: Differences Are Different)

**Exact DS name:** Assumed "Differences" Are Not Different

**Definition:** Things treated as different when they are not. Two or more facts
or things that are identical are treated as different.

**Key nuance:**

- The semanticist's error: "no two things can ever be the same because they
  occupy different space" — this makes thought and communication impossible.
- In data: failing to merge duplicate records, or treating two references to
  the same entity as different entities.

**Real-world manifestations:**

- Duplicate customer records that aren't recognized as the same person
- Two identifiers for the same entity not linked
- "John Smith" and "J. Smith" not recognized as the same
- Parallel data silos with overlapping entities not reconciled

**Detection approach (structural):**

1. Fuzzy matching: find records with similar attributes that might be the same.
2. Transitive identity: if A=B and B=C, then A=C must hold.
3. Reference resolution: check that different mentions of the same entity
   use the same identifier.

**Confidence scoring:**

- High (0.8): same unique identifier but treated as different
- Medium (0.6): high attribute overlap (same name, same birth date, same address)
- Low (0.3): possible match (similar names, partial attribute overlap)

**Pluspoint pair — Differences Are Different:** Things that are totally unlike
are recognized as different. Detection: distinct entities are correctly
distinguished, no false merging.

---

## 9. WRONG TARGET (Opposite: Correct Target)

**Exact DS name:** Wrong Target

**Definition:** An incorrect selection of an objective to attempt or attack.
Mistaken identity, mistaken purposes or goals. Contains the element of
injustice.

**Key nuance:**

- Wrong Target = aiming at the wrong thing (the objective itself is wrong).
- Contains injustice: blaming the wrong person, attacking the wrong problem.
- The opposite direction from Wrong Source (Wrong Source = taking info from
  the wrong place; Wrong Target = aiming at the wrong place).

**Real-world manifestations:**

- Blaming a symptom instead of the cause
- Punishing the wrong person for an action
- A policy that addresses the wrong problem
- A search that returns irrelevant results
- A medical treatment for the wrong condition

**Detection approach (structural):**

1. Goal alignment: does the action align with the stated goal?
2. Causality check: is the target actually the cause of the problem?
3. Attribution verification: is the attributed agent actually responsible?

**Confidence scoring:**

- Medium (0.5): requires understanding of goals and causality
- Low (0.3): highly context-dependent

**Pluspoint pair — Correct Target:** The objective being attempted or attacked
is the correct one. Detection: goals, actions, and targets are aligned.

---

## 10. WRONG SOURCE (Opposite: Correct Source)

**Exact DS name:** Wrong Source

**Definition:** Information, orders, gifts, or materiel taken from the wrong
source. The opposite direction from Wrong Target.

**Key nuance:**

- Wrong Source = taking from the wrong place (the origin is wrong).
- Skill 10 (Source Credibility Assessment) is the systematic evaluation of
  this: Proximity, Competence, Motive, Consistency, Track Record.
- A "reliable source" data system is one to AVOID (DS 6) — Philby was a
  "reliable source" for 30 years while being a Russian spy.

**Real-world manifestations:**

- A news article citing a known propagandist as fact
- Medical advice from a non-medical source
- Financial advice from someone with a conflict of interest
- A quote taken out of context from an unreliable source
- Using Wikipedia as a primary source for scientific claims

**Detection approach (structural; v2, E3.5 scope a, Sep 2, 2026):**

The implemented detector (`audit_wrong_source` in `include/truth_engine.h`)
keys on DECLARED source standing, not on contradiction participation (the
pre-v2 rule — "any source that produced a ProvNeg is unreliable" — was DS
#11's prime-suspect heuristic wearing DS #10's name and never detected a
genuine wrong source). Standing is data, declared per corpus by two
extraction-level conventions (ours to emit):

1. `SourceRank(S, Ln)` — authority of source S, L1 highest (Skill-10
   Proximity/Competence/Track-Record collapsed to one axis for v1).
2. `RelReq(rel, Lm)` — asserting rel requires a source of level ≤ Lm.

Detection = an asserted fact (via its Prov row) cited from a source whose
authority level EXCEEDS the relation's requirement. The CONTRADICTION plays
no role: a sergeant countermanding a lieutenant's order is Wrong Source
whether or not anyone else ever speaks. DS #11 remains a separate, weaker
signal handled by Contrary Facts.

When either convention is absent the detector DECLINES (no finding) — naming
a wrong source requires standing evidence; missing conventions are an
extraction gap, not a signal. On FEVER/HalluMix today (no standing metadata)
Wrong Source is therefore "not yet producible" and reports 0 findings — the
honest state. E5 per-source track records are a future SourceRank source.

**Confidence scoring:**

- High (0.8): explicit rank violation against a declared RelReq.
- (Graded severity by violation margin is future work.)

**False positive risks:**

- RelReq set too low/high for the purpose (convention quality is our
  responsibility — the conventions are ours to get right).
- Context matters: a source authoritative for one relation may not be for
  another — RelReq is per-relation by design.
- Bias vs falsehood: a biased source is not necessarily a wrong source.

**Pluspoint pair — Correct Source:** Information taken from the correct source.
Detection: sources have good track records, claims are corroborated by
reliable sources, no conflicts of interest.

---

## 11. CONTRARY FACTS (Opposite: Data Proven Factual)

**Exact DS name:** Contrary Facts

**Definition:** Two statements made on one subject which are contrary to each
other. One must be false.

**Key nuance:**

- In interrogation, anyone giving two contrary facts becomes a prime suspect.
- In data analysis, one cannot offhand distinguish which is the false fact,
  so it becomes a special outpoint.
- **When you hear two contrary facts, at least one is a Falsehood.** This links
  Contrary Facts to Falsehood (outpoint 4).
- The coexistence of P and !P IS the contradiction signal.

**Real-world manifestations:**

- Two witnesses give conflicting accounts of the same event
- A source makes two statements that contradict each other
- A document contains incompatible claims
- A dataset with two records that cannot both be true

**Detection approach (structural):**

1. Explicit contradiction: `tl_kb_contradictions` finds (P, !P) coexistence.
2. Implicit contradiction: two facts that cannot both be true given domain
   constraints (e.g., "John was in Paris" and "John was in London" at the
   same time).
3. Self-contradiction: a single source makes contradictory claims.

**Confidence scoring:**

- High (1.0): explicit P and !P in KB
- High (0.9): implicit contradiction given domain constraints
- Medium (0.6): conflicting claims from different sources

**False positive risks:**

- Temporal variation: "John was in Paris" (Monday) and "John was in London"
  (Tuesday) — not a contradiction
- Perspective differences: "The meeting was productive" vs "The meeting was
  a waste" — subjective, not factual contradiction
- Context dependence: "The light is on" in different rooms

**Pluspoint pair — Data Proven Factual:** See outpoint 4.

---

## 12. ADDED TIME (Opposite: Expected Time Period)

**Exact DS name:** Added Time

**Definition:** The reverse of Dropped Time. Something taking longer than it
possibly could, or two events occurring at the same moment involving the same
person who could not have experienced both.

**Key nuance:**

- **NOT the reverse of Dropped Time in the sense of opposite mechanism** —
  Dropped Time = time that should be noted and isn't (absence). Added Time =
  a duration/feasibility violation (presence of an impossible duration).
- Formally: Duration(event) = Tend - Tstart compared against a feasible range
  for that event class. A difference far outside the looseness tolerance is
  the outpoint.
- Its check needs per-relation feasible-duration knowledge + tolerance bands.

**Real-world manifestations:**

- A journey that took impossibly long (San Francisco to Saigon by ship in 9
  days when it takes 2-3 weeks)
- An event that supposedly lasted 20 hours in a 10-hour window
- A person who was in two places at the same time
- A process that completed before it started (negative duration)

**Detection approach (structural):**

1. Duration feasibility: compare event duration against known feasible ranges.
2. Temporal overlap: check that a person/entity is not in two places at once.
3. Clock consistency: verify that start < end for all events.

**Confidence scoring:**

- High (0.9): physically impossible duration (negative, or exceeds speed of
  light)
- Medium (0.7): improbable duration (outside 3-sigma of expected range)
- Low (0.4): unusual but not impossible duration

**Pluspoint pair — Expected Time Period:** Events occur in the time one would
reasonably expect. Detection: durations fall within feasible ranges, no
temporal impossibilities.

---

## 13. ADDED INAPPLICABLE DATA (Opposite: Applicable Data)

**Exact DS name:** Added Inapplicable Data

**Definition:** Data that is in no way applicable to the scene or situation.
Often put there to cover up neglect of duty or mask a real situation. Usually
contains other outpoints like wrong target or added time.

**Key nuance:**

- This is the companion to Omitted Data — instead of something missing,
  something irrelevant is added.
- Often used as a distraction: overwhelming with irrelevant data to hide the
  absence of relevant data.
- "The scene is missing, so data is mis-applied."

**Real-world manifestations:**

- A report full of irrelevant statistics that never addresses the actual
  question
- A legal document with thousands of pages of irrelevant material (document
  dump)
- A response to a question that doesn't answer the question but provides
  lots of other information
- Irrelevant search results mixed with relevant ones

**Detection approach (structural):**

1. Relevance scoring: does the data relate to the scene/situation?
2. Query drift: does the content match the stated topic?
3. Noise ratio: what fraction of the data is irrelevant to the main topic?

**Confidence scoring:**

- Medium (0.6): relevance is often subjective
- Low (0.3): requires deep domain knowledge to assess applicability

**Pluspoint pair — Applicable Data:** The data presented applies to the matter
in hand. Detection: data is relevant, on-topic, addresses the actual question.

---

## 14. INCORRECTLY INCLUDED DATUM (Opposite: Data in Same Classification)

**Exact DS name:** Incorrectly Included Datum — Data Not in Same Classification

**Definition:** A datum belonging to one zone of data, location, or time is
inserted into another zone where it doesn't belong. Data from two or more
different classes of material are introduced as the same class.

**Key nuance:**

- **The companion outpoint to Omitted Data** — instead of something missing,
  something is wrongly included.
- "The scene is missing, so data is mis-classified." — when you don't know what
  the scene should be, you put things in the wrong place.
- A pig in a parlor: pigs belong to barns, pens, farms. Parlors belong to
  teacups, knickknacks, conversation.
- A switch intended for a house put into an airplane electrical system — cuts
  out at 30,000 feet due to the wrong metal.

**Real-world manifestations:**

- A time entity in a person slot (T02 where a person's name should be)
- A person entity in a time slot
- A source entity in a relation slot
- Mixing data from different classification levels (public data in a
  classified document)
- A datum from one time period inserted into another

**Detection approach (structural):**

1. Entity class check: verify that each argument's entity type matches the
   expected type for that relation position.
   - ParentAt/KnowsAt/LikesAt: args 1,2 should be E-type (person), arg 3 should
     be T-type (time).
2. Type consistency: check that all values in a field are of the expected type.
3. Classification level check: verify that data doesn't mix classification
   levels inappropriately.

**Confidence scoring:**

- High (0.9): clear class mismatch (time entity in person slot)
- Medium (0.6): type inconsistency
- Low (0.3): borderline classification

**False positive roles:**

- Role variation: a person can also be an organization representative
- Dual classification: some entities legitimately belong to multiple classes
- Context-dependent classification: the same entity plays different roles in
  different contexts

**Pluspoint pair — Data in Same Classification:** Data is correctly classified
into its proper body of data. Detection: all entities match expected classes,
no cross-class contamination.

---

## Outpoint Interdependency Map

Outpoints rarely occur in isolation. They form chains and clusters:

```
Omitted Data ←→ Incorrectly Included Datum (companion pair)
    ↓
Altered Importance (missing data makes importance harder to assess)
    ↓
Wrong Target (missing data leads to wrong conclusions)

Dropped Time → Altered Sequence (no time → no sequence)
    ↓
Added Time (if time is wrong, durations are wrong)

Falsehood ←→ Contrary Facts (two contrary facts = at least one falsehood)
    ↓
Wrong Source (falsehoods trace back to unreliable sources)

Assumed Identities ←→ Assumed Differences (conflation vs fragmentation)
    ↓
Assumed Similarities (classification errors)

Added Inapplicable Data → Omitted Data (irrelevant data hides missing data)
```

**Detection priority for the TruthEngine:**

1. Structural checks first (Omitted Data, Dropped Time, Incorrectly Included
   Datum, Altered Sequence) — these are deterministic and have high precision
2. Contradiction checks second (Contrary Facts, Falsehood via tl_kb_contradictions)
3. Semantic checks third (Wrong Source, Added Time) — require corroboration
   models and domain knowledge
4. Contextual checks last (Wrong Target, Altered Importance, Added Inapplicable
   Data) — require deep domain understanding

---

## Confidence Scoring Framework

| Confidence | Meaning                               | Example                                     |
| ---------- | ------------------------------------- | ------------------------------------------- |
| 1.0        | Deterministic — structural absence    | ProvArg2 missing where schema requires it   |
| 0.9        | Near-certain — explicit contradiction | P and !P both in KB                         |
| 0.8        | High — multiple independent signals   | Contradicted by 3+ sources                  |
| 0.7        | Good — single strong signal           | Contradicted by 1 source + domain violation |
| 0.6        | Moderate — inferred from context      | Temporal inconsistency with domain rules    |
| 0.5        | Uncertain — requires judgment         | Importance weighting seems off              |
| 0.4        | Weak — possible but unconfirmed       | Single uncorroborated source                |
| 0.3        | Speculative — needs investigation     | Possible omission, gap in data              |

---

## Real-World Ingestion Considerations

When ingesting real-world data (not synthetic benchmarks), expect:

1. **Messy provenance:** Real data often lacks uniform provenance. The Prov table
   convention (design doc §4.1) must be built during ingestion, not assumed.

2. **Implicit temporality:** Real data often has implicit time (publication date,
   data collection date) that must be made explicit.

3. **Entity resolution:** Real data has the full spectrum of identity problems
   (outpoints 6, 7, 8) — duplicate records, name variants, conflation.

4. **Noise and incompleteness:** Real data has gaps that are NOT outpoints
   (data wasn't collected, not that it was omitted). Distinguishing "not yet
   known" from "omitted" is critical.

5. **Scale:** Real-world datasets (FEVER: 185k claims) require the sparse path
   (`TlSparseRel`, design doc §6) — O(#tuples) memory, not O(N²).

6. **Source heterogeneity:** Real data comes from sources with varying
   credibility. Skill 10 factors must be computed from track records, not
   assumed.

7. **Semantic ambiguity:** Real language is ambiguous. The same statement can
   be factual, false, or opinion depending on interpretation.
