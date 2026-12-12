#!/usr/bin/env python3
"""Prepare an ETS2/ATS controls.sii for the EtsNowPlaying gamepad media control.

The plugin sends radio commands to the game through its own input device ("semantical.radionext?0" and so on). If the
same gamepad combo is also bound to the radio in controls.sii, the game would switch the radio *as well* when the
plugin controls Spotify (and twice when it controls the radio). This script removes only the joystick bindings
("joy.", "joy2.", ... : gamepads, wheels and other game controllers) from the five radio mixes and keeps everything
else byte for byte:

    radionext  radioprev  radioup  radiodown  radiotoggle

Keyboard bindings of these mixes stay, and "semantical.<mix>?0" is added where it is missing. With --devices only the
named controllers lose their radio bindings (for example keep the radio buttons of a steering wheel: --devices joy2).
Which controller is "joy", "joy2", ... depends on the order the game found them; the script prints what it removes.

Close the game first: it writes controls.sii when it exits. The file must be a plain text controls.sii (the game
writes it that way); binary/encrypted SII files are refused.

Usage:
    python patch_controls.py --check controls.sii                        # only report, write nothing
    python patch_controls.py controls.sii controls.gamepad-media.sii     # write a new file
    python patch_controls.py --in-place controls.sii                     # back up to controls.sii.bak-<time>, then patch
    python patch_controls.py --in-place --devices joy controls.sii       # only the first controller
"""

import argparse
import os
import re
import shutil
import sys
import time

RADIO_MIXES = ("radionext", "radioprev", "radioup", "radiodown", "radiotoggle")
JOY_RE = re.compile(r"\b(joy\d*)\.")
LINE_RE = re.compile(rb'^(?P<head>\s*config_lines\[\d+\]:\s*"mix\s+(?P<mix>[a-z0-9_]+)\s+`)(?P<expr>[^`]*)(?P<tail>`"\s*)$')


def split_top_level(expr):
    """Splits an expression at '|' and '||' outside of parentheses: [(operator_before, term), ...]."""
    terms, depth, start, op = [], 0, 0, ""
    i = 0
    while i < len(expr):
        c = expr[i]
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
        elif c == "|" and depth == 0:
            terms.append((op, expr[start:i].strip()))
            op = "||" if expr.startswith("||", i) else "|"
            i += len(op)
            start = i
            continue
        i += 1
    terms.append((op, expr[start:].strip()))
    return terms


def join_terms(terms):
    out = ""
    for n, (op, term) in enumerate(terms):
        out += term if n == 0 else " %s %s" % (op, term)
    return out


def term_devices(term):
    """The joystick devices a binding uses ("joy", "joy2", ...)."""
    return set(JOY_RE.findall(term))


def patch_expr(mix, expr, devices=None):
    """Returns the expression without its joystick terms (and with the semantical input).

    devices: None = every joystick device, otherwise only bindings that use one of these ("joy", "joy2", ...)."""
    terms = [t for t in split_top_level(expr) if t[1]]

    def removed(term):
        used = term_devices(term)
        return bool(used) and (devices is None or bool(used & devices))

    kept = [t for t in terms if not removed(t[1])]
    if kept and kept[0][0]:
        kept[0] = ("", kept[0][1])
    semantical = "semantical.%s?0" % mix
    if not any(t[1] == semantical for t in kept):
        kept.append(("|", semantical))
    # The last binding slot and the semantical input are joined with a single '|', like the game writes it.
    if len(kept) >= 2 and kept[-1][1] == semantical:
        kept[-1] = ("|", semantical)
    return join_terms(kept)


