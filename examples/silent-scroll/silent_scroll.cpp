// silent scroll: a pack for open-field (OP-1 Field, OS 1.7.3).
//
// The unit's lists of sounds, engines, effects, LFOs and sequencers are one browser, and it loads what the cursor lands on
// at every step. With shift held, the blue and the ochre knob move the cursor and load nothing; letting shift go loads the
// one the cursor stands on, once.
//
// How. The unit hands a turn with shift to the list as knob 4 to 7. Those turns come here instead: the list's own two
// knobs are stepped and its cursor drawn, by the unit's functions, and the list's handler is not called. When shift goes
// up the knobs are put back as they were when it all began, and the list's own handler is given the shortest turn that
// lands on the row, then the one that lands on the sound. So whatever handles the list, the unit or a pack in front of it
// (fx presets, lfo presets, sequencer presets, slot presets), loads as it does for a turn made by hand.
//
// What shows it. While shift is held the second column stays, where the unit hides it, and the selection of both columns
// is drawn the other way round: the ground in the colour of the letters around it, the letters black. What is still loaded
// keeps its light letters, under the cursor or not, until shift goes up. Under the list only what answers with shift is
// left: CREATE, in a list that has folders.
//
// Threads. The list and its knobs on the key thread, inside the unit's own handling of a key or a knob; the look on the
// display thread, inside the unit's own drawing of the list.
#define OP1F_NAMED(name) __asm__(name)
typedef unsigned int u32;
typedef unsigned char u8;

#define W(a) (*(volatile u32*)(a))
#define B(a) (*(volatile u8*)(a))
#define FN(type, address) ((type)(address))
typedef void (*VPU)(void*, u32);
typedef void (*TurnFn)(u32, u32, int);
typedef u32 (*UpFn)(u32, u32);

struct FwText { u32 alloc; char in[16]; u32 length, room; };                                 // 28 bytes
struct FwChild { FwText name; u32 id, factory; };                                            // 36 bytes
struct FwRow { FwText name; u32 id, factory, alloc; FwChild *begin, *end, *room; };          // 52 bytes
struct FwRows { u32 alloc; FwRow *begin, *end, *room; };
static_assert(sizeof(FwText) == 28 && sizeof(FwChild) == 36 && sizeof(FwRow) == 52, "the browser's rows");

enum : u32 { BROWSER = 0x08018c40u, ROWS = 0x08018c28u, OBSERVER = 0x08018c2cu };
// The browser's words: its two knobs, "one is chosen", a deletion waiting for its yes, a name being typed.
enum : u32 { KNOB_ROW = 0x78, KNOB_CHILD = 0x98, CHOSEN = 0x5a, DELETING = 0x5b, EDITING = 0x4c };
// A knob's words: how many steps make one, where it stands, the last step it may stand on.
enum : u32 { UNIT = 0xc, AT = 0x10, TOP = 0x18 };
enum : u32 { SHIFT_KEY = 38, NO_ID = 0xffffffffu, TABLE = 64, PICK = 2 + 10 };
#define CURRENT() FN(u32 (*)(), 0x8c0bcf04u)()                      // the object that takes keys and knobs now
#define STEP(knob, turn) FN(u32 (*)(u32, int), 0x8c0b67c8u)((knob), (turn))
#define KNOB_TOP(knob, top) FN(VPU, 0x8c0b68b0u)((void*)(knob), (top))
#define KNOB_SET(knob, to) FN(VPU, 0x8c0b6900u)((void*)(knob), (to))
#define CURSOR(row, child) FN(void (*)(void*, u32, u32), 0x8fc31fd8u)(FN(void* (*)(), 0x8fc33000u)(), (row), (child))
#define BRIGHT(on) FN(void (*)(u32), 0x8c0bf408u)(on)
#define LABELS(c, shift) FN(VPU, 0x8c0bef14u)((void*)(c), (shift))
#define NOT_DELETING(c) FN(VPU, 0x8c0befceu)((void*)(c), 0)

