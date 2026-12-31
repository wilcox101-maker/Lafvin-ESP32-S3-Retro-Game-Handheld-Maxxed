#!/usr/bin/env python3
"""Collects the texts of rg_gui_confirm and rg_gui_alert, and the messages put together with snprintf, for test_dialogs.c. MIT licence."""
import re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STRING = r'(?:"(?:[^"\\]|\\.)*"|RG_\w+)'
JOINED = r'(%s(?:\s*%s)*)' % (STRING, STRING)
FILL = {"d": "12345", "u": "12345", "s": "a name of 20 letters", "x": "105", "c": "x"}

def fill(text):
    text = re.sub(r"%(?:%|[-0-9.]*l*([dusxc]))", lambda m: FILL[m.group(1)] if m.group(1) else "%", text)
    return re.sub(r"RG_\w+", '"/sd/retro-go/firmware"', text)

out = []
for folder in ("components/retro-go", "launcher/main", "updater/main"):
    for path in sorted((ROOT / folder).glob("*.c")):
        source = path.read_text(encoding="utf-8")
        for m in re.finditer(r'rg_gui_(confirm|alert)\(\s*(?:_\()?("[^"]*"|[\w>.-]+)\)?,\s*(?:_\()?([^;]*)', source):
            text = re.match(JOINED, m.group(3))
            if text:
                out.append((m.group(2), text.group(1), 2 if m.group(1) == "confirm" else 1))
        for m in re.finditer(r'snprintf\((?:message|text), sizeof\((?:message|text)\),\s*' + JOINED, source):
            out.append(('"%s"' % path.name, m.group(1), 2))
        # Reasons that a caller shows, and the longest name a network can have
        for m in re.finditer(r'return ' + JOINED + r'(?= :|;)', source):
            if "\\n" in m.group(1):
                out.append(('"%s"' % path.name, m.group(1), 1))
for problem in re.findall(r'"(The network %s[^"]*)"', (ROOT / "components/retro-go/rg_gui.c").read_text(encoding="utf-8")):
    out.append(('"Available Releases"', '"%s"' % problem.replace("%s", "WWWWWWWW a network of 32 letters"), 1))
for title, text, answers in out:
    print("{%s, %s, %d}," % (title if title.startswith('"') else '"Title"', fill(text), answers))
print("%d texts" % len(out), file=sys.stderr)
