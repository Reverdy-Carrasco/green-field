// Base 75: what each pack costs, measured while the unit runs, never what a pack declares. The measuring unit
// (module/build_b75_usage.cpp) keeps one record a card; the page under PERFS in the settings (module/build_b75_perfs.cpp)
// reads them. Only op1f_usage_of, op1f_usage_all and the mark op1f_usage_1 are a pack's to call (exported); the rest is the base's own. Taken in after one of the base's card headers, which names OP1F_NAMED.
//
// The measuring unit fills the records on the display thread, once a period of the base's counters, from what the
// other units already count: a pack's sound stages, effects, engines, drum voices, LFO waves and the other calls it
// gets on the sound's thread (its SOUND), its frame, late and under functions (its SCREEN), its own loaded size and the
// working memory it holds (its MEMORY). The page only reads; it never writes a record.
//
// Shares are per mille. NOW is the average over the last period (four seconds): 1000 is the whole of the processor's
// time (SOUND) or of the display thread's (SCREEN). PEAK is the heaviest single sound block or frame since the start,
// or since the page asked for new peaks (op1f_usage_new_peaks): SOUND's, the most cycles the pack's parts on the
// sound's thread took together within one block, per mille of a block's time (580,498 cycles: 64 frames at 44.1 kHz);
// SCREEN's, the most microseconds its frame, late and under functions took in one frame, per mille of a frame's time
// (the period's average frame). A peak passes 1000 when a block or a frame took longer than its time, up to 65535.
// The first six periods' frames (24 s), where packs read their files and draw their first screens, give no SCREEN peak. The calls through
// the base on other threads (a sequencer's ticks, keys) count in SOUND's NOW, not in its PEAK. A pack whose ask lost
// its place (base 70's reasons, OP1F_LOST_* in module/build_b70_lost.h) carries that reason in `off`: from base 76 the
// earliest reason still standing (op1f_lost_first), 0 again once its parts are back (op1f_lost_back).
//
// The history keeps the last OP1F_USAGE_HISTORY periods' averages (NOW) of each pack, the newest last, for the page's
// "last minute" strips.

#ifndef OP1F_BUILD_B75_USAGE_H
#define OP1F_BUILD_B75_USAGE_H

enum { OP1F_USAGE_HISTORY = 16 };

struct Op1fUsage {
    unsigned sound_now, sound_peak;          // per mille: the period's average of the processor, the heaviest block's
    unsigned screen_now, screen_peak;        // per mille: the period's average of the display thread, the heaviest frame's
    unsigned itself;                         // bytes: the pack's loaded code and zeroed data
    unsigned working;                        // bytes of working memory it holds now (asks at the start, effect and
                                             // engine blocks it owns, live on-demand blocks)
    unsigned short off;                      // 0 while it runs, else an OP1F_LOST_* reason
    unsigned short parts;                    // how many of its parts run on the sound's thread (stages, effects, ...)
    unsigned short sound_history[OP1F_USAGE_HISTORY];   // per mille, oldest first
    unsigned short screen_history[OP1F_USAGE_HISTORY];
    char name[16];                           // the card's name, zero padded, as base 70 names it
    unsigned seq_ticks;                      // the ticks its sequencer was given in the period (0: not running; the
                                             // period is 4 s). Past `name`, so a pack built before it reads the rest as before.
};

struct Op1fUsageAll {
    unsigned sound_now, sound_peak;          // per mille: the whole sound load of the unit, its own work and the packs':
                                             // the period's average, and its heaviest block of all as the packs' peaks
    unsigned packs_now;                      // per mille: the packs' share of sound_now, the sum of their records
    unsigned held;                           // bytes of working memory all packs hold now
    unsigned free;                           // bytes the base can still give packs
    unsigned periods;                        // periods counted since the start (0: nothing measured yet)
    unsigned count;                          // records in use: op1f_usage_of(0 .. count - 1)
};

// For packs (mark op1f_usage_1: not 0 where op1f_usage_of and op1f_usage_all are exported).
extern "C" const unsigned op1f_usage_1 OP1F_NAMED("op1f_usage_1");
// The record of the card in slot `slot` of the base's list of cards, or 0 past the last one.
extern "C" const Op1fUsage* op1f_usage_of(unsigned slot) OP1F_NAMED("op1f_usage_of");
// The unit's totals.
extern "C" const Op1fUsageAll* op1f_usage_all() OP1F_NAMED("op1f_usage_all");
// Starts every pack's peaks and the unit's peak anew from the next period.
extern "C" void op1f_usage_new_peaks() OP1F_NAMED("op1f_usage_new_peaks");

// Base 77, PERFS 2: the stack, what the sound's thread spends a block on split into the parts the owner picks, and
// the one call a pack may make (op1f_sound_free). Shares are per mille of one sound block's time (580,498 cycles), as
// SOUND's PEAK: 1000 is a whole block.

enum { OP1F_STACK_ROWS = 24, OP1F_EVENTS = 4, OP1F_MOMENT_ROWS = 8 };