extern "C" {
u32 silent_scroll_taker(u32) OP1F_NAMED("silent_scroll_taker");
u32 silent_scroll_key(const u32*) OP1F_NAMED("silent_scroll_key");
u32 silent_scroll_up(u32, u32) OP1F_NAMED("silent_scroll_up");
void silent_scroll_column(u32, u32) OP1F_NAMED("silent_scroll_column");
void silent_scroll_look(u32) OP1F_NAMED("silent_scroll_look");
extern volatile u8 silent_scroll_words[] OP1F_NAMED("silent_scroll_words");
extern const u8 silent_scroll_up_room[] OP1F_NAMED("silent_scroll_up_room");
}

// ---- The list ---------------------------------------------------------------------------------------------------------

static u32 place(u32 knob) { return FN(u32 (*)(u32, u32), 0x0402058cu)(W(knob + AT), W(knob + UNIT)); }   // the ROM's divide
static const FwRow* row_of(u32 r) { return ((const FwRows*)W(ROWS))->begin + r; }
static bool no_rows() { const FwRows* rows = (const FwRows*)W(ROWS); return rows == 0 || rows->begin == rows->end; }
static u32 children(const FwRow* r) { u32 n = 0; for (const FwChild* p = r->begin; p != r->end; ++p) ++n; return n; }
static bool folder(const FwRow* r) { return r->id == NO_ID; }       // a row that is nothing by itself: only what is in it loads

// A row with none of its children chosen: is it what is loaded? Not a folder that has some: nothing of it is.
static bool row_loaded(u32 r) {
    const FwRows* rows = (const FwRows*)W(ROWS);
    if (rows == 0 || r >= (u32)((u32)rows->end - (u32)rows->begin) / (u32)sizeof(FwRow)) return false;
    return !folder(rows->begin + r) || rows->begin[r].begin == rows->begin[r].end;
}

// What is chosen on a row: one of its children, from 0, or NONE: the row itself, or nothing yet.
enum { NONE = -1 };
struct Walk {
    bool on;
    u32 rows, first, last, observer;                                // the list it is about
    u32 row_at, child_at, child_top;                                // the knobs when it began, and what was chosen
    u8 chosen, loaded;                                              // `loaded`: the row it began on is (part of) what is loaded
    u32 from; int from_child;
    u32 row; int child;                                             // where the cursor is now
    int push;                                                       // steps against the first child, or towards it
    u32 left_row, left_child;                                       // the knobs as we left them
};
static Walk walk;
static volatile u8 turning;                                         // a knob is being handled: the knobs are not as we left them yet

static bool same_list() {
    const FwRows* rows = (const FwRows*)W(ROWS);
    return walk.on && walk.rows == (u32)rows && walk.first == (u32)rows->begin && walk.last == (u32)rows->end && walk.observer == W(OBSERVER)
        && walk.left_row == W(BROWSER + KNOB_ROW + AT) && walk.left_child == W(BROWSER + KNOB_CHILD + AT);
}
static void begin() {
    const u32 c = BROWSER;
    const FwRows* rows = (const FwRows*)W(ROWS);
    walk.rows = (u32)rows; walk.first = (u32)rows->begin; walk.last = (u32)rows->end; walk.observer = W(OBSERVER);
    walk.row_at = W(c + KNOB_ROW + AT);
    walk.child_at = W(c + KNOB_CHILD + AT); walk.child_top = W(c + KNOB_CHILD + TOP);
    walk.chosen = B(c + CHOSEN);
    walk.from = walk.row = place(c + KNOB_ROW);
    walk.from_child = walk.chosen != 0u && children(row_of(walk.from)) != 0u ? (int)place(c + KNOB_CHILD) : (int)NONE;
    walk.child = walk.from_child;
    walk.loaded = walk.from_child != (int)NONE || row_loaded(walk.from) ? 1 : 0;
    walk.push = 0;
    walk.on = true;
}
static void draw() {
    CURSOR(walk.row, place(BROWSER + KNOB_CHILD));
    BRIGHT(walk.child != (int)NONE || children(row_of(walk.row)) == 0u ? 1u : 0u);
    LABELS(BROWSER, 1);
}

