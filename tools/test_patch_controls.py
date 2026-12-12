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


    def test_all_joystick_devices(self):
        two = SAMPLE.replace(b"derived(joy.rstick_right?0, joy.rx)", b"joy2.b7?0")
        new, _, _ = pc.process(two)
        self.assertNotIn(b"joy2.b7", new)
        self.assertIn(b'"mix radionext `keyboard.pgdn?0 | semantical.radionext?0`"', new)

    def test_devices_filter_keeps_other_controllers(self):
        two = SAMPLE.replace(b"derived(joy.rstick_right?0, joy.rx)", b"joy2.b7?0")
        new, _, _ = pc.process(two, devices={"joy"})
        self.assertIn(b"joy2.b7?0", new)          # e.g. a wheel button stays
        self.assertNotIn(b"joy.rstick_left", new)  # the gamepad loses its radio bindings
        new, _, _ = pc.process(two, devices={"joy2"})
        self.assertNotIn(b"joy2.b7", new)
        self.assertIn(b"joy.rstick_left", new)

    def test_joystick_word_boundary(self):
        self.assertEqual(pc.term_devices("keyboard.joy?0"), set())
        self.assertEqual(pc.term_devices("modifier(a?0, joy3.b1?0)"), {"joy3"})


class CommandLineTests(unittest.TestCase):
    def setUp(self):
        import tempfile
        self.dir = tempfile.mkdtemp()
        self.path = os.path.join(self.dir, "controls.sii")
        with open(self.path, "wb") as f:
            f.write(SAMPLE)

    def tearDown(self):
        import shutil
        shutil.rmtree(self.dir)

    def run_cli(self, *args):
        import contextlib
        import io
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            return pc.main(list(args))

    def test_in_place_backs_up_first(self):
        self.assertEqual(self.run_cli("--in-place", self.path), 0)
        backups = [n for n in os.listdir(self.dir) if n.startswith("controls.sii.bak-")]
        self.assertEqual(len(backups), 1)
        with open(os.path.join(self.dir, backups[0]), "rb") as f:
            self.assertEqual(f.read(), SAMPLE)  # the backup is the untouched original
        with open(self.path, "rb") as f:
            self.assertEqual(f.read(), pc.process(SAMPLE)[0])

    def test_in_place_twice_keeps_one_backup(self):
        self.run_cli("--in-place", self.path)
        self.assertEqual(self.run_cli("--in-place", self.path), 0)  # nothing to change: no new backup
        self.assertEqual(len([n for n in os.listdir(self.dir) if ".bak-" in n]), 1)

    def test_output_never_overwrites_input_or_existing(self):
        self.assertEqual(self.run_cli(self.path, self.path), 2)
        out = os.path.join(self.dir, "out.sii")
        self.assertEqual(self.run_cli(self.path, out), 0)
        self.assertEqual(self.run_cli(self.path, out), 2)
        self.assertEqual(self.run_cli("--force", self.path, out), 0)

    def test_bad_arguments(self):
        self.assertEqual(self.run_cli("--devices", "keyboard", "--check", self.path), 2)
        self.assertEqual(self.run_cli("--in-place", self.path, os.path.join(self.dir, "x.sii")), 2)
        with open(self.path, "rb") as f:
            self.assertEqual(f.read(), SAMPLE)


if __name__ == "__main__":
    unittest.main()
