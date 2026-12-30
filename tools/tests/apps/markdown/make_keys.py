#!/usr/bin/env python3
"""Writes keys.txt: what to press in the Markdown app. Letters go through the six tiles, as a player would type them.

  make_keys.py > keys.txt
"""
ORDER = ["UP", "LEFT", "RIGHT", "DOWN", "B", "A"]
TILES = [["abcdef", "ghijkl", "mnopqr", "stuvwx", "yz.,'-", "#*?\n\1\2"], ["123456", "7890()", "[]_`>!", ":;/+=\"", "<$%&@|", "{}\\^~\2"]]
out = ["# Made by make_keys.py", "wait 200"]


def press(*keys):
    out.extend("press " + key for key in keys)


def tile(page, char):
    for i, six in enumerate(TILES[page]):
        if char in six:
            press(ORDER[i], ORDER[six.index(char)])
            return True
    return False


def write(text):  # capitals only where the app sets them by itself
    page = 0
    for char in text:
        if char == " ":
            press("START")
            page = 0
        elif not tile(page, char.lower()):
            tile(page, "\2")
            page = 1 - page
            tile(page, char)
        if char == "\n":
            page = 0


def shot(name):
    out.append("shot " + name)
    out.append("wait 100")


# The list, and the welcome note's page
shot("list")
press("DOWN", "DOWN", "DOWN", "A")  # sample.md, behind two folders and one note
shot("page-top")
press("RIGHT")
shot("page-table")
press("RIGHT")
shot("page-code")
press("RIGHT", "RIGHT", "RIGHT", "RIGHT")
shot("page-end")
press("OPTION")
shot("page-paper")
press("OPTION", "OPTION", "MENU")
shot("page-menu")
press("A")
shot("contents")
press("UP", "A")
press("SELECT", "SELECT")
shot("box")
press("A")
shot("box-ticked")
press("B", "B")

# A new note
press("UP", "UP", "UP", "UP", "A")
shot("new")
press("MENU", "DOWN", "DOWN", "A", "B")  # from the letter keys to the six tiles
shot("tiles")
press("OPTION+A")
shot("shortcuts")
press("UP")
write("Workshop list")
press("RIGHT")
shot("second-press")
press("SELECT")
write("\n")
press("OPTION+A", "DOWN")
write("Order scre")
shot("suggestion")
press("OPTION")
write("\nPrint the cover")
press("OPTION+A", "LEFT")
shot("bold")
write("\n\nSome text. And more")
press("OPTION+SELECT")
write("much: 42!")
press("OPTION+UP", "OPTION+UP", "OPTION+DOWN", "OPTION+B", "OPTION+START")
shot("moved")
press("MENU")
shot("edit-menu")
press("A")
shot("saved")
press("A", "MENU", "DOWN", "DOWN", "A", "B")
shot("letter-keys")
press("A", "RIGHT", "A", "B", "DOWN", "DOWN", "DOWN", "A")
shot("letter-keys-wide")
press("MENU", "DOWN", "A")
shot("undone")
out.append("wait 4000")  # the draft is written now, and then the power goes
shot("end")
print("\n".join(out))
