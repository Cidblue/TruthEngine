#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2027-01-01 (Target 3 claim atom schema)
"""
truth_ingest.py — TruthEngine Phase C1: CSV/JSON -> .tl ingestion.

Converts structured claim data (CSV or JSON) into a Tensor Logic .tl corpus
following the TruthEngine KB conventions (docs/TruthEngine_Design.md section 4):

  - every assertion is emitted twice: once as a natural domain fact
    (with `!` prefix when explicitly negated), once as a uniform-schema
    provenance row set (Prov / ProvSrc / ProvRel / ProvArg1 / ProvArg2 /
    ProvTime / ProvNeg)
  - raw names are minted into engine-safe constant IDs:
      entities -> E00, E01, ...   (order of first appearance)
      times    -> T00, T01, ...   (chronological when parseable, else appearance)
      sources  -> S1, S2, ...     (order of first appearance)
      provenance records -> P0001, P0002, ... (input order)
  - a consecutive `Before` chain over the timeline + BeforeC closure rules
    are emitted when any timed assertion exists
  - provenance-level times (record flag `time_prov_only`, E3.5 scope c
    part 2): the time gets its T-id, ProvTime row, timeline entry and
    SchemaTime derivation but is NOT appended to the natural fact — the
    date dates the ASSERTION, not the relation's arguments (used for
    dates mined from evidence text so 2-arg queries keep matching)
  - schema facts (E3.5 scope c — declared schemas): per-relation schema and
    entity-class conventions are emitted so the audit detectors can consume
    DECLARED expectations instead of only intra-corpus heuristics:
      SchemaArg2(rel)   — relation expects a second argument
      SchemaTime(rel)   — relation expects a time argument
      EntityClass(id, class) — entity class (entity/time/source)
      SourceRank(S, L)  — source authority level (smaller = higher)
      RelReq(rel, L)    — relation's minimum authority requirement
    SchemaArg2/SchemaTime are DERIVED from the extraction step's own records
    (the extractor demonstrated the relation's full shape at least once —
    the extractor is the authority on relation semantics). EntityClass
    declares every minted id's class. Convention facts carry NO Prov rows
    (declarations, not evidence); SourceRank/RelReq are declared upstream
    (bench corpus or a future E5 track-record source), not derived here.

This module also hosts the SHARED EMITTER used by
tools/truth_extract_validate.py (import truth_ingest).

Usage (from the project root):
    python tools/truth_ingest.py <input.csv|input.json> <output.tl> [--entities <map.csv>]
                                 [--declarations <file.csv|json>] [--classes <map.csv>]
                                 [--doc-texts <file.txt>] [--ordering <file.txt|csv|json>]
                                 [--namespace <ns>]

    Merge mode (design §13 tooling emit support for ;-lists):
    python tools/truth_ingest.py --merge-dir <dir> --kb <csv> <ns> [--kb <csv> <ns>]...
        Ingests each CSV under its namespace, emits <dir>/<ns>.tl per KB,
        and writes <dir>/manifest.tsv whose kb_path is a ;-list of all
        emitted .tl files for cross-document verification.

    --namespace <ns> (design §13, cross-document merges): mint every id
    under the per-corpus identity prefix <ns>_ and emit the declaration
    Namespace(<ns>). A row's multi-KB guard accepts a merge of files with
    DISTINCT declared namespaces without --merge-shared-ids. Omit the flag
    and the output is byte-identical to a pre-namespace run.

Input formats
-------------
CSV (header required; arg2/time/end/source/neg columns optional, empty = absent):
    relation,arg1,arg2,time,end,source,neg
    ParentAt,Alice,Bob,2024-01-01,2024-01-02,S1,

    Add a `time_prov_only` column (any truthy value) when the date DATES THE
    RECORD rather than being an argument of the relation: the time keeps its
    T-id, ProvTime row, timeline entry and SchemaTime derivation, but the
    natural fact keeps its extraction arity (so 2-argument claims still match
    it). Real-world exports whose dates are record metadata usually want this;
    bench-style relations with a time ARGUMENT leave it off.

JSON (list of records):
    [{"relation": "ParentAt", "args": ["Alice", "Bob"],
      "time": "2024-01-01", "end": "2024-01-02", "source": "S1", "neg": false,
      "time_prov_only": false}, ...]

PHASE 2 — DECLARED CONVENTIONS (intake carries what the detectors check
against; declarations carry NO Prov rows — they are not evidence):

    --classes <map.csv>            name,class  (name = a raw surface OR a minted
                                   id; entities default to class "entity")
    --doc-texts <file.txt>         one document chunk per line (the corpus's own
                                   source text; powers the grounding detector)
    --declarations <file.csv|json>
      CSV header: relation,arg1,arg2,arg3     (arg3 used only by ExpectedWindow)
      JSON: [{"relation": "SourceRank", "args": ["S3", "L5"]}, ...]
      Allowed relations and their shapes:
        SourceRank(src, Ln)             source authority (L1 highest .. L5)
        RelReq(rel, Ln)                 minimum authority the relation requires
        Importance(rel, Ln)             declared importance level
        Target(rel, entity)             the relation's objective subjects (a SET)
        SchemaArg1(rel, Class)          entity class the relation's arg0 requires
                                        (an ALIAS for SlotClass(rel, Arg1, Class))
        SlotClass(rel, slot, Class)     class a slot requires (design 4.18):
                                        slot in {Arg1, Arg2, Time}; Arg1 is the
                                        subject (#7's domain), Arg2 the object
                                        and Time the temporal slot (#14's domain)
        ExpectedWindow(rel, Wmin, Wmax) event-window bounds (integer W-tokens)
        SameAs(e1, e2)                  two ids naming the same entity
        TierAbove(a, b)                 named-tier order (design 4.17): tier a
                                        stands above tier b (transitive)
        SourceTime(source, time)        provenance-chain floor (design 4.1a):
                                        when the source CLAIMED — arg2 is a
                                        raw ISO date the corpus mints (record
                                        times / template TIMES)

    Levels use the L-token form (L1..L5) and windows the W-token form (W1, W2,
    ...): this TL dialect tokenizes IDENTIFIERS only — a bare numeral is a
    parse error, not a value (OC-025). The record `end` column dates the
    record's event window (ProvEnd) and is measured against a declared
    ExpectedWindow in Before-chain steps.

ORDERING RULES (E3.5 scope c part 2 — the C1 mirror of the extraction
template's ORDERING section; the SAME rows work in both intakes):

    --ordering <file.txt|csv|json>
      .txt   'BEFORE | arg1 | arg2' rows ('#' comments and blanks allowed)
      .csv   header before,after (one pair per row)
      .json  [{"before": "...", "after": "..."}, ...]

    A rule asserts that every dated record mentioning arg1 precedes every
    dated record mentioning arg2; the Altered Sequence detector (#3)
    checks it against the evidence's own ProvTime dating. Both names must
    be entities that appear in at least one claim (raw surface or a minted
    E-id) — a rule about an entity this extract never mentions is
    REJECTED, never minted: it could never be checked (OC-038). A
    self-rule (Before(x, x)) is rejected; an exact duplicate row is
    collapsed with a warning. Rules carry NO Prov rows.

Stdlib only. Run from the project root (paths relative to CWD).
"""

import csv
import json
import os
import re
import sys
from datetime import datetime

# ------------------------------------------------------------------ #
# Validation helpers
# ------------------------------------------------------------------ #

IDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")

# Relation names that would collide with the provenance table / timeline
# machinery. The audit rules in include/truth_engine.h query these.
RESERVED_RELATIONS = {
    "Prov", "ProvSrc", "ProvRel", "ProvArg1", "ProvArg2", "ProvTime",
    "ProvNeg", "Before", "BeforeC",
    "SchemaArg2", "SchemaTime", "EntityClass", "SourceRank", "RelReq",
    "TierAbove", "SlotClass",
    "Importance", "MentionText", "DocText",
    "SourceTime", "Namespace",
}

TRUTHY = {"1", "true", "yes", "y", "neg", "negated"}


class IngestError(Exception):
    """Fatal input problem (file-level, not per-record)."""


# --- Relation + modifier schema (Target 13, 2027-01-01) -----------------
# A relation record carries `relation` (single-word base, e.g. "Born") and an
# optional `modifier` (preposition/role phrase, e.g. "in", "at school").
# Legacy records without `modifier` keep fused names ("BornIn"); emit splits
# them at the first CamelCase token that is a known preposition. The engine
# predicate key is relation_key(base, modifier) = base + "__" + modifier
# atom, so a KB fact and a claim match only when BOTH parts match. Names
# with no recognized preposition keep the name itself as base (aliases).
REL_MOD_SEP = "__"
PREPOSITION_TOKENS = {
    "in", "at", "on", "of", "for", "by", "with", "to", "from", "into",
    "onto", "about", "during", "after", "before", "between", "among",
    "through", "under", "over", "against", "as", "per", "since", "until",
    "within", "without", "near",
}
_CAMEL_RE = re.compile(r"[A-Z]+(?=[A-Z][a-z]|$)|[A-Z]?[a-z]+|[0-9]+")


def modifier_atom(modifier):
    """Engine-safe modifier atom: lowercase, non-alnum runs -> '_'."""
    return re.sub(r"[^a-z0-9]+", "_", str(modifier).strip().lower()).strip("_")


def relation_key(base, modifier=None):
    """Canonical predicate key for a (relation, modifier) pair."""
    atom = modifier_atom(modifier) if modifier else ""
    return f"{base}{REL_MOD_SEP}{atom}" if atom else base


def split_relation(name):
    """Split a legacy fused relation name into (base, modifier_or_None).

    The first CamelCase token that is a preposition (not the first token)
    starts the modifier: BornIn -> (Born, in); BornAt -> (Born, at);
    StudiedAtSchool -> (Studied, at school). No preposition -> (name, None)."""
    raw = re.sub(r"[^A-Za-z0-9_]", "_", str(name).strip())
    if raw:
        raw = raw[0].upper() + raw[1:]
    tokens = _CAMEL_RE.findall(raw)
    for i, tok in enumerate(tokens):
        if i >= 1 and tok.lower() in PREPOSITION_TOKENS:
            return "".join(tokens[:i]), " ".join(t.lower() for t in tokens[i:])
    return raw, None


def resolve_pair(rel_raw, mod_raw=None):
    """Resolve (relation, modifier) input to (base_raw, modifier_or_None).

    Explicit non-empty `modifier` wins; otherwise the relation is a legacy
    fused name and is split. Returns raw (un-normalized) strings."""
    if mod_raw is not None and str(mod_raw).strip():
        return str(rel_raw).strip(), str(mod_raw).strip().lower()
    return split_relation(rel_raw)


