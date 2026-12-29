// seq presets: presets for the sequencers, as the unit has them for its sounds.
//
// The unit's list of sequencers (shift + the sequencer key) and its list of sounds are one browser: rows in blue, each
// with a list of its own in ochre. The sequencers' rows come with that list empty. This pack fills it.
//
//   open     the call that opens the list hands the browser our rows (the unit's, with the presets behind them) and
//            our observer, which passes everything on to the unit's own but the pick of a preset and its deletion.
//   turn     the blue knob picks a sequencer and leaves what it plays alone; the second loads the preset under the
//            cursor. Turned left past the first preset, the second knob brings back what was there when the list opened.
//   name     T1 and T4 are the browser's own; the write behind them goes to our files, not to the list of sounds.
//   save     the sequencer key held: the unit's own popup and times (0.6 s, 2 s), its own names (year-day#number).
//
// A preset of the unit's own sequencers is the JSON the unit itself writes for that sequencer in user/op1.json: its own
// save writes it, its own load reads it back. Another pack's sequencer joins with seq_presets.h and gives its bytes.
//
// Threads. The browser's functions run on the key thread, and only change the table of names; the files, the
// sequencers' data and the popup are the frame function's alone, on the display thread.
#include "build_r6e_card.h"
#define SEQ_PRESETS_HOST
#include "seq_presets.h"

typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;

extern "C" const Op1fCard op1f_card_seq_presets OP1F_NAMED("op1f_card_seq_presets");
static const char LOG[] = "op1f/seq_presets.cpp";
#define CARD (&op1f_card_seq_presets)

enum { NAME = 24, SEQS = 24, NATIVE = 7, PRESETS = 400, EACH = 99, ROWS = 32, GUESTS = 16 };
enum { PATTERN, ENDLESS, TOMBOLA, FINGER, SKETCH, ARPEGGIO, HOLD };

// The firmware's words.
#define W(a) (*(volatile u32*)(a))
#define B(a) (*(volatile u8*)(a))
struct FwText { u32 alloc; union { char in[16]; char* out; }; u32 length, room; };        // 28 bytes
struct FwChild { FwText name; u32 id; u32 factory; };                                    // 36 bytes
struct FwRow { FwText name; u32 id; u32 factory; u32 alloc; FwChild *begin, *end, *room; };  // 52 bytes
struct FwRows { u32 alloc; FwRow *begin, *end, *room; u32 more[4]; };
static_assert(sizeof(FwText) == 28 && sizeof(FwChild) == 36 && sizeof(FwRow) == 52, "the browser's rows");
struct Json { u32 w[4]; };

#define FN(type, address) ((type)(address))
typedef void (*V0)(); typedef u32 (*U0)(); typedef void (*VP)(void*); typedef void (*VPU)(void*, u32);
#define SIDE (W(0x84d21088u) != 0u ? 1u : 0u)                       // 0 the synth, 1 the drum
#define MODE() FN(U0, 0x8c0bcb44u)()
#define SHIFT() FN(U0, 0x8fc24ca4u)()
#define SEQ_NAME(type) FN(const char* (*)(u32), 0x8fca1d00u)(type)
enum : u32 { OBSERVER = 0x08018c2cu, EDITS = 0x08018c30u, MANAGER = 0x08018d2cu, MODE_BROWSER = 8, MODE_SEQ = 7 };
// The browser's controller: two knobs, a flag "a preset is chosen", and the name being edited.
enum : u32 { KNOB_ROW = 0x78, KNOB_CHILD = 0x98, CHOSEN = 0x5a, EDITING = 0x4c };
#define KNOB_TOP(knob, top) FN(VPU, 0x8c0b68b0u)((void*)(knob), (top))
#define KNOB_SET(knob, to) FN(VPU, 0x8c0b6900u)((void*)(knob), (to))
#define LABELS(c, shift) FN(VPU, 0x8c0bef14u)((void*)(c), (shift))
#define BRIGHT(on) FN(void (*)(u32), 0x8c0bf408u)(on)
#define BROWSER() FN(void* (*)(), 0x8fc33000u)()
#define CURSOR(row, child) FN(void (*)(void*, u32, u32), 0x8fc31fd8u)(BROWSER(), (row), (child))
#define JSON_MAKE(j, kind) FN(VPU, 0x8c085ba8u)((j), (kind))
#define JSON_END(j) FN(VP, 0x8c0844e0u)(j)
#define JSON_HAS(j, k) FN(u32 (*)(const void*, const char*), 0x8c085068u)((j), (k))
#define JSON_AT(j, k) FN(void* (*)(void*, const char*), 0x8c085e84u)((j), (k))
#define JSON_SET(to, from) FN(void* (*)(void*, const void*), 0x8c0845b8u)((to), (from))
#define JSON_INT(j) FN(int (*)(const void*), 0x8c084840u)(j)
#define JSON_NUMBER(j, n) FN(void (*)(void*, int), 0x8c083b1cu)((j), (n))
#define JSON_PUSH(a, v) FN(void* (*)(void*, const void*), 0x8c085d54u)((a), (v))
#define JSON_SIZE(j) FN(u32 (*)(const void*), 0x8c084c22u)(j)
#define JSON_ITEM(j, n) FN(const void* (*)(const void*, u32), 0x8c084ee0u)((j), (n))
#define JSON_CHARS(j) FN(const char* (*)(const void*), 0x8c084748u)(j)
#define JSON_WRITE(path, j) FN(int (*)(const FwText*, const void*), 0x8c053168u)((path), (j))
#define TEXT_MAKE(out, s) FN(void (*)(FwText*, const char*), 0x8c03e434u)((out), (s))
#define MAKE_FOLDERS(path) FN(int (*)(const char*), 0x8c05206cu)(path)          // each part before a slash
#define JSON_FILE(path, j) FN(int (*)(const char*, void*), 0x8c0534d0u)((path), (j))
#define STORE_GET(group, key, j) FN(int (*)(u32, const char*, const char*, void*), 0x8d4f1b64u)(0, (group), (key), (j))
#define STORE_SET(group, key, j) FN(int (*)(u32, const char*, const char*, const void*), 0x8d4f2600u)(0, (group), (key), (j))
#define TYPE_OF_ROW(id, j) FN(int (*)(u32, const char*, u32, void*), 0x8d4f20ccu)(1, "seq_types", (id), (j))
#define NOTIFY(object) FN(VP, 0x8fca1ed2u)(object)
#define FREE(p) FN(VP, 0x8d4e63ccu)(p)
#define RENAME(from, to) FN(int (*)(const char*, const char*), 0x8c051f88u)((from), (to))
#define NEW(bytes) FN(void* (*)(u32), 0x8d4e63bcu)(bytes)
#define FILE_SIZE(path) FN(int (*)(const char*), 0x8c051f9cu)(path)
#define SAVING(slot, left, synth) FN(void (*)(u32, u32, u32), 0x8fc635acu)((slot), (left), (synth))
#define SAVED() FN(V0, 0x8fc63588u)()
#define SAVE_FULL(slot, synth) FN(void (*)(u32, u32), 0x8fc6355cu)((slot), (synth))
#define SAVE_HIDE() FN(V0, 0x8fc6351cu)()
enum { OUR_SLOT = 1000 };                                           // the popup's number for a sequencer

