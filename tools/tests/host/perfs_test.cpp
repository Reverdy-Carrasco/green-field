// Host test of the PERFS page's pure parts (module/build_b75_perfs.cpp, base 75): the figures in words ("21%", "412 kb",
// "2.3 mb", the unit's own font takes small letters), base 70's reason words after "OFF: ", the rank, a name in small
// letters cut at 15, the order (packs that are off first, then the sorted column largest first, now or peak), the fold
// of the smallest into one row and its sums, and a share by subtraction. Base 85: the red knob's pack on each view (the
// line chosen), its words BACK ON or NEW PEAKS, its press calling the five units' backs for that slot then new peaks, and
// WHAT HAPPENED's BACK ON for an event; the lost-place unit, the five units and new peaks are stand-ins that count.
// Built for a 32-bit target, once for every case:
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/perfs_test.cpp -o <out>.js && node <out>.js
// or Visual Studio's compiler for x86. tools/tests/test_b75_perfs.py runs it.
#include <cstdio>
#include <cstring>

#include "../../../module/build_b75_perfs.cpp"

// Base 85, the stand-ins: the lost-place unit's answer a slot (`can`), the five units' backs and new peaks, each call
// counted with the slot it was for, the parts each brings back (`gives`).
static unsigned can[256];
static unsigned gives[5], calls[5], slot_of[5], order_of[5], called, peaks;
static unsigned stand_back(unsigned unit, unsigned slot) { ++calls[unit]; slot_of[unit] = slot; order_of[unit] = called++; return gives[unit]; }
extern "C" unsigned op1f_lost_can_back(unsigned slot) { return slot < 256u ? can[slot] : 0u; }
extern "C" unsigned op1f_stages_back(unsigned slot) { return stand_back(0, slot); }
extern "C" unsigned op1f_effects_back(unsigned slot) { return stand_back(1, slot); }
extern "C" unsigned op1f_engines_back(unsigned slot) { return stand_back(2, slot); }
extern "C" unsigned op1f_drums_back(unsigned slot) { return stand_back(3, slot); }
extern "C" unsigned op1f_lfos_back(unsigned slot) { return stand_back(4, slot); }
extern "C" void op1f_usage_new_peaks() { ++peaks; }
static void stand_fresh() { memset(can, 0, sizeof can); memset(gives, 0, sizeof gives); memset(calls, 0, sizeof calls); memset(slot_of, 0, sizeof slot_of); called = 0; peaks = 0; }

static int failed;
static void same(const char* what, const char* got, const char* want) {
    printf("case: %s: %s\n", what, got);
    if (strcmp(got, want) != 0) { printf("FAILED: %s: got '%s', want '%s'\n", what, got, want); ++failed; }
}
static void equal(const char* what, unsigned got, unsigned want) {
    printf("case: %s: %u\n", what, got);
    if (got != want) { printf("FAILED: %s: got %u, want %u\n", what, got, want); ++failed; }
}

static Op1fUsage make(const char* name, unsigned sound, unsigned sound_peak, unsigned screen, unsigned screen_peak, unsigned bytes, unsigned off) {
    Op1fUsage u;
    memset(&u, 0, sizeof u);
    strncpy(u.name, name, 15);
    u.sound_now = sound; u.sound_peak = sound_peak; u.screen_now = screen; u.screen_peak = screen_peak;
    u.itself = bytes; u.off = (unsigned short)off;
    return u;
}