def process(data, devices=None):
    """Returns (new_bytes, changes, warnings)."""
    if not data.startswith(b"SiiNunit"):
        raise ValueError("not a plain text SII file (it must start with 'SiiNunit')")
    changes, warnings = [], []
    lines = data.splitlines(keepends=True)
    out = []
    mixes = {}
    for line in lines:
        body = line.rstrip(b"\r\n")
        ending = line[len(body):]
        m = LINE_RE.match(body)
        if m:
            mixes[m.group("mix").decode()] = m.group("expr").decode("utf-8")
        if m and m.group("mix").decode() in RADIO_MIXES:
            mix = m.group("mix").decode()
            expr = m.group("expr").decode("utf-8")
            new = patch_expr(mix, expr, devices)
            if new != expr:
                changes.append((mix, expr, new))
                body = m.group("head") + new.encode("utf-8") + m.group("tail")
        out.append(body + ending)

    missing = [mx for mx in RADIO_MIXES if mx not in mixes]
    if missing:
        warnings.append("mixes not found (nothing to do for them): " + ", ".join(missing))
    # Hints for the plugin's default combo (LB + right stick / X). Other modifiers: check your bindings yourself.
    if "joy.b5" not in mixes.get("cstm_mod_1", ""):
        warnings.append("cstm_mod_1 is not LB (joy.b5): with the plugin's default modifier LB, check that LB + right stick "
                        "and LB + X trigger no other game action")
    for look in ("j_look_lr_c", "j_look_ud_c"):
        if "no_cstm_mod" not in mixes.get(look, ""):
            warnings.append("%s does not use no_cstm_mod: the camera may move while LB + right stick is used" % look)
    return b"".join(out), changes, warnings


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input")
    ap.add_argument("output", nargs="?")
    ap.add_argument("--check", action="store_true", help="only report what would change")
    ap.add_argument("--force", action="store_true", help="overwrite the output file if it exists")
    ap.add_argument("--in-place", action="store_true",
                    help="patch the input file itself, after copying it to <input>.bak-<date>-<time>")
    ap.add_argument("--devices", help="comma separated joystick devices to clear, e.g. joy or joy,joy2 (default: all)")
    args = ap.parse_args(argv)

    devices = None
    if args.devices:
        devices = {d.strip() for d in args.devices.split(",") if d.strip()}
        bad = [d for d in devices if not re.fullmatch(r"joy\d*", d)]
        if bad or not devices:
            print("error: --devices takes joy, joy2, joy3, ... (got %s)" % args.devices, file=sys.stderr)
            return 2
    if args.in_place and args.output:
        print("error: give either an output file or --in-place, not both", file=sys.stderr)
        return 2

    with open(args.input, "rb") as f:
        data = f.read()
    try:
        new, changes, warnings = process(data, devices)
    except ValueError as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    for mix, old, now in changes:
        print("%s:\n  before: %s\n  after:  %s" % (mix, old, now))
    if not changes:
        print("nothing to change: the radio mixes have no gamepad bindings")
    for w in warnings:
        print("warning: %s" % w)
    if args.check:
        return 0
    if args.in_place:
        if not changes:
            print("unchanged: %s" % args.input)
            return 0
        backup = "%s.bak-%s" % (args.input, time.strftime("%Y%m%d-%H%M%S"))
        n = 1
        while os.path.exists(backup):
            n += 1
            backup = "%s.bak-%s-%d" % (args.input, time.strftime("%Y%m%d-%H%M%S"), n)
        shutil.copy2(args.input, backup)
        with open(args.input, "wb") as f:
            f.write(new)
        print("backup:  %s" % backup)
        print("written: %s (%d mix(es) changed)" % (args.input, len(changes)))
        return 0
    if not args.output:
        print("error: no output file given (use --check to only report, or --in-place)", file=sys.stderr)
        return 2
    if os.path.abspath(args.output) == os.path.abspath(args.input):
        print("error: refusing to overwrite the input file", file=sys.stderr)
        return 2
    if os.path.exists(args.output) and not args.force:
        print("error: %s exists (use --force)" % args.output, file=sys.stderr)
        return 2
    with open(args.output, "wb") as f:
        f.write(new)
    print("written: %s (%d mix(es) changed)" % (args.output, len(changes)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