// ---- Shift and a knob -------------------------------------------------------------------------------------------------

static void turn_rows(int turn) {
    const u32 c = BROWSER;
    STEP(c + KNOB_ROW, turn);
    u32 r = place(c + KNOB_ROW);
    if (r == walk.row) return;
    walk.row = r;
    walk.push = 0;
    if (r == walk.from) {                                           // back where it began: as it was
        W(c + KNOB_CHILD + TOP) = walk.child_top;
        W(c + KNOB_CHILD + AT) = walk.child_at;
        walk.child = walk.from_child;
    } else {
        u32 n = children(row_of(r));
        KNOB_TOP(c + KNOB_CHILD, n != 0u ? n - 1u : 0u);
        KNOB_SET(c + KNOB_CHILD, 0);
        walk.child = folder(row_of(r)) && n != 0u ? 0 : (int)NONE;
    }
    draw();
}
static void turn_children(int turn) {
    const u32 knob = BROWSER + KNOB_CHILD;
    const FwRow* r = row_of(walk.row);
    if (children(r) == 0u) return;
    int steps = (int)(short)turn >> 10, unit = (int)W(knob + UNIT);
    if (walk.child == (int)NONE) {                                  // a row's worth of steps takes the first
        walk.push = walk.push + steps < 0 ? 0 : walk.push + steps;
        if (walk.push < unit && !folder(r)) return;
        KNOB_SET(knob, 0);
        walk.child = 0;
    } else if (steps < 0 && W(knob + AT) == 0u) {                   // against the first: the row itself, where it is something
        if (folder(r)) return;
        walk.push -= steps;
        if (walk.push < unit) return;
        walk.child = NONE;
    } else {
        STEP(knob, turn);
        walk.push = 0;
        int at = (int)place(knob);
        if (at == walk.child) return;
        walk.child = at;
        draw();
        return;
    }
    walk.push = 0;
    draw();
}
static void silent_turn(void*, u32 knob, int turn) {
    const u32 c = BROWSER;
    const bool same = same_list();
    turning = same ? 1 : 0;
    if (!same) {
        if (B(c + DELETING) != 0u) NOT_DELETING(c);                 // it was for the one left now
        begin();
    }
    if (knob == 4u && W(c + KNOB_ROW + TOP) > 1u) turn_rows(turn);  // a list of one row: its children, as the unit does
    else turn_children(turn);
    walk.left_row = W(c + KNOB_ROW + AT);
    walk.left_child = W(c + KNOB_CHILD + AT);
    turning = 0;
}

// ---- Shift let go -----------------------------------------------------------------------------------------------------

static void list_turn(u32 knob, int steps) { FN(TurnFn, W(W(BROWSER) + 0x18u))(BROWSER, knob, steps * 1024); }
// The smallest turn that lands on `to`: from the last step before it, or for the first, from the one after it.
static void land(u32 which, u32 knob, u32 to) {
    u32 at = BROWSER + knob, unit = W(at + UNIT);
    W(at + AT) = to != 0u ? to * unit - 1u : unit;
    list_turn(which, to != 0u ? 1 : -1);
}
static void no_pick(void*, u32) {}
static u32 quiet[TABLE];                                            // the observer's table of functions, but its pick

