# sequencer presets

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): save, load and rename presets for every sequencer, the way the unit does it for its sounds.

| Hold SEQ to save | SHIFT + SEQ to load |
|---|---|
| ![The unit's own popup says SAVED, with the badge of SEQ OFF](docs/images/saved.png) | ![The list of sequencers in blue, with the presets of PATTERN in ochre](docs/images/list.png) |

*Captured in the op1emu emulator.*

**You make a sequencer for open-field?** It can have presets in this same list, with one file to copy and nobody to ask: see [the guide for pack authors](docs/for-pack-authors.md).

## Use

| To | Do this |
|---|---|
| **Save** | Hold SEQ for two seconds |
| **Open the list** | SHIFT + SEQ |
| **Choose a sequencer** | Blue knob |
| **Load a preset** | Ochre knob: each preset loads as you reach it |
| **Get your pattern back** | Ochre knob, left past the first preset |
| **Rename** | T1 |
| **Delete** | T4, then T4 again to confirm |

![Renaming a preset, with the unit's own editor](docs/images/rename.png)

- It works with PATTERN, ENDLESS, FINGER, SKETCH, ARPEGGIO and TOMBOLA, balls included. HOLD has nothing to save.
- Synth and drum have separate presets.
- A new preset is named after the date, like the unit's sounds: year, day of the year, number.

**Your pattern is kept only while the list is open.** Save it before you load a preset if you want to keep it.

## Install

The pack needs open-field's base 80 or later (`base.pack`).

1. Copy [`out/sequencer presets.pack`](out/sequencer%20presets.pack) into `user/pk/`.
2. Restart the unit.

The unit shows the pack as `seq presets`, because names stop at 15 characters. If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 2, 29 December 2026. Validated on a real OP-1 Field**, after tests in the [op1emu](https://github.com/atticusmas/op1emu) emulator.

Checked in the emulator:

- every pattern comes back exactly as it was saved, up to 999 steps in ENDLESS;
- presets are still there after a restart, renamed or deleted ones included;
- a damaged file, or one from another sequencer, is refused and your pattern stays;
- the unit's own sound presets still save, load and rename as stock;
- about twenty packs together, with none left out;
- a sequencer from another pack, joined with the guide's own example.

## Limits

- 99 presets for each sequencer and instrument, 400 in all.
- On a sequencer's page, a short press on SEQ acts when you release the key, so that holding it does not stop the sequencer.
- The display can freeze for about a quarter of a second when a very long ENDLESS pattern loads.

Presets are files in `user/pf/seq-synth/` and `user/pf/seq-drum/`. They stay there if you remove the pack.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md).

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/seq-presets/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/seq-presets/profile.json --all
python3 -I tools/pack_build.py card \
    --recipe examples/seq-presets/recipe.json \
    --out examples/seq-presets/seq_presets_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/seq-presets/recipe.json \
    --profile examples/seq-presets/profile.json \
    --out "out/sequencer presets.pack"
```

Built with open-field commit `da7af42` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field). `seq_presets.h`, the file made to be copied into other packs, is 0BSD: no credit needed.
