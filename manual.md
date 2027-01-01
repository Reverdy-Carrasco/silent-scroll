# silent scroll

Look through a list without changing the sound you hear.

## Scroll

Open a list of sounds, engines, effects, LFOs or sequencers. Hold `shift` and turn:

- `blue`: the left column
- `ochre`: the right column

![The list with shift held: the selection is black on blue and black on ochre, and the folder of the loaded sound is white](docs/images/shift.png)

The selection turns solid while `shift` is held. Nothing loads.

What is still loaded stays `white`, so you always see what you are hearing.

## Load

Release `shift`. The selection loads, once.

> Go back to where you started before you release, and nothing loads at all.

Without `shift`, the lists load at every step, as before.

## Good to know

- Notes still play the current sound while you scroll.
- `NAME` and `DEL` are hidden while `shift` is held, because those keys do something else with it. They come back when you release.
- `shift` + `T1` still creates a folder in the list of sounds. A key that acts on the list, or leaves it, loads your selection first.