static void commit() {
    const u32 c = BROWSER;
    if (!walk.on) return;
    const bool same = same_list();
    walk.on = false;
    if (!same) return;                                              // the list was closed or changed under it
    const u32 row = walk.row; const int child = walk.child;
    if (child != (int)NONE && (u32)child >= children(row_of(row))) return;     // its presets are fewer now
    W(c + KNOB_ROW + AT) = walk.row_at;
    W(c + KNOB_CHILD + TOP) = walk.child_top;
    W(c + KNOB_CHILD + AT) = walk.child_at;
    B(c + CHOSEN) = walk.chosen;
    const bool moved = row != walk.from;
    if (!moved && child == walk.from_child) return;
    if (moved) {
        // A folder loads its first sound: not when another one of it comes right behind.
        const bool mute = folder(row_of(row)) && child > 0;
        const u32 observer = W(OBSERVER), table = W(observer);
        if (mute) {
            for (u32 i = 0; i < (u32)TABLE; ++i) quiet[i] = W(table - 8u + i * 4u);
            quiet[PICK] = (u32)&no_pick;
            W(observer) = (u32)&quiet[2];
        }
        land(0, KNOB_ROW, row);
        if (mute) W(observer) = table;
    }
    const FwRow* r = row_of(row);
    if (children(r) == 0u) return;
    if (folder(r)) {
        if (child > 0) B(c + CHOSEN) = 1;                           // not the unit's first turn, which goes to the first sound
        if (child > 0 || (child == 0 && !moved)) land(1, KNOB_CHILD, (u32)child);
    } else if (child != (int)NONE) {                                // a pack's list: a row, with its presets
        if (B(c + CHOSEN) == 0u) { KNOB_SET(c + KNOB_CHILD, (u32)child); list_turn(1, 4); }
        else if (place(c + KNOB_CHILD) != (u32)child) land(1, KNOB_CHILD, (u32)child);
    } else if (!moved) {
        W(c + KNOB_CHILD + AT) = 0;
        list_turn(1, -4);
    }
}

// ---- The unit's three calls -------------------------------------------------------------------------------------------

static const u32 taker_table[8] = { 0, 0, 0, 0, 0, 0, (u32)&silent_turn, 0 };
static const u32* const taker = taker_table;

// A knob turned (4 to 7 with shift): the object to hand it to. Ours for the browser with shift.
extern "C" u32 silent_scroll_taker(u32 knob) {
    u32 c = CURRENT();
    if (c != (u32)BROWSER || no_rows() || B(c + EDITING) != 0u) return c;
    if (knob < 4u) { commit(); return CURRENT(); }
    return (u32)&taker;
}
// A key down with shift held. One that acts on the list or leaves it finds the cursor's choice loaded; notes, the tape's
// keys and the knobs' clicks leave it waiting.
extern "C" u32 silent_scroll_key(const u32* record) {
    u32 key = record[0];
    if (walk.on && CURRENT() == (u32)BROWSER && (key <= 12u || (key >= 16u && key <= 21u) || (key >= 43u && key <= 47u))) commit();
    return CURRENT();
}
// A key up over the browser.
extern "C" u32 silent_scroll_up(u32 c, u32 key) {
    if (key == (u32)SHIFT_KEY) commit();
    return FN(UpFn, silent_scroll_up_room)(c, key);
}

// ---- How it looks while shift is held ---------------------------------------------------------------------------------

#define SHIFT() FN(u32 (*)(), 0x8fc24ca4u)()
enum : u32 { TYPING = 0x848d3c56u, UNIT_ASKS = 0x84c97391u, UNIT_WORDS = 0x848d3c55u, TEXTS_NEW = 0x84c97393u };
enum : u32 { BLACK = 0xff000000u, BLUE = 0x84c96ad0u, OCHRE = 0x84c96ae0u, LIGHT = 0x84c96ae8u, TOP_ROW = 0x84c97374u, TOP_CHILD = 0x84c97378u };
// The list's screen: its nine labels a column, the grounds of the two selections, the row and the child under the cursor.
enum : u32 { LABELS_ROW = 0x14, LABELS_CHILD = 0x38, GROUND_ROW = 0x7c, GROUND_CHILD = 0x80, AT_ROW = 0xb0, AT_CHILD = 0xb4, LINES = 9 };
enum : u32 { SHOWN = 0x5c, FILL = 0x70, INK = 0x74, FILLS = 0x64 };

