#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""
truth_extract_template.py — TruthEngine Phase C2: extraction-template generator.

Emits a fill-in template from a free-text source file. The template IS the
LLM-agnostic ingestion contract (docs/TruthEngine_Design.md section 7): any
LLM (Cline models, Dolphin via copy-paste, a future --backend HTTP client)
fills it; tools/truth_extract_validate.py validates the filled template and
emits .tl.

Usage (from the project root):
    python tools/truth_extract_template.py <textfile> <output_template.txt>
                                           [--max-claims N] [--id PREFIX]

Template format (filled by an LLM or human):
  - a META section: source file, extractor identity, confidence per claim
  - an ENTITIES section: raw surface names (minted to E-ids by the validator)
  - a TIMES section: ISO timestamps (minted to T-ids)
  - a SOURCES section: source labels (minted to S-ids)
  - an optional ORDERING section: BEFORE | arg1 | arg2 sequencing rules
    (both entities must appear in at least one CLAIM; a self-rule is
    rejected; an exact duplicate row is collapsed with a warning)
  - optional DECLARATIONS / CLASSES sections (Phase C2): the declared
    conventions — SourceRank / RelReq / Importance / Target / SchemaArg1 /
    ExpectedWindow / SameAs rows and EntityClass membership — emitted as
    declarations with no Prov rows, so a free-text source is auditable on
    the same dimensions a structured export is
  - a CLAIMS section (legacy v1): one claim per line,
        RELATION | arg1 | arg2 | TIME_REF | SOURCE_REF | negated? | confidence
                 [| END_REF [| time_prov_only [| modifier]]]
    where TIME_REF/SOURCE_REF/END_REF index the TIMES/SOURCES lists
    (0-based) and negated?/time_prov_only are y/n. Lines beginning with #
    are comments.
  - an optional SENSES section (word meanings): `WORD | SENSE_ID | GLOSS`.
    Any word can declare more than one meaning; ATOMS reference one declared
    sense that matches the atom PRED. No fixed word or homonym list.
  - an optional ATOMS section (v2 word-level claim atoms): one atom per line,
        PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT
    where PRED is one lemma word, SLOTS is `label=value;...` (non-time slots),
    TIME is the time-slot value/tense/date, MODS is `PRED@slot=value;...`,
    SENSE is an optional word-sense id or `-` (required when the word has
    multiple declared senses), and CONTEXT is the source sentence kept with
    the record. ATOMS and CLAIMS can be mixed.

The LLM role is lexicographer: it proposes tokens, lemmas, classes, senses,
and roles from context. It never outputs a verdict and never sees gold or
evaluation labels. The validator rejects unknown refs, fused predicate names,
arity problems, multi-word slot values, bad confidence values, malformed
declarations, and missing sections — with clear per-line errors — and writes
a rejection report alongside the output. The source's own text can be attached
for the grounding check with `--doc-texts <file.txt>`. IDs follow first-mention
order (entities and sources) or chronology (parseable times) — see each
section's instructions.
"""

import os
import sys

TEMPLATE_HEADER = """\
# ==================================================================
# TruthEngine extraction template — fill this in and validate with:
#   python tools/truth_extract_validate.py <filled_template> <output.tl>
# (add --doc-texts <file.txt> — one source-text chunk per line — to let the
#  grounding check compare the claims against the source's own words)
#
# The filled template is the ingestion contract: structured, auditable,
# LLM-agnostic. Instructions per section are inline (lines starting
# with ## INSTRUCTIONS). Delete the instruction blocks when done.
# ==================================================================

## LLM ROLE — LEXICOGRAPHER
## The LLM proposes tokens, lemmas, classes, senses, and roles from context.
## It never outputs a verdict and never sees gold or evaluation labels.
## Use one-word predicate lemmas; put prepositions and roles in named slots.

META:
source_file: {source_file}
extractor:   (who/what extracted this — model name, human, ...)
date:        (extraction date, ISO)
overall_confidence: (high | medium | low)

## INSTRUCTIONS — ENTITIES
## List every distinct thing mentioned (people, places, objects, orgs),
## one per line, EXACTLY as it appears in the text. They are minted to
## E-ids in the order the CLAIMS first mention them (E00 = the first
## entity mentioned) — the list order does not assign ids. Do not list
## times or sources here.

ENTITIES:
# (one entity name per line)

## INSTRUCTIONS — TIMES
## List every distinct time mentioned, one per line, ISO format
## (YYYY-MM-DD, with time, or a reduced-precision year/YYYY-MM which sorts
## before finer dates inside it). They are minted to T-ids chronologically
## when every referenced time parses, otherwise in first-reference order.
## Only times a CLAIM actually reads (TIME_REF/END_REF) are minted — the
## list is a menu, not a manifest. Keep it chronological anyway.

