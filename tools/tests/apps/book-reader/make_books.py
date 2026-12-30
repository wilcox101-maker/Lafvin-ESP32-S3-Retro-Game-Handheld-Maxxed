#!/usr/bin/env python3
"""Books for the tests, whole ones and broken ones: make_books.py <folder>. The words are made up here. MIT licence."""
import os
import sys
import zipfile

OUT = sys.argv[1]
WORDS = ("the kit lay on the desk and its small screen lit the room while rain ran down the window and nobody spoke a word about "
         "lighthouses maps kettles or the long road north because every page had to be turned by hand before the evening was over").split()


def prose(seed, words):
    out, n = [], seed * 7 + 1
    for i in range(words):
        n = (n * 1103515245 + 12345) % 2**31
        w = WORDS[(n >> 8) % len(WORDS)]
        out.append(w.capitalize() if i == 0 or out[-1].endswith(".") else w)
        if i % 13 == 12:
            out[-1] += "."
    return " ".join(out) + "."


def chapter(number, paragraphs, extra=""):
    body = "".join("<p>%s</p>\n" % prose(number * 100 + i, 40 + i % 5 * 20) for i in range(paragraphs))
    return ('<?xml version="1.0" encoding="utf-8"?>\n<html xmlns="http://www.w3.org/1999/xhtml"><head><title>No &lt;title&gt; here</title>'
            '<style>p { color: red }</style></head><body class="a>b"><h2>Chapter %d<br/>The &amp; sign</h2>%s%s</body></html>' % (number, extra, body))


STYLED = ('<p>Plain, <b>bold</b>, <i>italic</i>, <b><i>both</i></b> and <strong>strong</strong>words.<!-- not <b>this</b> --> Caf&eacute; na&#239;ve, '
          '&ldquo;quotes&rdquo;&nbsp;&mdash; &#x20AC;5&hellip; Grüße, Żółw, Привет, Ελλάδα, 日本.</p>'
          '<ul><li>first point</li><li>second point</li></ul><hr/><p>One line<br/>and the next line.</p>'
          '<p>Donaudampfschifffahrtsgesellschaftskapitänsmützenabzeichenverordnungsentwurf is one word.</p><script>if (a < b) alert("no")</script>')
CONTAINER = '<container><rootfiles><rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles></container>'


def epub(name, chapters, old=False, extra=None, skip=(), method=zipfile.ZIP_DEFLATED):
    manifest = "".join('<item id="c%d" href="text/part%%20%d.xhtml" media-type="application/xhtml+xml"/>' % (i, i) for i in range(len(chapters)))
    spine = "".join('<itemref idref="c%d"/>' % i for i in range(len(chapters)))
    if old:
        manifest += '<item id="ncx" href="toc.ncx" media-type="application/x-dtbncx+xml"/>'
        toc = "toc.ncx", "<ncx><navMap>" + "".join('<navPoint><navLabel><text>Old part %d</text></navLabel><content src="text/part%%20%d.xhtml#a"/></navPoint>' % (i, i)
                                                   for i in range(len(chapters))) + "</navMap></ncx>"
    else:
        manifest = '<item href="nav.xhtml" id="nav" properties="nav" media-type="application/xhtml+xml"/>' + manifest
        toc = "nav.xhtml", '<html xmlns:epub="x"><body><nav epub:type="toc"><ol>' + "".join(
            '<li><a href="text/part%%20%d.xhtml"><span>%s</span></a></li>' % (i, "Cover" if i == 0 else "Chapter %d: rain &amp; maps" % i)
            for i in range(len(chapters))) + '</ol></nav><nav epub:type="page-list"><a href="text/part%200.xhtml">1</a></nav></body></html>'
    opf = ('<?xml version="1.0"?><opf:package xmlns:opf="o" xmlns:dc="d"><opf:metadata><dc:title>%s</dc:title><dc:creator>A. Tester</dc:creator></opf:metadata>'
           '<opf:manifest>%s</opf:manifest><opf:spine%s>%s</opf:spine></opf:package>') % (name, manifest.replace("<item", "<opf:item"), ' toc="ncx"' if old else "",
                                                                                         spine.replace("<item", "<opf:item"))
    files = {"META-INF/container.xml": CONTAINER, "OEBPS/content.opf": opf, "OEBPS/" + toc[0]: toc[1], **(extra or {})}
    files.update({"OEBPS/text/part %d.xhtml" % i: c for i, c in enumerate(chapters)})
    path = os.path.join(OUT, name + ".epub")
    with zipfile.ZipFile(path, "w", method) as z:
        z.writestr(zipfile.ZipInfo("mimetype", (2026, 12, 30, 0, 0, 0)), "application/epub+zip", zipfile.ZIP_STORED)
        for file, data in files.items():
            if file not in skip:
                info = zipfile.ZipInfo(file, (2026, 12, 30, 0, 0, 0))
                info.compress_type = method
                z.writestr(info, data)
    return path


def text(name, data):
    with open(os.path.join(OUT, name), "wb") as f:
        f.write(data)


def damaged(source, name, change):
    data = bytearray(open(source, "rb").read())
    text(name, bytes(change(data)))


os.makedirs(os.path.join(OUT, "Series"), exist_ok=True)
COVER = '<html><body><svg><text>drawn</text></svg><img src="cover.jpg"/></body></html>'
good = epub("The rain book", [COVER, chapter(1, 6, STYLED), chapter(2, 60), chapter(3, 400), chapter(4, 3)])
epub("Series/An old book", [chapter(1, 5), chapter(2, 5)], old=True, method=zipfile.ZIP_STORED)
lines, line = [], ""
for p in range(300):
    for w in (prose(p, 60) + " ").split():
        if len(line) + len(w) > 70:
            lines.append(line.rstrip())
            line = ""
        line += w + " "
    lines += [line.rstrip(), ""]
    line = ""
text("Wrapped at seventy.txt", b"\xEF\xBB\xBF" + "\r\n".join(lines).encode())
text("Windows letters.txt", ("Grüße “quoted” – 5 € for a café.\n\nIndented:\n    one\n    two\n\n" + prose(3, 30)).encode("cp1252"))
text("notes.pdf", b"not listed")
# Must be refused with a message, or opened as far as they go
epub("x locked", [chapter(1, 2)], extra={"META-INF/encryption.xml": '<e xmlns:enc="http://www.w3.org/2001/04/xmlenc#"><m Algorithm="http://www.w3.org/2001/04/xmlenc#aes256-cbc"/></e>'})
epub("x no chapters", [])
epub("x no container", [chapter(1, 2)], skip=("META-INF/container.xml",))
damaged(good, "x cut short.epub", lambda d: d[:len(d) // 2])
damaged(good, "x flipped.epub", lambda d: d[:900] + bytes(b ^ 0x55 for b in d[900:6000]) + d[6000:])
text("x empty book.epub", b"")
text("x not a zip.epub", b"hello" * 100)
text("x sixteen.txt", "hello".encode("utf-16"))
text("x zeros only.txt", bytes(500))
text("x empty text.txt", b"")
