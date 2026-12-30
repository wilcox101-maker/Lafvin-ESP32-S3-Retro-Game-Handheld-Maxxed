#!/usr/bin/env python3
"""Broken, huge and hostile files for hostile.sh, all harmless to keep. hostile.py <folder> <how many random ones>"""
import os, random, sys

out, count = sys.argv[1], int(sys.argv[2])
os.makedirs(out, exist_ok=True)
K = 1024
FULL = 512 * K


def fill(text, size=FULL):
    text = text if isinstance(text, bytes) else text.encode()
    return (text * (size // len(text) + 1))[:size]


files = {
    "empty": b"", "one": b"x", "newline": b"\n", "bom": b"\xef\xbb\xbf", "bom-only-half": b"\xef\xbb", "nul": b"# a\0b\n", "utf16": "# Hi\n".encode("utf-16"),
    "crlf": b"# A\r\n\r\n- [ ] b\r\n- [x] c\r\n", "mixed-ends": b"a\r\nb\nc\rd\r\n", "cr-last": b"a\r\nb\r", "controls": bytes(range(1, 32)) * 50 + b"\x7f",
    "bad-utf8": bytes(range(128, 256)) * 40, "cut-utf8": b"abc \xf0\x9f\x99", "overlong": b"\xc0\xaf\xe0\x80\xaf\xf0\x80\x80\xaf" * 20,
    "style-forgery": b"\x01\x7f\x01\xff\x02\x02 | \x01", "entities": b"&#0; &#1; &#2; &#xD800; &#x110000; &#99999999999; &amp; &nope; &#x1F600; &NotEqualTilde;",
    "box-forms": b"- [ ]\n- [x]\n- [X] a\n- [ ] \n1. [ ] b\n> - [ ] c\n- - [ ] d\n",
    "full-letters": fill("a"), "too-long": fill("a", FULL + 1), "full-words": fill("word "), "full-spaces": fill(" "), "full-lines": fill("\n"), "full-crlf": fill("a\r\n", 3 * 170000),
    "full-quotes": fill(">"), "quotes-lines": fill("> > > > a\n"), "full-dashes": fill("- "), "items": fill("- \n"), "boxes": fill("- [ ] a\n"), "numbers": fill("999999999. a\n"),
    "nest": b"".join(b" " * (2 * i) + b"- a\n" for i in range(700)), "headings": fill("# a\n"), "rules": fill("---\n\n"), "fence-open": b"```\n" + fill("x\n", 300 * K),
    "code": fill("    a\n"), "stars": fill("*"), "stars-words": fill("*a **b "), "underscores": fill("_a"), "brackets": fill("["), "links": fill("[a](b) "), "links-open": fill("[a]("),
    "link-nest": b"[" * 50000 + b"a" + b"](b)" * 50000, "images": fill("![a"), "ticks": b"".join(b"`" * i + b" " for i in range(1, 900)), "tildes": fill("~~a"), "lt": fill("<"), "tags": fill("<a b='c'>"),
    "comments": fill("<!-- "), "comment-lines": fill("a <!-- b -->\n"), "autolinks": fill("www.a.b "), "mails": fill("a@b.c "), "at": fill("a@"), "urls": fill("https://"),
    "refs": b"".join(b"[r%d]: /u%d\n" % (i, i) for i in range(20000)) + fill("[r1] ", 50 * K), "ref-same": fill("[a]: /b\n"),
    "table-wide": b"|a" * 5000 + b"|\n" + b"|-" * 5000 + b"|\n" + b"|b" * 5000 + b"|\n", "table-long": b"|a|b|\n|-|-|\n" + fill("|c|d|\n", 400 * K), "tables": fill("|a|\n|-|\n|b|\n\n"),
    "table-empty": b"||\n|-|\n||\n", "table-words": b"|a|b|c|\n|-|:-:|-:|\n|" + fill("word ", 60 * K) + b"|" + fill("x", 3000) + b"|y|\n",
    "table-12": b"|" + b"abc def|" * 14 + b"\n|" + b"-|" * 14 + b"\n|" + b"abc def|" * 14 + b"\n", "mixed": fill("# a\n> - [ ] *b* `c`\n>   1. d\n\n|a|b|\n|-|-|\n|c|d|\n\n"),
}
rng = random.Random(1)
pieces = [b"# ", b"## ", b"- ", b"* ", b"1. ", b"- [ ] ", b"- [x] ", b"> ", b"```", b"~~~\n", b"`", b"**", b"*", b"_", b"~~", b"[", b"](", b")", b"![", b"]: ", b"|", b"|-|-|\n", b"---\n",
          b"===\n", b"\n", b"\n\n", b"    ", b"\t", b"\\", b"&amp;", b"&#65;", b"<b>", b"<!--", b"-->", b"<", b">", b"a", b"word ", b"\xc3\xa9", b"\xf0\x9f\x99\x82", b"\xff", b"\r\n", b"\r",
          b"\x01", b"\x02", b"https://a.b/", b"<br>", b"long" * 30, b" "]
for i in range(count):
    data = b"".join(rng.choice(pieces) for _ in range(rng.choice([5, 30, 200, 2000])))
    files["random-%05d" % i] = data
for name, data in files.items():
    open(os.path.join(out, name + ".md"), "wb").write(data)
