// The sequencer unit (module/build_r6_seq.cpp, with tools/tests/host/mock_seq_r5.h) driven on the PC as the firmware
// drives it: the packs' sequencers put in the list, one chosen for an instrument and switched on, the clock's pulses,
// the keys, the stop. Included after the unit, in its own file of the test; what it offers is plain C names, so that
// packs built in other files of the test (each its own, as on the unit) meet the unit only through the base's names.
//   sim_seq_add(card, ask)      the card in the next slot, its ask `ask` (a sequencer) registered as the next number
//   sim_seq_choose(host, n)     the unit on `host` (0 synth, 1 drum), the registration n chosen there and switched on
//   sim_seq_instrument(host)    the unit on `host`, nothing chosen
//   sim_seq_pulse()             one pulse of the clock to the chosen sequencer of the instrument the unit is on
//   sim_seq_key(key, vel, down) a key of the keyboard (0 to 23; the octave as mock_octave), answers whether it was taken
//   sim_seq_stop()              the chosen sequencer of the instrument the unit is on stopped (run STOP, its notes ended)
//   sim_seq_played()            what reached the instrument since the last call, "+60/100 -60 ..."
static u32 sim_pulse;

extern "C" int sim_seq_add(const Op1fCard* card, unsigned ask) {
    u32 slot = op1f_cards_2.count++;
    op1f_cards_2.slots[slot].card = card;
    u32 n = op1f_seq_registered;
    reg[n].slot = slot; reg[n].ask = ask; reg[n].table = (const Op1fSequencer*)card->asks[ask].what;
    for (u32 i = 0; i < (u32)NAME_ROOM; ++i) reg[n].name[i] = reg[n].table->head.name[i];
    op1f_seq_registered = n + 1;
    if (W32(TEMPO) == 0) { float f = 120.0f; u32 b; memcpy(&b, &f, 4); W32(TEMPO) = b; W32(PERIOD) = 60211200u; }
    return (int)n;
}
extern "C" void sim_seq_instrument(unsigned host) { W32(INSTRUMENT) = host; }
extern "C" void sim_seq_choose(unsigned host, int n) {
    W32(INSTRUMENT) = host;
    op1f_seq_switch((u32)(TYPE_FIRST + n));
    W8(host == 0 ? ON_SYNTH : ON_DRUM) = 1;
    ctl_on(0, 1);
    sim_pulse = 0;
}
extern "C" void sim_seq_pulse() {
    seq_tick(&players[host_now()], sim_pulse);
    sim_pulse = sim_pulse + 1u == (u32)PULSE_WRAP ? 0u : sim_pulse + 1u;
}
extern "C" int sim_seq_key(int key, unsigned velocity, int down) {
    Player* p = &players[host_now()];
    return down ? seq_key_down(p, key, 0, 1, velocity) : seq_key_up(p, key, 1);
}
extern "C" void sim_seq_stop() { seq_stop(&players[host_now()]); }
extern "C" const char* sim_seq_played() {
    static std::string out;
    out.clear();
    for (size_t i = 0; i < mock_played.size(); ++i) { if (i) out += ' '; out += mock_played[i]; }
    mock_played.clear();
    return out.c_str();
}
