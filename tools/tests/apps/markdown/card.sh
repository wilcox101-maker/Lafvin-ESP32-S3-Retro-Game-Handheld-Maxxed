#!/bin/bash
set -e
mkdir -p "$1/notes/garden" "$1/notes/work"
printf '# Garden\n\nWater the plants.\n' > "$1/notes/a-garden-note.md"
printf 'plain text\n' > "$1/notes/work/log.txt"
cat > "$1/notes/sample.md" <<'M'
# Workshop list

Things to do **before Friday**. See the [wiring notes](wiring.md) for the *pins*, and `GPIO6` for the light. ~~Old plan~~

- [x] Order screws, M2 x 6
- [ ] Print the new battery cover
- [ ] Ask about the screen, and whether the longer cable fits behind the board
  - Second level
    1. First
    2. Second

> Measure twice, cut once.
> > A quote in a quote.

## Parts

| Part | Count | Price |
|:-----|:-----:|------:|
| Screws, M2 x 6, stainless steel with a flat head | 12 | 1.20 |
| Battery cover | 1 | 0.35 |
| **Cable** | 2 | 4.00 |

### Code

```c
int main(void)
{
    return 0; // a line that is much longer than the screen of the kit is wide
}
```

---

1. One &amp; two &copy; 2026
2. ![A kit](kit.jpg) and <b>HTML</b> <!-- not shown -->

Umlauts: äöü, Привет, Ελληνικά, “quotes” — and an emoji 🙂.
M
