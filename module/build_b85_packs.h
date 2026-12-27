// Base 85: the PACKS page (module/build_b85_packs.cpp), what its units share. Names between the base's own units, no
// pack's: the list of the pack files on the unit, the four presses the page hands on (the manual, a pin, a mark, the
// removal), and the firmware's file calls the page and the units behind it read with.
//
// The list: every *.pack of user/pk but base.pack, sorted by the name its header gives (a file whose header is not
// read: by its file's name), at most OP1F_PACKS_MOST. An index below is a place in that sorted list, from 0. The list is
// read again each time the page opens, a pack a frame, on the display thread; an index stays the same pack until then.
//
// The notes file of a pack (the contract of piece 83, section 3): user/pf/manuals/<name>.ofn, <name> the header's name.

#ifndef OP1F_BUILD_B85_PACKS_H
#define OP1F_BUILD_B85_PACKS_H

enum { OP1F_PACKS_MOST = 128, OP1F_PACKS_PATH = 64 };

// The packs listed so far (the count is whole once the folder is listed, the facts come a pack a frame), and -1 while
// the folder was never listed: a listing is then asked for, done at the page's next frame work. Any thread.
extern "C" int op1f_packs_count() OP1F_NAMED("op1f_packs_count");
// A pack's name as its header gives it (or its file's name less .pack), 0 past the list. Any thread.
extern "C" const char* op1f_packs_name(unsigned index) OP1F_NAMED("op1f_packs_name");
// 1 when the pack's notes file is there, in form, and holds a manual (chapters and ops); 0 otherwise or not read yet.
extern "C" int op1f_packs_has_manual(unsigned index) OP1F_NAMED("op1f_packs_has_manual");
// The notes file's path into `out` (user/pf/manuals/<name>.ofn): its length, or 0 when the name cannot make one or
// `room` is too small.
extern "C" int op1f_packs_notes_path(unsigned index, char* out, unsigned room) OP1F_NAMED("op1f_packs_notes_path");
// The chosen row of the page.
extern "C" unsigned op1f_packs_chosen() OP1F_NAMED("op1f_packs_chosen");

// The options unit's (module/build_r8_options.cpp): the page asked open from the settings' row ALL PACKS (the key
// thread's count; the page opens at its next frame work).
extern "C" void op1f_packs_ask_open(unsigned from_settings) OP1F_NAMED("op1f_packs_ask_open");

// The presses the page hands on, from its frame work on the display thread (never from the key thread): blue press,
// grey press, red press on the chosen pack, and T4. packs_open_manual is the manual reader's (build_b85_reader.cpp);
// packs_mark (a mark for removal put on or taken off) and packs_remove_marked (the marked files handed to the door,
// op1f_door_ask_remove of module/build_r4c_door.h) are build_b85_packs.cpp's; packs_pin is build_b85_state.cpp's.
extern "C" void packs_open_manual(unsigned index) OP1F_NAMED("packs_open_manual");
// packs_pin answers as op1f_manuals_pin.
extern "C" int packs_pin(unsigned index) OP1F_NAMED("packs_pin");
extern "C" void packs_mark(unsigned index) OP1F_NAMED("packs_mark");
extern "C" void packs_remove_marked() OP1F_NAMED("packs_remove_marked");

// PACKS asked open again as it was last opened (from the settings or not), the same pack chosen: the reader's ochre
// press. Whether PACKS is up. The display thread.
extern "C" void op1f_packs_back() OP1F_NAMED("op1f_packs_back");
extern "C" int op1f_packs_is_open() OP1F_NAMED("op1f_packs_is_open");
// 1 when the list is read whole, each pack known by its header's name; 0 while it is read again (or never was: a
// listing is then asked). The display thread.
extern "C" int op1f_packs_list_whole() OP1F_NAMED("op1f_packs_list_whole");

