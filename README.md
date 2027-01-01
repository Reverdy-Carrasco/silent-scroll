# silent scroll

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): hold SHIFT to scroll through a list without loading what you pass. Release SHIFT, and the selection loads.

In stock, the lists load every item you scroll over. With this pack, the sound you are playing stays until you have chosen the next one.

| SHIFT held: nothing loads | SHIFT released: the selection loads |
|---|---|
| ![The selection black on blue and black on ochre, the folder of the loaded sound in white](docs/images/shift.png) | ![The same selection, with the unit's usual look](docs/images/released.png) |

*Captured in the op1emu emulator.*

## Use

It works in the lists of sounds, engines, effects (the master's too), LFOs and sequencers, for synth and drum.

| To | Do this |
|---|---|
| **Scroll in silence** | Hold SHIFT, turn the blue knob (left column) or the ochre knob (right column) |
| **Load the selection** | Release SHIFT |
| **Change your mind** | Go back to where you started, then release SHIFT: nothing loads |

Without SHIFT, the lists work as in stock. There is no option and no page.

While SHIFT is held:

- the selection is drawn in black on solid blue or solid ochre;
- what is still loaded keeps its white text, in both columns, under the selection or not. In the right column you see it when its row on the left is selected;
- the right column stays visible (stock hides it in some lists);
- NAME, DEL, CANCEL and OK are hidden, because those keys do something else with SHIFT. They come back when you release it;
- CREATE (SHIFT + T1) stays in lists that have folders.

## Install

The pack was built and tested with the `base.pack` of open-field commit `f5b478f`.

1. Copy [`out/silent scroll.pack`](out/silent%20scroll.pack) into `user/pk/`.
2. Restart the unit.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## With other packs

Effects, engines, LFOs and sequencers from other packs scroll like the unit's own. So do the presets of [fx presets](https://github.com/Reverdy-Carrasco/fx-presets), [lfo presets](https://github.com/Reverdy-Carrasco/lfo-presets), [sequencer presets](https://github.com/Reverdy-Carrasco/sequencer-presets) and [slot presets](https://github.com/Reverdy-Carrasco/slot-presets).

![The list of effects while SHIFT is held](docs/images/effects.png)

## Good to know

- The grey and red knobs with SHIFT act like the ochre one.
- A key that acts on the list or leaves it (T1 to T4, a slot, a mode key...) loads the selection first.
- If you pressed DEL and have not confirmed yet, scrolling with SHIFT cancels the deletion.
- While you type a name, SHIFT and the knobs work as in stock.

## State

**Version 4, 2 January 2027. Validated on a real OP-1 Field**, after tests in the [op1emu](https://github.com/atticusmas/op1emu) emulator.

New in version 4: what is still loaded stays white while SHIFT is held. Only the drawing changed. Scrolling, loading and the places in the firmware are those of version 3.

Checked in the emulator:

- every list above;
- the engine, effect and LFO in memory do not change while you scroll, and change once on release;
- notes held or played while scrolling, renaming, deleting, creating a folder;
- quick scrolling at the unit's own timing (`--timing unit`);
- version 2 with 27 other packs together, none left out;
- version 4 in every list above, with fx presets, lfo presets, sequencer presets and slot presets; the list of sounds also at the unit's own timing;
- version 3 with fx train, lfo, tape recall, 8 tracks, sidechain, maestro and vtape: the lists of sounds, effects (TRAIN included) and LFOs.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md).

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/silent-scroll/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --all \
    --profile examples/silent-scroll/profile.json
python3 -I tools/pack_build.py build3 \
    --recipe examples/silent-scroll/recipe.json \
    --profile examples/silent-scroll/profile.json \
    --out "out/silent scroll.pack"
```

Built with open-field commit `f5b478f` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
