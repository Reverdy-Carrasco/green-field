// Host test of the sequencers hosted by a sequencer (module/build_r6_seq.cpp): a host pack plays a guest
// pack's sequencer through op1f_guest_tick / _key / _run, the guest's notes reach the host's sink, the host plays them
// on as its own, and the base ends them when the host stops; the refusals (from outside the host's calls, the host's
// own sequencer, a guest chosen for an instrument, a guest already in a call, the drum for a synth-only guest); and
// the guest alone, chosen for the synth, playing as before. Built for a 32-bit target (the card holds four-byte
// addresses): emscripten and node,
//   em++ -std=c++11 -DOP1F_HOST -I module -I tools/tests/host tools/tests/host/seqhost_test.cpp -o <out>.js && node <out>.js
// tools/tests/test_seqhost.py runs it where both are at hand. VERBOSE=1 prints the base's lines.
#include <cassert>
#include <string>
#include "../../../module/build_r6_seq.cpp"

extern "C" volatile u32 op1f_usage_seq[256];   // the usage unit's per-card tick counts, which seq_tick bumps
volatile u32 op1f_usage_seq[256];
#include "seq_sim_r5.h"

static Op1fCard GUEST, HOST, SOLO, CA, CB, CC;
static Op1fAsk GUEST_ASKS[1], HOST_ASKS[1], SOLO_ASKS[1], CA_ASKS[1], CB_ASKS[1], CC_ASKS[1];
static Op1fSequencer GUEST_SEQ, HOST_SEQ, SOLO_SEQ, CA_SEQ, CB_SEQ, CC_SEQ;

// The guest: a key down is taken and remembered; at its next tick the note sounds, two ticks later it ends.
static int guest_note = -1, guest_due = 0, guest_sounding = -1, guest_off_due = 0, guest_answer = -2, guest_bent = -2, host_bent = 0, guest_cents = -50, guest_at = 0, sink_cents = 0;
static unsigned guest_runs;
static int guest_key(const Op1fKey* e) {
    if (e->what != (u32)OP1F_DOWN) return 1;
    if (e->key == 23) return 0;                         // the top key: the instrument's, as a guest may answer
    guest_note = (int)e->note; guest_due = 1;
    return 1;
}
static void guest_tick(const Op1fTick* t) {
    if (guest_sounding >= 0 && (int)t->count >= guest_off_due) { op1f_note_off(&GUEST, (unsigned)guest_sounding, 0); guest_sounding = -1; }
    if (guest_due) { guest_due = 0; guest_answer = guest_at ? op1f_note_on_at(&GUEST, (unsigned)guest_note, 90, 0, guest_at) : op1f_note_on(&GUEST, (unsigned)guest_note, 90, 0);
        if (!guest_at) guest_bent = op1f_note_bend(&GUEST, (unsigned)guest_note, guest_cents); guest_sounding = guest_note; guest_off_due = (int)t->count + 2; }
}
static void guest_run(unsigned, unsigned) { ++guest_runs; guest_due = 0; guest_sounding = -1; }

// The host: takes every key, hands it to the guest, plays what the guest plays a fifth up as its own notes.
static const Op1fSequencer* host_guest;
static int host_answers[8], host_tries;
static int sink_inner = 1;                              // what a hosted call from inside the sink answered
static bool sink_nest;
static bool host_sink_chain;                           // a test's: the host's sink hands the note on to the chain's next guest
static int chain_sink(void*, unsigned, unsigned, unsigned, unsigned);
static int host_sink(void* context, unsigned what, unsigned note, unsigned velocity, unsigned f) {
    if (host_sink_chain) return chain_sink(context, what, note, velocity, f);
    assert(context == &HOST);
    if (sink_nest) { Op1fTick t = { 32, 0, 0, 0, 12000, 5208, 0, 0 }; sink_inner = op1f_guest_tick(&HOST, host_guest, &t, host_sink, &HOST); }
    if (what == (u32)OP1F_NOTE_BENDS_) { sink_cents = (int)velocity; return host_bent = op1f_note_bend(&HOST, note + 7, (int)velocity); }
    return what == (u32)OP1F_NOTE_BEGINS ? op1f_note_on(&HOST, note + 7, velocity, 0) : op1f_note_off(&HOST, note + 7, 0);
}
static int host_key(const Op1fKey* e) {
    int a = op1f_guest_key(&HOST, host_guest, e, host_sink, &HOST);
    host_answers[host_tries++ & 7] = a;
    if (a == 0 && e->what == (u32)OP1F_DOWN) op1f_note_on(&HOST, e->note, e->velocity, 0);   // not taken: plays it straight
    return 1;
}
static void host_tick(const Op1fTick* t) { host_answers[host_tries++ & 7] = op1f_guest_tick(&HOST, host_guest, t, host_sink, &HOST); }
static void host_run(unsigned host, unsigned how) { op1f_guest_run(&HOST, host_guest, host, how, host_sink, &HOST); }