// The manual reader (module/build_b85_reader.cpp), for the shortcut, the pins and the state file. Display thread, from
// frame work.
//   op1f_reader_open   reads the notes file of the pack `name` (user/pf/manuals/<name>.ofn) and shows its manual at
//                      `place` px down its layout (held inside it), or its first screen for -1; over PACKS or any
//                      screen. A file that is refused opens nothing (op1f_reader_note says why for PACKS).
//   op1f_reader_is_open  1 while a manual is shown.
//   op1f_reader_name   the pack whose manual is shown, 0 when none.
//   op1f_reader_place  the place shown, px down the layout, -1 for the first screen (or when none is shown).
//   op1f_reader_close  closes the manual at the next frame; the screen under it comes back.
//   op1f_reader_note   the line PACKS shows for the pack `name` in place of its manual's (a manual that is being read,
//                      or did not open), 0 for none.
//   op1f_reader_frame  the reader's frame work, from op1f_packs_frame.
extern "C" void op1f_reader_open(const char* name, int place) OP1F_NAMED("op1f_reader_open");
extern "C" int op1f_reader_is_open() OP1F_NAMED("op1f_reader_is_open");
extern "C" const char* op1f_reader_name() OP1F_NAMED("op1f_reader_name");
extern "C" int op1f_reader_place() OP1F_NAMED("op1f_reader_place");
extern "C" void op1f_reader_close() OP1F_NAMED("op1f_reader_close");
extern "C" const char* op1f_reader_note(const char* name) OP1F_NAMED("op1f_reader_note");
extern "C" void op1f_reader_frame(unsigned short* fb) OP1F_NAMED("op1f_reader_frame");
//   op1f_reader_keep   the place kept for the manual of `name` (the state file's, at the start).
//   op1f_reader_kept   the place kept for it, -1 (its first screen) when none.
extern "C" void op1f_reader_keep(const char* name, int place) OP1F_NAMED("op1f_reader_keep");
extern "C" int op1f_reader_kept(const char* name) OP1F_NAMED("op1f_reader_kept");

// PACKS closed (the shortcut), at its next frame work; whether a pack of the name is listed: 1 yes, 0 no, -1 the folder
// was never listed (a listing is asked). The display thread.
extern "C" void op1f_packs_close() OP1F_NAMED("op1f_packs_close");
extern "C" int op1f_packs_has(const char* name) OP1F_NAMED("op1f_packs_has");

// The shortcut, the pins and the state file (module/build_b85_state.cpp).
//   op1f_manuals_key        from the cards unit's key path (module/build_r6d_cards.cpp), before the top page and the
//                           packs: a key's down or up or a knob's turn (OP1F_DOWN, OP1F_DOWN_SHIFT, OP1F_UP, OP1F_TURN),
//                           the base's frame clock (op1f_ms) and whether the base's top page is asked for or up. Not 0:
//                           the event is the shortcut's (COM under help) and reaches nothing else. The key thread.
//   op1f_manuals_frame      its frame work, from op1f_packs_frame, before the reader's.
//   op1f_manuals_setting    the setting MANUAL KEY (OP1F_MANUALS_ values); _set changes it (the options unit's frame work).
//   op1f_manuals_pinned     1 when the manual of `name` is pinned; op1f_manuals_pins the count.
//   op1f_manuals_pin        pins or unpins the manual of `name` (its place): 1 pinned now, 0 not any more, -1 refused
//                           (sixteen pins of packs that are there), OP1F_MANUALS_LIST_READING a seventeenth asked
//                           while the list is read again (nothing changed: a pin is judged gone from a whole list only).
//   op1f_manuals_pin_step   the grey turn: the pin `by` on from the manual `from` (the first pin from one not pinned),
//                           passing over pins gone; its name, place, rank from 1 and the count there; 0 when none.
enum { OP1F_MANUALS_PINS = 16, OP1F_MANUALS_LIST_READING = -2, OP1F_MANUALS_SHIFT_TWICE = 0, OP1F_MANUALS_HELP_COM = 1, OP1F_MANUALS_OFF = 2 };
extern "C" int op1f_manuals_key(unsigned what, unsigned key, unsigned ms, unsigned top_up) OP1F_NAMED("op1f_manuals_key");
extern "C" void op1f_manuals_frame() OP1F_NAMED("op1f_manuals_frame");
extern "C" unsigned op1f_manuals_setting() OP1F_NAMED("op1f_manuals_setting");
extern "C" void op1f_manuals_setting_set(unsigned value) OP1F_NAMED("op1f_manuals_setting_set");
extern "C" int op1f_manuals_pinned(const char* name) OP1F_NAMED("op1f_manuals_pinned");
extern "C" unsigned op1f_manuals_pins() OP1F_NAMED("op1f_manuals_pins");
extern "C" int op1f_manuals_pin(const char* name, int place) OP1F_NAMED("op1f_manuals_pin");
extern "C" const char* op1f_manuals_pin_step(const char* from, int by, int* place, unsigned* rank, unsigned* there) OP1F_NAMED("op1f_manuals_pin_step");
//   op1f_manuals_screen_keys  a count of the screen keys pressed (tempo, synth, drum, tape, mixer, the sequencer, COM,
//                           with or without shift) that the shortcut did not take, from the key path: a reading under way
//                           when one is pressed is dropped (the page would have closed). Any thread.
extern "C" unsigned op1f_manuals_screen_keys() OP1F_NAMED("op1f_manuals_screen_keys");