# --- Claim atom schema (program Target 3, 2027-01-01) -------------------
# Atom record/manifest fields: `pred` (one predicate word), `arity` (integer,
# includes the time slot when the frame has one), `slots` (ordered named
# slots as label=value pairs joined by ';', non-time slots), `time` (the
# time-slot value/tense or date), `mods` (modifier conditions as
# PRED@slot=value joined by ';'). A repeated slot label is coordination
# (each value is still one word). The `time` field is the atom time value
# when atom fields are present; legacy records keep their ISO record time.
ATOM_CORE_SLOTS = ("subject", "object", "time")
_SLOT_LABEL_RE = re.compile(r"^[a-z][a-z0-9_]*$")
_CONST_RE = re.compile(r"^[A-Za-z0-9_]+$")
_LEXICON_PATH = os.path.join(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))), "resources", "data", "lexicon.tl")
_LEX_FRAME_RE = re.compile(
    r"^\s*LexFrame\(\s*([A-Za-z0-9_]+)\s*,\s*A(\d+)\s*,\s*(TIME|TIMELESS)\)",
    re.M)
_LEX_SLOT_RE = re.compile(
    r"^\s*LexSlot\(\s*([A-Za-z0-9_]+)\s*,\s*P(\d+)\s*,\s*([a-z][a-z0-9_]*)\s*\)",
    re.M)
_ATOM_FRAME_CACHE = None


def is_fused_camel(raw):
    """True when a name fuses two CamelCase humps (BornIn, IsActress)."""
    s = str(raw).strip()
    if not s or "_" in s:
        return False
    return len(_CAMEL_RE.findall(s)) > 1


def normalize_atom_predicate(raw):
    """Normalize a single-word predicate; reject fused CamelCase names."""
    s = re.sub(r"[^A-Za-z0-9_]", "_", str(raw).strip())
    if not s or not IDENT_RE.match(s):
        raise IngestError(f"predicate {raw!r} is not a single identifier")
    if is_fused_camel(s):
        raise IngestError(f"predicate {raw!r} is a fused CamelCase name "
                          f"(use one predicate word and named slots)")
    if s in RESERVED_RELATIONS:
        raise IngestError(f"predicate {raw!r} is reserved")
    return s[0].upper() + s[1:]


SENSE_ID_RE = re.compile(r"^[A-Za-z][A-Za-z0-9_]*$")


def parse_sense_entry(raw):
    """Parse one SENSES row `WORD | SENSE_ID | GLOSS`.

    Returns {"word": normalized one-word lemma, "sense_id": identifier,
    "gloss": nonempty short meaning note}. Any word can be declared; there
    is no fixed homonym list.
    """
    parts = [p.strip() for p in str(raw).split("|", 2)]
    if len(parts) != 3:
        raise IngestError("sense row must be 'WORD | SENSE_ID | GLOSS'")
    word_raw, sense_id, gloss = parts
    if not word_raw:
        raise IngestError("sense row needs a word")
    word = normalize_atom_constant(word_raw)
    if not SENSE_ID_RE.match(sense_id):
        raise IngestError(f"sense id {sense_id!r} must be an identifier")
    if not gloss:
        raise IngestError("sense gloss is required")
    return {"word": word, "sense_id": sense_id, "gloss": gloss}


def normalize_atom_constant(raw, allow_absent=False):
    """Normalize a single-word constant; reject fused CamelCase and spaces."""
    if allow_absent and (raw is None or str(raw).strip() in ("", "-")):
        return None
    s = str(raw).strip()
    if not s:
        raise IngestError(f"constant {raw!r} is empty")
    if re.search(r"\s", s):
        raise IngestError(f"constant {raw!r} is multi-word "
                          f"(slot values are one word)")
    if not _CONST_RE.match(s):
        raise IngestError(f"constant {raw!r} is not a single word token")
    if is_fused_camel(s):
        raise IngestError(f"constant {raw!r} is a fused CamelCase name")
    return s.lower()


def _atom_pairs(raw, kind):
    """Normalize slot/mod input to raw (label, value) pairs.

    Accepts the canonical `label=value;...` string, a mapping, a list of
    `label=value` strings or two-item pairs, or single-entry objects.
    """
    if raw is None or (isinstance(raw, str) and raw.strip() in ("", "-")):
        return []
    if isinstance(raw, dict):
        return list(raw.items())
    if isinstance(raw, str):
        items = []
        for part in raw.split(";"):
            if not part.strip():
                continue
            if "=" not in part:
                raise IngestError(f"{kind} {part!r} must be label=value")
            items.append(tuple(part.split("=", 1)))
        return items
    if isinstance(raw, (list, tuple)):
        items = []
        for part in raw:
            if isinstance(part, dict):
                if "label" in part and "value" in part:
                    items.append((part["label"], part["value"]))
                elif len(part) == 1:
                    items.append(next(iter(part.items())))
                else:
                    raise IngestError(f"{kind} object {part!r} is not label=value")
            elif isinstance(part, (list, tuple)) and len(part) == 2:
                items.append((part[0], part[1]))
            elif isinstance(part, str) and "=" in part:
                items.append(tuple(part.split("=", 1)))
            else:
                raise IngestError(f"{kind} item {part!r} must be label=value")
        return items
    raise IngestError(f"{kind} must be a string, mapping, or list of pairs")


def parse_atom_slots(raw):
    """Parse slots (label=value;...) into ordered [(label, value)] pairs."""
    slots = []
    for label_raw, value_raw in _atom_pairs(raw, "slot"):
        label = str(label_raw).strip()
        if not _SLOT_LABEL_RE.match(label):
            raise IngestError(f"slot label {label!r} is not a lowercase identifier")
        if label == "time":
            raise IngestError("time belongs in the `time` field, not in `slots`")
        value = str(value_raw).strip()
        slots.append((label, "-" if value in ("", "-")
                      else normalize_atom_constant(value)))
    return slots


def parse_atom_mods(raw):
    """Parse mods (PRED@slot=value;...) into [(pred, slot, value)] triples."""
    if raw is None or (isinstance(raw, str) and raw.strip() in ("", "-")):
        return []
    if isinstance(raw, dict):
        pairs = list(raw.items())
    elif isinstance(raw, str):
        pairs = []
        for part in raw.split(";"):
            if part.strip():
                if "@" not in part or "=" not in part:
                    raise IngestError(f"modifier {part!r} must be PRED@slot=value")
                key, value = part.split("=", 1)
                pairs.append((key, value))
    elif isinstance(raw, (list, tuple)):
        pairs = []
        for part in raw:
            if isinstance(part, dict):
                if "pred" in part and "slot" in part and "value" in part:
                    pred = normalize_atom_predicate(part["pred"])
                    slot = str(part["slot"]).strip()
                    if not _SLOT_LABEL_RE.match(slot):
                        raise IngestError(f"modifier slot label {slot!r} is not a lowercase identifier")
                    pairs.append((f"{pred}@{slot}", part["value"]))
                    continue
                if len(part) != 1:
                    raise IngestError(f"modifier object {part!r} is not PRED@slot=value")
                key, value = next(iter(part.items()))
            elif isinstance(part, (list, tuple)) and len(part) == 3:
                pred = normalize_atom_predicate(part[0])
                slot = str(part[1]).strip()
                if not _SLOT_LABEL_RE.match(slot):
                    raise IngestError(f"modifier slot label {slot!r} is not a lowercase identifier")
                pairs.append((f"{pred}@{slot}", part[2]))
                continue
            elif isinstance(part, str) and "@" in part and "=" in part:
                key, value = part.split("=", 1)
            else:
                raise IngestError(f"modifier item {part!r} must be PRED@slot=value")
            pairs.append((key, value))
    else:
        raise IngestError("mods must be a string, mapping, or list")
    mods = []
    for key, value in pairs:
        key = str(key)
        if "@" not in key:
            raise IngestError(f"modifier {key!r} must be PRED@slot=value")
        pred_raw, slot_raw = key.split("@", 1)
        slot = slot_raw.strip()
        if not _SLOT_LABEL_RE.match(slot):
            raise IngestError(f"modifier slot label {slot!r} is not a lowercase identifier")
        mods.append((normalize_atom_predicate(pred_raw), slot,
                     normalize_atom_constant(value)))
    return mods


def parse_atom_time(raw):
    """Parse the atom time value; absent (- or empty) returns None.

    Accepts a one-word token (tense word, month, ...) or an ISO date string
    (evidence record times may be ISO dates).
    """
    if raw is None or str(raw).strip() in ("", "-"):
        return None
    s = str(raw).strip()
    if parse_iso(s):
        return s
    return normalize_atom_constant(raw)


def lexicon_frames():
    """Read LexFrame + LexSlot facts from resources/data/lexicon.tl.

    Each frame is {arity, has_time, slots} where slots is the frame's label
    list in position order (LexSlot rows). stdlib only.
    """
    global _ATOM_FRAME_CACHE
    if _ATOM_FRAME_CACHE is not None:
        return _ATOM_FRAME_CACHE
    frames = {}
    try:
        with open(_LEXICON_PATH, encoding="utf-8") as f:
            text = f.read()
    except OSError:
        _ATOM_FRAME_CACHE = frames
        return frames
    for m in _LEX_FRAME_RE.finditer(text):
        frames[m.group(1)] = {"arity": int(m.group(2)),
                              "has_time": m.group(3) == "TIME", "slots": []}
    slot_rows = []
    for m in _LEX_SLOT_RE.finditer(text):
        slot_rows.append((m.group(1), int(m.group(2)), m.group(3)))
    for pred, pos, label in sorted(slot_rows, key=lambda r: (r[0], r[1])):
        if pred in frames:
            frames[pred]["slots"].append(label)
    _ATOM_FRAME_CACHE = frames
    return frames


def atom_key(pred, slot_labels):
    """Canonical key for a claim atom: pred + '__' + first non-core slot.

    Identical to C truth_atom_key() (include/truth_engine.h). No non-core
    slot -> the predicate alone. Born + slot in -> Born__in.
    """
    for label in slot_labels:
        if label not in ATOM_CORE_SLOTS:
            return relation_key(pred, label)
    return relation_key(pred, None)


def pair_key_to_atom(pair_key):
    """Map a Target 13 pair key (Base__slot_phrase) to atom fields.

    Born__in -> pred Born, slot label in, no slot value (the value comes from
    the row's argument). Studied__at_school -> slot at, value school. Nothing
    is dropped; a legacy key without '__' maps to the predicate alone.
    """
    base, sep, rest = str(pair_key).partition(REL_MOD_SEP)
    if not sep or not rest:
        return {"pred": base, "slot_label": None, "slot_value": None}
    parts = rest.split("_", 1)
    return {"pred": base, "slot_label": parts[0],
            "slot_value": parts[1] if len(parts) > 1 and parts[1] else None}