// A chain of guests that each play a note at their tick: the host's sink hands a note on to the next guest, from inside
// the sink, as a train of HOST cars does.
static int chain_level, chain_answer[3], chain_ticks[3];
static Op1fCard* const chain_cards[3] = { &CA, &CB, &CC };
static const Op1fSequencer* const chain_seqs[3] = { &CA_SEQ, &CB_SEQ, &CC_SEQ };
static void chain_play(int i) { ++chain_ticks[i]; op1f_note_on(chain_cards[i], 60 + (unsigned)i, 90, 0); }
static void ca_tick(const Op1fTick*) { chain_play(0); }
static void cb_tick(const Op1fTick*) { chain_play(1); }
static void cc_tick(const Op1fTick*) { chain_play(2); }
static unsigned chain_min_free = 99;                     // the fewest call records free seen at any sink of the chain
static int chain_sink(void*, unsigned what, unsigned, unsigned, unsigned) {
    { const unsigned f = op1f_cards_records_free(); if (f < chain_min_free) chain_min_free = f; }
    if (what == (u32)OP1F_NOTE_BEGINS && chain_level < 3) {
        Op1fTick tk = { 32, 0, 0, 0, 12000, 5208, 0, 0 };
        int level = chain_level++;
        chain_answer[level] = op1f_guest_tick(&HOST, chain_seqs[level], &tk, chain_sink, &HOST);
    }
    return 1;
}

static void sequencer(Op1fSequencer* q, const char* name, unsigned flags, void (*tick)(const Op1fTick*), int (*key)(const Op1fKey*),
                      void (*run)(unsigned, unsigned)) {
    memset(q, 0, sizeof *q); q->head.bytes = sizeof *q; strncpy(q->head.name, name, 15); q->head.flags = flags;
    q->tick = tick; q->key = key; q->run = run;
}
static void card(Op1fCard* c, const char* name, Op1fAsk* asks, Op1fSequencer* q) {
    memset(c, 0, sizeof *c); c->mark = OP1F_CARD_MARK; c->bytes = OP1F_CARD_LEVEL_5_BYTES; c->level = 5;
    strncpy(c->name, name, sizeof c->name - 1); c->asks = asks; c->ask_count = 1;
    asks[0].kind = OP1F_ASK_SEQUENCER; asks[0].bytes = sizeof *q; asks[0].what = q;
}
static void pulses(int n) { for (int i = 0; i < n; ++i) sim_seq_pulse(); }
static std::string played() { return sim_seq_played(); }

