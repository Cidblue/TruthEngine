#!/usr/bin/env python3
# Date: 2027-01-01
# Created: 2027-01-01
# Revised: 2027-01-01
"""Persistent regression tests for Target 3 atom inputs and Target 4 atoms.

Run from the project root:
    python tools/test_atom_inputs.py
"""
import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import truth_ingest as ti
import truth_extract_template as tpl
import truth_extract_validate as val


class AtomInputForms(unittest.TestCase):
    def test_slots_accept_canonical_and_structured_forms(self):
        expected = [("subject", "topman"), ("in", "clothing")]
        forms = [
            "subject=Topman;in=clothing",
            ["subject=Topman", "in=clothing"],
            [("subject", "Topman"), ("in", "clothing")],
            {"subject": "Topman", "in": "clothing"},
            [{"label": "subject", "value": "Topman"}, {"in": "clothing"}],
        ]
        for form in forms:
            with self.subTest(form=form):
                self.assertEqual(ti.parse_atom_slots(form), expected)

    def test_mods_accept_canonical_and_structured_forms(self):
        expected = [("Film", "subject", "sean_penn"),
                    ("Former", "time", "past_not_now")]
        forms = [
            "Film@subject=sean_penn;Former@time=past_not_now",
            ["Film@subject=sean_penn", "Former@time=past_not_now"],
            [("Film", "subject", "sean_penn"), ("Former", "time", "past_not_now")],
            {"Film@subject": "sean_penn", "Former@time": "past_not_now"},
            [{"pred": "Film", "slot": "subject", "value": "sean_penn"},
             {"Former@time": "past_not_now"}],
        ]
        for form in forms:
            with self.subTest(form=form):
                self.assertEqual(ti.parse_atom_mods(form), expected)

    def test_absent_constant_and_predicate_normalization(self):
        self.assertIsNone(ti.normalize_atom_constant("-", allow_absent=True))
        self.assertEqual(ti.normalize_atom_constant("Topman"), "topman")
        self.assertEqual(ti.normalize_atom_predicate("Born In"), "Born_In")
        self.assertEqual(ti.normalize_atom_predicate("tap_dancer"), "Tap_dancer")
        self.assertFalse(ti.is_fused_camel("T02"))
        self.assertEqual(ti.normalize_atom_constant("T02", allow_absent=False), "t02")
        for fused in ("IsActress", "BornIn"):
            with self.subTest(fused=fused):
                with self.assertRaises(ti.IngestError):
                    ti.normalize_atom_predicate(fused)

    def test_atom_manifest_accepts_structured_fields_and_uses_slot_values(self):
        rec = {
            "claim_id": "x", "pred": "Total", "arity": 3,
            "slots": {"subject": "ripon", "at": "840"},
            "time": "past", "mods": ["Around@at=840"],
            "sense": "SENSE_MINUTE_01",
        }
        self.assertEqual(ti.validate_atom_record(rec), [])
        with tempfile.TemporaryDirectory() as d:
            src = os.path.join(d, "rows.json")
            out = os.path.join(d, "manifest.tsv")
            with open(src, "w", encoding="utf-8") as f:
                import json
                json.dump([rec], f)
            self.assertEqual(ti.emit_atom_manifest_file(src, out), 1)
            with open(out, encoding="utf-8", newline="") as f:
                import csv
                row = list(csv.DictReader(f, delimiter="\t"))[0]
        self.assertEqual((row["arg1"], row["arg2"]), ("ripon", "840"))
        self.assertEqual(row["slots"], "subject=ripon;at=840")
        self.assertEqual(row["mods"], "Around@at=840")
        self.assertEqual(row["sense"], "SENSE_MINUTE_01")


