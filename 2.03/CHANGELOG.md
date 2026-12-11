# Blast Doors 2.03: changelog

What changed from 2.01, and how the reconstruction differs from the original exe. [PATCH-NOTES.md](../PATCH-NOTES.md#203-june-1999) has the full list, and `notes/changes-*.md` the details by address. There's no 2.02 in between: what I call 2.01 was released as 2.02. See [2.01 or 2.02?](../CHANGELOG.md#201-or-202).

## 2.03 (27 June 1999)

New:

- The Online Demolition League on the Blast Net page: chat, Most Kills and Top Score rankings by day, week, month or year, and a list of who's online. Round scores are reported to the server.
- Help works. The Help buttons show `Manual.htm` as scrolling text. F1 still does nothing.
- Settings are saved when you quit. There's a "shared copy" mode for when the game is started from a network share.
- Redrawn network pages, and a new set of UI controls: word-wrapped scrolling text, multi-line entry fields and a scroll bar.

Fixed: a long owner callsign no longer overflows, and ini keys are no longer saved with a doubled `=`.

Balance, AI, weapons, maps and cheat codes are unchanged.

New problems:

- The game crashes at the end of every single-player or hot-seat round. With no server connected, the new score report calls through a NULL pointer. 2.04 fixes this.
- The Help dialog has no frame, because `Art/HelpDlg.bmp` isn't shipped.
- Text boxes leak a GDI region every time they're drawn, and scroll lists leak a brush.
- Weapon Designer names and descriptions can no longer be typed, and hot-seat names are thrown away.
- The rankings are off by one.
- Server chat is used as a format string, so a `%` can crash the game or garble the text.

## The reconstruction

Built from the 2.01 reconstruction: unchanged functions were carried over and changed ones rewritten. All of 2.01's `WIN11:` changes carry over. New ones:

- The GDI region and brush leaks are fixed.
- A text box's height and scroll position start at 0.
- `LoadTextFile` checks its allocation and closes its file.
- The round-end score report is skipped when there's no server, so single-player rounds don't crash.
- Server chat is printed with `"%s"`, the rankings list is capped at 20 entries, and the ranking line index is checked.

About 140 original bugs are kept and marked `QUIRK:`.