int main() {
    sequencer(&GUEST_SEQ, "pendel", 0, guest_tick, guest_key, guest_run);
    sequencer(&HOST_SEQ, "train", OP1F_SEQ_ALL_MIDI, host_tick, host_key, host_run);
    sequencer(&SOLO_SEQ, "solo", OP1F_SEQ_SYNTH_ONLY, guest_tick, guest_key, 0);
    card(&GUEST, "guest", GUEST_ASKS, &GUEST_SEQ);
    card(&HOST, "host", HOST_ASKS, &HOST_SEQ);
    card(&SOLO, "solo", SOLO_ASKS, &SOLO_SEQ);
    sequencer(&CA_SEQ, "chain-a", 0, ca_tick, 0, 0); card(&CA, "ca", CA_ASKS, &CA_SEQ);
    sequencer(&CB_SEQ, "chain-b", 0, cb_tick, 0, 0); card(&CB, "cb", CB_ASKS, &CB_SEQ);
    sequencer(&CC_SEQ, "chain-c", 0, cc_tick, 0, 0); card(&CC, "cc", CC_ASKS, &CC_SEQ);
    int g = sim_seq_add(&GUEST, 0), h = sim_seq_add(&HOST, 0), s = sim_seq_add(&SOLO, 0);
    const int ca = sim_seq_add(&CA, 0), cb = sim_seq_add(&CB, 0), cc = sim_seq_add(&CC, 0);

    // The list of the others: the host's own left out, the base's order kept.
    assert(&op1f_seqhost_1 != 0 && op1f_seqhost_1 == 1u);                           // the mark
    assert(op1f_seq_other(&HOST, 0) == &GUEST_SEQ && op1f_seq_other(&HOST, 1) == &SOLO_SEQ && op1f_seq_other(&HOST, 2) == &CA_SEQ && op1f_seq_other(&HOST, 5) == 0);
    assert(op1f_seq_other(&GUEST, 0) == &HOST_SEQ);
    host_guest = &GUEST_SEQ;

    // From outside the host's calls: refused, the guest not called.
    Op1fTick t = { 32, 0, 0, 0, 12000, 5208, 0, 0 };
    assert(op1f_guest_tick(&HOST, &GUEST_SEQ, &t, host_sink, &HOST) == OP1F_NOT_NOW);

    // The host chosen for the synth: run ON reaches the guest, a key goes to it, its note comes out a fifth up as the host's.
    sim_seq_choose(0, h);
    assert(guest_runs == 1);
    assert(sim_seq_key(5, 100, 1) == 1 && host_answers[0] == 1);
    assert(played() == "");
    pulses(1);
    assert(guest_answer == 1 && played() == "+65/90");  // key 5 plays 58, a fifth up 65
    assert(guest_bent == 0 && host_bent == 0);           // a host that never asked for bends gets none
    pulses(2);
    assert(played() == "-65");
    // A key the guest lets go: the host plays it straight; its up is not the guest's.
    assert(sim_seq_key(23, 80, 1) == 1 && played() == "+76/80");
    // A note the host has sounding when it stops: ended by the base, with the guest told STOP.
    sim_seq_key(0, 100, 1); pulses(1);
    assert(played() == "+60/90");
    sim_seq_stop();
    assert(guest_runs == 2);
    std::string ended = played();
    assert(ended.find("-60") != std::string::npos && ended.find("-76") != std::string::npos);

    // The guest's own note call outside a hosted call: refused (it is no chosen sequencer).
    assert(op1f_note_on(&GUEST, 61, 100, 0) == 0 && played() == "");

    // A hosted call from inside the sink, the same guest: busy.
    sim_seq_choose(0, h);
    sink_nest = true; sim_seq_key(2, 100, 1); pulses(1); sink_nest = false;
    assert(sink_inner == HOST_BUSY && played() == "+62/90");
    pulses(3); played();

    // The host can not host its own sequencer, nor the drum host a synth-only guest.
    host_guest = &HOST_SEQ; pulses(1); assert(host_answers[(host_tries - 1) & 7] == OP1F_BAD_NAME);
    sim_seq_stop(); played();
    host_guest = &SOLO_SEQ; sim_seq_choose(1, h); pulses(1); assert(host_answers[(host_tries - 1) & 7] == OP1F_BAD_NAME);
    sim_seq_stop(); played();

    // The guest chosen for the drum itself: the synth's host is refused with OP1F_BUSY, the guest never ticked twice.
    host_guest = &GUEST_SEQ;
    sim_seq_choose(1, g);
    sim_seq_choose(0, h);
    pulses(1); assert(host_answers[(host_tries - 1) & 7] == HOST_BUSY);
    sim_seq_stop(); played();

    // The guest chosen for the synth by itself: as before, its notes reach the instrument.
    sim_seq_choose(0, g);
    sim_seq_key(7, 100, 1); pulses(1);
    assert(played() == "+60/90");
    sim_seq_stop();
    assert(played() == "-60");
    // a host that takes bends: the guest's bend reaches the sink, which moves its own note.
    assert(op1f_guest_bends(&HOST) == 1 && op1f_guest_bends(0) == OP1F_BAD_NAME);
    host_guest = &GUEST_SEQ; sim_seq_choose(1, h); sim_seq_stop(); played();         // the guest no longer the drum's
    sim_seq_choose(0, h);
    sim_seq_key(5, 100, 1); pulses(1);
    assert(played() == "+65/90" && guest_bent == 1 && host_bent == 1 && sink_cents == -50);
    sim_seq_stop(); played();
    // a bend beyond the range reaches the sink held to it; a note begun at a pitch (op1f_note_on_at) hands the sink
    // its begin and then its cents as a bend.
    guest_cents = -100000; sim_seq_choose(0, h); sim_seq_key(5, 100, 1); pulses(1);
    assert(sink_cents == -4800);
    sim_seq_stop(); played(); guest_cents = -50;
    guest_at = 30; sink_cents = 0; sim_seq_choose(0, h); sim_seq_key(5, 100, 1); pulses(1);
    assert(played() == "+65/90" && guest_answer == 1 && sink_cents == 30);
    sim_seq_stop(); played(); guest_at = 0;

    // The guest's page stands in for the host's while the host is chosen and its screen up; leaving ends it.
    sim_seq_choose(0, h); W32(MODE) = SEQ_MODE;
    Op1fStanding st;
    assert(op1f_seq_standing(&st) && st.slot == reg[h].slot);
    assert(op1f_guest_show(&HOST, &HOST_SEQ) == OP1F_BAD_NAME && op1f_guest_show(&HOST, &GUEST_SEQ) == 1);
    assert(op1f_seq_standing(&st) && st.slot == reg[g].slot && st.where == 0);
    assert(op1f_guest_show(&HOST, 0) == 1 && op1f_seq_standing(&st) && st.slot == reg[h].slot);
    op1f_guest_show(&HOST, &GUEST_SEQ);
    W32(MODE) = 0; assert(!op1f_seq_standing(&st));
    W32(MODE) = SEQ_MODE; assert(op1f_seq_standing(&st) && st.slot == reg[h].slot);   // the host's own page again
    op1f_guest_show(&HOST, &SOLO_SEQ); sim_seq_choose(1, h);                          // the drum: a synth-only guest never stands in
    assert(op1f_seq_standing(&st) && st.slot == reg[h].slot);
    sim_seq_stop(); played(); W32(MODE) = 0;
    // Hosted calls and the call records (Faust's review of #342): each hosted level takes two of the table's eight records,
    // so a train of HOST cars is held to HOSTED_DEPTH_MOST levels at once (the third answers OP1F_BUSY, its guest is not
    // called) and to HOSTED_RECORDS_SPARE records left free for other threads; a hosted tick is counted for the usage.
    {
        auto last = [] { return host_answers[(host_tries - 1) & 7]; };
        auto reset = [] { chain_level = 1; chain_answer[0] = chain_answer[1] = chain_answer[2] = -2; chain_ticks[0] = chain_ticks[1] = chain_ticks[2] = 0; };
        sim_seq_choose(0, h); host_guest = &CA_SEQ; host_sink_chain = true;
        const u32 ua = op1f_usage_seq[reg[ca].slot], ub = op1f_usage_seq[reg[cb].slot], uc = op1f_usage_seq[reg[cc].slot];
        reset(); chain_min_free = 99; pulses(1);
        assert(chain_min_free >= 3);                                                        // the spare: three records stay free for other threads at the deepest sink
        assert(chain_ticks[0] == 1 && chain_ticks[1] == 1 && chain_ticks[2] == 0);          // two levels run, the third not
        assert(chain_answer[2] == HOST_BUSY);
        assert(op1f_usage_seq[reg[ca].slot] == ua + 1 && op1f_usage_seq[reg[cb].slot] == ub + 1 && op1f_usage_seq[reg[cc].slot] == uc);   // counted once each that ran
        assert(mock_records.size() <= 1);                                                    // every hosted record given back (the host's own may stand)
        sim_seq_stop(); played();
        // fewer than three records free: refused at the first level, the guest not called
        sim_seq_choose(0, h); reset(); mock_free_claimed = 4; pulses(1); mock_free_claimed = -1;        // the level takes two: five free are needed, three are left
        assert(last() == HOST_BUSY && chain_ticks[0] == 0 && op1f_usage_seq[reg[ca].slot] == ua + 1);
        sim_seq_stop(); played();
        sim_seq_choose(0, h); reset(); mock_free_claimed = 5; pulses(1); mock_free_claimed = -1;        // exactly enough: the first level runs
        assert(chain_ticks[0] == 1);
        sim_seq_stop(); played();
        // the table full when the guest's own record is asked: refused, not left busy, the next call as before
        sim_seq_choose(0, h); reset(); mock_refuse_next = true; mock_refuse_skip = 1; pulses(1);       // (the host's own tick took its record first)
        assert(last() == HOST_BUSY && chain_ticks[0] == 0);
        mock_refuse_next = false; reset(); pulses(1);
        assert(chain_ticks[0] == 1);
        host_sink_chain = false; sim_seq_stop(); played(); host_guest = &GUEST_SEQ;
    }
    (void)s;
    printf("seqhost host test: ok\n");
    return 0;
}