// One row of the stack: a part that ran on the sound's thread, the unit's own or a pack's.
struct Op1fStackRow {
    char name[16];             // as shown, upper case: the unit's "SYNTH" or "DRUM", "SOUND FX", "MASTER FX", "TAPE",
                               // "THE REST" (at most 9 letters, the role in `where`); a pack's part carries its pack's
                               // card name
    char where[12];            // what it is to the sound, upper case: "ENGINE", "FX AND LFO", "EFFECT", "LFO", "STAGE",
                               // "EXTRA 6", "MASTER", "" for the tape and the rest
    unsigned char unit;        // 1: one of the unit's own parts (drawn grey), 0: a pack's part (drawn blue)
    unsigned char pack;        // the card slot of its pack (op1f_usage_of) when unit is 0, else 0xff
    unsigned short off;        // 0 while it runs, else an OP1F_LOST_* reason
    unsigned now;              // its average over the last period (four seconds)
    unsigned peak;             // its share of the heaviest moment (below): the rows' peaks add up to total_peak
    unsigned most;             // its own heaviest block since the start or the last op1f_usage_new_peaks
};

// The stack: what the sound's thread spends a block on, split into the parts the owner picks.
struct Op1fStack {
    unsigned live;             // the sound in play: 0 to 7 synth 1 to 8, 8 the drum
    unsigned total_now;        // the whole block's average over the last period; the rows' `now` add up to it
    unsigned total_peak;       // the heaviest moment's whole block; the rows' `peak` add up to it. Base 88: the moment is
                               // the sound in play's own, its MASTER FX and TAPE at their heaviest beside any sound
    unsigned peak_age;         // seconds since the heaviest moment
    unsigned line;             // the guard's line (900): past it eight times in 512 blocks, a part is switched off
    unsigned free;             // line less the heaviest moment replayed with what runs now (each running row's larger
                               // of its peak and its second heaviest block in the last period), at least 0: op1f_sound_free's
    unsigned count;            // rows in use, largest `peak` first
    Op1fStackRow row[OP1F_STACK_ROWS];
    unsigned peak_live;        // the sound of the heaviest moment, for PEAK's title and its engine row's name. Base 88:
                               // always `live` (up to base 87 the moment could be another sound's)
};

// A switch-off (or a refused ask) and the moment that caused it, kept until the next start.
struct Op1fMomentRow { char name[16]; unsigned char unit; unsigned char pack; unsigned short share; };
struct Op1fUsageEvent {
    unsigned seq;              // 1, 2, ... in the order they happened since the start
    unsigned seconds;          // the unit's seconds since the start when it happened
    unsigned short reason;     // OP1F_LOST_*
    unsigned char pack;        // the card slot of the pack that lost a part or an ask
    unsigned char kind;        // 1 stage, 2 effect, 3 engine, 4 drum engine, 5 LFO wave, 6 memory ask, 0 unknown
    char where[12];            // "SYNTH 2", "DRUM", "MASTER", "" when not known
    unsigned total;            // sound reasons: the moment's whole block (the mean of the blocks that ran over)
    unsigned from, to;         // sound reasons: the part before the moment, and in it
    unsigned asked, free;      // memory: bytes it asked for, bytes free then
    unsigned count;            // rows of the moment in use, largest first (sound: shares per mille; memory: the
    Op1fMomentRow row[OP1F_MOMENT_ROWS];   // holders, share in KB)
    unsigned char host;        // the card slot of the pack whose rack ran the part (an effect inside fx train's train),
                               // 0xff none
};

#ifndef OP1F_NAMED
#define OP1F_NAMED(x)
#endif
// The stack as last measured (the display thread fills it once a period, the page reads it).
extern "C" const Op1fStack* op1f_usage_stack() OP1F_NAMED("op1f_usage_stack");
// How many events since the start; op1f_usage_event(0) is the newest, up to OP1F_EVENTS - 1 back, 0 past them.
extern "C" unsigned op1f_usage_events() OP1F_NAMED("op1f_usage_events");
extern "C" const Op1fUsageEvent* op1f_usage_event(unsigned back) OP1F_NAMED("op1f_usage_event");

// For packs (base 77, mark op1f_sound_free_1): per mille of a block the unit has free under the guard's line at its
// heaviest moment replayed with what runs now (Op1fStack::free), the same figure PERFS shows as FREE. A pack that adds sound work (fx train's wagons) asks it before
// it adds, so that it refuses only what the unit cannot take.
extern "C" unsigned op1f_sound_free() OP1F_NAMED("op1f_sound_free");

// For packs (base 88, mark op1f_sound_effect_new_1): what the card's pack runs as the effect of `sound` (0 to 7 the synth's,
// 8 to 15 the drum's, 16 the master) is another one now, which the base cannot see for itself; what its moment held for
// the one before is forgotten.
extern "C" const unsigned op1f_sound_effect_new_1 OP1F_NAMED("op1f_sound_effect_new_1");
extern "C" void op1f_sound_effect_new(const Op1fCard* card, unsigned sound) OP1F_NAMED("op1f_sound_effect_new");

#endif