def validate_atom_record(rec):
    """Validate optional atom fields on a record. Returns list of errors.

    Fills rec['pred_norm'], rec['arity_int'], rec['slots_parsed'],
    rec['time_norm'], rec['mods_parsed'], rec['atom_key'] on success.
    Empty list when the record has no atom fields (legacy record).
    """
    if not any(rec.get(k) not in (None, "")
               for k in ("pred", "arity", "slots", "mods")):
        return []
    errors = []
    try:
        pred = normalize_atom_predicate(rec.get("pred"))
    except IngestError as e:
        return [str(e)]
    arity = None
    if rec.get("arity") is None or str(rec.get("arity")).strip() == "":
        errors.append("arity is required for an atom record")
    else:
        try:
            arity = int(str(rec.get("arity")).strip())
            if arity < 0:
                raise ValueError
        except ValueError:
            errors.append(f"arity {rec.get('arity')!r} must be a non-negative integer")
    try:
        slots = parse_atom_slots(rec.get("slots"))
    except IngestError as e:
        errors.append(str(e)); slots = []
    try:
        time_v = parse_atom_time(rec.get("time"))
    except IngestError as e:
        errors.append(str(e)); time_v = None
    try:
        mods = parse_atom_mods(rec.get("mods"))
    except IngestError as e:
        errors.append(str(e)); mods = []
    if arity is not None:
        labels = {lab for lab, _ in slots}
        slot_count = len(labels) + (1 if time_v is not None else 0)
        if slot_count != arity:
            errors.append(f"slot count {slot_count} does not match arity {arity}")
        frame = lexicon_frames().get(pred.upper())
        if frame:
            if frame["arity"] != arity:
                errors.append(f"arity {arity} does not match frame arity "
                              f"{frame['arity']} for {pred}")
            if frame["has_time"] and time_v is None:
                errors.append(f"frame for {pred} needs a time slot but time is empty")
            frame_non_time = [lab for lab in frame.get("slots", [])
                              if lab != "time"]
            if frame_non_time:
                given = []
                for lab, _ in slots:
                    if lab not in given:
                        given.append(lab)
                bad = [lab for lab in given if lab not in frame_non_time]
                if bad:
                    errors.append(
                        f"slot label {bad[0]!r} is not in the frame for {pred} "
                        f"(slots: {', '.join(frame_non_time)})")
                else:
                    order = [frame_non_time.index(lab) for lab in given]
                    if order != sorted(order):
                        errors.append(
                            f"slot order {';'.join(given)} does not match frame "
                            f"order for {pred} ({', '.join(frame_non_time)})")
    if errors:
        return errors
    rec["pred_norm"] = pred
    rec["arity_int"] = arity
    rec["slots_parsed"] = slots
    rec["time_norm"] = time_v
    rec["mods_parsed"] = mods
    rec["atom_key"] = atom_key(pred, [lab for lab, _ in slots] +
                               (["time"] if time_v is not None else []))
    return []


def has_atom_fields(rec):
    """True when a record carries any atom field (pred/arity/slots/mods)."""
    return any(rec.get(k) not in (None, "")
               for k in ("pred", "arity", "slots", "mods"))


def map_atom_record(rec, value_resolver=None, require_values=False):
    """Map atom fields on a record to the shared emitter record shape.

    The ONE atom-to-record mapper used by every intake (direct CSV/JSON,
    template ATOMS, FEVER emit, HalluMix emit). Validates through
    validate_atom_record, then sets:
      rel_raw = predicate, mod_raw = first non-core slot label,
      args = frame-ordered non-time slot values, time = atom time,
      atom_record = True (the emitter adds time MentionText for these).

    A '-' slot value is absent; it is skipped from args (and rejected when
    require_values is True: evidence records must state every frame slot).
    value_resolver(label, value) maps a normalized slot constant to the raw
    argument surface (the template uses it to resolve ENTITIES names).
    Raises IngestError on any validation failure.
    """
    errs = validate_atom_record(rec)
    if errs:
        raise IngestError(errs[0])
    slots = rec["slots_parsed"]
    args = []
    for lab, val in slots:
        if val == "-":
            if require_values:
                raise IngestError(f"slot {lab} has no value "
                                  f"(evidence atom records need one)")
            continue
        raw = value_resolver(lab, val) if value_resolver else val
        if raw is None:
            raise IngestError(f"slot {lab} value {val!r} could not be resolved")
        args.append(str(raw))
    noncore = [lab for lab, _ in slots if lab not in ATOM_CORE_SLOTS]
    rec["rel_raw"] = rec["pred_norm"]
    rec["mod_raw"] = noncore[0] if noncore else None
    rec["args"] = args
    rec["time"] = rec["time_norm"]
    rec["atom_record"] = True
    return rec


def _format_atom_slots(slots):
    return ";".join(f"{lab}={val}" for lab, val in slots) if slots else "-"


def _format_atom_mods(mods):
    return ";".join(f"{p}@{s}={v}" for p, s, v in mods) if mods else "-"


def emit_atom_manifest_file(in_json, out_tsv):
    """Emit an extended manifest (atom schema columns) from a JSON row list."""
    with open(in_json, encoding="utf-8") as f:
        data = json.load(f)
    if not isinstance(data, list):
        raise IngestError("atom manifest JSON root must be a list")
    header = ("claim_id\tkb_path\trel\tmodifier\targ1\targ2\tfunctional"
              "\tneg\tgold\tclaim_text\tpred\tarity\tslots\ttime\tmods\tsense\n")
    rows = []
    for i, item in enumerate(data, start=1):
        if not isinstance(item, dict):
            raise IngestError(f"atom row {i}: not an object")
        errs = validate_atom_record(item)
        if errs:
            raise IngestError(f"atom row {i}: {errs[0]}")
        slots = item["slots_parsed"]
        labels = [lab for lab, _ in slots]
        noncore = [lab for lab in labels if lab not in ATOM_CORE_SLOTS]
        rel = str(item.get("rel") or item["pred_norm"])
        modifier = str(item.get("modifier") if item.get("modifier") is not None
                       else (noncore[0] if noncore else ""))
        arg1 = str(item.get("arg1") if item.get("arg1") is not None
                   else (slots[0][1] if slots else "-"))
        arg2 = str(item.get("arg2") if item.get("arg2") is not None
                   else (slots[1][1] if len(slots) > 1 else "-"))
        rows.append("\t".join([
            str(item.get("claim_id", "")), str(item.get("kb_path", "-")),
            rel, modifier, arg1, arg2,
            str(item.get("functional", 0)), str(item.get("neg", 0)),
            str(item.get("gold", "")), str(item.get("claim_text", "")),
            item["pred_norm"], str(item["arity_int"]),
            _format_atom_slots(slots),
            item["time_norm"] if item["time_norm"] is not None else "-",
            _format_atom_mods(item["mods_parsed"]),
            str(item.get("sense") or "-"),
        ]) + "\n")
    with open(out_tsv, "w", encoding="utf-8", newline="") as f:
        f.write(header)
        f.writelines(rows)
    print(f"atom manifest -> {out_tsv} ({len(rows)} rows)")
    return len(rows)


def normalize_modifier(mod_raw):
    """Return the normalized modifier phrase, or None when absent/empty."""
    if mod_raw is None or not str(mod_raw).strip():
        return None
    mod = re.sub(r"\s+", " ", str(mod_raw).strip().lower())
    if not modifier_atom(mod):
        raise IngestError(f"modifier unusable: {mod_raw!r}")
    return mod


def normalize_relation(raw):
    """Normalize a relation name to an engine-safe identifier.

    Returns (name, warning_or_None). Raises IngestError on unusable names.
    """
    name = re.sub(r"[^A-Za-z0-9_]", "_", str(raw).strip())
    if not name or not IDENT_RE.match(name):
        raise IngestError(f"relation name unusable after normalization: {raw!r}")
    orig = name
    name = name[0].upper() + name[1:]
    if name in RESERVED_RELATIONS:
        raise IngestError(f"relation name {name!r} is reserved (provenance/timeline machinery)")
    return name, (None if name == orig else f"normalized {raw!r} -> {name}")

def mangle_text(s, max_len=512):
    """Mangle free text into an engine-safe identifier atom (scope f text layer).

    Lowercase; camelCase boundaries get '_' inserted FIRST (\"StreetMusic\" ->
    \"street_music\" so the grounding tokenizer can match the doc's space-
    separated words); every non-alphanumeric run becomes a single '_';
    trimmed; capped at max_len chars (the cap only guards pathological
    inputs — a truncated tail loses tokens, so it is kept generous). The
    grounding detector (include/truth_engine.h audit_ungrounded_assertion)
    splits these atoms back into '_'-separated tokens, so the mangling is
    lossless at token granularity.
    """
    s = re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", str(s))
    s = re.sub(r"[^A-Za-z0-9]+", "_", s.lower()).strip("_")
    if not s:
        return None
    if not IDENT_RE.match(s):  # cannot happen after the sub, but stay safe
        return None
    return s[:max_len].rstrip("_") or None




def parse_iso(s):
    """Parse an ISO date/datetime prefix; return the string or None.

    Also accepts reduced-precision ISO 8601 forms so evidence-mined dates
    mint chronologically: bare 4-digit years ("1987", year precision) and
    "YYYY-MM" (month precision). String order sorts reduced precision
    before any more-precise date within the same period ("1987" <
    "1987-05-12"), which is the documented year/month-first ordering.
    """
    s = str(s).strip()
    if re.match(r"^\d{4}$", s) or re.match(r"^\d{4}-\d{2}$", s):
        return s
    for fmt in ("%Y-%m-%d %H:%M:%S", "%Y-%m-%dT%H:%M:%S", "%Y-%m-%d %H:%M", "%Y-%m-%d"):
        try:
            datetime.strptime(s, fmt)
            return s
        except ValueError:
            continue
    return None