class TemplateAtomContract(unittest.TestCase):
    def _template(self, atoms="", entities="janet_leigh", sources="FixtureSource",
                  senses=None):
        sense_block = ""
        if senses is not None:
            sense_block = f"SENSES:\n{senses}\n\n"
        return (
            "META:\n"
            "source_file: fixture.txt\n"
            "extractor: unit test\n"
            "date: 2027-01-01\n"
            "overall_confidence: high\n\n"
            f"ENTITIES:\n{entities}\n\n"
            "TIMES:\n\n"
            f"SOURCES:\n{sources}\n\n"
            f"{sense_block}"
            "CLAIMS:\n\n"
            "ATOMS:\n"
            f"{atoms}\n"
        )

    def test_single_word_atom_fixture_accepted(self):
        text = self._template(
            "Actress | 2 | subject=janet_leigh | past | - | "
            "SENSE_ACTRESS_01 | 0 | n | high | Janet Leigh was an actress.\n"
        )
        res = val.validate_template(text)
        self.assertEqual(res["errors"], [])
        self.assertEqual(len(res["records"]), 1)
        rec = res["records"][0]
        self.assertEqual(rec["atom_key"], "Actress")
        self.assertEqual(rec["sense"], "SENSE_ACTRESS_01")
        self.assertEqual(rec["context"], "Janet Leigh was an actress.")
        self.assertIn("Janet Leigh was an actress.", rec["comment"])

    def test_noncore_slot_maps_to_atom_key(self):
        text = self._template(
            "Study | 3 | subject=steve_ditko;at=school | past | - | "
            "SENSE_STUDY_01 | 0 | n | high | Steve Ditko studied at school.\n",
            entities="steve_ditko\nschool",
        )
        res = val.validate_template(text)
        self.assertEqual(res["errors"], [])
        self.assertEqual(res["records"][0]["atom_key"], "Study__at")

    def test_fused_predicate_rejected(self):
        for pred in ("IsActress", "BornIn"):
            with self.subTest(pred=pred):
                text = self._template(
                    f"{pred} | 2 | subject=janet_leigh | past | - | - | "
                    "0 | n | high | Janet Leigh was an actress.\n"
                )
                errs = val.validate_template(text)["errors"]
                self.assertTrue(errs, pred)
                self.assertTrue(any("fused CamelCase" in m for _, m in errs), errs)

    def test_multiword_slot_value_rejected(self):
        text = self._template(
            "Actress | 2 | subject=janet leigh | past | - | - | "
            "0 | n | high | Janet Leigh was an actress.\n",
            entities="janet leigh",
        )
        errs = val.validate_template(text)["errors"]
        self.assertTrue(any("multi-word" in m for _, m in errs), errs)

    def test_arity_and_time_frame_checks(self):
        bad_arity = self._template(
            "Actress | 3 | subject=janet_leigh | past | - | - | "
            "0 | n | high | Janet Leigh was an actress.\n"
        )
        self.assertTrue(any("slot count" in m for _, m in
                            val.validate_template(bad_arity)["errors"]))
        no_time = self._template(
            "Actress | 2 | subject=janet_leigh | - | - | - | "
            "0 | n | high | Janet Leigh was an actress.\n"
        )
        self.assertTrue(any("needs a time slot" in m for _, m in
                            val.validate_template(no_time)["errors"]))

    def test_legacy_claims_still_accepted(self):
        text = (
            "META:\nsource_file: x\nextractor: test\ndate: 2027-01-01\n"
            "overall_confidence: high\nENTITIES:\njanet_leigh\nTIMES:\n"
            "SOURCES:\nS\nCLAIMS:\n"
            "Actress | janet_leigh | - | - | 0 | n | high\n"
        )
        self.assertEqual(val.validate_template(text)["errors"], [])

    def test_generated_template_shows_v2_fields_and_llm_role(self):
        with tempfile.TemporaryDirectory() as d:
            src = os.path.join(d, "src.txt")
            with open(src, "w", encoding="utf-8") as f:
                f.write("Janet Leigh was an actress.\n")
            content = tpl.build_template(src)
        self.assertIn("ATOMS:", content)
        self.assertIn("SENSES:", content)
        self.assertIn("WORD | SENSE_ID | GLOSS", content)
        self.assertIn("PRED | ARITY | SLOTS | TIME | MODS | SENSE", content)
        self.assertIn("LLM ROLE", content)
        self.assertIn("never sees gold", content)
        self.assertIn("CONTEXT", content)

    def test_homonym_example_validates_all_senses(self):
        path = ROOT / "evals/truth/atom_template/homonym_example_filled.txt"
        res = val.validate_template(path.read_text(encoding="utf-8"))
        self.assertEqual(res["errors"], [])
        senses = {r["sense"] for r in res["records"]}
        self.assertEqual(senses, {"SENSE_MINUTE_01", "SENSE_MINUTE_02",
                                  "SENSE_READ_01", "SENSE_READ_02"})
        self.assertTrue(all(r["sense_gloss"] for r in res["records"]))

    def test_any_word_can_declare_multiple_senses(self):
        senses = (
            "bank | SENSE_BANK_01 | river_edge\n"
            "bank | SENSE_BANK_02 | money_place\n"
            "spring | SENSE_SPRING_01 | season\n"
            "spring | SENSE_SPRING_02 | water_source\n"
        )
        atoms = (
            "Bank | 2 | subject=river | past | - | SENSE_BANK_01 | 0 | n | high | The river bank was steep.\n"
            "Bank | 2 | subject=buildings | past | - | SENSE_BANK_02 | 0 | n | high | The bank lent money.\n"
            "Spring | 2 | subject=season | present | - | SENSE_SPRING_01 | 0 | n | high | Spring is warm.\n"
            "Spring | 2 | subject=water | past | - | SENSE_SPRING_02 | 0 | n | high | The spring was cold.\n"
        )
        res = val.validate_template(self._template(
            atoms, entities="river\nbuildings\nseason\nwater", senses=senses))
        self.assertEqual(res["errors"], [])
        self.assertEqual(
            [r["sense"] for r in res["records"]],
            ["SENSE_BANK_01", "SENSE_BANK_02", "SENSE_SPRING_01", "SENSE_SPRING_02"])

    def test_sense_registry_rejects_unknown_wrong_word_and_duplicate(self):
        senses = "bank | SENSE_BANK_01 | river_edge\nbank | SENSE_BANK_02 | money_place\n"
        atom = "Bank | 2 | subject=river | past | - | {sense} | 0 | n | high | The river bank was steep.\n"
        unknown = val.validate_template(self._template(
            atom.format(sense="SENSE_BANK_99"), entities="river", senses=senses))
        self.assertTrue(any("not declared in SENSES" in m for _, m in unknown["errors"]))
        wrong_word = val.validate_template(self._template(
            atom.format(sense="SENSE_SPRING_01"), entities="river",
            senses=senses + "spring | SENSE_SPRING_01 | season\n"))
        self.assertTrue(any("belongs to word" in m for _, m in wrong_word["errors"]))
        ambiguous = val.validate_template(self._template(
            atom.format(sense="-"), entities="river", senses=senses))
        self.assertTrue(any("declared senses" in m for _, m in ambiguous["errors"]))
        duplicate = val.validate_template(self._template(
            atom.format(sense="SENSE_BANK_01"), entities="river",
            senses=senses + "river | SENSE_BANK_01 | duplicate\n"))
        self.assertTrue(any("already declared" in m for _, m in duplicate["errors"]))


