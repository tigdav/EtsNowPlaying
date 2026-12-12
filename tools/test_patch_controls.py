#!/usr/bin/env python3
"""Tests for patch_controls.py (run: python -m unittest tools/test_patch_controls.py, or just run this file)."""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import patch_controls as pc  # noqa: E402

MOD = "cstm_mod_1?0 & (! cstm_mod_2?0) & (! cstm_mod_3?0) & (! cstm_mod_4?0) & (! cstm_mod_5?0) & (! cstm_mod_6?0)"

SAMPLE = (
    'SiiNunit\r\n{\r\ninput_config : _nameless.1.2.3 {\r\n'
    ' config_lines: 9\r\n'
    ' config_lines[0]: "device joy `xinput.xinput_gamepad_1`"\r\n'
    ' config_lines[1]: "mix cstm_mod_1 `unbound?0 | joy.b5?0`"\r\n'
    ' config_lines[2]: "mix j_look_lr_c `no_cstm_mod?0`"\r\n'
    ' config_lines[3]: "mix j_look_ud_c `no_cstm_mod?0`"\r\n'
    ' config_lines[4]: "mix radiotoggle `keyboard.home?0 || modifier(' + MOD + ', joy.b3?0) | semantical.radiotoggle?0`"\r\n'
    ' config_lines[5]: "mix radionext `keyboard.pgdn?0 || modifier(' + MOD + ', derived(joy.rstick_right?0, joy.rx)) | semantical.radionext?0`"\r\n'
    ' config_lines[6]: "mix radioprev `keyboard.pgup?0 || modifier(' + MOD + ', derived(joy.rstick_left?0, joy.rx)) | semantical.radioprev?0`"\r\n'
    ' config_lines[7]: "mix radioup `unbound?0 || modifier(' + MOD + ', derived(joy.rstick_up?0, joy.ry)) | semantical.radioup?0`"\r\n'
    ' config_lines[8]: "mix radiodown `unbound?0 || modifier(' + MOD + ', derived(joy.rstick_down?0, joy.ry))`"\r\n'
    ' config_lines[9]: "mix light `keyboard.l?0 || modifier(no_cstm_mod?0, short_press(joy.b3?0)) | semantical.light?0`"\r\n'
    '}\r\n\r\n}\r\n'
).encode("utf-8")


class PatchTests(unittest.TestCase):
    def test_split(self):
        terms = pc.split_top_level("a?0 || f(x | y, (z || w)) | s?0")
        self.assertEqual(terms, [("", "a?0"), ("||", "f(x | y, (z || w))"), ("|", "s?0")])

    def test_radio_mixes_lose_gamepad_only(self):
        new, changes, warnings = pc.process(SAMPLE)
        text = new.decode("utf-8")
        self.assertIn('"mix radiotoggle `keyboard.home?0 | semantical.radiotoggle?0`"', text)
        self.assertIn('"mix radionext `keyboard.pgdn?0 | semantical.radionext?0`"', text)
        self.assertIn('"mix radioprev `keyboard.pgup?0 | semantical.radioprev?0`"', text)
        self.assertIn('"mix radioup `unbound?0 | semantical.radioup?0`"', text)
        # The semantical input is added where it was missing.
        self.assertIn('"mix radiodown `unbound?0 | semantical.radiodown?0`"', text)
        self.assertEqual(len(changes), 5)
        self.assertEqual(warnings, [])

    def test_everything_else_is_byte_identical(self):
        new, _, _ = pc.process(SAMPLE)
        old_lines = SAMPLE.split(b"\r\n")
        new_lines = new.split(b"\r\n")
        self.assertEqual(len(old_lines), len(new_lines))
        for a, b in zip(old_lines, new_lines):
            if any(("mix %s " % m).encode() in a for m in pc.RADIO_MIXES):
                continue
            self.assertEqual(a, b)
        self.assertNotIn(b"\n\n", new.replace(b"\r\n", b"\r"))  # still CRLF everywhere

    def test_idempotent(self):
        once, _, _ = pc.process(SAMPLE)
        twice, changes, _ = pc.process(once)
        self.assertEqual(once, twice)
        self.assertEqual(changes, [])

    def test_refuses_binary(self):
        with self.assertRaises(ValueError):
            pc.process(b"ScsC\x00\x01binary")

    def test_warnings(self):
        other = SAMPLE.replace(b"joy.b5?0", b"joy.b6?0").replace(b"mix j_look_lr_c `no_cstm_mod?0`", b"mix j_look_lr_c `1`")
        _, _, warnings = pc.process(other)
        self.assertEqual(len(warnings), 2)


if __name__ == "__main__":
    unittest.main()
