#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""
truth_extract_validate.py — TruthEngine Phase C2: filled-template validator.

Parses a filled extraction template (contract format from
tools/truth_extract_template.py), validates it, and — when everything passes —
emits a .tl corpus via the shared emitter in truth_ingest.py (same KB
conventions as tools/truth_ingest.py: natural facts + Prov rows + timeline).
The template path carries the same DECLARED CONVENTIONS the C1 intake does
(Phase 2): the optional DECLARATIONS / CLASSES sections plus the
`--doc-texts` flag, so a free-text source is auditable on exactly the
dimensions a structured export is (Phase C2, Sep 23, 2026).

On any error, writes a rejection report (<output>.rejections.txt) listing
every problem with its line number, prints the same to stderr, and exits 1.
The output .tl is written ONLY when there are zero errors (nothing silently
partial).

Usage (from the project root):
    python tools/truth_extract_validate.py <filled_template> <output.tl>
                                           [--doc-texts <file.txt>]
                                           [--namespace <ns>]

    --namespace <ns> (design §13, cross-document merges): mint every id
    under the per-corpus identity prefix <ns>_ and emit Namespace(<ns>) —
    the SAME machinery as the C1 intake's flag (shared emitter + resolvers),
    so both intakes accept and reject namespace arguments identically.
    Omit the flag and the output is byte-identical to a pre-namespace run.

Validation performed:
  - required sections present and non-empty (META, ENTITIES, TIMES, SOURCES,
    CLAIMS; TIMES/SOURCES may be explicitly empty only if no claim refers to
    them). ORDERING, DECLARATIONS and CLASSES are OPTIONAL:
      ORDERING     "BEFORE | arg1 | arg2" (E3.5 scope c part 2) — entities
                   that must appear in at least one CLAIM; rows go through
                   the SAME resolver as the C1 intake
                   (truth_ingest.resolve_ordering), so both intakes accept
                   and reject identically: a name no CLAIM uses is
                   rejected, a self-rule is rejected, an exact duplicate
                   row is collapsed with a warning. Emitted as
                   Before(e1, e2) sequencing facts WITHOUT Prov rows
      DECLARATIONS "RELATION | arg1 | arg2 [| arg3]" — the declared
                   conventions (Phase 2): SourceRank / RelReq / Importance /
                   Target / SchemaArg1 / ExpectedWindow / SameAs /
                   SourceTime. Rows are
                   resolved and rendered by the SAME resolver as the C1
                   intake (truth_ingest.resolve_declarations), so both
                   intakes accept and reject exactly the same rows; every
                   declaration is emitted WITHOUT a Prov row
      CLASSES      "name | class" — EntityClass membership for a name in
                   ENTITIES (a name no claim used is minted an id here) or
                   for a minted E-id
  - legacy CLAIMS field count 7, 8, 9 or 10:
        RELATION | arg1 | arg2 | TIME_REF | SOURCE_REF | negated | confidence
                 [| END_REF [| time_prov_only [| modifier]]]
    arg2 optional for unary relations; END_REF is a TIMES index closing the
    record's event window (requires TIME_REF; the window is measured in
    Before-chain steps against a declared ExpectedWindow); time_prov_only=y
    dates the RECORD, not the relation's arguments (the natural fact keeps
    its extraction arity, so 2-arg claims keep matching it)
  - optional SENSES section (word meanings): `WORD | SENSE_ID | GLOSS`.
    Any word can declare one or more senses; sense ids are unique and each
    belongs to one word. When SENSES is present, an atom SENSE must name a
    declared sense for that PRED, and a word with multiple declared senses
    must choose one. Without SENSES, SENSE stays a free-form identifier.
  - optional ATOMS section (v2 word-level claim atoms), 10 fields:
        PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT
    PRED is one word (fused CamelCase rejected), SLOTS is non-time
    `label=value;...` with one-word values, TIME is the time-slot value,
    MODS is `PRED@slot=value;...`, SENSE is optional, and CONTEXT is the
    source sentence kept with the record. ATOMS uses the shared Target 3
    atom checks (slot count vs arity, lexicon time frames, fused names,
    multi-word slot values). CLAIMS and ATOMS can be mixed.
  - RELATION / PRED: identifier after normalization; not reserved
    (Prov/Before/... machinery)
  - arg1/arg2 and atom slot values must appear in the ENTITIES list
    (unknown-entity rejection; catch entity-name drift between sections)
  - TIME_REF / SOURCE_REF / END_REF: "-" or a valid 0-based index into
    TIMES/SOURCES
  - neg / time_prov_only fields: y/n; confidence: high/medium/low
  - claims count <= template max (100 by default; the template says so)
  - declarations are REJECTED, never repaired (the intake must not invent or
    mangle a standard the caller did not state — OC-038)