TIMES:
# (one ISO time per line)

## INSTRUCTIONS — SOURCES
## List every distinct source (document, speaker, outlet), one per line.
## S-ids are assigned in the order the CLAIMS first reference a source
## (S1 = the first source a claim names) — the list order does not assign
## ids.

SOURCES:
# (one source label per line)

## INSTRUCTIONS — ORDERING (optional)
## If the text states an explicit sequence ("X formed before Y released"),
## assert it here, one per line:
##   BEFORE | arg1 | arg2
## where arg1/arg2 are entity names EXACTLY as listed in ENTITIES (arg1
## happened first). Both must also appear in at least one CLAIM (so an
## entity id is minted for them). These ingested sequencing rules are
## emitted WITHOUT Prov rows — the Altered Sequence detector checks them
## against the evidence's own dating. A rule naming the same entity twice
## is rejected (a self-rule cannot be satisfied); an exact duplicate row is
## collapsed with a warning. Leave empty if the text states no orderings.

ORDERING:
# BEFORE | arg1 | arg2

## INSTRUCTIONS — DECLARATIONS (optional)
## The standards this corpus DECLARES — what the audit checks assertions
## AGAINST. One per line: RELATION | arg1 | arg2 [| arg3].
## Declarations are metadata, not evidence (they carry no provenance rows),
## and they are REJECTED unless well-formed — nothing is invented or
## repaired, so a typo can never become a finding:
##   SourceRank | <source> | L1..L5     source authority (L1 highest)
##   RelReq | <relation> | L1..L5        minimum authority the relation needs
##   Importance | <relation> | L1..L5    declared significance level
##   Target | <relation> | <entity>      the relation's objective subject(s);
##                                       repeat the row for a set
##   SchemaArg1 | <relation> | <Class>   entity class the relation's arg0 needs
##                                       (an ALIAS for SlotClass | rel | Arg1)
##   SlotClass | <relation> | <slot> | <Class>
##                                       class a slot requires (design §4.18);
##                                       <slot> is Arg1 (subject — #7's domain),
##                                       Arg2 (object) or Time (the temporal
##                                       slot) — Arg2/Time are #14's domain.
##                                       time/source/entity keep the engine's
##                                       lowercase structural spelling.
##   ExpectedWindow | <relation> | W<n> | W<m>   event-window bounds in
##                                       Before-chain steps ("W1 | W2" = 1..2;
##                                       min must not exceed max)
##   SameAs | <entity> | <entity>        two names for the same entity
##   TierAbove | <tier> | <tier>          order edge: the first tier outranks
##                                       the second (design §12.3 path 2 —
##                                       named tiers). A <tier> is an L-token
##                                       (L1..L5) OR a named-tier identifier;
##                                       order is taken by transitivity, so
##                                       TierAbove(A, B) + TierAbove(B, C)
##                                       makes A outrank C. Stack a NEW top by
##                                       TierAbove(NewTop, <current top>) — no
##                                       renumbering. A tier with no declared
##                                       path to another is INCOMPARABLE and the
##                                       detector declines (never fires).
## <source>/<entity> are raw names (spelled as in SOURCES/ENTITIES) or minted
## ids; naming something outside this extract is allowed — standing metadata
## — and mints a new id with a warning. Levels MUST be L-tokens and windows
## W-tokens (a bare numeral does not tokenize; it is a parse error).
## Leave the section empty if the source states no standards: a missing
## declaration makes the matching detector decline honestly, never fire.

DECLARATIONS:
# RELATION | arg1 | arg2 [| arg3]

## INSTRUCTIONS — CLASSES (optional)
## What kind of thing each entity is, one per line: name | class
##   name   a raw name EXACTLY as in ENTITIES, or a minted E-id.
##   class  an identifier (letters/digits/underscore, starting with a letter)
##          — "person", "Person" and "PERSON" all mean Person. Class names
##          are never mangled: a class that is not identifier-safe is
##          rejected. Classes feed the SchemaArg1 constraint check.
## Leave the section empty if the text gives you nothing to go on.

CLASSES:
# name | class