static const char* const OWN[NATIVE] = { "pattern", "endless", "tombola", "finger", "sketch", "arpeggio", "hold" };
static const char* const STORED[NATIVE][2] = { { "drumseq_synth", "drumseq_drum" }, { "endless_synth", "endless_drum" }, { 0, 0 },
    { "ok_synth", "ok_drum" }, { "sketch_synth", "sketch_drum" }, { "arpeggio_synth", "arpeggio_drum" }, { 0, 0 } };

// The presets known, by their names. `name` is what the owner sees, `disk` the file's: the frame function brings the disk
// in line. A place is taken by its `state`, written last.
enum { FREE_PLACE = 0, LIVE = 1, GONE = 2 };
struct Preset { char name[NAME], disk[NAME]; volatile u8 state; u8 key; };
static Preset presets[PRESETS];
static char names[SEQS][16];                                        // the sequencers met: the unit's seven first
static volatile u32 seqs;
static const SeqPresets* guests[GUESTS];
static volatile u32 guest_count;
static volatile u32 loaded[SEQS * 2];                               // the preset last loaded, from 1, by key (sequencer * 2 + side)
static volatile u32 want;                                           // what the frame function is to load: a preset from 1, or
enum : u32 { WANT_OWN = 0x10000u };                                 // this and a key: what was there when the list opened
static volatile u32 changes, opens;                                 // counted by the key thread

// The names the other sources of the pack (seq_presets.s, the table of changes) call these by.
struct FwRows; struct FwText;
extern "C" {
void seq_presets_open(const FwRows*, u32, void*, u32, u32) OP1F_NAMED("seq_presets_open");
void seq_presets_pick(void*, u32) OP1F_NAMED("seq_presets_pick");
void seq_presets_delete(void*, u32) OP1F_NAMED("seq_presets_delete");
void seq_presets_name(u32, u32, FwText*) OP1F_NAMED("seq_presets_name");
u32 seq_presets_key(u32, const u32*) OP1F_NAMED("seq_presets_key");
u32 seq_presets_shift_key(u32, const u32*) OP1F_NAMED("seq_presets_shift_key");
void seq_presets_turn(u32, u32, int) OP1F_NAMED("seq_presets_turn");
extern const void* const seq_presets_observer_table[14] OP1F_NAMED("seq_presets_observer_table");
extern u32 seq_presets_real OP1F_NAMED("seq_presets_real");              // the unit's own observer, for the functions passed on
}
u32 seq_presets_real;