Stdlib only. Run from the project root.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from truth_ingest import (ATOM_CORE_SLOTS, IngestError, emit_tl, map_atom_record,
                          mint_ids, normalize_atom_constant, normalize_class,
                          parse_iso, parse_sense_entry, resolve_declarations,
                          resolve_ordering, validate_atom_record,
                          validate_records, validate_namespace)

MAX_CLAIMS = 100
# ORDERING, DECLARATIONS and CLASSES are optional (E3.5 scope c part 2;
# Phase C2): parsed when present, never required. All other sections are
# mandatory.
SECTIONS = ("META", "ENTITIES", "TIMES", "SOURCES", "ORDERING",
            "DECLARATIONS", "CLASSES", "SENSES", "CLAIMS", "ATOMS")
REQUIRED_SECTIONS = ("META", "ENTITIES", "TIMES", "SOURCES")
# At least one of CLAIMS (legacy) or ATOMS (v2) must be present; checked
# after parse_template so an ATOMS-only template is valid.
CONFIDENCES = {"high", "medium", "low"}
# time_prov_only is a y/n flag like neg; "-" and empty mean "absent/false".
PROV_ONLY_VALUES = {"y": True, "n": False, "-": False, "": False}


def strip_where(msg, prefix):
    """Drop the intake-style location prefix from an IngestError message.

    truth_ingest's resolver prefixes its errors with the location it was
    given; the validator reports the template line itself, so the prefix is
    redundant in the rejection report.
    """
    return msg[len(prefix):] if msg.startswith(prefix) else msg


def parse_template(text):
    """Split template text into sections. Returns {name: [(lineno, line)]}."""
    sections = {}
    current = None
    for ln, raw in enumerate(text.splitlines(), start=1):
        line = raw.rstrip()
        m = re.match(r"^([A-Za-z]+):\s*$", line)
        if m and m.group(1) in SECTIONS:
            current = m.group(1)
            sections.setdefault(current, [])
            continue
        if current is not None:
            sections[current].append((ln, line))
    return sections


def section_items(entries):
    """Non-blank, non-comment lines of a section."""
    return [(ln, s) for ln, s in entries
            if s.strip() and not s.strip().startswith("#")]


def meta_value(entries, key):
    for _, s in section_items(entries):
        if ":" in s:
            k, v = s.split(":", 1)
            if k.strip().lower() == key:
                return v.strip()
    return None