def load_csv(path):
    """Load claims from CSV. Returns list of normalized record dicts."""
    records = []
    with open(path, "r", newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        if not reader.fieldnames:
            raise IngestError("CSV has no header row")
        fields = [fn.strip().lower() for fn in reader.fieldnames]
        atom_cols = "pred" in fields
        has_legacy = all(c in fields for c in ("relation", "arg1"))
        if not has_legacy and not atom_cols:
            raise IngestError("CSV needs either legacy columns (relation,arg1) "
                              f"or atom columns (pred,arity,slots,time); header: {fields}")
        for ln, row in enumerate(reader, start=2):
            get = lambda k: (row.get(k) or "").strip() if k in row else ""
            rel_raw = get("relation")
            atom_raw = get("pred")
            if not rel_raw and not atom_raw:
                continue  # blank line
            if rel_raw and atom_raw:
                raise IngestError(f"line {ln}: row mixes atom fields (pred) "
                                  "with legacy fields (relation)")
            if atom_raw and (get("arg1") or get("arg2")):
                raise IngestError(f"line {ln}: row mixes atom fields (pred) "
                                  "with legacy fields (arg1/arg2)")
            if rel_raw and (get("slots") or get("arity") or get("mods")):
                raise IngestError(f"line {ln}: row mixes legacy fields "
                                  "(relation) with atom fields (slots/arity/mods)")
            rec = {
                "line": ln,
                "rel_raw": rel_raw or atom_raw,
                "mod_raw": get("modifier") or None,
                "args": ([a for a in (get("arg1"), get("arg2")) if a]
                         if rel_raw else []),
                "time": get("time") or None,
                "pred": get("pred") or None,
                "arity": get("arity") or None,
                "slots": get("slots") or None,
                "mods": get("mods") or None,
                "sense": get("sense") or None,
                "end": get("end") or None,
                "source": get("source") or None,
                "neg": get("neg").lower() in TRUTHY,
                "time_prov_only": get("time_prov_only").lower() in TRUTHY,
            }
            records.append(rec)
    return records


def load_json(path):
    """Load claims from JSON. Returns list of normalized record dicts."""
    with open(path, "r", encoding="utf-8") as f:
        data = json.load(f)
    if not isinstance(data, list):
        raise IngestError("JSON root must be a list of claim records")
    records = []
    for i, item in enumerate(data):
        if not isinstance(item, dict):
            raise IngestError(f"JSON record {i} is not an object")
        rel_raw = item.get("relation")
        has_atom = has_atom_fields(item)
        if rel_raw and has_atom:
            raise IngestError(f"JSON record {i}: mixes atom fields "
                              "(pred/arity/slots/mods) with legacy 'relation'")
        if not rel_raw and not has_atom:
            raise IngestError(f"JSON record {i} missing 'relation' or atom "
                              "fields (pred/arity/slots)")
        args = item.get("args", []) if rel_raw else []
        if not isinstance(args, list):
            raise IngestError(f"JSON record {i}: 'args' must be a list")
        records.append({
            "line": i + 1,
            "rel_raw": str(rel_raw) if rel_raw else str(item.get("pred") or ""),
            "mod_raw": item.get("modifier"),
            "args": [str(a) for a in args],
            "time": item.get("time"),
            "end": item.get("end"),
            "source": item.get("source"),
            "neg": bool(item.get("neg", False)),
            "time_prov_only": bool(item.get("time_prov_only", False)),
            "pred": item.get("pred"),
            "arity": item.get("arity"),
            "slots": item.get("slots"),
            "mods": item.get("mods"),
            "sense": item.get("sense"),
            "context": item.get("context"),
        })
    return records


def validate_records(records):
    """Per-record structural validation. Returns list of (record, error) rejects."""
    rejects = []
    for rec in records:
        err = None
        atom = has_atom_fields(rec)
        if atom and not rec.get("atom_record"):
            try:
                map_atom_record(rec)
            except IngestError as e:
                rejects.append((rec, str(e)))
                continue
        if len(rec.get("args") or []) < 1:
            err = "needs at least 1 argument"
        elif len(rec["args"]) > 2:
            if atom:
                err = (f"atom evidence arity > 2 not yet producible "
                       f"({len(rec['args'])} non-time slot values; max is 2)")
            else:
                err = f"too many arguments ({len(rec['args'])}); max is arg1,arg2 + time"
        elif rec.get("end") and not rec.get("time"):
            err = "end time given without a start time (a window needs both)"
        elif rec.get("time_prov_only") and not rec.get("time"):
            err = "time_prov_only set with no time (nothing to date)"
        else:
            try:
                base_raw, mod_raw = resolve_pair(rec.get("rel_raw"),
                                                 rec.get("mod_raw"))
                base, warn = normalize_relation(base_raw)
                mod = normalize_modifier(mod_raw)
                rec["rel_base"] = base
                rec["rel_modifier"] = mod
                rec["rel"] = relation_key(base, mod)
                rec["rel_warn"] = warn
            except IngestError as e:
                err = str(e)
        if err:
            rejects.append((rec, err))
    return rejects


# ------------------------------------------------------------------ #
# Entity minting
# ------------------------------------------------------------------ #

def validate_namespace(ns):
    """Validate an intake namespace token (design §13, cross-document merges).

    The namespace prefixes every minted id (ns_E00, ns_T01, ns_S1, ns_P0001,
    ns_D00) and is emitted as the Namespace(ns) declaration the multi-KB guard
    reads. An identifier only (letters/digits/underscore, not digit-leading);
    NOT a bare minted-id shape (E05-style would read as an unprefixed id
    downstream); capped at 16 chars so prefixed ids stay well inside the
    engine's 24-byte id buffers. Raises IngestError on a bad token."""
    if not ns or not IDENT_RE.match(ns):
        raise IngestError(f"namespace {ns!r} must be an identifier "
                          f"(letters/digits/underscore, not digit-leading)")
    if re.match(r"^[ETSPD]\d+$", ns):
        raise IngestError(f"namespace {ns!r} looks like a bare minted id — "
                          f"choose a corpus name (e.g. 'council')")
    if len(ns) > 16:
        raise IngestError(f"namespace {ns!r} longer than 16 chars")
    return ns


def mint_ids(records, namespace=None):
    """Mint entity/time/source IDs. Mutates records in place, adding
    'arg_ids', 'time_id', 'end_id', 'src_id'. Returns (times, sources) raw
    lists. The `end` time (event-window close, #12) joins the same timeline:
    both start and end get T-ids and the consecutive Before chain spans
    them, so a declared ExpectedWindow's bounds are measured in steps.

    namespace (design §13, Oct 13, 2026): when given, EVERY minted id is
    prefixed '<namespace>_' (ns_E00, ns_T01, ns_S1) — the per-corpus identity
    namespace that lets the multi-KB guard accept a cross-document merge
    without --merge-shared-ids. The same prefix is applied by emit_tl to the
    ids it mints (Prov statement ids, DocText ids, the Before timeline) and
    by resolve_declarations to declaration-only mints, so a namespaced run
    contains NO unprefixed minted id (the guard's trust invariant — a
    Namespace declaration contradicted by a bare id is refused there)."""
    pfx = f"{namespace}_" if namespace else ""
    ent_ids = {}   # raw arg value -> E id
    src_ids = {}   # raw source   -> S id

    for rec in records:
        rec["arg_ids"] = [ent_ids.setdefault(a, f"{pfx}E{len(ent_ids):02d}")
                          for a in rec["args"]]

    # Times: chronological when ALL are ISO-parseable, else appearance order.
    times = []
    for rec in records:
        for tv in (rec.get("time"), rec.get("end")):
            if tv is not None and tv not in times:
                times.append(tv)
    if times and all(parse_iso(t) for t in times):
        times.sort()
    time_ids = {t: f"{pfx}T{i:02d}" for i, t in enumerate(times)}

    sources = []
    for rec in records:
        if rec["source"] is not None and rec["source"] not in sources:
            sources.append(rec["source"])
    src_list_ids = {s: f"{pfx}S{i + 1}" for i, s in enumerate(sources)}

    for rec in records:
        rec["time_id"] = time_ids.get(rec["time"]) if rec["time"] is not None else None
        rec["end_id"] = time_ids.get(rec["end"]) if rec.get("end") is not None else None
        rec["src_id"] = src_list_ids.get(rec["source"]) if rec["source"] is not None else None

    return times, sources, ent_ids


# ------------------------------------------------------------------ #
# Shared .tl emitter (also used by truth_extract_validate.py)
# ------------------------------------------------------------------ #

def emit_tl(records, times, sources, header_lines=None, doc_texts=None,
            declarations=None, classes_override=None, ordering=None,
            namespace=None):
    """Emit the .tl corpus text for normalized, ID-minted records.

    Mirrors src/truth_bench.c emit_corpus(): natural fact + Prov rows per
    assertion, Before chain + BeforeC closure rules over the timeline.

    Text layer (E3.5 scope f): `doc_texts` is an optional list of raw
    document-chunk strings attested by the corpus's source. When present,
    each chunk is emitted as a `DocText(D<i>, <mangled>)` declaration and
    every minted entity's raw surface as `MentionText(E.., <mangled>)`.
    These are DECLARATIONS (no Prov rows — the Prov table stays 1:1 with
    evidence assertions) consumed by the grounding detector
    `audit_ungrounded_assertion` in include/truth_engine.h.

    Phase 2 (Sep 21, 2026) — declared conventions: `declarations` is an
    optional list of dicts {"relation": <name>, "args": [<rendered>...]} whose
    args are ALREADY resolved to minted ids (see resolve_declarations); each
    is emitted as a declaration row with NO Prov row. `classes_override` maps
    minted ids to their declared EntityClass value (default "entity"), so a
    corpus can declare e.g. Person/Org memberships that SchemaArg1 class
    constraints are checked against (#7).

    Ordering rules (E3.5 scope c part 2): `ordering` is an optional list of
    (a_id, b_id) minted-id pairs — sequencing constraints the caller states
    about the world, resolved by resolve_ordering() from EITHER intake's
    rows. Emitted as Before(a, b) facts with NO Prov rows; the Altered
    Sequence detector checks them against the evidence's own dating. This
    is the ONE block both intake paths emit identically — keeping it in the
    shared emitter is what makes the template path and the C1 path produce
    the same corpus (comments included).

    namespace (design §13, Oct 13, 2026): the same token mint_ids prefixed
    the record ids with. When given, the ids THIS emitter mints itself —
    the Before timeline T-ids, Prov statement ids P####, DocText ids D## —
    get the same prefix, and the declaration block `Namespace(ns).` is
    emitted (the multi-KB guard reads it). When None nothing changes:
    byte-identical to the pre-namespace emitter (the belt).
    """
    pfx = f"{namespace}_" if namespace else ""
    out = []
    out.append("# Generated by tools/truth_ingest.py — TruthEngine KB conventions")
    out.append("# (docs/TruthEngine_Design.md section 4). Do not edit by hand; regenerate.")
    if header_lines:
        for h in header_lines:
            out.append(f"# {h}")
    out.append("")

    # Namespace declaration (design §13): the identity-scope assertion the
    # multi-KB guard reads. Emitted only on namespaced runs; the block is a
    # DECLARATION (no Prov row).
    if namespace:
        out.append("# Namespace declaration (design §13, cross-document merges) — declaration, not assertion")
        out.append(f"Namespace({namespace}).")
        out.append("")

    n_timed = sum(1 for r in records if r.get("time_id"))
    if n_timed > 0:
        out.append("# Timeline closure rules")
        out.append("BeforeC(x, y) <- Before(x, y).")
        out.append("BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).")
        out.append("")
        out.append("# Timeline (consecutive Before facts)")
        for i in range(len(times) - 1):
            out.append(f"Before({pfx}T{i:02d}, {pfx}T{i + 1:02d}).")
        out.append("")

    out.append("# Assertions (natural fact + provenance rows)")
    for i, rec in enumerate(records):
        pid = f"{pfx}P{i + 1:04d}"
        args = list(rec["arg_ids"])
        # Time joins the natural fact only when the relation's schema
        # includes it as an ARGUMENT (bench-style relations such as
        # ParentAt(x, y, T)). PROVENANCE-LEVEL times (rec["time_prov_only"],
        # E3.5 scope c part 2 — e.g. dates mined from evidence text) date
        # the assertion, not the relation's arguments: they ride the Prov
        # table only (ProvTime row below + timeline + SchemaTime), so the
        # natural fact keeps its extraction arity and 2-arg queries keep
        # matching it.
        if rec.get("time_id") and not rec.get("time_prov_only"):
            args.append(rec["time_id"])
        if rec.get("comment"):
            out.append(f"# {rec['comment']}")
        neg = "!" if rec.get("neg") else ""
        out.append(f"{neg}{rec['rel']}({', '.join(args)}).")

        out.append(f"Prov({pid}).")
        if rec.get("src_id"):
            out.append(f"ProvSrc({pid}, {rec['src_id']}).")
        out.append(f"ProvRel({pid}, {rec['rel']}).")
        out.append(f"ProvArg1({pid}, {args[0]}).")
        if len(args) > 1:
            out.append(f"ProvArg2({pid}, {args[1]}).")
        if rec.get("time_id"):
            out.append(f"ProvTime({pid}, {rec['time_id']}).")
        if rec.get("end_id"):
            out.append(f"ProvEnd({pid}, {rec['end_id']}).")
        if rec.get("neg"):
            out.append(f"ProvNeg({pid}).")
    out.append("")

    # Corpus text layer (E3.5 scope f) — declarations, not assertions.
    # DocText: the source's own document chunks (the world's attested text).
    # MentionText: every minted entity's raw surface form(s). Both carry NO
    # Prov rows; the grounding detector compares assertion content against
    # this text. Emitted only when the caller supplies document text — a
    # corpus without it honestly declines grounding checks.
    text_rows = []
    if doc_texts:
        for i, chunk in enumerate(doc_texts):
            m = mangle_text(chunk)
            if m:
                text_rows.append(f"DocText({pfx}D{i:02d}, {m}).")
    surfaces = {}
    for rec in records:
        for raw, eid in zip(rec["args"], rec["arg_ids"]):
            m = mangle_text(raw)
            if m:
                surfaces.setdefault(eid, set()).add(m)
        # Atom records: link each minted time to its token so a date/month
        # claim token matches the record time through the documented rule.
        if rec.get("atom_record"):
            for tv, tid in ((rec.get("time"), rec.get("time_id")),
                            (rec.get("end"), rec.get("end_id"))):
                if not tid or tv is None:
                    continue
                m = mangle_text(tv)
                if m:
                    surfaces.setdefault(tid, set()).add(m)
    for eid in sorted(surfaces):
        for m in sorted(surfaces[eid]):
            text_rows.append(f"MentionText({eid}, {m}).")
    if text_rows:
        out.append("# Corpus text (E3.5 scope f) — declarations, not assertions")
        out.extend(text_rows)
        out.append("")

    # Schema conventions (E3.5 scope c) — declarations, not assertions:
    # the extraction step demonstrated each relation's full shape at least
    # once (arity = its widest record; time-bearing if any record carries a
    # time), so the detectors can treat these as DECLARED expectations.
    # EntityClass declares every minted id's class. Convention facts carry
    # no Prov rows (they are declarations, not evidence — the Prov table
    # stays 1:1 with evidence assertions).
    rel_max_args = {}
    rel_timed = set()
    classes = {}
    for rec in records:
        rel = rec.get("rel")
        if rel and rel != "Mention":
            rel_max_args[rel] = max(rel_max_args.get(rel, 0), len(rec["arg_ids"]))
            if rec.get("time_id"):
                rel_timed.add(rel)
        for eid in rec["arg_ids"]:
            if classes_override and eid in classes_override:
                classes[eid] = classes_override[eid]
            else:
                classes[eid] = "entity"
        if rec.get("time_id"):
            classes[rec["time_id"]] = "time"
        if rec.get("end_id"):
            classes[rec["end_id"]] = "time"
        if rec.get("src_id"):
            classes[rec["src_id"]] = "source"
    # Every minted timeline time is a time (§4.1a: a declaration-minted
    # time — e.g. SourceTime's document floor — rides the timeline with
    # no record referencing it). setdefault: record-derived classes win.
    for _i in range(len(times)):
        classes.setdefault(f"{pfx}T{_i:02d}", "time")
    if rel_max_args or classes:
        out.append("# Schema conventions (E3.5 scope c) — declarations, not assertions")
        for rel in sorted(rel_max_args):
            if rel_max_args[rel] >= 2:
                out.append(f"SchemaArg2({rel}).")
        for rel in sorted(rel_timed):
            out.append(f"SchemaTime({rel}).")
        for eid in sorted(classes):
            out.append(f"EntityClass({eid}, {classes[eid]}).")
        out.append("")

    # Phase 2 — declared conventions (intake): standing, importance,
    # objectives, class constraints, event windows, identities. Arguments are
    # already resolved to minted ids by resolve_declarations(); every row is a
    # DECLARATION (no Prov row — conventions are ours, evidence is the data's).
    if declarations:
        out.append("# Declared conventions (Phase 2 intake) — declarations, not assertions")
        for d in declarations:
            out.append(f"{d['relation']}({', '.join(d['args'])}).")
        out.append("")

    # Ordering rules (E3.5 scope c part 2; both intake paths land here):
    # entity-pair sequencing constraints the caller states about the world.
    # The Altered Sequence detector checks them against the evidence's own
    # dating; every rule is a DECLARATION (no Prov row — a rule is not
    # evidence).
    if ordering:
        out.append("# Ingested ordering rules (E3.5 scope c part 2) — declarations, not assertions")
        for a, b in ordering:
            out.append(f"Before({a}, {b}).")
        out.append("")
    return "\n".join(out)


# ------------------------------------------------------------------ #
# Phase 2 — declared conventions (intake)
# ------------------------------------------------------------------ #
# A detector can only check a property the corpus DECLARES the standard for
# (SourceRank/RelReq for #10 Correct Source, Importance for #5 Altered
# Importance, Target for #9 Correct Target, SchemaArg1 for #7 Similarities,
# ExpectedWindow for #12 Expected Time Period, SameAs for #6 Identities).
# SourceTime (design §4.1a, memo §2 ruling, Oct 6 2026) is data-first: no
# detector consumes it yet — the acquisition/document floor rows exist so
# the chain question is answerable when the D-family audit lands.
# The declaration set is fixed here; WHICH declarations exist is the
# caller's data. Every declaration is emitted with NO Prov row — a
# convention is ours, evidence is the data's. A missing declaration makes
# its detector decline honestly, never fire (an absent standard is a corpus
# gap, not a signal).

DECL_RELATIONS = {
    "SourceRank": 2, "RelReq": 2, "Importance": 2, "Target": 2,
    "SchemaArg1": 2, "ExpectedWindow": 3, "SameAs": 2, "SourceTime": 2,
    "TierAbove": 2, "SlotClass": 3,
    "ValueExclusive": 2,   # ValueExclusive(rel, slot) — relation's slot is
                           # value-exclusive: each key has exactly one value
}

LEVEL_RE = re.compile(r"^L[1-5]$")
WINDOW_RE = re.compile(r"^W(\d+)$", re.IGNORECASE)


def auto_generate_declarations(records, sources, ent_ids, namespace=None):
    """Auto-generate default convention declarations from the ingested data.

    Produces sensible defaults so that any corpus ingested through this tool
    carries convention declarations out of the box — detectors that need
    standing/objectives/class constraints can fire instead of declining
    honestly. All auto-generated declarations use L3 (mid authority) and
    class "entity"; the caller can override with an explicit --declarations
    file.

    Returns list of {"relation": R, "args": [...]} dicts, already resolved
    to minted ids.

    Auto-generated:
      SourceRank(Sn, L3)      for each source seen in records
      RelReq(rel, L3)         for each relation seen in records
      SlotClass(rel, Arg1, entity) / SlotClass(rel, Arg2, entity)
                              for each relation slot — all entities default
                              to class "entity"

    NOT auto-generated (require domain knowledge / explicit declaration):
      Target(rel, entity)     NOT auto-generated — per-KB minted entity IDs
                              are not real-world objectives; auto-generating
                              them produces noise (Wrong Target findings on
                              arbitrary per-KB targets). Requires explicit
                              --declarations file with real-world objectives.
      ExpectedWindow          needs feasible time bounds per relation
      SameAs                  needs identity-equivalence knowledge
      Importance              needs domain-specific importance levels
      SchemaArg1 / SlotClass with non-"entity" class  needs class knowledge
    """
    pfx = f"{namespace}_" if namespace else ""
    rows = []

    # SourceRank for each source — L3 = mid authority (default standing).
    for i, src_name in enumerate(sources):
        sid = f"{pfx}S{i + 1}"
        rows.append({"relation": "SourceRank", "args": [sid, "L3"]})

    # Collect relations seen in records.
    rel_seen = {}
    arg2_counts = {}   # rel -> Counter of arg2 values (kept for reference)
    for rec in records:
        rel = rec.get("rel")
        if not rel:
            continue
        rel_seen[rel] = True
        if len(rec.get("arg_ids", [])) >= 2:
            arg2_eid = rec["arg_ids"][1] if len(rec["arg_ids"]) >= 2 else None
            if arg2_eid:
                if rel not in arg2_counts:
                    arg2_counts[rel] = {}
                arg2_counts[rel][arg2_eid] = arg2_counts[rel].get(arg2_eid, 0) + 1

    # RelReq for each relation — L3 = minimum authority requirement.
    for rel in sorted(rel_seen):
        rows.append({"relation": "RelReq", "args": [rel, "L3"]})

    # Target declarations are intentionally NOT auto-generated.
    # Per-KB minted entity IDs are not real-world objectives. See OC-ORG-26.

    # SlotClass for each relation slot — all entities default to "entity".
    for rel in sorted(rel_seen):
        rows.append({"relation": "SlotClass", "args": [rel, "Arg1", "entity"]})
        if rel in arg2_counts:
            rows.append({"relation": "SlotClass", "args": [rel, "Arg2", "entity"]})

    return rows


def load_declarations(path):
    """Load declaration rows. CSV header: relation,arg1,arg2,arg3 (arg3 only
    for ExpectedWindow); JSON: list of {"relation": ..., "args": [...]}.
    Returns [(line, rel_name, [raw args])]."""
    out = []
    ext = os.path.splitext(path)[1].lower()
    if ext == ".json":
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)
        if not isinstance(data, list):
            raise IngestError("declarations JSON root must be a list of objects")
        for i, item in enumerate(data):
            if not isinstance(item, dict):
                raise IngestError(f"declaration {i} is not an object")
            rel = str(item.get("relation", "")).strip()
            args = [str(a).strip() for a in item.get("args", [])]
            out.append((i + 1, rel, args))
        return out
    with open(path, "r", newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        if not reader.fieldnames:
            raise IngestError("declarations CSV has no header row")
        for ln, row in enumerate(reader, start=2):
            rel = (row.get("relation") or "").strip()
            if not rel:
                continue
            args = [a for a in ((row.get("arg1") or "").strip(),
                                (row.get("arg2") or "").strip(),
                                (row.get("arg3") or "").strip()) if a]
            out.append((ln, rel, args))
    return out


# The engine's OWN structural class standard (docs/TruthEngine_Design.md §4:
# entities default to class "entity"; slot_id_class resolves a minted T-id to
# "time" and an S-id to "source" — all LOWERCASE, and the emitter writes
# EntityClass(T00, time)/EntityClass(S1, source) verbatim). A declaration that
# names one of these structural classes must KEEP the engine's canonical
# lowercase form: capitalizing it (the UpperFirst default below) would emit
# SlotClass(rel, Time, "Time") that never string-matches the engine's
# structural "time" and would false-fire #14 Incorrectly Included Datum on
# every well-typed timed record. User-named classes (Person, Org) keep the
# UpperFirst normalization.
ENGINE_STRUCTURAL_CLASSES = ("entity", "time", "source")


def normalize_class(raw, where):
    """Normalize a class name to an engine identifier: an identifier
    (letters/digits/underscore, starting with a letter), UpperFirst.

    The engine's three structural class names (entity/time/source) are
    preserved in canonical lowercase so they match slot_id_class's structural
    resolution (see ENGINE_STRUCTURAL_CLASSES above).

    A name that is not already identifier-safe is REJECTED, never mangled:
    silently turning "Person!" into "Person_" would declare a standard no
    other row matches and turn a typo into a spurious class-mismatch finding
    (the intake must not invent a standard the caller did not state).
    """
    s = str(raw).strip()
    if not IDENT_RE.match(s):
        raise IngestError(f"{where}: class name {raw!r} is not an identifier "
                          f"(letters/digits/underscore, starting with a letter)")
    if s.lower() in ENGINE_STRUCTURAL_CLASSES:
        return s.lower()
    return s[0].upper() + s[1:]


def load_classes(path):
    """Load an entity-class map (columns name,class; name may be a raw surface
    or a minted E-id). Returns {name: normalized_class}."""
    out = {}
    with open(path, "r", newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        if not reader.fieldnames:
            raise IngestError("classes CSV has no header row")
        fields = [fn.strip().lower() for fn in reader.fieldnames]
        for required in ("name", "class"):
            if required not in fields:
                raise IngestError(f"classes CSV missing column {required!r} "
                                  f"(header: {fields})")
        for ln, row in enumerate(reader, start=2):
            name = (row.get("name") or "").strip()
            cls = (row.get("class") or "").strip()
            if not name:
                continue
            if not cls:
                raise IngestError(f"classes CSV line {ln}: empty class for {name!r}")
            out[name] = normalize_class(cls, f"classes line {ln}")
    return out


def resolve_declarations(decls, ent_ids, src_ids, entity_class_map, rel_seen,
                         time_ids=None, namespace=None):
    """Resolve declaration rows to engine identifiers and render them.

    ent_ids / src_ids / entity_class_map are MUTATED when a declaration names
    an entity or source the records never mentioned — legitimate (standing and
    objectives are metadata and may cover ids outside this extract): the name
    is minted a new id, its EntityClass is declared, and a warning is issued.
    Nothing is invented: the caller's declaration is carried, never extended.

    time_ids ({raw ISO time -> minted T-id}, design §4.1a) resolves
    SourceTime's second argument; without it a SourceTime row is refused —
    a declaration never mints a timeline of its own here (the caller's
    records / template TIMES are the time inventory).

    namespace (design §13): the intake's identity prefix. Fresh mints carry
    it ({ns}_E00 / {ns}_S1), and an EXPLICIT minted-id argument is accepted
    only in the prefixed form ({ns}_E05) — a bare E05 under a namespace is
    treated as a raw surface name (minted a fresh prefixed id, warned), so a
    namespaced run can never absorb an unprefixed id (the guard's trust
    invariant). Without a namespace the bare-E05 adoption is unchanged.

    Returns (rows, warnings) where rows are {"relation": R, "args": [...]}.
    Raises IngestError on a malformed declaration (unknown declaration
    relation, wrong arity, bad L/W token, reversed window, self-identity,
    unminted SourceTime) —
    nothing is written.
    """
    rows, warns = [], []
    n_src = len(src_ids)
    pfx = f"{namespace}_" if namespace else ""
    ent_id_re = re.compile(rf"^{re.escape(namespace)}_E\d+$") if namespace \
        else re.compile(r"^E\d+$")
    src_id_re = re.compile(rf"^{re.escape(namespace)}_S\d+$") if namespace \
        else re.compile(r"^S\d+$")

    def ent(name, where):
        if name in ent_ids:
            return ent_ids[name]
        if ent_id_re.match(name):
            ent_ids[name] = name
            entity_class_map.setdefault(name, "entity")
            return name
        eid = f"{pfx}E{len(ent_ids):02d}"
        ent_ids[name] = eid
        entity_class_map[eid] = "entity"
        warns.append(f"{where}: {name!r} has no record — minted {eid}")
        return eid

    def src(name, where):
        nonlocal n_src
        if name in src_ids:
            return src_ids[name]
        if src_id_re.match(name):
            src_ids[name] = name
            entity_class_map.setdefault(name, "source")
            return name
        n_src += 1
        sid = f"{pfx}S{n_src}"
        src_ids[name] = sid
        entity_class_map[sid] = "source"
        warns.append(f"{where}: source {name!r} has no record — minted {sid}")
        return sid

    def level(a, where, kind):
        # memo §4 path 3 (design §12.3 path 2 — named tiers): a level token is
        # either a scalar rank L1..L5 (LEVEL_RE — unchanged policy) or a NAMED
        # tier (any identifier that is not itself a scalar-looking L1..L9, so
        # scalars and named tiers never collide; the engine's tier_cmp draws
        # the same boundary via level_of). Named tiers are ordered by declared
        # TierAbove edges — see below. A bare numeral still does not tokenize
        # (OC-025) and L6..L9 stay rejected at the intake (engine-side scalars,
        # not an intake policy). Ordering an undeclared tier is a corpus gap,
        # not an error — the detector declines.
        if LEVEL_RE.match(a):
            return a
        if IDENT_RE.match(a) and not re.match(r"^L[1-9]$", a):
            return a
        raise IngestError(f"{where}: {kind} level {a!r} must be an L-token "
                          f"L1..L5 or a named-tier identifier "
                          f"(bare numerals do not tokenize — OC-025)")

    for ln, raw_rel, args in decls:
        where = f"declarations line {ln}"
        if raw_rel not in DECL_RELATIONS:
            raise IngestError(f"{where}: unknown declaration relation {raw_rel!r} "
                              f"(allowed: {', '.join(sorted(DECL_RELATIONS))})")
        want = DECL_RELATIONS[raw_rel]
        if len(args) != want:
            raise IngestError(f"{where}: {raw_rel} takes {want} argument(s), "
                              f"got {len(args)}")
        if raw_rel == "SourceRank":
            rows.append({"relation": raw_rel,
                         "args": [src(args[0], where),
                                  level(args[1], where, "source")]})
        elif raw_rel in ("RelReq", "Importance"):
            rel, _w = normalize_relation(args[0])
            if rel not in rel_seen:
                warns.append(f"{where}: {raw_rel} names relation {rel} with no "
                             f"records in this extract (allowed — standing and "
                             f"importance are metadata)")
            rows.append({"relation": raw_rel,
                         "args": [rel, level(args[1], where, raw_rel)]})
        elif raw_rel == "Target":
            rel, _w = normalize_relation(args[0])
            rows.append({"relation": raw_rel, "args": [rel, ent(args[1], where)]})
        elif raw_rel == "SchemaArg1":
            rel, _w = normalize_relation(args[0])
            rows.append({"relation": raw_rel,
                         "args": [rel, normalize_class(args[1], where)]})
        elif raw_rel == "SlotClass":
            # design §4.18 (memo §4 path 4 scope B): the uniform per-slot
            # class requirement SlotClass(rel, slot, Class). slot ∈ {Arg1,
            # Arg2, Time} — Arg1 is the subject (#7's domain; SchemaArg1 is
            # its alias), Arg2 the object and Time the temporal slot (#14's
            # domain). A bad slot token is rejected here; the engine declines
            # on an UNdeclared slot (no invented signal).
            rel, _w = normalize_relation(args[0])
            slot = args[1]
            if slot not in ("Arg1", "Arg2", "Time"):
                raise IngestError(
                    f"{where}: SlotClass slot {slot!r} must be one of "
                    f"Arg1, Arg2, Time")
            rows.append({"relation": raw_rel,
                         "args": [rel, slot, normalize_class(args[2], where)]})
        elif raw_rel == "ExpectedWindow":
            rel, _w = normalize_relation(args[0])
            m1 = WINDOW_RE.match(args[1])
            m2 = WINDOW_RE.match(args[2])
            if not m1 or not m2:
                raise IngestError(f"{where}: window bounds {args[1]!r}/{args[2]!r} "
                                  f"must be W-tokens like W1 (identifier form — "
                                  f"OC-025)")
            if int(m1.group(1)) > int(m2.group(1)):
                raise IngestError(f"{where}: window min {args[1]} > max {args[2]}")
            rows.append({"relation": raw_rel, "args": [rel, args[1], args[2]]})
        elif raw_rel == "ValueExclusive":
            # design §4.22 (value-exclusivity): ValueExclusive(rel, slot)
            # declares that each key of relation `rel` on `slot` has exactly
            # one value — e.g. WonState.Arg2 means each state has one winner.
            rel, _w = normalize_relation(args[0])
            slot = args[1]
            if slot not in ("Arg1", "Arg2", "Time"):
                raise IngestError(
                    f"{where}: ValueExclusive slot {slot!r} must be one of "
                    f"Arg1, Arg2, Time")
            rows.append({"relation": raw_rel, "args": [rel, slot]})
        elif raw_rel == "SourceTime":
            if not time_ids or args[1] not in time_ids:
                raise IngestError(
                    f"{where}: SourceTime time {args[1]!r} is not a minted "
                    f"corpus time (no record and no template TIMES entry "
                    f"produced it)")
            tid = time_ids[args[1]]
            entity_class_map.setdefault(tid, "time")
            rows.append({"relation": raw_rel,
                         "args": [src(args[0], where), tid]})
        elif raw_rel == "TierAbove":
            # memo §4 path 3 (design §12.3 path 2): a declared order edge
            # "a outranks b" over named tiers / scalars. Order is taken by
            # TRANSITIVITY in the engine (tier_above BFS); the intake only
            # checks the local shape. A self-edge TierAbove(x, x) is a cycle
            # (nothing is strictly above itself) — rejected, the reflexivity
            # rule (OC-044). No reachability/cycle check here: an undeclared
            # or unordered pair makes the detector DECLINE, never fire.
            ta = level(args[0], where, "tier")
            tb = level(args[1], where, "tier")
            if ta == tb:
                raise IngestError(f"{where}: TierAbove({args[0]}, {args[1]}) is a "
                                  f"self-edge (a tier is not above itself)")
            rows.append({"relation": raw_rel, "args": [ta, tb]})
        else:  # SameAs
            a = ent(args[0], where)
            b = ent(args[1], where)
            if a == b:
                raise IngestError(f"{where}: SameAs({args[0]}, {args[1]}) is a "
                                  f"self-identity (both resolve to {a})")
            rows.append({"relation": raw_rel, "args": [a, b]})
    return rows, warns


# ------------------------------------------------------------------ #
# Ordering rules (E3.5 scope c part 2) — the C1 mirror of the
# extraction template's ORDERING section. A rule asserts that every dated
# record mentioning arg1 precedes every dated record mentioning arg2; the
# Altered Sequence detector (#3) checks it against the evidence's own
# ProvTime dating. Rules are DECLARATIONS (no Prov rows): a rule is a
# claim about the world stated by the caller, not evidence.
# ------------------------------------------------------------------ #

def load_ordering(path):
    """Load ordering rows in file order. Returns [(line, arg1, arg2)].

    Three on-disk forms, all naming entities (raw surfaces or minted E-ids):
      .txt   'BEFORE | arg1 | arg2' rows — the extraction template's
             ORDERING shape, so the SAME rows work in both intakes
      .csv   header before,after (one pair per row)
      .json  [{"before": "...", "after": "..."}, ...]

    Shape errors raise IngestError (nothing is written); name resolution
    happens in resolve_ordering.
    """
    out = []
    ext = os.path.splitext(path)[1].lower()
    if ext == ".json":
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)
        if not isinstance(data, list):
            raise IngestError("ordering JSON root must be a list of objects")
        for i, item in enumerate(data):
            if not isinstance(item, dict):
                raise IngestError(f"ordering item {i} is not an object")
            a = str(item.get("before", "")).strip()
            b = str(item.get("after", "")).strip()
            if not a or not b:
                raise IngestError(f"ordering item {i}: 'before' and 'after' "
                                  f"must both be non-empty")
            out.append((i + 1, a, b))
        return out
    if ext == ".csv":
        with open(path, "r", newline="", encoding="utf-8") as f:
            reader = csv.DictReader(f)
            if not reader.fieldnames:
                raise IngestError("ordering CSV has no header row")
            fields = [fn.strip().lower() for fn in reader.fieldnames]
            for required in ("before", "after"):
                if required not in fields:
                    raise IngestError(f"ordering CSV missing column "
                                      f"{required!r} (header: {fields})")
            for ln, row in enumerate(reader, start=2):
                a = (row.get("before") or "").strip()
                b = (row.get("after") or "").strip()
                if not a and not b:
                    continue
                if not a or not b:
                    raise IngestError(f"ordering CSV line {ln}: 'before' and "
                                      f"'after' must both be non-empty")
                out.append((ln, a, b))
        return out
    if ext != ".txt":
        raise IngestError(f"unsupported ordering file type {ext!r} "
                          f"(use .txt, .csv or .json)")
    with open(path, "r", encoding="utf-8") as f:
        for ln, raw in enumerate(f, start=1):
            s = raw.strip()
            if not s or s.startswith("#"):
                continue
            parts = [p.strip() for p in s.split("|")]
            if len(parts) != 3 or parts[0].upper() != "BEFORE":
                raise IngestError(f"ordering line {ln}: {s!r} must be "
                                  f"'BEFORE | arg1 | arg2'")
            if not parts[1] or not parts[2]:
                raise IngestError(f"ordering line {ln}: ordering args must "
                                  f"be non-empty")
            out.append((ln, parts[1], parts[2]))
    return out


def resolve_ordering(rows, ent_ids, namespace=None):
    """Resolve ordering rows to minted entity-id pairs.

    ent_ids maps the extract's entity surfaces to their minted E-ids.
    namespace (design §13): the intake's identity prefix — an EXPLICIT
    minted-id argument is accepted only in the prefixed form ({ns}_E05);
    a bare E05 under a namespace is rejected as before (not an entity of
    this extract).
    Returns (pairs, warnings, rejects):
      pairs     [(a_id, b_id)] — deduped, in first-statement order
      warnings  [str] — duplicate rows collapsed
      rejects   [(line, msg)] — rows that cannot become a checkable rule

    A rule the engine could never check is REJECTED, never minted: both
    names must be entities with records in this extract (an entity no
    record mentions has no dating, so the Altered Sequence check would
    decline forever — OC-038). A self-rule (Before(x, x)) is rejected; an
    exact duplicate row is collapsed with a warning (the rule set is a
    set — and the KB stores duplicate facts once anyway, so collapsing
    changes nothing downstream; the caller should still know).
    """
    pairs, warns, rejects = [], [], []
    seen = {}
    ids = set(ent_ids.values())
    id_re = re.compile(rf"^{re.escape(namespace)}_E\d+$") if namespace \
        else re.compile(r"^E\d+$")

    def ent(raw):
        if raw in ent_ids:
            return ent_ids[raw]
        if id_re.match(raw) and raw in ids:
            return raw
        return None

    for ln, a_raw, b_raw in rows:
        a = ent(a_raw)
        if a is None:
            rejects.append((ln, f"{a_raw!r} names no entity in this extract "
                                f"(ordering args must be entities that "
                                f"appear in at least one CLAIM)"))
            continue
        b = ent(b_raw)
        if b is None:
            rejects.append((ln, f"{b_raw!r} names no entity in this extract "
                                f"(ordering args must be entities that "
                                f"appear in at least one CLAIM)"))
            continue
        if a == b:
            rejects.append((ln, f"Before({a_raw}, {b_raw}) is a self-rule "
                                f"(both resolve to {a})"))
            continue
        if (a, b) in seen:
            warns.append(f"ordering line {ln}: duplicate rule {a_raw} -> "
                         f"{b_raw} collapsed (first stated on line "
                         f"{seen[(a, b)]})")
            continue
        seen[(a, b)] = ln
        pairs.append((a, b))
    return pairs, warns, rejects


def write_entity_map(path, records, times, sources):
    """Write the raw-name -> minted-ID mapping CSV (audit trail)."""
    seen_ent, seen_src, seen_time = set(), set(), set()
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["id", "raw", "class"])
        for rec in records:
            for raw, eid in zip(rec["args"], rec["arg_ids"]):
                if eid not in seen_ent:
                    seen_ent.add(eid)
                    w.writerow([eid, raw, "entity"])
            if rec.get("time_id") and rec["time_id"] not in seen_time:
                seen_time.add(rec["time_id"])
                w.writerow([rec["time_id"], rec["time"], "time"])
            if rec.get("src_id") and rec["src_id"] not in seen_src:
                seen_src.add(rec["src_id"])
                w.writerow([rec["src_id"], rec["source"], "source"])


