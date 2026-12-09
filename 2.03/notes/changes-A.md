# 2.01 -> 2.03: widget library and helpers

Area: 0x401000-0x4065b0 (widget.cpp/widget.h 0x401000-0x40563f, file.cpp 0x405e50-0x40609f,
GDI text helpers 0x4060a0-0x4061ef, strutil.cpp 0x4061f0-0x4065af). bignum.cpp and crt.cpp are
unchanged apart from addresses.

Every other function in the range is the 2.01 function, moved to a new address. Their diffs
show only relocation, register choice or reordered instructions: for example Dialog::Animate,
Button::Draw and ScrollBox::LButtonDown.

## Player-visible

1. **GDI leak in text boxes (regression, original only).** `Text::Draw` (0x402f00) clips each
   draw to the box with `CreateRectRgn` + `SelectClipRgn` and never deletes the region. A Text
   with no sprite is redrawn every frame, so a screen that shows one (the Help dialog, the net
   info pages, the store's designer text) leaks about one GDI object per frame. Win9x/NT stop
   at 10,000 objects per process, after which text and later all GDI drawing fail. That takes
   a few minutes on one of these screens. 2.04 still has no DeleteObject. The WIN11 build
   deletes the region.
2. **GDI leak in scroll lists (regression, original only).** `ScrollList::Draw` (0x401c00) now
   fills the selected line with `CreateSolidBrush(color)` on every redraw and never deletes the
   brush. In 2.01 it used a stock brush. Scroll lists redraw only when dirty, so this leak is
   slower than the Text one. The WIN11 build deletes the brush.
3. **Scroll lists take their own font and colours.** `ScrollList` gained `color` (+0x39) and
   `selColor` (+0x3d), and `Draw` now uses the list's `font` field. 2.01 always drew in
   Fixedsys, black on white. The constructor (Sprite*, ...) at 0x401ba0 sets Fixedsys 9, black
   and white, so default lists look the same. `DrawScrollLines` now gets the colours passed in.
4. **Text cursor blink is less reliable (regression).** `TextField::Draw` (0x403190) shows the
   `*` cursor whenever the field has the capture (`f & 4`) and `timeGetTime()/500` is odd. Unlike
   2.01's Label it no longer marks the field dirty when the blink changes. A field with a sprite
   therefore blinks only when something else redraws it. A `*` drawn just before the field loses
   the capture stays on screen until the next redraw. Fields without a sprite redraw every
   frame and still blink normally.
5. **Scrollable, word-wrapped text boxes (new).** `Text` (0x402d10-0x403070) draws with
   `DT_WORDBREAK` (plus `DT_CENTER` if flag 1). It is clipped to its rectangle, scrolled up by
   `scrollY` (+0x35), and stores the drawn height in `textH` (+0x31) so a scroll bar can size
   itself. Clicks inside a Text are taken (return 2) and go no further. Keys are ignored.
6. **Multi-line text entry (new).** `TextField::SetStyle` (0x403160) can set `multiline`
   (+0x35). The field then draws with `DT_WORDBREAK` instead of `DT_SINGLELINE`. Key handling
   (0x403330) is the same as 2.01's editable Label: backspace, Enter calls `onEnter`, characters
   ' '..'z' are added up to maxLen-1. A click inside plays the click sound if nothing else is
   playing (0x4032d0).
7. **Scroll bar widget (new).** `ScrollBar` (ctor 0x402260, Draw 0x402290, LButtonDown 0x4025d0,
   MouseMove 0x402700, Type 0x402740) draws a bar and thumb from its stretched sprite. It asks
   its callback for position `fn(-1)` and range `fn(-2)`, and calls `fn(pos)` when clicked or
   dragged. Its only user is the Help dialog (0x41f7b0). QUIRK: a ScrollBar without a sprite
   would crash in Draw.
8. **No read-only text-entry mode.** 2.01's `Label` was either a read-only label or an editable
   field, depending on `SetText`. 2.03 splits it into `Text` (read-only) and `TextField` (always
   editable). Callers had to pick one, and the weapon designer's name/description boxes became
   read-only `Text`s (see changes-D.md item 2).

## Not visible

9. **Widget type ids renumbered.** `Type()` values index a name table at 0x452350 (FPanel,
   FDialog, FImage, FText, FTextField, FButton, FButtonGroup, FSlider, FSelect, FList,
   FScrollbar, GPanel, GButton, GButtonGroup, GList, GSlider, UNKNOWN). Nothing reads that table.
   New ids:
   - Button 5 (was 4), List 6 (5), Slider 7 (6), RectList 8 (7), Panel 11 (9), ImageButton 12
     (10), ImageList 13 (11), ScrollList/ScrollBox 14 (12), Gauge 15 (13), Widget 16 (14).
   - New classes: Text 3, TextField 4, ScrollBar 10.
   - The type functions folded into other code are Container 0x40de60, Dialog 0x410ad0, Text
     0x410ae0, TextField 0x410b10 and Panel 0x42dc10.
   - No code in 2.03 branches on these ids in a way that changes behaviour.
10. **`Text::SetStyle` (0x402ed0)** sets the flags word whole, so it also clears or sets
    TEXT_OWNTEXT (2). A copied text (`SetTextCopy` 0x402e90) can then leak, or a borrowed one
    can be freed by the destructor (0x402e30). No 2.03 caller does this.
11. **ScrollBox constructor** (0x4035b0, with the (x, y, w, h) ScrollList constructor inlined) leaves the new
    `color`/`selColor` unset. ScrollBox::Draw does not read them, so this has no effect.
12. **Text constructors** leave `textH` and `scrollY` unset. The heap is zeroed on a fresh
    Win95 heap in practice. The WIN11 build sets both to 0.
13. **`LoadTextFile` (0x405fc0)** dropped 2.01's NULL check on the malloc result, so a failed
    allocation writes through NULL. WIN11 restores the check and closes the file handle.
14. **New string helpers** in strutil.cpp:
    - `StrCopyN(dst, src, size)` (0x406240): a bounded copy that always NUL-terminates and
      returns the length.
    - `StrCatf(buf, size, fmt, ...)` (0x406280): appends formatted text. Nothing calls it in
      2.03.
    - `StrInsertf(buf, size, fmt, ...)` (0x4062f0): puts formatted text at the start, used for
      the chat logs (net.cpp 0x434b70). QUIRK: both format into an unchecked 1024-byte buffer,
      and StrInsertf overflows `buf` if the new text alone is longer than size-1. net.cpp
      passes chat text as the format string, so a `%` in chat is a format bug in the original.
      See changes-C.md.
15. **2.01 Label functions removed**: the Label ctor/SetText/Draw/Key/LButtonDown group and its
    vtable 0x44c078. widget.h keeps a COMPAT copy of `Label` (untagged) only so that
    not-yet-ported callers still compile.