int main() {
    char t[64];
    percent_text(t, 214); same("percent 214", t, "21%");
    percent_text(t, 215); same("percent 215 rounds up", t, "22%");
    percent_text(t, 0); same("percent 0", t, "0%");
    percent_text(t, 1000); same("percent 1000", t, "100%");
    percent_text(t, 1); same("percent 1", t, "0%");
    bytes_text(t, 412u * 1024u); same("bytes 412 KB", t, "412 kb");
    bytes_text(t, 596); same("bytes 596", t, "1 kb");
    bytes_text(t, 0); same("bytes 0", t, "0 kb");
    bytes_text(t, 2411724u); same("bytes 2.3 MB", t, "2.3 mb");
    bytes_text(t, 1048576u); same("bytes 1 MB", t, "1.0 mb");
    bytes_text(t, 63484672u); same("bytes 60.5 MB", t, "60.5 mb");
    bytes_text(t, 200u * 1048576u); same("bytes 200 MB", t, "200 mb");
    put_u(t, 4000000000u); same("a large number", t, "4000000000");
    off_text(t, OP1F_LOST_BUDGET); same("off budget", t, "OFF: THE SOUND RAN OUT OF TIME");
    off_text(t, OP1F_LOST_SLOW); same("off slow", t, "OFF: ONE CALL TOOK TOO LONG");
    off_text(t, OP1F_LOST_ITS_MEMORY); same("off its memory", t, "OFF: NO MEMORY LEFT");
    off_text(t, OP1F_LOST_SLOW_PICK); same("off slow until a pick", t, "OFF: ONE CALL TOOK TOO LONG");    // base 76; base 77 the plain words
    off_text(t, OP1F_LOST_SLOW_PICK + 1); same("off a reason it does not know", t, "OFF: ");
    rank_text(t, 2, 16, SORT_SOUND); same("rank", t, "2 OF 16 IN SOUND");
    rank_text(t, 5, 12, SORT_SCREEN); same("rank screen", t, "5 OF 12 IN SCREEN");
    name_text(t, "FX_Train is a long name"); same("name", t, "fx train is a l");
    strcpy(t, "60.5 mb free"); upper(t); same("upper", t, "60.5 MB FREE");
    equal("share 1 of 2 in 220", share(500, 1000, 220), 110);
    equal("share over", share(2000, 1000, 220), 220);
    equal("share of nothing", share(5, 0, 220), 0);
    equal("share of large", share(850000u, 64334672u, 220), 2);

    // The screen keys: a press of tempo, synth, drum, tape, mixer, the sequencer or COM, shifted or not, closes the page.
    const unsigned screen[7] = { 1, 2, 3, 4, 5, 21, 44 };
    for (int i = 0; i < 7; ++i) {
        equal("a screen key closes", key_route(OP1F_DOWN, screen[i]), KEY_CLOSES);
        equal("a screen key with shift closes", key_route(OP1F_DOWN_SHIFT, screen[i]), KEY_CLOSES);
        equal("a screen key's release is the page's (its down went on, so its up goes there too)", key_route(OP1F_UP, screen[i]), KEY_TAKEN);
    }
    equal("shift goes on and the page stays", key_route(OP1F_DOWN, 38), KEY_PASSES);
    const unsigned kept[10] = { 0, 6, 7, 18, 20, 22, 43, 45, 54, 57 };   // help, T1, T2, record, a slot, a piano key, ...
    for (int i = 0; i < 10; ++i) equal("the page's key", key_route(OP1F_DOWN, kept[i]), KEY_TAKEN);
    equal("T1 with shift is the page's", key_route(OP1F_DOWN_SHIFT, 6), KEY_TAKEN);
    equal("a turn is the page's", key_route(OP1F_TURN, 2), KEY_TAKEN);

    // The order: off first in slot order, then largest first; equal keys in slot order.
    Op1fUsage u[12] = { make("a", 30, 40, 5, 9, 1000, 0), make("b", 210, 250, 20, 30, 412 * 1024, 0), make("c", 0, 0, 0, 0, 10, OP1F_LOST_BUDGET),
                        make("d", 140, 270, 30, 80, 2411724, 0), make("e", 30, 60, 1, 1, 5, 0), make("f", 0, 0, 0, 0, 10, OP1F_LOST_MEMORY),
                        make("g", 1, 1, 1, 1, 1, 0), make("h", 2, 2, 2, 2, 2, 0), make("i", 3, 3, 3, 3, 3, 0), make("j", 4, 4, 4, 4, 4, 0),
                        make("k", 5, 5, 5, 5, 5, 0), make("l", 6, 6, 6, 6, 6, 0) };
    const Op1fUsage* rec[12];
    for (int i = 0; i < 12; ++i) rec[i] = &u[i];
    u8 order[12];
    char got[16];
    unsigned m = sort_rows(rec, 12, SORT_SOUND, 0, order);
    for (unsigned i = 0; i < m; ++i) got[i] = rec[order[i]]->name[0];
    got[m] = 0;
    same("order by sound now", got, "cfbdaelkjihg");
    m = sort_rows(rec, 12, SORT_SOUND, 1, order);
    for (unsigned i = 0; i < m; ++i) got[i] = rec[order[i]]->name[0];
    got[m] = 0;
    same("order by sound peak", got, "cfdbealkjihg");
    m = sort_rows(rec, 12, SORT_MEMORY, 0, order);
    for (unsigned i = 0; i < m; ++i) got[i] = rec[order[i]]->name[0];
    got[m] = 0;
    same("order by memory", got, "cfdbalekjihg");
    const Op1fUsage* holes[3] = { &u[0], 0, &u[1] };
    m = sort_rows(holes, 3, SORT_SCREEN, 0, order);
    equal("a missing record left out", m, 2);
    equal("screen: the larger first", order[0], 2);

    // The fold: twelve packs, eight rows: seven packs and one row of the five smallest, summed.
    m = sort_rows(rec, 12, SORT_SOUND, 0, order);
    equal("rows shown folded", rows_shown(m, 0), 7);
    equal("rows shown unfolded", rows_shown(m, 1), 12);
    equal("rows shown when they fit", rows_shown(8, 0), 8);
    Fold f = fold_of(rec, order, m, rows_shown(m, 0), 0);
    equal("fold count", f.count, 5);
    equal("fold sound", f.sound, 1 + 2 + 3 + 4 + 5);
    equal("fold screen", f.screen, 1 + 2 + 3 + 4 + 5);
    equal("fold bytes", f.bytes, 1 + 2 + 3 + 4 + 5);
    put_s(put_u(t, f.count), " more"); same("fold words", t, "5 more");
    Fold fp = fold_of(rec, order, m, rows_shown(m, 0), 1);
    equal("fold count, peaks", fp.count, 5);
    equal("fold sound peak: the highest, not a sum", fp.sound, 5);     // k to g: 5, 4, 3, 2, 1 (a sum would be 15)
    equal("fold screen peak: the highest, not a sum", fp.screen, 5);
    equal("fold bytes, peaks: still added up", fp.bytes, f.bytes);

    // The row the page opens on: the first that runs, under the packs that are off (as mock 2c); all off: the first.
    m = sort_rows(rec, 12, SORT_SOUND, 1, order);
    equal("opens on the first running row", first_running(rec, order, m), 2);
    equal("that row is a running pack", rec[order[first_running(rec, order, m)]]->off, 0);
    const Op1fUsage* all_off[2] = { &u[2], &u[5] };
    m = sort_rows(all_off, 2, SORT_SOUND, 1, order);
    equal("all off: the first row", first_running(all_off, order, m), 0);

    // A knob's click counted once: the press (61 to 64) not, the click (54 to 57) once; T1 and turns counted.
    Counts k;
    memset((void*)&k, 0, sizeof k);
    count_key(&k, OP1F_DOWN, 61, 0);
    equal("a blue press is not counted", k.blue_click, 0);
    count_key(&k, OP1F_DOWN, 54, 0);
    equal("a blue click is counted once", k.blue_click, 1);
    count_key(&k, OP1F_DOWN, 62, 0);
    count_key(&k, OP1F_DOWN, 55, 0);
    equal("an ochre press and click: once", k.ochre_click, 1);
    count_key(&k, OP1F_DOWN, 64, 0);
    count_key(&k, OP1F_DOWN, 57, 0);
    equal("a red press and click: once", k.red_click, 1);
    count_key(&k, OP1F_UP, 54, 0);
    equal("an up is not a click", k.blue_click, 1);
    count_key(&k, OP1F_DOWN, 6, 0);
    equal("T1", k.t1, 1);
    count_key(&k, OP1F_TURN, 0, -1024);
    equal("a blue turn counted", k.blue, (unsigned)-1024);

    // Steps: 4096 a step, rounded toward zero both ways; one click each way comes back.
    int raw = 0;
    unsigned taken = 0, counted = 0;
    counted -= 1024u;
    equal("one click back: no step", (unsigned)steps(&raw, counted, &taken), 0);
    counted += 1024u;
    equal("and forward again: no step", (unsigned)steps(&raw, counted, &taken), 0);
    equal("nothing left over", (unsigned)raw, 0);
    counted += 3u * 1024u;
    equal("three clicks: no step", (unsigned)steps(&raw, counted, &taken), 0);
    counted += 1024u;
    equal("the fourth: a step", (unsigned)steps(&raw, counted, &taken), 1);
    counted -= 4u * 1024u;
    equal("four back: a step back", (unsigned)steps(&raw, counted, &taken), (unsigned)-1);
    counted -= 3u * 1024u;
    equal("three back: no step", (unsigned)steps(&raw, counted, &taken), 0);
    counted -= 9u * 1024u;
    equal("nine more back: three steps back", (unsigned)steps(&raw, counted, &taken), (unsigned)-3);

    // Base 77. The view it opens on: WHAT HAPPENED while there are more events than it last showed, else YOUR SOUND.
    equal("opens on what happened at a new event", opening_view(1, 0), V_HAPPENED);
    equal("opens on your sound when no event is new", opening_view(2, 2), V_SOUND);
    equal("opens on your sound with no event", opening_view(0, 0), V_SOUND);
    equal("a second new event opens on what happened again", opening_view(3, 2), V_HAPPENED);
    // The ochre turn's views, held at both ends; WHAT HAPPENED only while an event exists.
    equal("from your sound back to what happened", view_step(V_SOUND, -1, 1), V_HAPPENED);
    equal("no what happened without an event", view_step(V_SOUND, -1, 0), V_SOUND);
    equal("your sound on to packs by sound", view_step(V_SOUND, 1, 0), V_BY_SOUND);
    equal("held at packs by memory", view_step(V_BY_MEMORY, 1, 1), V_BY_MEMORY);
    equal("two steps", view_step(V_HAPPENED, 2, 1), V_BY_SOUND);
    equal("a long turn back is held", view_step(V_BY_MEMORY, -9, 1), V_HAPPENED);
    equal("by screen sorts by screen", sort_of(V_BY_SCREEN), SORT_SCREEN);
    equal("by memory sorts by memory", sort_of(V_BY_MEMORY), SORT_MEMORY);
    equal("a pack's page from your sound steps by sound", sort_of(V_SOUND), SORT_SOUND);
    // The pack lists sort by the figure shown: with nothing playing (every NOW 0) PEAK still orders them.
    Op1fUsage q[3] = { make("x", 0, 50, 0, 1, 1, 0), make("y", 0, 300, 0, 2, 1, 0), make("z", 0, 120, 0, 3, 1, 0) };
    const Op1fUsage* qr[3] = { &q[0], &q[1], &q[2] };
    m = sort_rows(qr, 3, SORT_SOUND, 1, order);
    for (unsigned i = 0; i < m; ++i) got[i] = qr[order[i]]->name[0];
    got[m] = 0;
    same("silent unit, by sound peak: the heaviest first", got, "yzx");
    m = sort_rows(qr, 3, SORT_SOUND, 0, order);
    for (unsigned i = 0; i < m; ++i) got[i] = qr[order[i]]->name[0];
    got[m] = 0;
    same("silent unit, by sound now: slot order (all 0%)", got, "xyz");
    m = sort_rows(qr, 3, SORT_SCREEN, 1, order);
    for (unsigned i = 0; i < m; ++i) got[i] = qr[order[i]]->name[0];
    got[m] = 0;
    same("by screen peak", got, "zyx");
    // A pack's page steps through the list by slot, held at both ends.
    const u8 ord[4] = { 7, 2, 9, 4 };
    equal("index of a slot", index_in(ord, 4, 9), 2);
    equal("a slot not in the list", index_in(ord, 4, 5), 4);
    equal("next pack", next_slot(ord, 4, 2, 1), 9);
    equal("previous pack", next_slot(ord, 4, 2, -1), 7);
    equal("held at the end", next_slot(ord, 4, 4, 3), 4);
    equal("held at the start", next_slot(ord, 4, 7, -2), 7);
    equal("a slot gone: the first", next_slot(ord, 4, 5, 1), 7);
    // YOUR SOUND's rows: by the figure shown, largest first, equal ones in the stack's order.
    Op1fStack st;
    memset(&st, 0, sizeof st);
    const char* nm[5] = { "A", "B", "C", "D", "E" };
    const unsigned nw[5] = { 10, 300, 0, 40, 40 }, pk[5] = { 500, 200, 150, 90, 90 };
    for (int i = 0; i < 5; ++i) { strcpy(st.row[i].name, nm[i]); st.row[i].now = nw[i]; st.row[i].peak = pk[i]; }
    st.count = 5;
    u8 so[OP1F_STACK_ROWS];
    m = sort_stack(&st, 1, so);
    for (unsigned i = 0; i < m; ++i) got[i] = st.row[so[i]].name[0];
    got[m] = 0;
    same("stack by peak", got, "ABCDE");
    m = sort_stack(&st, 0, so);
    for (unsigned i = 0; i < m; ++i) got[i] = st.row[so[i]].name[0];
    got[m] = 0;
    same("stack by now", got, "BDEAC");
    st.count = 99;
    equal("a stack's count held to its rows", sort_stack(&st, 1, so), OP1F_STACK_ROWS);
    equal("no stack: no rows", sort_stack(0, 1, so), 0);
    // Base 77: at PEAK the title and the unit's engine row are the moment's sound; at NOW the sound in play.
    st.live = 2; st.peak_live = 8;
    strcpy(st.row[0].name, "SYNTH"); strcpy(st.row[0].where, "ENGINE"); st.row[0].unit = 1;
    strcpy(st.row[1].name, "fx train"); strcpy(st.row[1].where, "ENGINE"); st.row[1].unit = 0;
    strcpy(st.row[2].name, "EXTRA 3"); strcpy(st.row[2].where, "ENGINES"); st.row[2].unit = 1;
    equal("the title at peak: the moment's sound", shown_live(&st, 1), 8);
    equal("the title at now: the sound in play", shown_live(&st, 0), 2);
    same("the engine row at peak", stack_row_name(&st, &st.row[0], 1), "DRUM");
    same("the engine row at now", stack_row_name(&st, &st.row[0], 0), "SYNTH");
    same("a pack's engine part keeps its name", stack_row_name(&st, &st.row[1], 1), "fx train");
    same("a unit's row of another where keeps its name", stack_row_name(&st, &st.row[2], 1), "EXTRA 3");
    // The words.
    equal("udiv", udiv(4000000000u, 60u), 66666666u);
    equal("udiv small", udiv(59u, 60u), 0);
    equal("udiv by nothing", udiv(5u, 0u), 0);
    live_text(t, 1); same("synth 2", t, "SYNTH 2");
    live_text(t, 7); same("synth 8", t, "SYNTH 8");
    live_text(t, 8); same("the drum", t, "DRUM");
    ago_text(t, 4); same("under 5 seconds", t, "JUST NOW");
    ago_text(t, 5); same("5 seconds", t, "5 SEC AGO");
    ago_text(t, 59); same("under a minute", t, "59 SEC AGO");
    ago_text(t, 60); same("a minute", t, "1 MIN AGO");
    ago_text(t, 200); same("three minutes", t, "3 MIN AGO");
    same("why budget", why_text(OP1F_LOST_BUDGET), "THE SOUND RAN OUT OF TIME");
    same("why slow", why_text(OP1F_LOST_SLOW), "ONE CALL TOOK TOO LONG");
    same("why slow until a pick", why_text(OP1F_LOST_SLOW_PICK), "ONE CALL TOOK TOO LONG");
    same("why memory", why_text(OP1F_LOST_MEMORY), "NO MEMORY LEFT");
    same("why its memory", why_text(OP1F_LOST_ITS_MEMORY), "NO MEMORY LEFT");
    same("why too many", why_text(OP1F_LOST_TOO_MANY), "TOO MANY SOUND PACKS");
    same("why form", why_text(OP1F_LOST_FORM), "ITS FILE IS NOT IN ORDER");
    same("why unknown", why_text(99), "");
    headline_text(t, "FX_TRAIN", OP1F_LOST_BUDGET); same("switched off", t, "fx train switched off");
    headline_text(t, "FX_TRAIN", OP1F_LOST_MEMORY); same("left out at the start", t, "fx train left out");
    headline_text(t, "FX_TRAIN", OP1F_LOST_SLOW_PICK); same("slow: switched off", t, "fx train switched off");
    part_text(t, 2, "SYNTH 2", 0); same("its effect on synth 2", t, "ITS EFFECT ON SYNTH 2");
    part_text(t, 2, "SYNTH 2", "FX_TRAIN"); same("base 77: in a rack", t, "ITS EFFECT IN FX TRAIN, SYNTH 2");
    part_text(t, 2, "", "FX_TRAIN"); same("in a rack, where not known", t, "ITS EFFECT IN FX TRAIN");
    part_text(t, 2, "SYNTH 2", "ABCDEFGHIJKLMNOP"); same("in a rack, too long for a line: the old words", t, "ITS EFFECT ON SYNTH 2");
    part_text(t, 6, "", 0); same("its memory ask", t, "ITS MEMORY ASK");
    part_text(t, 9, "DRUM", 0); same("an unknown kind", t, "A PART ON DRUM");
    char where12[12]; memcpy(where12, "ABCDEFGHIJKL", 12);
    part_text(t, 1, where12, 0); same("a where of twelve letters, no zero", t, "ITS STAGE ON ABCDEFGHIJKL");
    older_text(t, "pluck", OP1F_LOST_SLOW, 720); same("an older event's line", t, "PLUCK SWITCHED OFF, 12 MIN AGO: ONE CALL TOOK TOO LONG");
    equal("budget is a sound reason", sound_reason(OP1F_LOST_BUDGET), 1);
    equal("memory is not a sound reason", sound_reason(OP1F_LOST_MEMORY), 0);
    equal("a memory ask not in order: no memory lines", memory_reason(OP1F_LOST_FORM, 4096), 0);       // base 77
    equal("no memory left, what it asked known: memory lines", memory_reason(OP1F_LOST_MEMORY, 4096), 1);
    equal("no memory left, what it asked not known: none", memory_reason(OP1F_LOST_MEMORY, 0), 0);
    equal("its stage left aside: none", memory_reason(OP1F_LOST_ITS_MEMORY, 4096), 0);
    // The moment: the switched part is its pack's row with the share it had; WHAT HAPPENED's lines and their packs.
    Op1fUsageEvent e0, e1;
    memset(&e0, 0, sizeof e0);
    memset(&e1, 0, sizeof e1);
    e0.reason = OP1F_LOST_BUDGET; e0.pack = 5; e0.to = 190; e0.count = 4;
    e0.row[0].unit = 1; e0.row[0].pack = 0xff; e0.row[0].share = 380;
    e0.row[1].unit = 0; e0.row[1].pack = 5; e0.row[1].share = 60;
    e0.row[2].unit = 0; e0.row[2].pack = 5; e0.row[2].share = 190;
    e0.row[3].unit = 0; e0.row[3].pack = 3; e0.row[3].share = 120;
    equal("the switched part: its share", switched_row(&e0), 2);
    e0.to = 1;
    equal("the switched part: else its pack's first row", switched_row(&e0), 1);
    e0.pack = 8;
    equal("no row of its pack", switched_row(&e0), 4);
    e0.pack = 5;
    // Base 77: WAS, the pack's share before: its share in the moment less what the switched part grew by.
    Op1fUsageEvent ew;
    memset(&ew, 0, sizeof ew);
    ew.from = 39; ew.to = 50;
    equal("was: two effects of a pack, one grew by 11", was_share(&ew, 75), 64);
    ew.from = 0; ew.to = 100;
    equal("was: at least 0", was_share(&ew, 60), 0);
    ew.from = 50; ew.to = 40;
    equal("was: a part that shrank", was_share(&ew, 30), 40);
    e1.reason = OP1F_LOST_MEMORY; e1.pack = 3; e1.count = 0;
    const Op1fUsageEvent* evs[2] = { &e0, &e1 };
    equal("lines: the event, its 4 rows, 1 older", happened_lines(evs, 2), 6);
    equal("no events, no lines", happened_lines(evs, 0), 0);
    equal("line 0 opens the event's pack", happened_pack(evs, 2, 0), 5);
    equal("the unit's row opens nothing", happened_pack(evs, 2, 1), NO_PACK);
    equal("a pack's row opens its pack", happened_pack(evs, 2, 4), 3);
    equal("an older event opens its pack", happened_pack(evs, 2, 5), 3);
    equal("past the lines", happened_pack(evs, 2, 6), NO_PACK);
    e0.count = 40;
    equal("a moment's count held to its rows", moment_rows(&e0), OP1F_MOMENT_ROWS);

    // Base 85: the red knob. The pack of the line chosen on each view, its words, its press.
    stand_fresh();
    e0.count = 4;
    can[5] = 1;                                                     // slot 5 has a part off that can come back, 3 none
    equal("what happened: the newest event's pack", happened_pack(evs, 2, 0), 5);
    same("what happened: its line BACK ON", red_words(happened_pack(evs, 2, 0)), "PRESS: BACK ON");
    same("what happened: the unit's row, NEW PEAKS", red_words(happened_pack(evs, 2, 1)), "PRESS: NEW PEAKS");
    same("what happened: a row of a pack with nothing off, NEW PEAKS", red_words(happened_pack(evs, 2, 4)), "PRESS: NEW PEAKS");
    same("what happened: a moment's row of the pack off, BACK ON", red_words(happened_pack(evs, 2, 3)), "PRESS: BACK ON");
    same("what happened: past the lines, NEW PEAKS", red_words(happened_pack(evs, 2, 9)), "PRESS: NEW PEAKS");
    Op1fStack sk;
    memset(&sk, 0, sizeof sk);
    sk.count = 3;
    sk.row[0].unit = 1; sk.row[0].pack = 0xff; sk.row[0].peak = 300;
    sk.row[1].unit = 0; sk.row[1].pack = 5; sk.row[1].peak = 200; sk.row[1].off = OP1F_LOST_BUDGET;
    sk.row[2].unit = 0; sk.row[2].pack = 3; sk.row[2].peak = 100;
    u8 sko[OP1F_STACK_ROWS];
    m = sort_stack(&sk, 1, sko);
    equal("your sound: a pack's row, its pack", sound_pack(&sk, sko, m, 1), 5);
    equal("your sound: the unit's own row, none", sound_pack(&sk, sko, m, 0), NO_PACK);
    equal("your sound: past the rows, none", sound_pack(&sk, sko, m, 3), NO_PACK);
    equal("your sound: no stack, none", sound_pack(0, sko, 0, 0), NO_PACK);
    same("your sound: the row of the pack off, BACK ON", red_words(sound_pack(&sk, sko, m, 1)), "PRESS: BACK ON");
    same("your sound: another pack's row, NEW PEAKS", red_words(sound_pack(&sk, sko, m, 2)), "PRESS: NEW PEAKS");
    same("your sound: the unit's row, NEW PEAKS", red_words(sound_pack(&sk, sko, m, 0)), "PRESS: NEW PEAKS");
    const u8 lo[9] = { 5, 3, 7, 8, 9, 10, 11, 12, 13 };
    equal("a pack list: the chosen pack's row", list_pack(lo, 7, 0), 5);
    equal("a pack list: the fold's row, none", list_pack(lo, 7, 7), NO_PACK);
    same("a pack list: the pack off, BACK ON", red_words(list_pack(lo, 7, 0)), "PRESS: BACK ON");
    same("a pack list: a running pack, NEW PEAKS", red_words(list_pack(lo, 7, 1)), "PRESS: NEW PEAKS");
    can[13] = 1;
    same("a pack list: the fold's row though a folded pack is off, NEW PEAKS", red_words(list_pack(lo, 7, 7)), "PRESS: NEW PEAKS");
    same("one pack's page: that pack off, BACK ON", red_words(5), "PRESS: BACK ON");
    same("one pack's page: a pack with nothing off, NEW PEAKS", red_words(3), "PRESS: NEW PEAKS");
    same("no pack, NEW PEAKS", red_words(NO_PACK), "PRESS: NEW PEAKS");
    equal("no slot past the cards asked", red_back(0x1ff), 0);
    // The press on a pack with a part off: the five units called once each, for that slot, in order; then new peaks.
    gives[0] = 1; gives[1] = 2; gives[4] = 1;
    equal("the press: how many came back", red_press(5), 4);
    for (unsigned i = 0; i < 5; ++i) {
        equal("the press: each unit called once", calls[i], 1);
        equal("the press: for the pack's slot", slot_of[i], 5);
        equal("the press: stages, effects, engines, drums, waves in order", order_of[i], i);
    }
    equal("the press: then new peaks", peaks, 1);
    // Nothing was off any more when the five were called: 0 back, only new peaks.
    memset(gives, 0, sizeof gives);
    equal("the press: none was off any more, 0", red_press(5), 0);
    equal("the press: the five called again", calls[2], 2);
    equal("the press: new peaks again", peaks, 2);
    // A line of a pack with nothing off, of the unit's own, or of none: only new peaks, none of the five called.
    equal("the press on a pack with nothing off", red_press(3), 0);
    equal("the press on the unit's row", red_press(NO_PACK), 0);
    equal("no unit called for those: still the ten calls", calls[0] + calls[1] + calls[2] + calls[3] + calls[4], 10);
    equal("new peaks each time", peaks, 4);
    // WHAT HAPPENED: BACK ON for an event of a part switched off whose pack has nothing off any more; none for an ask
    // left out at the start, none while its pack still has a part off.
    can[5] = 0;
    equal("the event's pack has nothing off: BACK ON", event_back(&e0), 1);
    can[5] = 1;
    equal("the event's pack still has a part off: none", event_back(&e0), 0);
    equal("an ask left out at the start: none", event_back(&e1), 0);
    Op1fUsageEvent es;
    memset(&es, 0, sizeof es);
    es.reason = OP1F_LOST_SLOW_PICK; es.pack = 3;
    equal("a wave too slow, its pack nothing off: BACK ON", event_back(&es), 1);
    es.reason = OP1F_LOST_SLOW;
    equal("a stage too slow, its pack nothing off: BACK ON", event_back(&es), 1);
    es.pack = NO_PACK;
    equal("an event of no pack: none", event_back(&es), 0);

    if (failed) { printf("perfs host test: %d FAILED\n", failed); return 1; }
    printf("perfs host test: ok\n");
    return 0;
}
