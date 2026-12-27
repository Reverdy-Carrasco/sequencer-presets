# Give your sequencer presets

You wrote a sequencer for open-field ([level 5](https://github.com/LaP0573/open-field/blob/main/docs/level-5.md)). With one file and two short functions, it gets presets like the unit's own. You don't need to ask us, to be listed here, or to credit anyone.

![ECHO, a sequencer from another pack, in the list with its three presets](images/other-pack.png)

*A test build of open-field's `echo` example, joined with this file.*

| Done for you | Yours to write |
|---|---|
| The hold on `SEQ`, the popup, the list, renaming, deleting, the files, separate presets for synth and drum | One function that gives your data, one that takes it back |

If sequencer presets is not on the unit, nothing changes: your pack runs as before.

## 1. Copy the file

Copy [`seq_presets.h`](../examples/seq-presets/seq_presets.h) next to your sources. Its licence is 0BSD: use it, change it and share it freely, with no notice to keep.

Your `recipe.json` stays the same. Don't add `seq presets` to `works_with`: the link is optional and made when the unit starts.

## 2. Write the two functions, and join

Here is a whole example, for a sequencer of 16 steps:

```cpp
#include "seq_presets.h"

struct Pattern { unsigned length; unsigned steps[16]; };
static Pattern patterns[2];                      // what your sequencer plays: 0 the synth's, 1 the drum's

struct Preset { unsigned version; Pattern pattern; };

static int my_save(unsigned host, void* out, unsigned room) {
    if (room < sizeof(Preset)) return 0;
    Preset* p = (Preset*)out;
    p->version = 1;
    p->pattern.length = patterns[host].length;
    for (int i = 0; i < 16; ++i) p->pattern.steps[i] = patterns[host].steps[i];
    return sizeof(Preset);                       // the bytes written; 0 or less: nothing to save
}

static int my_load(unsigned host, const void* data, unsigned bytes) {
    const Preset* p = (const Preset*)data;
    if (bytes != sizeof(Preset) || p->version != 1) return 0;            // not a preset of ours
    if (p->pattern.length < 1 || p->pattern.length > 16) return 0;
    unsigned was = op1f_mask();                  // your tick may run at any moment
    patterns[host].length = p->pattern.length;
    for (int i = 0; i < 16; ++i) patterns[host].steps[i] = p->pattern.steps[i];
    op1f_unmask(was);
    return 1;                                    // taken
}

static const SeqPresets my_presets = { sizeof(SeqPresets), "my-seq", my_save, my_load };
```

Then, at the top of your card's frame function:

```cpp
static int joined;
if (!joined) { joined = 1; seq_presets_join(&my_presets); }
```

That's all. Replace `my-seq` with the `name` of your sequencer's ask in `recipe.json` (not its label).

## 3. Try it

1. Put `base.pack`, `sequencer presets.pack` and your pack on the unit, or in the [op1emu](https://github.com/atticusmas/op1emu) emulator.
2. Choose your sequencer and hold `SEQ` for two seconds: the popup says SAVED.
3. Change your pattern, then press `SHIFT` + `SEQ`. The preset you just saved is highlighted: turn the ochre knob left. Your changed pattern is still there.
4. Turn it right: the saved pattern comes back. Turn it left again: your changed pattern returns.

If this doesn't work, check that `seq_presets_join` returns 1. It returns 0 when sequencer presets is absent, when the table is incomplete, when the name is one of the unit's own or already joined, or when 16 sequencers have joined.

## The rules

- **`host`** is 0 for the synth and 1 for the drum.
- **Thread.** Both functions run on the display thread, one at a time, never inside your own frame function. Your `tick` and `key` can run meanwhile: keep the time under `op1f_mask` short. For a big pattern, fill a second copy and switch to it with one word.
- **`save` must change nothing.** It is also called just before the first preset is loaded, to keep the current pattern. Those bytes may then go back to `load`.
- **`load` can be called often**, once for each preset the knob passes, and while your sequencer plays.
- **Check before you change anything.** Files can be damaged or come from another version. Return 0 and leave your pattern as it was.
- **The buffer is not yours** after you return. It starts on a 32-byte boundary. Copy what you keep.
- **Size:** 32,768 bytes at most for a preset.
- **Keep reading your old versions.** Start with a version number, so later releases can still open earlier presets.
- **Keep your sequencer's name.** The presets are filed under it: a new name starts with an empty list.
- `my_presets` and its name stay in place while the unit runs: make them constant.

## Where presets go

`user/pf/seq-synth/<name>/` and `user/pf/seq-drum/<name>/`, one `.bin` file each, holding exactly the bytes you gave. The limits are 99 presets for each sequencer and instrument, and 400 in all.