def validate_template(text, namespace=None):
    """Validate a filled template. Returns a result dict:

      records      ingest-format record dicts (empty when errors)
      errors       list of (lineno, message) — nothing is written on any error
      meta_notes   human-readable summary strings for the .tl header
      ordering     [(a_id, b_id)] resolved sequencing pairs (no Prov rows)
      declarations [{"relation", "args"}] resolved rows (no Prov rows)
      classes      {minted id: declared class} for the emitter's override
      times/sources  raw lists minted from the claims (ids in the records)
      warnings     caller-facing notes (ids minted for names outside claims)

    namespace (design §13): threaded to the SAME shared mint/resolvers the
    C1 intake uses — both paths accept and reject identically.
    """
    errors = []
    sections = parse_template(text)

    for sec in REQUIRED_SECTIONS:
        if sec not in sections:
            errors.append((0, f"missing section {sec}:"))
    if "CLAIMS" not in sections and "ATOMS" not in sections:
        errors.append((0, "missing section CLAIMS:"))

    if errors:
        return {"records": [], "errors": errors, "meta_notes": [],
                "ordering": [], "declarations": [], "classes": {},
                "times": [], "sources": [], "warnings": []}

    meta_notes = []
    extractor = meta_value(sections["META"], "extractor")
    if not extractor or extractor.startswith("("):
        errors.append((0, "META: extractor not filled in"))
    else:
        meta_notes.append(f"extractor: {extractor}")

    # ENTITIES / TIMES / SOURCES lists
    entities = [s.strip() for _, s in section_items(sections["ENTITIES"])]
    times = [s.strip() for _, s in section_items(sections["TIMES"])]
    tpl_times = list(times)   # the template's raw TIMES list (§4.1a — kept
    # across the mint_ids() rebinding below for SourceTime resolution)
    sources = [s.strip() for _, s in section_items(sections["SOURCES"])]
    ent_set = set(entities)

    if not entities:
        errors.append((0, "ENTITIES: list is empty"))
    for i, t in enumerate(times):
        if not parse_iso(t):
            errors.append((0, f"TIMES[{i}] {t!r} is not ISO (YYYY-MM-DD[ hh:mm[:ss]])"))
    if not sources:
        errors.append((0, "SOURCES: list is empty (at least one source required)"))

    # ORDERING (optional, E3.5 scope c part 2): "BEFORE | arg1 | arg2"
    # lines asserting that arg1 precedes arg2 — ingested sequencing rules
    # the engine checks against the evidence's own dating (Altered Sequence).
    ordering = []  # (lineno, arg1, arg2)
    for ln, s in section_items(sections.get("ORDERING", [])):
        parts = [p.strip() for p in s.split("|")]
        if len(parts) != 3 or parts[0].upper() != "BEFORE":
            errors.append((ln, f"ordering line {s!r} must be 'BEFORE | arg1 | arg2'"))
            continue
        oa, ob = parts[1], parts[2]
        if not oa or not ob:
            errors.append((ln, "ordering args must be non-empty"))
            continue
        if oa not in ent_set:
            errors.append((ln, f"ordering arg1 {oa!r} not in ENTITIES list "
                               f"(spell it exactly as listed)"))
            continue
        if ob not in ent_set:
            errors.append((ln, f"ordering arg2 {ob!r} not in ENTITIES list "
                               f"(spell it exactly as listed)"))
            continue
        ordering.append((ln, oa, ob))

    # DECLARATIONS (optional, Phase C2): the declared conventions. Syntax is
    # checked here; ids are resolved below (they need the minted entities).
    # Rows go through the SAME resolver as the C1 intake, so both intakes
    # accept and reject identically (L/W-token form, reversed windows,
    # self-identities — nothing is invented or mangled; OC-038).
    decl_lines = []  # (lineno, relation, [args])
    for ln, s in section_items(sections.get("DECLARATIONS", [])):
        parts = [p.strip() for p in s.split("|")]
        if not parts[0]:
            errors.append((ln, f"declaration line {s!r} must be "
                               f"'RELATION | arg1 | arg2 [| arg3]'"))
            continue
        args = parts[1:]
        while args and args[-1] == "":  # tolerate a trailing '|'
            args.pop()
        if any(a == "" for a in args):
            errors.append((ln, f"declaration line {s!r} has an empty field "
                               f"(fields must be non-empty)"))
            continue
        decl_lines.append((ln, parts[0], args))

    # CLASSES (optional, Phase C2): declared EntityClass membership.
    # Resolved below (needs the minted ids).
    class_lines = []  # (lineno, name, class_raw)
    for ln, s in section_items(sections.get("CLASSES", [])):
        parts = [p.strip() for p in s.split("|")]
        if len(parts) != 2 or not parts[0] or not parts[1]:
            errors.append((ln, f"classes line {s!r} must be 'name | class'"))
            continue
        class_lines.append((ln, parts[0], parts[1]))

    claims = section_items(sections.get("CLAIMS", []))
    atom_claims = section_items(sections.get("ATOMS", []))
    if not claims and not atom_claims:
        errors.append((0, "CLAIMS: no claims found"))
    if len(claims) + len(atom_claims) > MAX_CLAIMS:
        errors.append((0, f"CLAIMS/ATOMS: {len(claims) + len(atom_claims)} claims exceeds max {MAX_CLAIMS}"))

    # Normalized single-word entity lookup for atom slot constants. Legacy
    # multi-word entity names stay valid for legacy CLAIMS; atom slot values
    # must be one-word constants listed in ENTITIES.
    ent_lookup = {}
    for e in entities:
        try:
            ent_lookup[normalize_atom_constant(e)] = e
        except IngestError:
            pass

    records = []
    for ln, s in claims:
        fields = [f.strip() for f in s.split("|")]
        if len(fields) not in (7, 8, 9, 10):
            errors.append((ln, f"expected 7, 8, 9 or 10 ' | '-separated fields "
                               f"(RELATION | arg1 | arg2 | TIME_REF | SOURCE_REF "
                               f"| negated | confidence [| END_REF "
                               f"[| time_prov_only [| modifier]]]), "
                               f"got {len(fields)}: {s!r}"))
            continue
        rel_raw, a1, a2, tref, sref, neg, conf = fields[:7]
        eref = fields[7] if len(fields) >= 8 else "-"
        tpo_raw = fields[8] if len(fields) >= 9 else "-"
        mod_raw = (fields[9] if len(fields) == 10
                   and fields[9] not in ("", "-") else None)

        if a1 == "-" or not a1:
            errors.append((ln, "arg1 is required ('-' only allowed for arg2)"))
            continue
        if a1 not in ent_set:
            errors.append((ln, f"arg1 {a1!r} not in ENTITIES list (spell it exactly as listed)"))
            continue
        args = [a1]
        if a2 not in ("", "-"):
            if a2 not in ent_set:
                errors.append((ln, f"arg2 {a2!r} not in ENTITIES list (spell it exactly as listed)"))
                continue
            args.append(a2)

        time = None
        if tref not in ("", "-"):
            try:
                ti = int(tref)
                if not (0 <= ti < len(times)):
                    raise ValueError
                time = times[ti]
            except ValueError:
                errors.append((ln, f"TIME_REF {tref!r} is not a valid 0-based TIMES index"))
                continue

        src = None
        if sref not in ("", "-"):
            try:
                si = int(sref)
                if not (0 <= si < len(sources)):
                    raise ValueError
                src = sources[si]
            except ValueError:
                errors.append((ln, f"SOURCE_REF {sref!r} is not a valid 0-based SOURCES index"))
                continue

        # END_REF (optional, Phase C2): closes the record's event window
        # (ProvEnd). The engine measures the span in Before-chain steps
        # against a declared ExpectedWindow (#12) and against other records'
        # dating (#3) — an end without a start has nothing to measure.
        end = None
        if eref not in ("", "-"):
            try:
                ei = int(eref)
                if not (0 <= ei < len(times)):
                    raise ValueError
                end = times[ei]
            except ValueError:
                errors.append((ln, f"END_REF {eref!r} is not a valid 0-based TIMES index"))
                continue
            if time is None:
                errors.append((ln, "END_REF given without TIME_REF (a window needs both)"))
                continue

        neg_l = neg.lower()
        if neg_l not in ("y", "n"):
            errors.append((ln, f"neg field {neg!r} must be y or n"))
            continue
        if conf.lower() not in CONFIDENCES:
            errors.append((ln, f"confidence {conf!r} must be high|medium|low"))
            continue
        if tpo_raw.lower() not in PROV_ONLY_VALUES:
            errors.append((ln, f"time_prov_only {tpo_raw!r} must be y or n"))
            continue
        prov_only = PROV_ONLY_VALUES[tpo_raw.lower()]
        if prov_only and time is None:
            errors.append((ln, "time_prov_only=y with no TIME_REF (nothing to date)"))
            continue

        records.append({
            "line": ln,
            "rel_raw": rel_raw,
            "mod_raw": mod_raw,
            "args": args,
            "time": time,
            "end": end,
            "source": src,
            "neg": neg_l == "y",
            "time_prov_only": prov_only,
            "conf": conf.lower(),
        })

    # SENSES (Target 4): a data-driven registry for any word with one or
    # more meanings. No fixed homonym list: the extractor declares each
    # sense, and ATOMS must reference a matching declared sense when a word
    # has multiple meanings. Without a SENSES section, SENSE stays free-form.
    has_senses = "SENSES" in sections
    sense_by_id, sense_words = {}, {}
    for ln, s in section_items(sections.get("SENSES", [])):
        try:
            ent = parse_sense_entry(s)
        except IngestError as e:
            errors.append((ln, str(e)))
            continue
        key = ent["sense_id"].lower()
        if key in sense_by_id:
            errors.append((ln, f"sense id {ent['sense_id']!r} already declared "
                               f"on line {sense_by_id[key]['line']}"))
            continue
        ent["line"] = ln
        sense_by_id[key] = ent
        sense_words.setdefault(ent["word"], []).append(ent["sense_id"])

    # ATOMS (Target 4 v2): validate the word-level atom fields with the shared
    # Target 3 checks, then build the same emitter record shape as legacy
    # claims so the template path still emits one .tl corpus.
    for ln, s in atom_claims:
        parts = [p.strip() for p in s.split("|", 9)]
        if len(parts) != 10:
            errors.append((ln, "atom line expected 10 ' | '-separated fields "
                               "(PRED | ARITY | SLOTS | TIME | MODS | SENSE | "
                               "SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT), "
                               f"got {len(parts)}: {s!r}"))
            continue
        (pred_raw, arity_raw, slots_raw, time_raw, mods_raw, sense_raw,
         sref, neg, conf, context) = parts
        atom_errs = []
        if not context:
            atom_errs.append("atom context sentence is required (last field)")
        sense = None if sense_raw in ("", "-") else sense_raw
        sense_entry = None
        if sense is not None and not re.match(r"^[A-Za-z][A-Za-z0-9_]*$", sense):
            atom_errs.append(f"atom sense {sense!r} must be an identifier or '-'")

        src = None
        if sref not in ("", "-"):
            try:
                si = int(sref)
                if not (0 <= si < len(sources)):
                    raise ValueError
                src = sources[si]
            except ValueError:
                atom_errs.append(f"SOURCE_REF {sref!r} is not a valid 0-based SOURCES index")

        neg_l = neg.lower()
        if neg_l not in ("y", "n"):
            atom_errs.append(f"neg field {neg!r} must be y or n")
        conf_l = conf.lower()
        if conf_l not in CONFIDENCES:
            atom_errs.append(f"confidence {conf!r} must be high|medium|low")

        atom_rec = {
            "line": ln, "pred": pred_raw, "arity": arity_raw,
            "slots": slots_raw, "time": time_raw, "mods": mods_raw,
            "rel_raw": pred_raw, "mod_raw": None, "args": [],
            "end": None, "source": src, "neg": neg_l == "y",
            "time_prov_only": False,
        }
        for msg in validate_atom_record(atom_rec):
            atom_errs.append(msg)

        if not atom_errs:
            pred_word = atom_rec["pred_norm"].lower()
            if has_senses:
                if sense is not None:
                    ent = sense_by_id.get(sense.lower())
                    if ent is None:
                        atom_errs.append(
                            f"atom sense {sense!r} is not declared in SENSES "
                            "(WORD | SENSE_ID | GLOSS)")
                    elif ent["word"] != pred_word:
                        atom_errs.append(
                            f"atom sense {sense!r} belongs to word "
                            f"{ent['word']!r}, not predicate "
                            f"{atom_rec['pred_norm']!r}")
                    else:
                        sense_entry = ent
                        sense = ent["sense_id"]
                else:
                    choices = sense_words.get(pred_word, [])
                    if len(choices) > 1:
                        atom_errs.append(
                            f"predicate {atom_rec['pred_norm']!r} has "
                            f"{len(choices)} declared senses "
                            f"({', '.join(choices)}); choose one in SENSE")

            def _resolve_slot(lab, val):
                raw = ent_lookup.get(val)
                if raw is None:
                    raise IngestError(
                        f"slot {lab} value {val!r} not in ENTITIES list "
                        "(atom slot values are one-word constants; spell them as listed)")
                return raw

            # Shared atom-to-record mapper (one contract for every intake):
            # frame order, slot checks, args, relation key, atom_record flag.
            try:
                map_atom_record(atom_rec, value_resolver=_resolve_slot)
            except IngestError as e:
                atom_errs.append(str(e))
            if not atom_errs and not atom_rec["args"]:
                atom_errs.append("atom record needs at least one non-time slot value")

        if atom_errs:
            for msg in atom_errs:
                errors.append((ln, msg))
            continue

        slots_fmt = ";".join(f"{lab}={val}" for lab, val in atom_rec["slots_parsed"]) or "-"
        mods_fmt = ";".join(f"{p}@{sl}={v}" for p, sl, v in atom_rec["mods_parsed"]) or "-"
        atom_rec["slots"] = slots_fmt
        atom_rec["mods"] = mods_fmt
        atom_rec["source"] = src
        atom_rec["conf"] = conf_l
        atom_rec["sense"] = sense
        atom_rec["sense_gloss"] = sense_entry["gloss"] if sense_entry else None
        atom_rec["context"] = context
        sense_meta = f"sense={sense or '-'}"
        if sense_entry:
            sense_meta += f" gloss={sense_entry['gloss']}"
        atom_rec["comment"] = (
            f"atom {atom_rec['atom_key']}: pred={atom_rec['pred_norm']} "
            f"arity={atom_rec['arity_int']} slots={slots_fmt} "
            f"time={atom_rec['time_norm'] or '-'} mods={mods_fmt} "
            f"{sense_meta} context={context!r} "
            f"source={src or '-'} neg={neg_l} conf={conf_l}")
        records.append(atom_rec)

    if not errors:
        # Structural validation (arity, relation name) — the same per-record
        # checks the C1 intake applies. Normalizes rec["rel"] as a side
        # effect, which the declaration resolution below relies on.
        errors = [(rec["line"], err) for rec, err in validate_records(records)
                  if err]

    decl_rows, warns = [], []
    classes_map = {}
    times, sources, ent_ids = [], [], {}
    pfx = f"{namespace}_" if namespace else ""
    if not errors:
        # Mint ids with the SAME minting the C1 intake uses (entities and
        # sources in first-mention order, times chronological when every
        # referenced time is ISO), so both intakes name identical ids for
        # identical content.
        times, sources, ent_ids = mint_ids(records, namespace=namespace)

        # ORDERING: resolved through the SHARED resolver, so both intakes
        # accept and reject the same rows identically (a name must be an
        # entity a CLAIM uses; a self-rule is rejected; an exact duplicate
        # row is collapsed with a warning). Nothing is minted for a rule the
        # engine could never check (OC-038).
        ordering, order_warns, order_rejects = resolve_ordering(
            ordering, ent_ids, namespace=namespace)
        for ln, msg in order_rejects:
            errors.append((ln, msg))
        warns.extend(order_warns)

        # DECLARATIONS: resolved one line at a time through the SHARED
        # resolver so an IngestError is attributed to the line that raised
        # it. A declaration may name an entity or source outside the claims —
        # legitimate standing metadata: the name is minted (with a warning),
        # never dropped, exactly as in C1.
        src_ids = {name: f"{pfx}S{i + 1}" for i, name in enumerate(sources)}
        rel_seen = {r["rel"] for r in records if r.get("rel")}
        # §4.1a SourceTime: the time arg resolves against the minted time
        # map. A declaration may carry a NEW time (the document's own
        # publication date, referenced by no claim) — accepted only when it
        # is one of the template's TIMES entries AND sorts at/after the
        # minted timeline's end, so it appends chronologically last and
        # existing T-ids never shift. Interleaving or unknown times are
        # REFUSED with the line number, never re-minted silently.
        time_map = {t: f"{pfx}T{i:02d}" for i, t in enumerate(times)}
        for ln, rel, args in decl_lines:
            if (rel == "SourceTime" and len(args) == 2
                    and args[1] not in time_map):
                t_raw = args[1]
                if t_raw not in tpl_times:
                    errors.append((ln, f"SourceTime time {t_raw!r} is not in "
                                       f"the template TIMES list"))
                    continue
                if times and t_raw < times[-1]:
                    errors.append((ln, f"SourceTime time {t_raw!r} intercalates "
                                       f"the minted timeline (existing T-ids "
                                       f"would shift) — reference it from a "
                                       f"claim TIME_REF instead"))
                    continue
                times.append(t_raw)   # chronologically last (or the first)
                time_map[t_raw] = f"{pfx}T{len(times) - 1:02d}"
            try:
                rows, ws = resolve_declarations([(ln, rel, args)], ent_ids,
                                                src_ids, classes_map, rel_seen,
                                                time_ids=time_map,
                                                namespace=namespace)
            except IngestError as e:
                errors.append((ln, strip_where(str(e),
                                               f"declarations line {ln}: ")))
                continue
            decl_rows.extend(rows)
            warns.extend(ws)

    if not errors:
        # CLASSES: a name resolves against the minted ids; a raw ENTITIES
        # member no claim or declaration used is minted here (it IS declared
        # in this template — no invention); any other name is rejected.
        for ln, name, cls_raw in class_lines:
            if name in ent_ids:
                eid = ent_ids[name]
            elif (re.match(rf"^{re.escape(namespace)}_E\d+$", name)
                  if namespace else re.match(r"^E\d+$", name)):
                eid = name
            elif name in ent_set:
                eid = f"{pfx}E{len(ent_ids):02d}"
                ent_ids[name] = eid
                warns.append(f"classes line {ln}: {name!r} appears in no "
                             f"CLAIM/DECLARATION — minted {eid}")
            else:
                errors.append((ln, f"classes: {name!r} is not listed in "
                                   f"ENTITIES and is not an E-id"))
                continue
            try:
                classes_map[eid] = normalize_class(cls_raw, f"classes line {ln}")
            except IngestError as e:
                errors.append((ln, strip_where(str(e), f"classes line {ln}: ")))

    if errors:
        return {"records": [], "errors": errors, "meta_notes": meta_notes,
                "ordering": [], "declarations": [], "classes": {},
                "times": [], "sources": [], "warnings": []}
    return {"records": records, "errors": [], "meta_notes": meta_notes,
            "ordering": ordering, "declarations": decl_rows,
            "classes": classes_map, "times": times, "sources": sources,
            "warnings": warns}


