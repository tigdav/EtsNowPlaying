#!/usr/bin/env python3
"""Prepare an ETS2/ATS controls.sii for the EtsNowPlaying gamepad media control.

The plugin sends radio commands to the game through its own input device ("semantical.radionext?0" and so on). If the
same gamepad combo is also bound to the radio in controls.sii, the game would switch the radio *as well* when the
plugin controls Spotify (and twice when it controls the radio). This script removes only the gamepad ("joy...")
bindings from the five radio mixes and keeps everything else byte for byte:

    radionext  radioprev  radioup  radiodown  radiotoggle

Keyboard bindings of these mixes stay, and "semantical.<mix>?0" is added where it is missing.

It never touches the input file: it writes a new file (and refuses to overwrite an existing one unless --force).
The file must be a plain text controls.sii (the game writes it that way); binary/encrypted SII files are refused.

Usage:
    python patch_controls.py controls.sii controls.gamepad-media.sii
    python patch_controls.py --check controls.sii      # only report, write nothing
"""

import argparse
import re
import sys

RADIO_MIXES = ("radionext", "radioprev", "radioup", "radiodown", "radiotoggle")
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


def patch_expr(mix, expr):
    """Returns the expression without its gamepad terms (and with the semantical input)."""
    terms = [t for t in split_top_level(expr) if t[1]]
    kept = [t for t in terms if "joy." not in t[1]]
    if kept and kept[0][0]:
        kept[0] = ("", kept[0][1])
    semantical = "semantical.%s?0" % mix
    if not any(t[1] == semantical for t in kept):
        kept.append(("|", semantical))
    # The last binding slot and the semantical input are joined with a single '|', like the game writes it.
    if len(kept) >= 2 and kept[-1][1] == semantical:
        kept[-1] = ("|", semantical)
    return join_terms(kept)


def process(data):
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
            new = patch_expr(mix, expr)
            if new != expr:
                changes.append((mix, expr, new))
                body = m.group("head") + new.encode("utf-8") + m.group("tail")
        out.append(body + ending)

    missing = [mx for mx in RADIO_MIXES if mx not in mixes]
    if missing:
        warnings.append("mixes not found (nothing to do for them): " + ", ".join(missing))
    if "joy.b5" not in mixes.get("cstm_mod_1", ""):
        warnings.append("cstm_mod_1 is not LB (joy.b5): check that the plugin's modifier does not trigger other game actions")
    for look in ("j_look_lr_c", "j_look_ud_c"):
        if "no_cstm_mod" not in mixes.get(look, ""):
            warnings.append("%s does not use no_cstm_mod: the camera keeps moving while LB + right stick is used" % look)
    return b"".join(out), changes, warnings


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input")
    ap.add_argument("output", nargs="?")
    ap.add_argument("--check", action="store_true", help="only report what would change")
    ap.add_argument("--force", action="store_true", help="overwrite the output file if it exists")
    args = ap.parse_args(argv)

    with open(args.input, "rb") as f:
        data = f.read()
    try:
        new, changes, warnings = process(data)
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
    if not args.output:
        print("error: no output file given (use --check to only report)", file=sys.stderr)
        return 2
    import os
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