class SharedAtomContract(unittest.TestCase):
    def _emit(self, records):
        rejects = ti.validate_records(records)
        self.assertEqual(rejects, [])
        times, sources, _ = ti.mint_ids(records)
        return ti.emit_tl(records, times, sources)

    def test_direct_json_atom_record_maps_and_emits(self):
        with tempfile.TemporaryDirectory() as d:
            src = os.path.join(d, "atoms.json")
            with open(src, "w", encoding="utf-8") as f:
                import json
                json.dump([{
                    "pred": "Study", "arity": 3,
                    "slots": "subject=steve_ditko;at=school",
                    "time": "past", "mods": "-", "source": "S1",
                }], f)
            records = ti.load_json(src)
        text = self._emit(records)
        self.assertEqual(records[0]["rel"], "Study__at")
        self.assertEqual(records[0]["args"], ["steve_ditko", "school"])
        self.assertIn("Study__at(E00, E01, T00).", text)
        self.assertIn("ProvTime(P0001, T00).", text)
        self.assertIn("MentionText(T00, past).", text)

    def test_direct_csv_atom_record_accepted(self):
        with tempfile.TemporaryDirectory() as d:
            src = os.path.join(d, "atoms.csv")
            with open(src, "w", encoding="utf-8", newline="") as f:
                f.write("pred,arity,slots,time,mods\n"
                        "Actress,2,subject=janet_leigh,past,-\n")
            records = ti.load_csv(src)
        self._emit(records)
        self.assertEqual(records[0]["rel"], "Actress")

    def test_mixed_atom_and_legacy_record_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            src = os.path.join(d, "mixed.json")
            with open(src, "w", encoding="utf-8") as f:
                import json
                json.dump([{
                    "relation": "IsActress", "pred": "Actress",
                    "arity": 2, "slots": "subject=janet_leigh",
                    "time": "past",
                }], f)
            with self.assertRaises(ti.IngestError):
                ti.load_json(src)

    def test_frame_slot_label_and_order_checked(self):
        bad_label = {
            "pred": "Study", "arity": 3,
            "slots": "subject=steve_ditko;where=school", "time": "past",
        }
        errs = ti.validate_atom_record(bad_label)
        self.assertTrue(any("not in the frame" in m for m in errs), errs)
        bad_order = {
            "pred": "Study", "arity": 3,
            "slots": "at=school;subject=steve_ditko", "time": "past",
        }
        errs = ti.validate_atom_record(bad_order)
        self.assertTrue(any("does not match frame order" in m for m in errs), errs)

    def test_high_arity_evidence_gate_is_named(self):
        records = [{
            "line": 1, "pred": "Have", "arity": 4,
            "slots": "subject=greek_language;object=speaker;in=albania",
            "time": "present", "mods": "-",
        }]
        rejects = ti.validate_records(records)
        self.assertEqual(len(rejects), 1)
        self.assertIn("not yet producible", rejects[0][1])

    def test_evidence_iso_time_and_absent_evidence_slot(self):
        ok = {"pred": "Born", "arity": 3,
              "slots": "subject=francis_i;in=france", "time": "1494-09-12"}
        self.assertEqual(ti.validate_atom_record(ok), [])
        record = {"line": 1, "pred": "Born", "arity": 3,
                  "slots": "subject=francis_i;in=-", "time": "december"}
        with self.assertRaises(ti.IngestError):
            ti.map_atom_record(record, require_values=True)

    def test_claim_wildcard_slot_maps_to_predicate_key(self):
        record = {"line": 1, "pred": "Born", "arity": 3,
                  "slots": "subject=francis_i;in=-", "time": "december"}
        self.assertEqual(ti.validate_atom_record(record), [])
        ti.map_atom_record(record)
        self.assertEqual(record["rel_raw"], "Born")
        self.assertEqual(record["mod_raw"], "in")
        self.assertEqual(record["args"], ["francis_i"])
        self.assertEqual(record["atom_key"], "Born__in")

    def test_coordination_split_expands_atom_manifest_rows(self):
        import truth_fever as tf
        item = {
            "claim_id": "212317", "pred": "Artist", "arity": 2,
            "slots": "subject=mary_kate_olsen;subject=ashley_olsen",
            "time": "present",
            "mods": ("Child@subject=mary_kate_olsen;"
                     "Child@subject=ashley_olsen;Former@time=past_not_now"),
        }
        same = tf._coord_split_items(item, False)
        self.assertEqual(len(same), 1)
        rows = tf._coord_split_items(item, True)
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[0]["slots"], "subject=mary_kate_olsen")
        self.assertEqual(rows[1]["slots"], "subject=ashley_olsen")
        self.assertEqual(rows[0]["mods"],
                         "Child@subject=mary_kate_olsen;Former@time=past_not_now")
        self.assertEqual(rows[1]["mods"],
                         "Child@subject=ashley_olsen;Former@time=past_not_now")


if __name__ == "__main__":
    unittest.main(verbosity=2)
