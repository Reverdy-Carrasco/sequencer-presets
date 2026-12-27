// seq_presets.h: presets for your own sequencer, in the unit's list of sequencers.
//
// For a pack that adds a sequencer (open-field, level 5). Copy this file into your pack: no permission to ask, no
// credit needed, no build dependency (0BSD: use, change and share it freely). The pack "seq presets" shows presets
// beside the unit's own sequencers: hold the sequencer key to save, shift + the sequencer key to load, rename and
// delete. With this file, your sequencer gets the same, drawn and stored for you.
//
// Nothing to do when "seq presets" is not on the unit: the name below is optional, your pack runs as before.
//
//   static int my_save(unsigned host, void* out, unsigned room) { ...; return bytes; }     // 0 or less: nothing to save
//   static int my_load(unsigned host, const void* data, unsigned bytes) { ...; return 1; } // 0: not a preset of yours
//   static const SeqPresets presets = { sizeof(SeqPresets), "my-seq", my_save, my_load };
//
//   // once, from your frame function:
//   if (!joined) { joined = 1; seq_presets_join(&presets); }
//
// The whole guide, with an example: https://github.com/Reverdy-Carrasco/sequencer-presets/blob/main/docs/for-pack-authors.md
//
// The rules
//   - `sequencer` is the name in your sequencer's ask (recipe.json), not its label.
//   - `host` is 0 for the synth, 1 for the drum. Each has its own presets.
//   - Both functions are called on the display thread, one at a time, never inside your own frame function. Your tick
//     and key functions may run meanwhile: share single words, or use op1f_mask.
//   - `save` must change nothing: it is also called just before a first preset is loaded, to keep the current pattern.
//     Those bytes may go back to `load`.
//   - A preset is your bytes, as you wrote them, 32,768 at most. Begin with a version number of your own, so that a
//     later version of your pack can read the presets of an earlier one.
//   - `load` gets exactly what `save` gave. The buffer is not yours once you come back: copy what you keep.
//   - The table and its name stay in place while the unit runs (constant data).
#ifndef SEQ_PRESETS_H
#define SEQ_PRESETS_H

struct SeqPresets {
    unsigned bytes;                                                       // sizeof(SeqPresets)
    const char* sequencer;                                                // your sequencer's name, 1 to 15 characters
    int (*save)(unsigned host, void* out, unsigned room);                 // the bytes written, 0 or less for none
    int (*load)(unsigned host, const void* data, unsigned bytes);         // not 0 when it was taken
};
enum { SEQ_PRESETS_ROOM = 32768 };

#ifndef SEQ_PRESETS_HOST
extern "C" int op1f_seq_presets_join(const SeqPresets*) asm("op1f_seq_presets_join") __attribute__((weak));

// Not 0 when "seq presets" is on the unit and took your sequencer.
static inline int seq_presets_join(const SeqPresets* mine) {
    return &op1f_seq_presets_join != 0 ? op1f_seq_presets_join(mine) : 0;
}
#endif
#endif
