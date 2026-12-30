#!/usr/bin/env python3
"""Makes main/word_list.c, the words the editor suggests, most used first. MIT licence, see extras/LICENCE.txt.

  make_word_list.py <folder with books as .txt> > ../main/word_list.c

The order comes from counting words in books that are in the public domain in the US, from Project Gutenberg. Their
numbers there: 11 35 36 55 98 174 209 345 730 863 1155 1250 1342 1661 2009 2148 2852 4363 5230 6133 10743 14838 20203
41445 58866 61262 64317 67138. Nothing of their text is kept. Old books don't know what people write notes about today,
so the words in TODAY, written for this app, go in behind the first 500.
"""
import collections
import glob
import re
import sys

TODAY = """todo update version email phone message meeting project website internet password username account login computer laptop
keyboard screen battery charger cable adapter connector resistor capacitor voltage current circuit solder soldering firmware software
hardware sensor button switch speaker display module board controller handheld console game games level player score save backup
download upload install installed settings setting config folder file files card memory storage flash driver error errors bug fixed
test tests testing tested result results release build builds feature features issue issues request review merge branch commit
repository markdown heading list link links picture video music radio shopping groceries milk bread butter cheese eggs coffee
chicken rice pasta tomato tomatoes onion onions potato potatoes salad breakfast lunch dinner recipe minutes minute hour hours today
tomorrow yesterday tonight weekend monday tuesday wednesday thursday friday saturday sunday january february march april may june
july august september october november december birthday appointment doctor dentist holiday flight ticket tickets hotel address
invoice payment budget receipt order ordered delivery package parcel print printer printed plastic filament screws screw tools
workshop measure measured inches metal wiring power supply amplifier antenna wireless network router server online offline check
checked reminder remember important urgent finished pending ideas notes note summary example examples warning reference source sources
code function program script design layout prototype replace replaced remove removed repair repaired cleaning garage garden bicycle
truck car tyres engine parts spare number numbers temperature percent average maximum minimum""".split()
OLD = set("""thee thou thy thine hath doth whilst thence whence hither thither upon unto shew shewn betwixt countenance ejaculated
damn damned queer gutenberg ebook electronic trademark foundation sahib monsieur madame mademoiselle negro""".split())

count, seen, capital = collections.Counter(), collections.Counter(), collections.Counter()
for name in glob.glob(sys.argv[1] + "/*.txt"):
    text = open(name, encoding="utf-8", errors="ignore").read()
    text = re.sub(r"(?s)^.*?\*\*\* ?START OF.*?\*\*\*", "", text)
    text = re.sub(r"(?s)\*\*\* ?END OF.*", "", text)
    words = re.findall(r"(?<![\w'’])[A-Za-z]{4,14}(?![\w'’])", text)
    lower = collections.Counter(w.lower() for w in words)
    size = max(len(words), 1)
    for word, n in lower.items():
        count[word] += min(n / size, 0.001)  # no book may push its own favourite
        seen[word] += 1
    capital.update(w.lower() for w in words if w[0].isupper())
    capital.subtract(w.lower() for w in words if w[0].islower())
ranked = [w for w, _ in sorted(count.items(), key=lambda i: (-i[1], i[0])) if seen[w] >= 6 and capital[w] <= 0 and w not in OLD]
words = list(dict.fromkeys(ranked[:500] + [w for w in TODAY if len(w) > 3] + ranked))[:5000]
print("// Made by tools/make_word_list.py, which says where the words come from. MIT licence, see extras/LICENCE.txt.")
print("const char word_list[] =")
line = ""
for word in words:
    if len(line) + len(word) > 110:
        print('    "%s"' % line)
        line = ""
    line += word + " "
print('    "%s";' % line)