def ingest_one_kb(csv_path, namespace):
    """Ingest a single CSV into a namespaced .tl text (merge mode).

    Basic flow: load + validate + mint ids + emit_tl. Declarations,
    classes and ordering rules are single-mode concerns and are not
    supported here; callers that need them should use the single-input
    path. Returns (tl_text, claims, stats); claims is a list of dicts
    with rel/arg1/arg2/neg for manifest emission.
    """
    ext = os.path.splitext(csv_path)[1].lower()
    if ext == ".csv":
        records = load_csv(csv_path)
    elif ext == ".json":
        records = load_json(csv_path)
    else:
        raise IngestError(f"unsupported input type {ext!r} (use .csv or .json)")

    rejects = validate_records(records)
    if rejects:
        for rec, err in rejects:
            print(f"REJECT line {rec['line']}: {rec['rel_raw']!r} — {err}",
                  file=sys.stderr)
        raise IngestError(f"{len(rejects)} record(s) rejected; nothing written")

    if not records:
        raise IngestError("input contains no claims")

    times, sources, _ent_ids = mint_ids(records, namespace=namespace)

    header = [f"source: {csv_path}",
              f"claims: {len(records)}  entities: "
              f"{len({i for r in records for i in r['arg_ids']})}  "
              f"times: {len(times)}  sources: {len(sources)}"]
    if namespace:
        header.append(f"namespace: {namespace} (design §13 identity prefix)")

    text = emit_tl(records, times, sources, header,
                   doc_texts=None, declarations=[], classes_override={},
                   ordering=[], namespace=namespace)

    claims = []
    for r in records:
        claims.append({
            "rel": r.get("rel", ""),
            "arg1": r.get("arg1", ""),
            "arg2": r.get("arg2", ""),
            "neg": "1" if r.get("neg") else "0",
            "gold": r.get("gold") or "SUPPORTS",
        })
    stats = {
        "claims": len(records),
        "entities": len({i for r in records for i in r["arg_ids"]}),
        "times": len(times),
        "sources": len(sources),
    }
    return text, claims, stats