def main(argv):
    if len(argv) < 3 or len(argv) > 7:
        print(__doc__)
        return 2
    tpl_path, out_path = argv[1], argv[2]
    doc_path = None
    if "--doc-texts" in argv:
        doc_path = argv[argv.index("--doc-texts") + 1]
    namespace = None
    if "--namespace" in argv:
        try:
            namespace = validate_namespace(argv[argv.index("--namespace") + 1])
        except IngestError as e:
            print(f"ERROR: {e}", file=sys.stderr)
            return 1

    try:
        with open(tpl_path, "r", encoding="utf-8") as f:
            text = f.read()
    except OSError as e:
        print(f"ERROR: cannot read {tpl_path}: {e}", file=sys.stderr)
        return 1

    res = validate_template(text, namespace=namespace)
    errors = res["errors"]

    if errors:
        rep_path = out_path + ".rejections.txt"
        lines = [f"Rejection report for {tpl_path}", "=" * 60]
        for ln, msg in errors:
            lines.append(f"  line {ln}: {msg}")
        lines.append(f"\n{len(errors)} error(s). Output NOT written.")
        report = "\n".join(lines) + "\n"
        with open(rep_path, "w", encoding="utf-8") as f:
            f.write(report)
        print(report, file=sys.stderr)
        print(f"ERROR: {len(errors)} error(s); report -> {rep_path}; "
              f"output NOT written", file=sys.stderr)
        return 1

    records = res["records"]
    times, sources = res["times"], res["sources"]
    ordering = res["ordering"]

    doc_texts = None
    header = [f"template: {tpl_path}"] + res["meta_notes"] + [
        f"claims: {len(records)}  entities: "
        f"{len({i for r in records for i in r['arg_ids']})}  "
        f"times: {len(times)}  sources: {len(sources)}"]
    if doc_path:
        try:
            with open(doc_path, "r", encoding="utf-8") as df:
                doc_texts = [ln.strip() for ln in df if ln.strip()]
        except OSError as e:
            print(f"ERROR: cannot read {doc_path}: {e}", file=sys.stderr)
            return 1
        header.append(f"doc texts: {len(doc_texts)} chunks from {doc_path}")
    if res["declarations"]:
        header.append(f"declarations: {len(res['declarations'])} "
                      f"(template DECLARATIONS section)")
    if res["classes"]:
        header.append(f"declared entity classes: {len(res['classes'])}")
    if ordering:
        header.append(f"ordering rules: {len(ordering)} "
                      f"(template ORDERING section)")
    if namespace:
        header.append(f"namespace: {namespace} (design §13 identity prefix)")
    # Ordering rules (E3.5 scope c part 2) are emitted by the shared emitter
    # with every other declaration block — one code path for both intakes,
    # so the template path and the C1 path produce the same corpus
    # (comments included).
    tl_text = emit_tl(records, times, sources, header,
                      doc_texts=doc_texts, declarations=res["declarations"],
                      classes_override=res["classes"], ordering=ordering,
                      namespace=namespace)

    with open(out_path, "w", encoding="utf-8") as f:
        f.write(tl_text)

    for w in res["warnings"]:
        print(f"WARN {w}", file=sys.stderr)
    n_neg = sum(1 for r in records if r["neg"])
    n_ents = len({i for r in records for i in r["arg_ids"]})
    print(f"validated {len(records)} claims ({n_neg} negated) -> {out_path}")
    print(f"  entities: {n_ents}  times: {len(times)}  sources: {len(sources)}"
          f"  orderings: {len(ordering)}"
          f"  declarations: {len(res['declarations'])}"
          f"  declared classes: {len(res['classes'])}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))