static volatile u8 folders;                                         // shift went down over a list with folders: T1 makes one

// The unit's call to hide the second column (shift down) or show it again (shift up). In place of the whole function: the
// column stays.
extern "C" void silent_scroll_column(u32, u32 hide) {
    u8 any = 0;
    if (hide != 0u && W(ROWS) != 0u) {
        const FwRows* rows = (const FwRows*)W(ROWS);
        for (const FwRow* r = rows->begin; r != rows->end; ++r) if (folder(r)) any = 1;
    }
    folders = any;
    B(TEXTS_NEW) = 1;                                               // as the unit's own does
}

struct Ground { u32 paint, colour; };                               // the paint we changed (0: none), and what it was
static Ground ground[2];

// Where the picture keeps the colour a shape is filled with: a list of them, and in the shape its number in it, from 1.
static u32 fill_of(u32 screen, u32 node) {
    u32 picture = W(screen + 4u), number = W(node + FILL);
    if (picture == 0u || number == 0u) return 0;
    u32 at = W(picture + FILLS) + (number - 1u) * 4u;
    return at < W(picture + FILLS + 4u) ? at : 0u;
}

// The letters of one line of a column, if it is on the screen. The unit writes all nine again at each frame.
static void ink(u32 screen, u32 k, u32 which, u32 colour) {
    u32 line = which - W(k ? TOP_CHILD : TOP_ROW);
    if (line >= (u32)LINES) return;
    u32 label = W(screen + (k ? LABELS_CHILD : LABELS_ROW) + line * 4u);
    if (label != 0u) W(label + INK) = colour;
}
// Something was scrolled over since the last load, in the list on the screen.
static bool scrolling() { return walk.on && (turning != 0u || same_list()); }

static void look(u32 screen, u32 k, bool on) {
    Ground* g = &ground[k];
    u32 node = W(screen + (k ? GROUND_CHILD : GROUND_ROW));
    u32 paint = node != 0u ? fill_of(screen, node) : 0u;
    if (g->paint != 0u && (!on || g->paint != paint)) {
        if (g->paint == paint) W(paint) = g->colour;                // another one: the picture was read anew
        g->paint = 0;
    }
    if (!on || paint == 0u) return;
    if (g->paint == 0u) { g->colour = W(paint); g->paint = paint; }
    W(paint) = W(k ? OCHRE : BLUE);
    const u32 row = W(screen + AT_ROW), at = W(screen + (k ? AT_CHILD : AT_ROW));
    const bool shown = k == 0u || B(node + SHOWN) != 0u;            // one of the second column is under the cursor, or none
    if (shown) ink(screen, k, at, BLACK);
    // What is loaded: where the scrolling began, or with none begun, what the cursor stands on.
    if (!scrolling()) {
        u32 second = W(screen + GROUND_CHILD);
        if (k != 0u ? shown : (second != 0u && B(second + SHOWN) != 0u) || row_loaded(row)) ink(screen, k, at, W(LIGHT));
    } else if (k == 0u) { if (walk.loaded != 0u) ink(screen, 0, walk.from, W(LIGHT)); }
    else if (row == walk.from && walk.from_child != (int)NONE) ink(screen, 1, (u32)walk.from_child, W(LIGHT));
}

// In the drawing of the list, once the unit has placed and coloured everything, before it draws the picture.
extern "C" void silent_scroll_look(u32 screen) {
    const bool on = SHIFT() != 0u && B(TYPING) == 0u;
    silent_scroll_words[2] = on ? 0 : B(UNIT_ASKS);                   // CANCEL and OK
    silent_scroll_words[3] = on && folders != 0u ? 1 : 0;             // CREATE
    silent_scroll_words[7] = on ? 0 : B(UNIT_WORDS);                  // NAME and DEL
    look(screen, 0, on);
    look(screen, 1, on);
}