def _merge_main(argv):
    """Merge mode: ingest multiple --kb <csv> <ns> pairs into namespaced
    .tl files, then emit a manifest.tsv whose kb_path is a ;-list of all
    emitted .tl files (design §13 tooling emit support for ;-lists).

    CLI: truth_ingest.py --merge-dir <dir> --kb <csv> <ns> [--kb <csv> <ns>]...
    """
    merge_dir = None
    try:
        merge_dir = argv[argv.index("--merge-dir") + 1]
    except (ValueError, IndexError):
        print("ERROR: --merge-dir requires a directory argument",
              file=sys.stderr)
        return 2

    kbs = []
    i = 1
    while i < len(argv):
        if argv[i] == "--kb":
            if i + 2 >= len(argv):
                print("ERROR: --kb requires <csv> <ns>", file=sys.stderr)
                return 2
            kbs.append((argv[i + 1], argv[i + 2]))
            i += 3
        elif argv[i] == "--merge-dir":
            i += 2
        else:
            i += 1

    if not kbs:
        print("ERROR: --merge-dir requires at least one --kb <csv> <ns>",
              file=sys.stderr)
        return 2

    try:
        os.makedirs(merge_dir, exist_ok=True)
    except OSError as e:
        print(f"ERROR: cannot create merge dir {merge_dir}: {e}",
              file=sys.stderr)
        return 2

    all_claims = []
    kb_files = []
    for csv_path, ns in kbs:
        try:
            ns = validate_namespace(ns)
        except IngestError as e:
            print(f"ERROR: bad namespace {ns!r}: {e}", file=sys.stderr)
            return 2
        try:
            text, claims, stats = ingest_one_kb(csv_path, ns)
        except IngestError as e:
            print(f"ERROR: {csv_path}: {e}", file=sys.stderr)
            return 1
        tl_name = f"{ns}.tl"
        tl_path = os.path.join(merge_dir, tl_name)
        with open(tl_path, "w", encoding="utf-8", newline="") as f:
            f.write(text)
        kb_files.append(tl_name)
        all_claims.extend(claims)
        print(f"ingested {stats['claims']} claims from {csv_path} -> {tl_path}"
              f" ({stats['entities']} entities, {stats['times']} times,"
              f" {stats['sources']} sources)")

    kb_path_list = ";".join(f"{merge_dir}/{tl_name}".replace("\\", "/")
                            for tl_name in kb_files)
    manifest_path = os.path.join(merge_dir, "manifest.tsv")
    with open(manifest_path, "w", encoding="utf-8", newline="") as f:
        f.write("claim_id\tkb_path\trel\targ1\targ2\tfunctional\tneg\tgold\n")
        for idx, c in enumerate(all_claims, start=1):
            f.write(f"M{idx:03d}\t{kb_path_list}\t{c['rel']}\t{c['arg1']}"
                    f"\t{c['arg2']}\t0\t{c['neg']}\t{c['gold']}\n")
    print(f"manifest: {manifest_path} ({len(all_claims)} claims,"
          f" kb_path={kb_path_list})")
    return 0


