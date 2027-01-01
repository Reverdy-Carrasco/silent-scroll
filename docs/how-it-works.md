# How silent scroll works

The lists of sounds, engines, effects, LFOs and sequencers are one browser in the firmware. It loads what the cursor lands on at every step.

## Scrolling

The firmware hands a knob turned with SHIFT to the list as knob 4 to 7. Over the browser, the pack takes those turns. It steps the list's own two knobs and draws the cursor with the firmware's functions, and never calls the list's handler.

## Loading

When SHIFT goes up:

1. the knobs are put back where they were when scrolling began;
2. the list's own handler is given the shortest turn that lands on the row, then the one that lands on the item.

So whatever handles the list, the firmware or a pack in front of it, loads as it does for a turn made by hand. A folder would load its first sound at step 2: that load is held back when another sound of the folder follows.

If the list was closed or changed in between, the selection is dropped.

## The look

Just before the list's picture is drawn, the pack swaps the fill of the two selections and blackens the selected names. The original fills are kept and put back when SHIFT goes up.

What is still loaded is then written in the firmware's own light grey: the row and the item where scrolling began, or, before any turn, those under the cursor. A folder with none of its items chosen is not marked, since nothing in it is loaded.

## Places

| Address | Form | Role |
|---|---|---|
| `0x8c0b1c14` | call | A knob turned: the object that takes it |
| `0x8c0b1b64` | call | A key down with SHIFT: the object that takes it |
| `0x8c0bef48` | jump | The browser: a key up |
| `0x8fc31f60` | jump | The browser's screen: hide the second column (replaced) |
| `0x8fc343c8` | call | The browser's screen: just before its picture is drawn |
| `0x8fc343e8` | load | Which words stand under the list: CANCEL and OK, or CREATE |
| `0x8fc34400` | load | The same: NAME and DEL |

Everything runs on the key thread, except the look, which runs on the display thread.
