# Sticky Notes Widget

A soft, floating sticky-note widget for Windows, built as a [Windhawk](https://windhawk.net) mod. It lives inside `explorer.exe`, so it starts with Windows whenever Windhawk does, and needs no separate program.

**Version:** 1.5  **Author:** Danyal Khan

---

## What it does

- **Up to 8 notes**, each with its own colored index tab on the side of the widget.
- **Checklists**: add a checkbox to any line, click it to tick it, and ticked items get a line through them.
- **Reminders**: pick a line, pick a time, and a notification slides in with a tune when it is due.
- **Whiteboard**: a temporary drawing board with pens, shapes, colors and an eraser. Save a screenshot of it as a PNG.
- **Smooth look**: anti-aliased rounded edges, vector icons, and colors that fade when they change.
- **Everything is saved automatically** (notes, colors, position, size, pin state and reminders).

---

## Install

1. Install [Windhawk](https://windhawk.net) and open it.
2. Click **Create a new mod** (the `+` button).
3. Replace the whole template with the contents of the `.wh.cpp` source file.
4. Click **Compile Mod** (Ctrl+B), then **Enable mod**.

The widget appears on screen right away. Use **Ctrl+Alt+N** to show or hide it.

**Compiler options** (already set in the source header): `-lgdi32 -lgdiplus -lwinmm`
**Injected into:** `explorer.exe`

---

## Using the widget

### Top bar

From left to right:

| Button | What it does |
|---|---|
| Checkbox | Adds a checkbox to the current line. Click it again on a line that already has one to **remove** it. |
| Bell | Opens the reminder popup for the current line. |
| Whiteboard | Opens the temporary whiteboard. |
| Bin | Deletes the current note **immediately**, with no confirmation. If it is your last note, its text is cleared instead. |
| + | Creates a new note (each new note gets the next pastel color). |
| Pin | Keeps the widget always on top and locks it in place. |
| Colors | Opens the color popup. |

### Notes and tabs

- Click a tab to switch notes. The selected tab is a little wider.
- Tabs match their note color by default, but you can give a tab its own color.
- Tabs can be on the left or the right (see [Settings](#settings)).

### Moving and resizing

- **Unpinned:** drag the top bar to move the widget. Drag the right edge, bottom edge or bottom-right corner to resize it.
- **Pinned:** the widget is locked in place and stays on top.
- Closing the widget only hides it. Use the shortcut to bring it back.

### Checkboxes

- Click the checkbox button to add a box, or press Enter on a checkbox line to start the next item.
- Click a box to tick or untick it. Ticked items get a line through the text.
- Pressing Enter on an empty checkbox item removes the box and ends the list.

### Colors

The color popup has three rows:

| Row | Meaning |
|---|---|
| **Note** | Color of the note body. |
| **Text** | Color of the text. **A** means automatic (dark or light, depending on the note). |
| **Tab** | Color of the note's tab. **=** means "same as the note". |

---

## Reminders

1. Write a line in your note and put the cursor on it (or select some text).
2. Click the **bell**.
3. Pick a time and press **Set reminder** (or press Enter).

In the reminder popup:

- **Arrows** change the hour (±1) and the minutes (±5). The **mouse wheel** does the same: over the left half it changes hours, over the right half it changes minutes.
- **Quick chips:** `+10 min`, `+30 min`, `+1 hour`, `Tomorrow` (9:00).
- **Upcoming** lists your next reminders. Click the ✕ next to one to cancel it.
- **Esc** closes the popup. Clicking outside it closes it too.
- With the 12-hour clock selected, an **AM/PM** button appears next to the minutes. Click it to flip between morning and evening.

A small badge on the bell shows how many reminders are pending.

### When a reminder is due

A notification slides in at the bottom-right of the screen and plays your chosen tune. It never steals keyboard focus.

| Button | What it does |
|---|---|
| **Snooze 10 min** | Reminds you again in 10 minutes. |
| **Done** | Dismisses the notification. |
| **✕** | Dismisses the notification. |

The tune stops when the last notification is closed. Reminders survive restarts, and any that came due while the widget was not running show up when it starts.

---

## Whiteboard

A scratch board for quick sketches. It is **temporary**: closing it erases everything.

**Tools:** Pen, Line, Arrow, Rectangle, Ellipse, Triangle, Eraser
**Colors:** 8 pen colors (picking a color while the eraser is active switches back to the pen)
**Sizes:** 3 pen sizes (the eraser is three times thicker than the pen)

| Control | What it does |
|---|---|
| **Save image** | Saves what you see as a PNG in `Pictures\Whiteboard` and also copies it to the clipboard. |
| **Clear** | Wipes the board right away. |
| **✕** | Closes the whiteboard and erases the drawing. |
| Title bar | Drag to move the whiteboard anywhere. |
| Edges and corners | Drag any edge or corner to resize it. |

Shapes show a live preview while you drag and are placed when you let go. If you shrink the board and make it bigger again, your drawing is still there. Clicking the whiteboard button while it is open just brings it to the front.

Saved files are named like `Whiteboard_2026-10-29_14-30-05.png`.

---

## Settings

Open the mod's **Settings** tab in Windhawk.

### Show / hide shortcut

| Setting | Default | Notes |
|---|---|---|
| Ctrl / Alt / Shift / Win | Ctrl + Alt | Any combination of modifiers. |
| Key | `N` | A letter, a number, or `F1` to `F12`. |

If the shortcut is already used by another program, you hear a beep and it will not register. Pick a different combination.

### Tabs

| Setting | Default | Range |
|---|---|---|
| Tabs on the right side | off | off = left, on = right |
| Tab width | 16 | 8 - 40 |
| Selected tab width | 24 | 8 - 40 |
| Tab height | 40 | 16 - 56 |
| Gap between tabs | 1 | 0 - 12 |

### Notepad size

| Setting | Default | Range |
|---|---|---|
| Notepad width | 340 | 290 - 1600 |
| Notepad height | 400 | 360 - 1600 |

Applied when you save the settings. The widget always keeps enough height for all 8 tabs. Resizing by dragging still works and the size is remembered.

### Alarm tune

| Setting | Default | Notes |
|---|---|---|
| Time format | 24-hour clock | 24-hour (`14:30`) or 12-hour (`2:30 PM`). Used in the reminder popup and the notification. |
| Play a tune | on | Turn the sound off if you only want the visual notification. |
| Tune | Chime | Chime, Cheerful melody, Soft bell, Digital alarm clock. Built in, no sound files needed. |
| Volume | 70 | 10 - 100 (%) |
| Repeat | 2 | How many times the tune plays (1 - 6). |
| Own sound file | empty | Full path to a `.wav` file. If set, it replaces the built-in tunes. |

When you change the tune, volume, repeat or sound file, the tune plays once as a preview. Changing only the time format does not.

---

## Where your data is stored

Everything lives in `%APPDATA%\WhNotepad`:

| File | Contents |
|---|---|
| `note_0.txt` ... `note_7.txt` | The text of each note (plain UTF-8). |
| `state.ini` | Window position and size, active note, pin state and colors. |
| `reminders.txt` | Pending reminders (tab-separated: time, color, text). |

Deleting a note also removes its text file. The whiteboard saves nothing by itself; only images you save go to `Pictures\Whiteboard`.

To move your notes to another PC, copy the `WhNotepad` folder to the same place there.

---

## Troubleshooting

| Problem | Try this |
|---|---|
| The mod does not load at all | A typo in the settings block at the top of the source file stops Windhawk from loading it. Check the YAML indentation. |
| The widget is not visible | Press the show / hide shortcut. If its saved position was off-screen, it is moved back to a visible spot on startup. |
| The shortcut does nothing (and beeps) | Another program already uses it. Choose a different key combination in Settings. |
| The reminder tune is silent | Check the volume of **Explorer** in the Windows volume mixer, and that "Play a tune" is on. |
| Nothing happens when I click the checkbox button | Click inside the note's text first so the cursor is on the line you want. |
| Two widgets appear | Only one should ever appear. A named mutex stops other Explorer processes from creating a second one. Restart Explorer if you see an odd state. |

---

## Notes and limitations

- The note body is a plain Windows text box, so there is no bold, italic or other rich formatting. Strikethrough on ticked items is drawn separately.
- Because the text box sits in its own small window on top of the note, dragging the widget can lag by a frame.
- The checkbox characters use the **Segoe UI Symbol** font, which ships with Windows.
- The whiteboard is not saved between sessions by design. Use **Save image** to keep a drawing.

---

## Version history

| Version | Changes |
|---|---|
| 1.5 | 12-hour / 24-hour time format option with an AM/PM button in the reminder popup. |
| 1.4 | Whiteboard (tools, colors, eraser, resize, save image). Checkbox button now removes an existing checkbox. Minimum widget width raised to 290. |
| 1.3 | Alarm tunes (4 built-in plus your own `.wav`), volume and repeat settings, tune preview. |
| 1.2 | Settings for tab side, tab size and notepad size. New reminder popup layout. |
| 1.1 | Tabs only differ in width (the selected one is wider). |
| 1.0 | Hover animation removed from tabs. |
| 0.9 | Index-divider tab shape, reminders (bell, popup, notification) and a configurable shortcut. |
| 0.8 | Smooth color fades and strikethrough on ticked checkboxes. |
| 0.7 | Bin button in the top bar. Tab color follows the note color. |
| 0.4 - 0.6 | Smooth edges (layered window), manual resizing, and fixes for size drift. |
| 0.1 - 0.3 | First version: notes inside Explorer, tabs, top bar buttons, color popup, pin. |
