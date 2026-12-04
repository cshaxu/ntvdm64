"""Preserve proven original exclusions across diagnostic-only source edits."""
import importlib.util
from pathlib import Path
import unittest
import sys

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location(
    'inventory', ROOT / 'tools/audit/inventory-host-mirror-diffs.py')
inventory = importlib.util.module_from_spec(spec)
spec.loader.exec_module(inventory)


class ReferenceExclusionsTest(unittest.TestCase):
    def setUp(self):
        self.original = b'#if DBG\nfirst();\n#endif\n#if DBG\nsecond();\n#endif\n'
        self.reference = b'#line 4\n#if DBG\n#error excluded\n#endif\n'
        self.current = self.reference.replace(b'#line 4\n', b'')
        self.identity = dict(path='unit.c', original_sha256=inventory.sha(self.original),
                             current_sha256=inventory.sha(self.reference))
        self.records = [dict(original_start=5, original_end=5, current_error=3)]

    def pair(self, **changes):
        values = dict(original=self.original, reference=self.reference,
                      current=self.current, identity=self.identity, records=self.records)
        values.update(changes)
        return inventory.reference_error_pairs(**values)

    def test_second_same_named_arm_survives_removed_line(self):
        self.assertEqual(self.pair(), {1: (3, 5)})
        self.assertEqual(self.pair(current=b'\n' + self.current), {2: (3, 5)})
        self.assertNotEqual(inventory.lines(self.reference), inventory.lines(self.current))

    def test_unchanged_repeated_guard_uses_original_discovery(self):
        reference = self.current  # No diagnostic anchor proving a repeated arm.
        identity = dict(self.identity, current_sha256=inventory.sha(reference))
        records = [dict(self.records[0], current_error=2)]
        self.assertEqual(inventory.changed_reference_pairs(
            self.original, reference, reference, identity, records), {})
        with self.assertRaises(ValueError):
            inventory.changed_reference_pairs(self.original, reference,
                b'\n' + reference, identity, records)
        with self.assertRaises(ValueError):
            inventory.changed_reference_pairs(self.original, reference, reference,
                dict(identity, current_sha256='bad'), records)

    def test_nonformat_changes_cannot_inherit(self):
        for suffix in (b'call();\n', b'/* changed */\n', b'#define X 1\n'):
            self.assertEqual(self.pair(current=self.current + suffix), {})
        self.assertEqual(self.pair(current=self.current.replace(b'DBG', b'OTHER')), {})
        self.assertEqual(self.pair(current=b'#line 4 "different.c"\n'+self.current), {})

    def test_wrong_hash_rejected(self):
        for key in ('original_sha256', 'current_sha256'):
            identity = dict(self.identity, **{key: '0' * 64})
            with self.assertRaises(ValueError): self.pair(identity=identity)

    def test_invalid_evidence_rejected(self):
        for changes in (dict(current_error=2), dict(original_end=4),
                        dict(original_start=3)):
            with self.assertRaises(ValueError):
                self.pair(records=[dict(self.records[0], **changes)])
        with self.assertRaises(ValueError): self.pair(records=self.records * 2)
        # Same guard and valid extent are insufficient: the saved source anchor
        # proves the second arm, so a substituted first-arm record is invalid.
        with self.assertRaises(ValueError):
            self.pair(records=[dict(original_start=2, original_end=2, current_error=3)])

    def test_original_error_is_not_exclusion(self):
        original = self.original.replace(b'second();', b'#error original diagnostic')
        identity = dict(self.identity, original_sha256=inventory.sha(original))
        with self.assertRaises(ValueError): self.pair(original=original, identity=identity)

    def test_original_guard_mismatch_rejected(self):
        original = self.original.replace(b'#if DBG\nsecond', b'#if OTHER\nsecond')
        identity = dict(self.identity, original_sha256=inventory.sha(original))
        with self.assertRaises(ValueError): self.pair(original=original, identity=identity)

    def test_reference_error_body_must_be_exclusive(self):
        reference = self.reference.replace(b'#error excluded', b'#error excluded\ncode();')
        identity = dict(self.identity, current_sha256=inventory.sha(reference))
        with self.assertRaises(ValueError):
            self.pair(reference=reference, current=reference, identity=identity)

    def test_immutable_witness_survives_multiple_generations(self):
        commit='a'*40
        record=dict(self.records[0],current_error=2,
                    proof='verified prior census/source '+commit+';')
        identity=dict(self.identity,current_sha256=inventory.sha(self.current))
        def load(revision,path):
            self.assertEqual((revision,path),(commit,'unit.c'))
            return self.reference
        pairs,witnesses=inventory.witnessed_reference_pairs(self.original,
            self.current,self.current,identity,[record],load)
        self.assertEqual(pairs,{1:(3,5)})
        with self.assertRaises(ValueError):
            inventory.witnessed_reference_pairs(self.original,self.current,
                self.current,identity,[dict(record,proof='verified prior census/source bad;')],load)
        record['witness']=witnesses[1]
        later=b'\n'+self.current
        pairs,again=inventory.witnessed_reference_pairs(self.original,
            self.current,later,identity,[record],load)
        self.assertEqual(pairs,{2:(3,5)})
        self.assertEqual(again[2],witnesses[1])
        for mutation in (dict(original_start=2,original_end=2),dict(current_error=3),
                         dict(witness=dict(record['witness'],sha256='0'*64)),
                         dict(witness=dict(record['witness'],error=2))):
            with self.assertRaises(ValueError):
                inventory.witnessed_reference_pairs(self.original,self.current,
                    later,identity,[dict(record,**mutation)],load)
        with self.assertRaises(AssertionError):
            inventory.witnessed_reference_pairs(self.original,self.current,later,
                identity,[dict(record,witness=dict(record['witness'],commit='b'*40))],load)
        changed=self.current+b'call();\n'
        with self.assertRaises(ValueError):
            inventory.witnessed_reference_pairs(self.original,changed,changed,
                dict(identity,current_sha256=inventory.sha(changed)),[record],load)
        self.assertEqual(inventory.witnessed_reference_pairs(self.original,
            self.current,changed,identity,[record],load),( {}, {} ))


if __name__ == '__main__':
    unittest.main()