## INSTRUCTIONS — SENSES (optional; use for every word with more than one meaning)
## Declare each word meaning, one per line: WORD | SENSE_ID | GLOSS
##   WORD      predicate lemma word as used in ATOMS, one word.
##   SENSE_ID  identifier for the chosen meaning; unique across this template.
##   GLOSS     short meaning note (one word/underscore, e.g. unit_of_time).
## A word with more than one meaning gets one row per meaning with different
## SENSE_IDs. Any word can be declared; there is no fixed word list. In ATOMS,
## SENSE must name a declared row whose WORD matches PRED. If a word has more
## than one declared sense, an atom must choose one in SENSE.

SENSES:
# WORD | SENSE_ID | GLOSS

## INSTRUCTIONS — CLAIMS
## One claim per line, fields separated by " | ":
##   RELATION | arg1 | arg2 | TIME_REF | SOURCE_REF | negated | confidence
##   RELATION   single-word base relation identifier (e.g. Born, Competes);
##              first letter uppercased by the validator. A legacy fused
##              name (e.g. BornIn) is split at the first preposition token.
##   modifier   optional LAST field: the separate preposition/role phrase
##              (e.g. in, at, on, "at school"). Omit or "-" for none.
##   arg1, arg2 arg2 optional for unary relations (use "-" to omit).
##   TIME_REF   0-based index into your TIMES list, or "-" if none.
##   SOURCE_REF 0-based index into your SOURCES list, or "-" if none.
##   negated    y (explicitly negated claim) or n.
##   confidence high | medium | low — how sure the extractor is.
## Optional 8th/9th/10th fields — use them only when they apply:
##   END_REF    TIMES index closing the record's event window ("-" = open).
##              Requires TIME_REF. The window is measured in Before-chain
##              steps against a declared ExpectedWindow.
##   time_prov_only  y/n: the time dates the RECORD (prov level only — the
##              fact keeps its arity). Omit ("-" or "n") when the time is
##              part of the relation itself.
##   modifier   optional 10th field: separate preposition/role phrase
##              (in, at, on, "at school"); RELATION stays the base word.
## Max {max_claims} claims.

CLAIMS:
# RELATION | arg1 | arg2 | TIME_REF | SOURCE_REF | neg | confidence [| END_REF [| time_prov_only [| modifier]]]

## INSTRUCTIONS — ATOMS (v2 word-level claim atoms; optional, can be mixed with CLAIMS)
## One atom per line, fields separated by " | ":
##   PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT
##   PRED       one predicate lemma word (e.g. Born, Work, Actress). Fused
##              CamelCase names (IsActress, BornIn) are REJECTED.
##   ARITY      integer slot count, including the time slot when the frame has one.
##   SLOTS      non-time slots as label=value pairs joined by ";":
##              "subject=janet_leigh" or "subject=steve_ditko;in=school".
##              A slot value is ONE word (underscore allowed, e.g. new_york);
##              a repeated label lists coordinated constants; "-" = absent.
##   TIME       the time-slot value (tense word, date token) or "-" if absent.
##   MODS       modifier conditions as PRED@slot=value joined by ";", or "-".
##              Each modifier PRED is one word; slot value is one word.
##   SENSE      optional word-sense identifier from SENSES (e.g. SENSE_MINUTE_01)
##              or "-". Required when PRED has multiple declared senses; must
##              belong to the PRED word.
##   SOURCE_REF 0-based index into SOURCES, or "-".
##   NEGATED    y (explicit negation) or n.
##   CONFIDENCE high | medium | low.
##   CONTEXT    the source sentence kept with the record (last field; may contain " | ").
## The validator checks fused names, slot count vs arity, lexicon time frames,
## multi-word slot values, and sense references against SENSES. The LLM never
## outputs a verdict or sees gold labels.
## Max {max_claims} claims across CLAIMS and ATOMS.

ATOMS:
# PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT
"""


def build_template(source_path, max_claims=100):
    try:
        with open(source_path, "r", encoding="utf-8") as f:
            text = f.read()
    except OSError as e:
        print(f"ERROR: cannot read {source_path}: {e}", file=sys.stderr)
        return None
    # Keep the header short: first line of the text file as its label.
    label = text.strip().splitlines()[0][:80] if text.strip() else "(empty file)"
    return TEMPLATE_HEADER.format(source_file=source_path, max_claims=max_claims) + \
        f"\n# Source text first line: {label}\n"


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    src, out = argv[1], argv[2]
    max_claims = 100
    if "--max-claims" in argv:
        max_claims = int(argv[argv.index("--max-claims") + 1])
    content = build_template(src, max_claims)
    if content is None:
        return 1
    with open(out, "w", encoding="utf-8") as f:
        f.write(content)
    print(f"template -> {out}  (fill it, then: "
          f"python tools/truth_extract_validate.py {out} <output.tl>)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))