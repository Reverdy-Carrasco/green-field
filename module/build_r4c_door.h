// Base 85: what the door (module/build_r4c_door.cpp) offers the base's own units. Names between the base's units, no
// pack's. The door does not include this file (its host tests compile it alone): the numbers below are its enum's
// ASK_ and OWN_ values, held equal by its tests.
//
// A removal asked on the unit itself (piece 83). The PACKS page hands the door the pack files the owner marked, and the
// door asks exactly as after the install page's `remove` for each and `commit`: its own page (`change the packs?`,
// `t1 apply and restart`, `t2 cancel`, closes in 60 s); after T1 its apply, with its note and its finishing after a cut,
// and the restart; after T2 or the 60 s nothing on the disk has changed.

#ifndef OP1F_BUILD_R4C_DOOR_H
#define OP1F_BUILD_R4C_DOOR_H

// op1f_door_ask_remove's answers.
enum {
    OP1F_DOOR_ASK_TAKEN = 0,        // the door took the request: its page comes up at the next frame
    OP1F_DOOR_ASK_BUSY = 1,         // the door is busy: a transfer, files waiting, removals a page noted, an asking or an
                                    // apply, a page that talked to it within 10 s, or the start's first seconds
    OP1F_DOOR_ASK_DISK = 2,         // the disk mode is open
    OP1F_DOOR_ASK_BASE = 3,         // a name is base.pack, which is never removed
    OP1F_DOOR_ASK_NO_FILE = 4,      // no file of a name in user/pk
    OP1F_DOOR_ASK_TOO_MANY = 5,     // more names than the door notes (128)
    OP1F_DOOR_ASK_NAME = 6,         // a name the loader would not take as a pack file's
    OP1F_DOOR_ASK_TAPE = 7,         // the tape moves
    OP1F_DOOR_ASK_POWER = 8,        // the unit is being switched off
    OP1F_DOOR_ASK_SWITCH = 9,       // the unit must be switched off and on first (as the install page says it)
    OP1F_DOOR_ASK_REFUSED = 10,     // another of the apply's checks refused it (the log's line 37 says which)
    OP1F_DOOR_ASK_NOTHING = 11      // no name given
};

// op1f_door_remove_asked's answers: where the last request of the unit's own stands.
enum {
    OP1F_DOOR_REMOVE_NONE = 0,      // none since the start (or a page's apply came after it)
    OP1F_DOOR_REMOVE_ASKING = 1,    // the door's page asks
    OP1F_DOOR_REMOVE_APPLYING = 2,  // T1 was pressed: the apply runs
    OP1F_DOOR_REMOVE_DECLINED = 3,  // T2, the 60 s, an abort by a page, or the apply stopped before any change: nothing
                                    // changed, the marks may come back
    OP1F_DOOR_REMOVE_APPLIED = 4,   // the change is made: the restart is asked
    OP1F_DOOR_REMOVE_UNFINISHED = 5 // a removal failed: the door's page says to switch the unit off and on
};

// `names`: `count` names of pack files of user/pk, as the install page's `remove` takes them ("lfo.pack"), at most 39
// characters each. From the display thread's frame work only (never the key thread). Answers an OP1F_DOOR_ASK_ value.
extern "C" int op1f_door_ask_remove(const char* const* names, unsigned count) OP1F_NAMED("op1f_door_ask_remove");
// An OP1F_DOOR_REMOVE_ value. The display thread.
extern "C" int op1f_door_remove_asked() OP1F_NAMED("op1f_door_remove_asked");

#endif