# ------------------------------------------------------------------ #
# CLI
# ------------------------------------------------------------------ #

def main(argv):
    # --- atom manifest mode (program Target 3): JSON rows -> extended TSV ---
    if "--atom-manifest" in argv:
        if len(argv) != 4:
            print("ERROR: --atom-manifest <claims.json> <manifest.tsv>",
                  file=sys.stderr)
            return 2
        try:
            emit_atom_manifest_file(argv[2], argv[3])
        except (IngestError, OSError) as e:
            print(f"ERROR: {e}", file=sys.stderr)
            return 1
        return 0

    # --- merge mode: multiple namespaced KBs + ;-list manifest ---
    if "--merge-dir" in argv:
        return _merge_main(argv)

    if len(argv) < 3 or len(argv) > 16:
        print(__doc__)
        return 2
    in_path, out_path = argv[1], argv[2]
    map_path = None
    decl_path = None
    classes_path = None
    if "--entities" in argv:
        map_path = argv[argv.index("--entities") + 1]
    if "--declarations" in argv:
        decl_path = argv[argv.index("--declarations") + 1]
    if "--classes" in argv:
        classes_path = argv[argv.index("--classes") + 1]
    doc_path = None
    if "--doc-texts" in argv:
        doc_path = argv[argv.index("--doc-texts") + 1]
    ord_path = None
    if "--ordering" in argv:
        ord_path = argv[argv.index("--ordering") + 1]
    namespace = None
    if "--namespace" in argv:
        try:
            namespace = validate_namespace(argv[argv.index("--namespace") + 1])
        except IngestError as e:
            print(f"ERROR: {e}", file=sys.stderr)
            return 1
    pfx = f"{namespace}_" if namespace else ""

    ext = os.path.splitext(in_path)[1].lower()
    try:
        if ext == ".csv":
            records = load_csv(in_path)
        elif ext == ".json":
            records = load_json(in_path)
        else:
            raise IngestError(f"unsupported input type {ext!r} (use .csv or .json)")

        rejects = validate_records(records)
        if rejects:
            for rec, err in rejects:
                print(f"REJECT line {rec['line']}: {rec['rel_raw']!r} — {err}",
                      file=sys.stderr)
            raise IngestError(f"{len(rejects)} record(s) rejected; nothing written")

        if not records:
            raise IngestError("input contains no claims")

        times, sources, ent_ids = mint_ids(records, namespace=namespace)

        # Phase 2 — declared conventions: resolve the caller's declarations to
        # minted ids. Standing and objectives may legitimately name ids outside
        # this extract; those are minted (with a warning), never dropped.
        #
        # When --declarations is NOT provided, auto-generate defaults from the
        # data so every corpus carries convention declarations out of the box
        # (SourceRank, RelReq, Target, SlotClass). Detectors that need these
        # can fire instead of declining honestly. Explicit declarations from
        # --declarations override auto-generated defaults for the same
        # (relation, args) key.
        decl_rows, decl_warns = [], []
        classes_map = {}
        src_ids = {name: f"{pfx}S{i + 1}" for i, name in enumerate(sources)}
        rel_seen = {r["rel"] for r in records if r.get("rel")}
        time_ids = {t: f"{pfx}T{i:02d}" for i, t in enumerate(times)}

        # 1. Auto-generate defaults from the data (always).
        auto_rows = auto_generate_declarations(records, sources, ent_ids,
                                               namespace=namespace)
        # Key by (relation, tuple(args)) for merge dedup.
        decl_by_key = {}
        for row in auto_rows:
            key = (row["relation"], tuple(row["args"]))
            decl_by_key[key] = row

        # 2. If --declarations provided, load + resolve explicit rows, then
        #    overlay (explicit overrides auto-generated for same key).
        if decl_path:
            decls = load_declarations(decl_path)
            explicit_rows, explicit_warns = resolve_declarations(
                decls, ent_ids, src_ids, classes_map, rel_seen,
                time_ids=time_ids, namespace=namespace)
            decl_warns.extend(explicit_warns)
            for row in explicit_rows:
                key = (row["relation"], tuple(row["args"]))
                decl_by_key[key] = row  # explicit wins
            decl_rows = list(decl_by_key.values())
        else:
            decl_rows = auto_rows
        # Caller-declared entity classes (name = raw surface or E-id).
        if classes_path:
            ent_id_re = re.compile(rf"^{re.escape(namespace)}_E\d+$") \
                if namespace else re.compile(r"^E\d+$")
            for name, cls in load_classes(classes_path).items():
                eid = ent_ids.get(name)
                if eid is None and ent_id_re.match(name):
                    eid = name
                if eid is None:
                    raise IngestError(f"classes: {name!r} is neither a record "
                                      f"argument nor an E-id")
                classes_map[eid] = cls

        # Ordering rules (E3.5 scope c part 2; the template's ORDERING
        # section mirror): resolved through the SHARED resolver, so both
        # intakes accept and reject the same rows identically. Rejected
        # rows abort the ingest — a rule the engine could never check is
        # never silently dropped.
        ord_pairs, ord_warns, ord_rejects = [], [], []
        if ord_path:
            ord_pairs, ord_warns, ord_rejects = resolve_ordering(
                load_ordering(ord_path), ent_ids, namespace=namespace)
            if ord_rejects:
                for ln, msg in ord_rejects:
                    print(f"REJECT line {ln}: {msg}", file=sys.stderr)
                raise IngestError(f"{len(ord_rejects)} ordering row(s) "
                                  f"rejected; nothing written")
            if ord_pairs and not any(r.get("time_id") for r in records):
                ord_warns.append("ordering rules supplied but no record "
                                 "carries a time - the Altered Sequence "
                                 "check compares them against the evidence's "
                                 "dating and will decline")

        header = [f"source: {in_path}",
                  f"claims: {len(records)}  entities: "
                  f"{len({i for r in records for i in r['arg_ids']})}  "
                  f"times: {len(times)}  sources: {len(sources)}"]
        doc_texts = None
        if doc_path:
            with open(doc_path, "r", encoding="utf-8") as df:
                doc_texts = [ln.strip() for ln in df if ln.strip()]
            header.append(f"doc texts: {len(doc_texts)} chunks from {doc_path}")
        if decl_rows:
            header.append(f"declarations: {len(decl_rows)} from {decl_path}")
        if classes_map:
            header.append(f"declared entity classes: {len(classes_map)}")
        if ord_pairs:
            header.append(f"ordering rules: {len(ord_pairs)} from {ord_path}")
        if namespace:
            header.append(f"namespace: {namespace} (design §13 identity prefix)")
        text = emit_tl(records, times, sources, header, doc_texts=doc_texts,
                       declarations=decl_rows, classes_override=classes_map,
                       ordering=ord_pairs, namespace=namespace)

        with open(out_path, "w", encoding="utf-8") as f:
            f.write(text)
        if map_path:
            write_entity_map(map_path, records, times, sources)

        for w in decl_warns + ord_warns:
            print(f"WARN {w}", file=sys.stderr)
        n_neg = sum(1 for r in records if r["neg"])
        print(f"ingested {len(records)} claims ({n_neg} negated) -> {out_path}")
        n_ents = len({i for r in records for i in r["arg_ids"]})
        print(f"  entities: {n_ents}  times: {len(times)}  sources: {len(sources)}")
        if decl_rows:
            print(f"  declarations: {len(decl_rows)} from {decl_path} "
                  f"(conventions - no Prov rows)")
        if classes_map:
            print(f"  declared entity classes: {len(classes_map)}")
        if ord_pairs:
            print(f"  ordering rules: {len(ord_pairs)} from {ord_path} "
                  f"(no Prov rows)")
        if map_path:
            print(f"  entity map: {map_path}")
        return 0
    except IngestError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))