#ifndef OP1F_HOST
// The firmware's file calls, the same the door uses (module/build_r4c_door.cpp says how each was read). Display thread.
typedef int (*Op1fB85FileOpenFn)(const char* path, const char* mode);                  // a descriptor, negative on a failure
typedef int (*Op1fB85FileReadFn)(void* buffer, int size, int count, int descriptor);   // the count read
typedef int (*Op1fB85FileCloseFn)(int descriptor);
typedef int (*Op1fB85FileSeekFn)(int descriptor, unsigned low, unsigned high, int from);   // the new place's low word
typedef int (*Op1fB85FileSizeFn)(const char* path);                                    // -1 when there is no file
typedef void* (*Op1fB85DirOpenFn)(const char* path);                                   // 0 when it cannot be opened
typedef void* (*Op1fB85DirNextFn)(void* handle);                                       // an entry, its name at +11; 0 at the end
typedef int (*Op1fB85DirCloseFn)(void* handle);
#define B85_FILE_OPEN ((Op1fB85FileOpenFn)0x8fc8a9d8u)
#define B85_FILE_READ ((Op1fB85FileReadFn)0x8fc8a9a8u)
#define B85_FILE_CLOSE ((Op1fB85FileCloseFn)0x8fc8a994u)
#define B85_FILE_SEEK ((Op1fB85FileSeekFn)0x8c0a3630u)
#define B85_READ_MODE ((const char*)0x848daec0u)          // the text "rb", which the open compares its mode with
#define B85_FILE_SIZE ((Op1fB85FileSizeFn)0x8c051f9cu)
#define B85_DIR_OPEN ((Op1fB85DirOpenFn)0x8c051e28u)
#define B85_DIR_NEXT ((Op1fB85DirNextFn)0x8c0a4bd0u)
#define B85_DIR_CLOSE ((Op1fB85DirCloseFn)0x8c0a57d4u)
#define B85_DIR_NAME_AT 11
#define B85_DISK_OPEN (*(volatile unsigned*)0x84d25bccu)   // not 0 while the disk mode is open: no file work then
// The door's word (module/build_r4c_door.cpp): not 0 from a file's begin through a commit, its question (its own top
// page) and its apply. PACKS, the reader and the shortcut open no page meanwhile, so that none comes up over the door's.
extern "C" volatile unsigned op1f_door_installing OP1F_NAMED("op1f_door_installing");
// The firmware's power popup byte, 1 while the unit's own switch-off notice is up: the door's POWER_POPUP_SHOWN
// (module/build_r4c_door.cpp, also the cards unit's and the cost unit's; the door's header holds no addresses). The
// manuals' state is written once when it comes up with a place not yet written.
#define B85_POWER_POPUP (*(volatile unsigned char*)0x84c9b3e4u)
#endif

#endif