static u32 length(const char* s) { u32 n = 0; while (s[n]) ++n; return n; }
static bool same(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
static bool before(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return (u8)*a < (u8)*b; }
static u32 put(char* out, u32 at, u32 room, const char* s) { while (*s && at + 1 < room) out[at++] = *s++; out[at] = 0; return at; }
static void copy(void* to, const void* from, u32 bytes) { u32* a = (u32*)to; const u32* b = (const u32*)from; for (u32 n = bytes >> 2; n != 0u; --n) *a++ = *b++; }

static int find_seq(const char* name) {
    for (u32 i = 0; i < seqs; ++i) if (same(names[i], name)) return (int)i;
    return -1;
}
static int add_seq(const char* name) {
    int at = find_seq(name);
    if (at >= 0 || seqs >= (u32)SEQS || length(name) > 15u || !name[0]) return at;
    put(names[seqs], 0, 16, name);
    seqs = seqs + 1;
    return (int)seqs - 1;
}
static const SeqPresets* guest_of(u32 seq) {
    for (u32 i = 0; i < guest_count; ++i) if (same(guests[i]->sequencer, names[seq])) return guests[i];
    return 0;
}
static bool has_presets(u32 seq) { return seq < (u32)NATIVE ? seq != (u32)HOLD : guest_of(seq) != 0; }

extern "C" int op1f_seq_presets_join(const SeqPresets* g) OP1F_NAMED("op1f_seq_presets_join");
extern "C" int op1f_seq_presets_join(const SeqPresets* g) {
    if (g == 0 || g->bytes < sizeof(SeqPresets) || g->sequencer == 0 || g->save == 0 || g->load == 0) return 0;
    for (u32 i = 0; i < guest_count; ++i) if (guests[i] == g) return 1;
    if (guest_count >= (u32)GUESTS || seqs == 0u) { if (seqs != 0u) return 0; for (u32 i = 0; i < (u32)NATIVE; ++i) put(names[i], 0, 16, OWN[i]); seqs = NATIVE; }
    int seq = add_seq(g->sequencer);
    if (seq < (int)NATIVE || guest_of((u32)seq) != 0) return 0;     // one of the unit's own names, no room, or taken
    guests[guest_count] = g;
    guest_count = guest_count + 1;
    return 1;
}

// ---- The list, on the key thread ------------------------------------------------------------------------------------

struct Observer { const void* const* table; u32 mode, more[2]; };
static Observer observer = { 0, MODE_SEQ, { 0, 0 } };
static FwRows rows;
static FwRow row[ROWS];
static FwChild child[PRESETS];
static u8 row_key[ROWS];
enum { NOT_TURNING, ROW_TURNING, CHILD_TURNING };
static u32 turning;
static int push;                                                    // the second knob's steps while no preset is chosen, or against the first

static bool ours() { return W(OBSERVER) == (u32)&observer; }
static u32 knob_at(u32 knob) { return FN(u32 (*)(u32, u32), 0x0402058cu)(W(knob + 0x10), W(knob + 0xc)); }  // the ROM's divide
static u32 row_at(u32 c) { return knob_at(c + KNOB_ROW); }
static u32 child_at(u32 c) { return knob_at(c + KNOB_CHILD); }
static u32 children(const FwRow* r) { u32 n = 0; for (const FwChild* p = r->begin; p != r->end; ++p) ++n; return n; }
static u32 rows_in(const FwRows* r) { u32 n = 0; for (const FwRow* p = r->begin; p != r->end; ++p) ++n; return n; }
static u32 preset_of(const FwChild* p) { return p->id & 0xffffu; }   // a child's id: 0x10000 and its place in `presets`

static void write_name(FwText* t, char* name) {
    u32 n = length(name);
    t->alloc = 0; t->length = n;
    if (n < 16u) { put(t->in, 0, 16, name); t->room = 15; }
    else { t->out = name; t->room = 31; }                           // the browser only reads its rows
}
static void write_child(FwChild* c, u32 preset) {
    write_name(&c->name, presets[preset].name);
    c->id = 0x10000u | preset; c->factory = 0;
}
static void sort(FwChild* from, FwChild* to) {                      // by name, as the unit's own; at most 99
    for (FwChild* i = from; i != to; ++i) {
        u32 p = preset_of(i);
        FwChild* j = i;
        while (j != from && before(presets[p].name, presets[preset_of(j - 1)].name)) { write_child(j, preset_of(j - 1)); --j; }
        write_child(j, p);
    }
}
static int loaded_child(u32 r) {
    u32 p = loaded[row_key[r]], n = 0;
    if (p != 0u) for (const FwChild* c = row[r].begin; c != row[r].end; ++c, ++n) if (preset_of(c) == p - 1u) return (int)n;
    return -1;
}

// The rows: the unit's, and behind each the presets of its sequencer for this side. 0 when they do not fit ours.
static bool build(const FwRows* unit) {
    if (rows_in(unit) > (u32)ROWS || seqs == 0u) return false;
    copy(&rows, unit, sizeof rows);
    u32 side = SIDE, n = 0;
    FwChild* free = child;
    for (const FwRow* u = unit->begin; u != unit->end; ++u, ++n) {
        FwRow* r = &row[n];
        copy(r, u, sizeof(FwRow));
        r->alloc = 0; r->begin = free; row_key[n] = 0xff;
        Json j;
        JSON_MAKE(&j, 0);
        int seq = -1;
        if (TYPE_OF_ROW(u->id, &j) && JSON_HAS(&j, "type")) seq = find_seq(JSON_CHARS(JSON_AT(&j, "type")));
        JSON_END(&j);
        if (seq >= 0 && has_presets((u32)seq)) {
            row_key[n] = (u8)((u32)seq * 2u + side);
            for (u32 p = 0; p < (u32)PRESETS; ++p)
                if (presets[p].state == LIVE && presets[p].key == row_key[n]) { free->id = 0x10000u | p; ++free; }
            sort(r->begin, free);
        }
        r->end = r->room = free;
        r->factory = r->begin == r->end ? 1u : 0u;                  // a sequencer's own name is never edited
    }
    rows.begin = row; rows.end = rows.room = row + n;
    return true;
}

typedef void (*OpenFn)(const FwRows*, u32, void*, u32, u32);
#define OPEN FN(OpenFn, 0x8c0bf94cu)
#define CONTROLLER() FN(u32 (*)(), 0x8c0be6c0u)()

// What the browser shows of the choice: bright when a preset is chosen, or where there is none to choose.
static void show(u32 c) {
    u32 r = row_at(c), n = children(&row[r]);
    CURSOR(r, child_at(c));
    BRIGHT(B(c + CHOSEN) != 0u || n == 0u ? 1u : 0u);
    W(EDITS) = B(c + CHOSEN) != 0u && n != 0u ? 2u : 4u;             // NAME and DEL only for a preset that is chosen
    LABELS(c, SHIFT());
}
static void land(u32 c) {                                           // on a row: its preset loaded last, or none
    u32 r = row_at(c), n = children(&row[r]);
    int at = loaded_child(r);
    KNOB_TOP(c + KNOB_CHILD, n != 0u ? n - 1u : 0u);
    KNOB_SET(c + KNOB_CHILD, at >= 0 ? (u32)at : 0u);
    B(c + CHOSEN) = n == 0u || at >= 0;
    push = 0;
    show(c);
}

extern "C" void seq_presets_open(const FwRows* unit, u32 cursor, void* real, u32 mode, u32 flag) {
    if (!build(unit)) { OPEN(unit, cursor, real, mode, flag); return; }
    seq_presets_real = (u32)real;
    observer.table = seq_presets_observer_table;
    opens = opens + 1;
    turning = NOT_TURNING;
    OPEN(&rows, cursor, &observer, 2, 0);                           // 2: a list whose names are the owner's
    land(CONTROLLER());
}

static void choose(u32 c) {
    u32 r = row_at(c), at = child_at(c);
    if (at >= children(&row[r])) return;
    u32 p = preset_of(row[r].begin + at) + 1u;
    loaded[row_key[r]] = p;
    want = p;
}

extern "C" void seq_presets_pick(void*, u32 id) {
    if (turning == ROW_TURNING) FN(VPU, W(W(seq_presets_real) + 0x28))((void*)seq_presets_real, id);   // the sequencer, as ever
    else if (turning == CHILD_TURNING) choose(CONTROLLER());
}

extern "C" void seq_presets_delete(void*, u32) {
    u32 c = CONTROLLER();
    FwRow* r = &row[row_at(c)];
    u32 at = child_at(c);
    if (at >= children(r)) return;
    u32 p = preset_of(r->begin + at), key = row_key[row_at(c)];
    for (FwChild* k = r->begin + at; k + 1 != r->end; ++k) write_child(k, preset_of(k + 1));
    r->end = r->end - 1;
    if (r->begin == r->end) r->factory = 1;
    if (loaded[key] == p + 1u) loaded[key] = 0;
    if (want == p + 1u) want = 0;
    presets[p].state = GONE;
    changes = changes + 1;
    B(c + CHOSEN) = 0;
    push = 0;
}

// The browser hands a new name to the unit's list of sounds: ours goes to our own. The text is the browser's own copy.
extern "C" void seq_presets_name(u32 synth, u32 id, FwText* text) {
    if (!ours()) { FN(void (*)(u32, u32, FwText*), 0x8d4ff18cu)(synth, id, text); return; }
    u32 c = CONTROLLER();
    FwRow* r = &row[row_at(c)];
    u32 at = child_at(c);
    if (at >= children(r)) return;
    u32 p = preset_of(r->begin + at);
    char* t = text->room >= 16u ? text->out : text->in;
    if (text->length > (u32)NAME - 1u) { text->length = NAME - 1; t[NAME - 1] = 0; }   // the browser then looks for the name we keep
    for (const FwChild* k = r->begin; k != r->end; ++k)
        if (preset_of(k) != p && same(presets[preset_of(k)].name, t)) return;             // cut to one there already
    put(presets[p].name, 0, NAME, t);
    sort(r->begin, r->end);
    changes = changes + 1;
}

extern "C" u32 seq_presets_key(u32 c, const u32* record) {
    typedef u32 (*KeyFn)(u32, const u32*);
    if (!ours()) return FN(KeyFn, 0x8c0bff14u)(c, record);
    if (record[0] == 10u || record[0] == 11u) return 1;             // lift and drop carry sounds
    u32 answer = FN(KeyFn, 0x8c0bff14u)(c, record);
    if (ours() && MODE() == MODE_BROWSER && B(c + EDITING) == 0u) show(c);
    return answer;
}
extern "C" u32 seq_presets_shift_key(u32 c, const u32* record) {
    if (ours() && record[0] == 6u) return 1;                        // would make a folder of sounds
    return FN(u32 (*)(u32, const u32*), 0x8c0c0d28u)(c, record);
}
extern "C" void seq_presets_turn(u32 c, u32 knob, int turn) {
    typedef void (*TurnFn)(u32, u32, int);
    const TurnFn unit = FN(TurnFn, 0x8c0bf4b8u);
    if (!ours() || B(c + EDITING) != 0u) { unit(c, knob, turn); return; }
    u32 r = row_at(c);
    if (knob == 0u) {
        turning = ROW_TURNING;
        unit(c, knob, turn);
        turning = NOT_TURNING;
        if (row_at(c) != r) land(c);
        return;
    }
    u32 n = children(&row[r]);
    if (n == 0u) return;
    int steps = (int)(short)turn >> 10;
    if (B(c + CHOSEN) == 0u) {                                      // none chosen yet: a row's worth of steps takes the first
        push = push + steps < 0 ? 0 : push + steps;
        if (push < 4) return;
        push = 0;
        KNOB_SET(c + KNOB_CHILD, child_at(c));
        B(c + CHOSEN) = 1;
        choose(c);
        show(c);
    } else if (steps < 0 && W(c + KNOB_CHILD + 0x10) == 0u) {       // against the first: back to the owner's own
        push -= steps;
        if (push < 4) return;
        push = 0;
        B(c + CHOSEN) = 0;
        loaded[row_key[r]] = 0;
        want = WANT_OWN | row_key[r];
        show(c);
    } else {
        push = 0;
        turning = CHILD_TURNING;
        unit(c, knob, turn);
        turning = NOT_TURNING;
    }
}

// ---- The sequencers' data, on the display thread --------------------------------------------------------------------

static u32 object_of(u32 seq, u32 side) {                           // the getter makes both sides' at its first call
    switch (seq) {
    case PATTERN: FN(U0, 0x8fc9d988u)(); return side ? 0x84d201dcu : 0x84d20040u;
    case FINGER: FN(U0, 0x8fc9bed8u)(); return side ? 0x84d1ecb4u : 0x84d1e560u;
    case SKETCH: FN(U0, 0x8fc95b08u)(); return side ? 0x84d16548u : 0x84d122d4u;
    case ARPEGGIO: FN(U0, 0x8fc9a7e4u)(); return side ? 0x84d1dbc0u : 0x84d1db98u;
    case ENDLESS: { FN(U0, 0x8fc93348u)(); u32 slot = W(0x84ca9814u + side * 4u) & 3u; return (side ? 0x84cdc644u : 0x84ca99a4u) + slot * 0xcb28u; }
    }
    return 0;
}
// The name the unit stores a sequencer's data under. ENDLESS's own function names its copies.
static const char* stored_name(u32 seq, u32 side, u32 object, FwText* text) {
    text->room = 0;
    if (seq != (u32)ENDLESS) return STORED[seq][side];
    FN(void (*)(FwText*, u32, u32), 0x8fc92aa6u)(text, object, W(object + 0xcb24));
    return text->room >= 16u ? text->out : text->in;
}
static void end_text(FwText* text) { if (text->room >= 16u) FREE(text->out); text->room = 0; }

static void number_in(Json* j, const char* key, int n) { Json v; JSON_NUMBER(&v, n); JSON_SET(JSON_AT(j, key), &v); JSON_END(&v); }
static int number_of(Json* j, const char* key) { return JSON_INT(JSON_AT(j, key)); }
static bool list_of(Json* j, const char* key, u32 size) { return JSON_HAS(j, key) && JSON_SIZE(JSON_AT(j, key)) == size; }

// TOMBOLA keeps nothing but two knobs in the unit's file. Its preset holds the three knobs, the turn and the balls' notes.
enum : u32 { GRAVITY = 0x08018d9cu, SPEED = 0x08018db8u, BOUNCE = 0x08018dd4u, KNOB_FLOAT = 0xc };
enum : u32 { HEXAGON = 0x84d1cd84u, BY_HAND = 0x8490bbc8u, BALL_IN = 0x84d1ce98u, BALL_BODY = 0x84d1ce58u, BALL_NOTE = 0x84d1da44u };
#define TOMBOLA_TAKE(h) FN(VP, 0x8fc99aa0u)(h)
#define TOMBOLA_GIVE(h) FN(VP, 0x8fc98534u)(h)

static bool tombola_save(Json* out) {
    u32 h[4];
    JSON_MAKE(out, 7);
    Json balls;
    JSON_MAKE(&balls, 6);
    TOMBOLA_TAKE(h);
    number_in(out, "gravity", (int)W(GRAVITY + KNOB_FLOAT));
    number_in(out, "bounce", (int)W(BOUNCE + KNOB_FLOAT));
    number_in(out, "speed", (int)W(SPEED + KNOB_FLOAT));
    number_in(out, "turn", (int)W(W(HEXAGON) + 0x48));
    number_in(out, "by_hand", (int)B(BY_HAND));
    for (u32 i = 0; i < 16u; ++i) if (B(BALL_IN + i) != 0u) {
        Json n;
        JSON_NUMBER(&n, (int)W(BALL_NOTE + i * 20u));
        JSON_PUSH(&balls, &n);
        JSON_END(&n);
    }
    TOMBOLA_GIVE(h);
    JSON_SET(JSON_AT(out, "balls"), &balls);
    JSON_END(&balls);
    return true;
}
static void tombola_knob(u32 knob, int bits) { W(knob + KNOB_FLOAT) = (u32)bits; NOTIFY((void*)knob); }
static bool tombola_load(Json* j) {
    if (!JSON_HAS(j, "gravity") || !JSON_HAS(j, "bounce") || !JSON_HAS(j, "speed") || !JSON_HAS(j, "turn") || !JSON_HAS(j, "balls")) return false;
    u32 h[4];
    typedef u32 (*FloatFn)(u32);
    const void* balls = JSON_AT(j, "balls");
    u32 many = JSON_SIZE(balls);
    if (many > 16u) many = 16;
    tombola_knob(GRAVITY, number_of(j, "gravity"));
    tombola_knob(BOUNCE, number_of(j, "bounce"));
    tombola_knob(SPEED, number_of(j, "speed"));
    FN(FloatFn, 0x8fc68378u)(FN(FloatFn, 0x8c0b6b78u)(GRAVITY));     // the page's pictures of the knobs, as its controller sets them
    FN(FloatFn, 0x8fc6840cu)(FN(FloatFn, 0x8c0b6b78u)(BOUNCE));
    FN(FloatFn, 0x8fc68364u)(W(SPEED + KNOB_FLOAT));
    TOMBOLA_TAKE(h);
    FN(VPU, 0x8fc985ccu)(h, W(GRAVITY + KNOB_FLOAT));
    FN(VPU, 0x8fc98590u)(h, W(BOUNCE + KNOB_FLOAT));
    FN(FloatFn, 0x8fc99154u)(W(SPEED + KNOB_FLOAT));
    FN(VPU, 0x8fc98724u)(h, JSON_HAS(j, "by_hand") && number_of(j, "by_hand") ? 1u : 0u);
    u32 hexagon = W(HEXAGON);
    W(hexagon + 0x48) = (u32)number_of(j, "turn");
    W(hexagon + 0x8c) = 0;
    *(volatile u16*)hexagon = (u16)(*(volatile u16*)hexagon & ~8u);  // awake
    for (u32 i = 0; i < 16u; ++i) if (B(BALL_IN + i) != 0u) {        // every ball out, as the unit puts one out that fell
        u32 body = W(BALL_BODY + i * 4u);
        FN(FloatFn, 0x8fc99c66u)(BALL_NOTE + i * 20u);               // its note ended
        *(volatile u16*)body = (u16)(*(volatile u16*)body | 8u);
        W(body + 0x8c) = 0;
        for (u32 w = 0x40; w <= 0x54u; w += 4u) W(body + w) = 0;
        u32 to[2] = { FN(u32 (*)(int), 0x04021854u)(1000 + (int)i), 0x447a0000u };
        FN(void (*)(u32, const u32*, u32), 0x8c07930cu)(body, to, 0);
        B(BALL_IN + i) = 0;
    }
    TOMBOLA_GIVE(h);
    for (u32 i = 0; i < many; ++i) {
        int note = JSON_INT(JSON_ITEM(balls, i));
        if (note >= 0 && note < 128) FN(int (*)(u32, int, int), 0x8fc99d78u)(0x84d1d73cu, note, 0);   // a ball, as a key gives one
    }
    return true;
}

static bool take(u32 seq, u32 side, Json* out) {                    // the sequencer's data as JSON; the caller ends it
    if (seq == (u32)TOMBOLA) return tombola_save(out);
    JSON_MAKE(out, 0);
    u32 object = object_of(seq, side);
    if (object == 0u) return false;
    FwText text;
    const char* key = stored_name(seq, side, object, &text);
    FN(VP, W(W(object) + 8))((void*)object);                        // the unit's own save, into its document
    bool got = STORE_GET("sequencers", key, out) != 0;
    end_text(&text);
    return got;
}
static bool whole(u32 seq, Json* j) {                               // the unit's loads stop the unit where a member is missing
    switch (seq) {
    case PATTERN: return JSON_HAS(j, "swing") && JSON_HAS(j, "length") && JSON_HAS(j, "start") && list_of(j, "notes", 16);
    case FINGER: return JSON_HAS(j, "swing") && JSON_HAS(j, "pm") && list_of(j, "length", 14) && list_of(j, "notes", 896);
    case SKETCH: return JSON_HAS(j, "length") && JSON_HAS(j, "points") && number_of(j, "length") >= 0 && number_of(j, "length") <= 1024;
    case ARPEGGIO: return JSON_HAS(j, "timing") && JSON_HAS(j, "length") && JSON_HAS(j, "octave");
    case ENDLESS: return JSON_HAS(j, "timing") && JSON_HAS(j, "swing") && JSON_HAS(j, "steps") && JSON_HAS(j, "euclidean_offset");
    }
    return false;
}
static bool give(u32 seq, u32 side, Json* j) {                      // JSON into the sequencer, through the unit's own load
    if (seq == (u32)TOMBOLA) return tombola_load(j);
    u32 object = object_of(seq, side), scratch = (u32)op1f_memory(CARD, 0);
    if (object == 0u || !whole(seq, j) || (seq == (u32)ENDLESS && scratch == 0u)) return false;
    FwText text;
    bool set = STORE_SET("sequencers", stored_name(seq, side, object, &text), j) != 0;
    end_text(&text);
    if (!set) return false;
    typedef void (*LoadFn)(u32, u32);
    switch (seq) {
    case PATTERN:
        FN(LoadFn, 0x8fc9d7d0u)(object, side == 0u);
        if (JSON_HAS(j, "pm")) W(object + 0x194) = (u32)number_of(j, "pm");   // the unit writes it and never reads it
        break;
    case FINGER: FN(LoadFn, 0x8fc9bd0cu)(object, side == 0u); break;
    case SKETCH: FN(LoadFn, 0x8fc95978u)(object, side == 0u); break;
    case ARPEGGIO: FN(LoadFn, 0x8fc9a668u)(object, side == 0u); break;
    case ENDLESS: {
        // Its load adds steps behind the last one: it is run on a copy, and the steps are put under the player at once.
        copy((void*)scratch, (const void*)object, 0x30);
        copy((void*)(scratch + 0xcb1c), (const void*)(object + 0xcb1c), 12);
        W(scratch + 0xcb1c) = 0;
        W(scratch + 0x18) = 0;
        FN(VP, 0x8fc92f88u)((void*)scratch);
        u32 steps = W(scratch + 0xcb1c);
        if (steps < W(object + 0xcb1c)) W(object + 0xcb1c) = steps;
        copy((void*)(object + 0x30), (const void*)(scratch + 0x30), steps * 0x34u);
        copy((void*)(object + 0x1c), (const void*)(scratch + 0x1c), 20);
        W(object + 0x18) = 0;
        W(object + 0xcb1c) = steps;
        break; }
    }
    NOTIFY((void*)object);
    return true;
}

// ---- The files and the key held, on the display thread --------------------------------------------------------------

static u32 file_name(char* out, u32 key, const char* name) {
    u32 at = put(out, 0, 64, names[key >> 1]);
    at = put(out, at, 64, "/");
    at = put(out, at, 64, name);
    return put(out, at, 64, (key >> 1) < (u32)NATIVE ? ".json" : ".bin");
}
static bool path_of(char* out, u32 room, u32 key, const char* name) {
    char file[64];
    file_name(file, key, name);
    return op1f_path(CARD, key & 1u, file, out, room) >= 0;
}

// What was there when the list opened, by key, kept before the first load over it.
struct Own { u32 state; Json json; void* bytes; u32 size; };         // state: 0 none, 1 json, 2 bytes
static Own own[SEQS * 2];
static u32 opens_seen, changes_seen;
static void forget_own() {
    for (u32 k = 0; k < (u32)SEQS * 2u; ++k) {
        if (own[k].state == 1u) JSON_END(&own[k].json);
        if (own[k].state == 2u) FREE(own[k].bytes);
        own[k].state = 0;
    }
}
static void keep_own(u32 key) {
    if (own[key].state != 0u) return;
    u32 seq = key >> 1;
    if (seq < (u32)NATIVE) {
        if (take(seq, key & 1u, &own[key].json)) own[key].state = 1; else JSON_END(&own[key].json);
        return;
    }
    const SeqPresets* g = guest_of(seq);
    u32* room = (u32*)op1f_memory(CARD, 0);
    if (g == 0 || room == 0) return;
    int got = g->save(key & 1u, room, SEQ_PRESETS_ROOM);
    if (got <= 0 || got > (int)SEQ_PRESETS_ROOM) return;
    own[key].bytes = NEW(((u32)got + 3u) & ~3u);
    own[key].size = (u32)got;
    copy(own[key].bytes, room, ((u32)got + 3u) & ~3u);
    own[key].state = 2;
}

static bool load(u32 p) {
    u32 key = presets[p].key, seq = key >> 1;
    bool done = false;
    if (seq < (u32)NATIVE) {
        char path[96];
        Json j;
        JSON_MAKE(&j, 0);
        if (path_of(path, sizeof path, key, presets[p].disk) && FILE_SIZE(path) > 0 && JSON_FILE(path, &j)) done = give(seq, key & 1u, &j);
        JSON_END(&j);
    } else {
        const SeqPresets* g = guest_of(seq);
        void* room = op1f_memory(CARD, 0);
        char file[64];
        file_name(file, key, presets[p].disk);
        int got = g != 0 && room != 0 ? op1f_read(CARD, key & 1u, file, room, SEQ_PRESETS_ROOM) : 0;
        if (got > 0) done = g->load(key & 1u, room, (u32)got) != 0;
    }
    op1f_log(done ? 3 : 2, LOG, __LINE__, "%s '%s' for the %s: %s", names[seq], presets[p].disk, key & 1u ? "drum" : "synth", done ? "loaded" : "not loaded");
    return done;
}
static void load_own(u32 key) {
    if (own[key].state == 1u) give(key >> 1, key & 1u, &own[key].json);
    if (own[key].state == 2u) { const SeqPresets* g = guest_of(key >> 1); if (g != 0) g->load(key & 1u, own[key].bytes, own[key].size); }
}

// A free place and a free name for a new preset, or -1. The names are the unit's for a sound it saves: year-day#number.
static int new_place(u32 key, char* name) {
    const int* now = FN(const int* (*)(), 0x8fca82a8u)();
    int place = -1;
    u32 many = 0;
    for (u32 p = 0; p < (u32)PRESETS; ++p) {
        if (presets[p].state == FREE_PLACE) { if (place < 0) place = (int)p; }
        else if (presets[p].key == key) ++many;
    }
    if (place < 0 || many >= (u32)EACH) return -1;
    for (int n = 1; n < 100; ++n) {
        FN(int (*)(char*, u32, const char*, ...), 0x8c061d70u)(name, NAME, "%i-%03i#%02i", now[5] + 1900, now[7] + 1, n);
        bool taken = false;
        for (u32 p = 0; p < (u32)PRESETS && !taken; ++p)
            taken = presets[p].state != FREE_PLACE && presets[p].key == key && (same(presets[p].name, name) || same(presets[p].disk, name));
        if (!taken) return place;
    }
    return -1;
}
static bool save(u32 seq, u32 side, int place, const char* name) {
    u32 key = seq * 2u + side;
    char file[64];
    file_name(file, key, name);
    int wrote = -1;
    if (seq < (u32)NATIVE) {
        Json j;
        if (take(seq, side, &j)) {
            char path[96];                                          // the unit's own writer: a spare file, then renamed
            if (path_of(path, sizeof path, key, name)) {
                u32 words[12];
                for (u32 i = 0; i < 12u; ++i) words[i] = 0;
                FwText* text = (FwText*)words;
                MAKE_FOLDERS(path);
                TEXT_MAKE(text, path);
                if (JSON_WRITE(text, &j)) wrote = FILE_SIZE(path);
                end_text(text);
            }
        }
        JSON_END(&j);
    } else {
        const SeqPresets* g = guest_of(seq);
        void* room = op1f_memory(CARD, 0);
        int got = g != 0 && room != 0 ? g->save(side, room, SEQ_PRESETS_ROOM) : 0;
        if (got > 0 && got <= (int)SEQ_PRESETS_ROOM) wrote = op1f_write(CARD, side, file, room, (u32)got);
    }
    if (wrote <= 0) return false;
    Preset* p = &presets[place];
    put(p->name, 0, NAME, name);
    put(p->disk, 0, NAME, name);
    p->key = (u8)key;
    p->state = LIVE;
    loaded[key] = (u32)place + 1u;
    op1f_log(3, LOG, __LINE__, "%s '%s' saved for the %s, %i bytes", names[seq], name, side ? "drum" : "synth", wrote);
    return true;
}

static u32 scan_folder, scan_seq, scanned;
static char listed[EACH * OP1F_FILE_NAME];
static void scan() {                                                // the names on the disk, one folder a frame
    if (scan_seq == 0u) {                                           // the sub folders: sequencers of packs too
        int got = op1f_folders(CARD, scan_folder, listed, sizeof listed);
        if (got == OP1F_NOT_NOW) return;
        const char* s = listed;
        for (int i = 0; i < got; ++i) { add_seq(s); s += length(s) + 1u; }
    }
    if (scan_seq < seqs) {
        u32 key = scan_seq * 2u + scan_folder;
        int got = op1f_list_in(CARD, scan_folder, names[scan_seq], listed, sizeof listed);
        if (got == OP1F_NOT_NOW) return;
        const char* s = listed;
        const char* tail = scan_seq < (u32)NATIVE ? ".json" : ".bin";
        u32 place = 0;
        for (int i = 0; i < got; ++i) {
            u32 n = length(s), cut = length(tail);
            if (n > cut && n - cut < (u32)NAME && same(s + n - cut, tail)) {
                while (place < (u32)PRESETS && presets[place].state != FREE_PLACE) ++place;
                if (place == (u32)PRESETS) break;
                Preset* p = &presets[place];
                put(p->name, 0, n - cut + 1u, s);
                put(p->disk, 0, n - cut + 1u, s);
                p->key = (u8)key;
                p->state = LIVE;
            }
            s += n + 1u;
        }
        ++scan_seq;
        return;
    }
    scan_seq = 0;
    if (++scan_folder == 2u) {
        scanned = 1;
        u32 many = 0;
        for (u32 p = 0; p < (u32)PRESETS; ++p) if (presets[p].state == LIVE) ++many;
        op1f_log(3, LOG, __LINE__, "%i presets on the disk", many);
    }
}

// The disk brought in line with the names: a file removed or renamed.
static void follow() {
    char from[96], to[96], file[64];
    for (u32 i = 0; i < (u32)PRESETS; ++i) {
        Preset* p = &presets[i];
        if (p->state == GONE) {
            file_name(file, p->key, p->disk);
            int got = op1f_remove(CARD, p->key & 1u, file);
            if (got == OP1F_NOT_NOW) return;
            op1f_log(3, LOG, __LINE__, "'%s' deleted", file);
            p->state = FREE_PLACE;
        } else if (p->state == LIVE && !same(p->name, p->disk)) {
            char name[NAME];
            put(name, 0, NAME, p->name);
            bool clear = true;                                      // a file still to be renamed or removed may hold that name: later, then
            for (u32 k = 0; k < (u32)PRESETS; ++k) if (k != i && presets[k].state != FREE_PLACE && presets[k].key == p->key && same(presets[k].disk, name)) clear = false;
            if (!clear || !path_of(from, sizeof from, p->key, p->disk) || !path_of(to, sizeof to, p->key, name)) { --changes_seen; continue; }
            int made = RENAME(from, to);
            op1f_log(made ? 3 : 2, LOG, __LINE__, "'%s' renamed '%s': %s", p->disk, name, made ? "done" : "failed");
            put(p->disk, 0, NAME, name);
            if (!made) put(p->name, 0, NAME, p->disk);
        }
    }
}

// The sequencer key, held. The input function counts; the frame function times and saves.
static volatile u32 presses, held, took, saved_press;
static Op1fInput pressed;
extern "C" int seq_presets_input(const Op1fInput* e) OP1F_NAMED("seq_presets_input");
extern "C" int seq_presets_input(const Op1fInput* e) {
    if (e->key != 21u) {
        if (e->what == (u32)OP1F_DOWN && e->key == 38u) held = 0;   // shift: another gesture
        return 0;
    }
    if (e->what == (u32)OP1F_DOWN) {
        presses = presses + 1;
        held = 1;
        u32 side = SIDE;
        // On its own page the key switches the sequencer off. That waits for the key's up, so that a save does not stop it.
        took = e->mode == (u32)MODE_SEQ && B(MANAGER + (side ? 8u : 9u)) != 0u && W(0x84d1ccccu + side * 4u) != (u32)HOLD;
        if (took == 0u) return OP1F_SEEN;
        copy(&pressed, e, sizeof pressed);
        return 1;
    }
    if (e->what == (u32)OP1F_UP) {
        held = 0;
        if (took != 0u && saved_press != presses) op1f_key_pass(CARD, &pressed);
        took = 0;
        return 1;
    }
    return 0;
}

static u32 since, press_seen, popup;
static void hold(const Op1fFrame* now) {
    u32 side = SIDE;
    bool on = held != 0u && now->shift == 0u && now->disk == 0u && W(0x11902dacu) != 1u && W(0x84d21088u) < 2u;
    if (on && press_seen != presses) { press_seen = presses; since = now->ms; popup = 0; }
    if (!on || saved_press == presses) { if (popup == 1u) { SAVE_HIDE(); popup = 0; } if (!on) since = now->ms; return; }
    u32 gone = now->ms - since;
    if (gone < 600u) return;
    if (now->mode != (u32)MODE_SEQ) return;                         // the key opens the sequencer's page: a save is of what it shows
    const char* name = SEQ_NAME(W(0x84d1ccccu + side * 4u));
    int seq = name != 0 ? find_seq(name) : -1;
    if (seq < 0 || !has_presets((u32)seq)) return;
    char text[NAME];
    int place = new_place((u32)seq * 2u + side, text);
    if (place < 0) { SAVE_FULL(OUR_SLOT, side == 0u); popup = 1; return; }
    if (gone < 2000u) { SAVING(OUR_SLOT, 2000u - gone, side == 0u); popup = 1; return; }
    saved_press = presses;
    popup = 0;
    if (save((u32)seq, side, place, text)) SAVED(); else SAVE_FULL(OUR_SLOT, side == 0u);
}

// ---- The save popup's badge, on the display thread ------------------------------------------------------------------
//
// In the place of a sound's number stands the badge of SEQ OFF, drawn by the unit from its own picture (seq_popup.svg). No place of
// the firmware is changed for it: the popup is one object the unit makes once, and it is given a copy of its table with our
// draw in it, which passes on whatever is not our popup. Other packs may do the same: each keeps the one before it.
enum : u32 { POPUP = 0x84c9b484u, POPUP_SLOT = 0x84c9b470u, MATRIX = 0x0802fec8u };
// A part of a picture: its parts from +0x48 to +0x4c, the function that draws it at +8 of its table.
#define PARTS(part) W((part) + 0x48u)
#define PARTS_END(part) W((part) + 0x4cu)
static u32 popup_table[9];
typedef void (*DrawFn)(void* popup, u32 time);                       // time: since the last draw, which ends the popup
static DrawFn unit_draw;
static void draw_part(u32 picture, u32 part, int x) {               // as the unit draws a whole picture: the picture, for its colours,
    u32 how[12];                                                    // the matrix of the screen, and an offset
    how[0] = picture;
    for (u32 i = 0; i < 9u; ++i) how[1u + i] = W(MATRIX + i * 4u);
    how[10] = (u32)x & 0xffffu;
    how[11] = 0;
    FN(void (*)(u32, const u32*), W(W(part) + 8u))(part, how);
}
enum : u32 { NOTICE = 0x84c9c018u };                                   // the notice of SEQ OFF: its picture at +4
enum { BADGE_X = -17 };                                               // it is narrower: its badge stands 17 pixels to the right
static void draw_badge() {
    u32 picture = W(NOTICE + 4u);
    if (picture == 0u) return;
    u32 dots = FN(u32 (*)(u32, const char*, u32), 0x8fc25cc0u)(NOTICE, "Q", 1);      // 0 when it is not there
    // The picture's parts: the frame, the badge's square, the black behind the words, the dots, the words.
    u32 at = PARTS(picture);
    while (at != PARTS_END(picture) && W(at) != dots) at += 4u;
    if (dots == 0u || at == PARTS_END(picture) || at - PARTS(picture) < 8u) return;
    draw_part(picture, W(at - 8u), BADGE_X);
    draw_part(picture, dots, BADGE_X);
}
static void popup_draw(void* popup, u32 time) {
    if (W(POPUP_SLOT) != (u32)OUR_SLOT) { unit_draw(popup, time); return; }
    u32 synth = W((u32)popup + 0x1cu), drum = W((u32)popup + 0x20u), a = PARTS_END(synth), b = PARTS_END(drum);
    PARTS_END(synth) = PARTS(synth); PARTS_END(drum) = PARTS(drum);  // the sound's own badge left out, for this draw
    unit_draw(popup, time);
    PARTS_END(synth) = a; PARTS_END(drum) = b;
    draw_badge();
}
static void take_popup() {
    if (unit_draw != 0 || W(POPUP) == 0u || W(POPUP + 0x1cu) == 0u || W(POPUP + 0x20u) == 0u) return;   // not made yet: at a later frame
    u32 from = W(POPUP) - 8u;
    for (u32 i = 0; i < 9u; ++i) popup_table[i] = W(from + i * 4u);
    unit_draw = (DrawFn)popup_table[2 + 3];
    popup_table[2 + 3] = (u32)&popup_draw;
    W(POPUP) = (u32)&popup_table[2];
}

extern "C" void seq_presets_frame(const Op1fFrame* now) OP1F_NAMED("seq_presets_frame");
extern "C" void seq_presets_frame(const Op1fFrame* now) {
    if (seqs == 0u) { for (u32 i = 0; i < (u32)NATIVE; ++i) put(names[i], 0, 16, OWN[i]); seqs = NATIVE; }
    take_popup();
    if (!scanned) { if (now->disk == 0u) scan(); return; }
    if (now->disk == 0u && changes_seen != changes) { changes_seen = changes; follow(); }
    if (opens_seen != opens) { opens_seen = opens; forget_own(); }
    u32 w = want;
    if (w != 0u) {
        want = 0;
        if (w & WANT_OWN) load_own(w & 0xffu);
        else { keep_own(presets[w - 1u].key); if (presets[w - 1u].state == LIVE) load(w - 1u); }
    }
    hold(now);
}
