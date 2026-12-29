# How it works

The unit shows its sequencers and its sounds with the same browser: rows in blue, each with a list in ochre. For the sequencers, the firmware leaves the ochre list empty. This pack fills it.

It changes five places of the firmware. The loader checks each place before changing it. Addresses are for the stock `os.ldr` 1.7.3, SHA-256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.

| Address | What the pack does there |
|---|---|
| `0x8c0c108a` | Opens the list of sequencers: gives the browser the rows with their presets |
| `0x8c0bfb2a` | Confirms a name: renames our file instead of a sound |
| `0x8400fbd4`, `0x8400fbd8` | A key in the browser, without and with SHIFT |
| `0x8400fbe0` | A knob turned in the browser |

Source: `seq_presets.cpp`, `seq_presets.s`.

- **The data.** The firmware already writes each sequencer as JSON in `user/op1.json`. A preset is that same JSON, written by the firmware's own save and read by its own load.
- **PATTERN.** The firmware writes the playing direction (`pm`) but never reads it back. The pack restores it.
- **ENDLESS.** The firmware's load adds steps after the existing ones. The pack runs it on a copy, then puts the steps in place at once.
- **TOMBOLA.** The firmware does not save the balls. The pack keeps them with the settings, in a format of its own.
- **Damaged files.** The firmware stops when a value is missing, so the pack checks a file before handing it over.
- **The SAVING popup.** No place is changed for it. The pack gives the popup a copy of its table of functions, with its own draw in it. The badge comes from the picture of the unit's own SEQ OFF notice, `seq_popup.svg`.
- **SEQ held.** On a sequencer's page, the pack holds the key press back and gives it to the firmware on release, unless it was a save.
- **Threads.** The browser runs on the key thread and only changes the table of names. Files, sequencer data and the popup belong to the display thread.
- **Other packs** join through one optional name, `op1f_seq_presets_join`. See [the guide for pack authors](for-pack-authors.md).
