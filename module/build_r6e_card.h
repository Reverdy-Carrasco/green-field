// Made for OS 1.7.3 from this source's OS 1.7.0 form; every address the code uses is 1.7.3's; an address in a comment that the code does not use may still be 1.7.0's.
// Step R6e, the release's words for base 30 (2026-11-21): base 30's header as it was built, which stays as it was for base
// 30's reviewed build, with the words on where the unit's lists show a pack's engine and a pack's effect mended. The
// unit sorts its engine list and its lists of effects by name, so a pack's engine or effect stands among the unit's own
// where its name falls (fold after fm, crush before cwo), not at the end; and the base's list of effects
// (op1f_rack_list) is said in its own order, the order of the effects' numbers. Every declaration stands here at the
// same place with the same meaning and nothing is added: the guard is base 30's, so a unit that names both headers gets
// one of them. What base 30's header said follows and holds, but where these words say otherwise.
//
// Step R6d: what a pack shows the base, and what the base offers a pack, at level 10, for base.pack 30: the value as
// heard. A sibling of module/build_r6_card.h, which stays as it was for base 29: every declaration of it stands here at
// the same place with the same meaning, and level 10 adds behind it one helper, op1f_param_heard, and the mark
// op1f_level_10; no kind of ask and no field of the card.
//
// Level 10: the value as heard. op1f_param_get answers a value of a pack's effect or engine as it is set: the knob's
// place. While one of the unit's LFOs moves that knob (or another pack's offset on the unit's knob words), the sound
// plays another value, block by block. op1f_param_heard answers that one: the value the audio last used, in the pack's
// own numbers, kept by the base where it maps the block's knob words into the pack's values (an engine's render of a
// voice, an effect's call at a place of the unit's). Where the place has not played in the last few blocks it answers
// the value as set, as op1f_param_get does. A page that shows its values draws these, so that the owner sees an LFO
// move them, and turns them with op1f_param_set as before. The firmware's own pages are not touched: the base keeps
// its own copy and takes nothing the firmware's own pages read.
//
// The mark. A pack that calls op1f_param_heard asks for level 10 the way a pack asks for every earlier level, through
// its card: its recipe says level 10 (a card of level 10 is a card of level 9's 64 bytes), and its card's source, which
// tools/pack_build.py writes from the recipe, names op1f_level_10, so nothing is written by hand. Under a base below
// level 10 the loader leaves such a pack out, as it does for any mark it lacks. A base of level 10 offers op1f_level_1
// to op1f_level_9 too, and op1f_bare_1.
//
// And from base 30 on, for level 9's engines: the base writes an engine's sounds only where the unit has room for all
// of them and 20 more of the owner's own (the unit takes 500 user sounds, synth and drum together; 100 on a unit set to
// the classic content): else none, with a line, and again at the next start.
//
// What base 29's header said follows and holds.
//
// Step R6: what a pack shows the base, and what the base offers a pack, at level 9, for base.pack 29: synth engines. A
// sibling of module/build_r5_card.h, which stays as it was for base 28: every declaration of it stands here at the same
// place with the same meaning, and level 9 adds behind it. Level 9 adds one kind of ask, OP1F_ASK_ENGINE, and the mark
// op1f_level_9; no helper and no field of the card: the helpers of level 8, op1f_param_get, op1f_param_set and
// op1f_riding, answer for an ask of this kind too, `place` then being a synth sound's slot (0 to 7).
//
// Level 9: synth engines. A pack adds an engine to the unit's list of engines (shift and T1 on a synth sound) with
// one ask of kind OP1F_ASK_ENGINE. The owner meets it where he meets every engine:
//   - the engine list shows its name among the unit's own engines, in the order of their names (a row with no sound
//     of its own is passed over by a walk from sound to sound: shift and T1 shows it); picking it puts it on the
//     sound, as any engine;
//   - the sound list shows a folder of the engine's own sounds, written the first time the pack runs (each sound of
//     the ask's list, once for each version of the pack; a file is never written over, and a folder of the owner's of
//     the same name is never touched). The folder shows after the next start;
//   - T1 shows the engine's page: level 5's page that stands in (op1f_page_stand_in, this ask's number), or the base's
//     blank page with the engine's name until the pack gives one;
//   - the four knobs turn values 1 to 4, and with shift values 5 to 8; the unit's LFOs (and any pack's offsets on the
//     unit's knob words) move them, and the LFO pages name them;
//   - saving the sound keeps it. A sound saved with a pack's engine is a sound of the unit's own engine `dsynth`, its
//     eight knobs inside dsynth's own ranges, with the engine's name added at the top: the unit without the pack plays
//     it as dsynth, with its knobs where the engine left them; with open-field and without the pack it is silent.
//     Nothing is ever reset.
//
// The unit keeps the voices: which voice plays which note, stealing, the play modes, glide, the envelope, velocity,
// pan and the mix are the unit's own, before and after the engine. An engine fills one voice's block of sound from
// its values and its pitch; the unit then applies its envelope, the velocity, the pan and the mix as for any engine.
//
// The threads. `render` is called on the audio thread, once a block for each voice that sounds, one voice after the
// other (never two at once): it may not wait, allocate, log or call the base, uses at most OP1F_STAGE_STACK_MOST bytes
// of stack with what it calls, and comes back within what the table declares. A note's start and its release reach no
// function of the pack: the next block of that voice says them in `events`. `reset` is called on the display thread,
// as a frame function is. What `render` shares with the pack's frame function is single words.
//
// The mark. A pack with an ask of this kind needs op1f_level_9, the mark of a base of level 9 (its card's source
// names it, so nothing is written by hand). A base of level 9 offers op1f_level_1 to op1f_level_8 too, and op1f_bare_1.
// The name sorts before op1f_param_get, so a pack that names both is still left out under a base below level 9, as the
// loader does for any mark it lacks. What base 28's header said follows and holds.
//
// Step R5: what a pack shows the base, and what the base offers a pack, at level 8, for base.pack 28: effects. A
// sibling of base 27's header for pack authors, which stays as it was for base 27: every declaration of it stands here at the
// same place with the same meaning, and level 8 adds behind it. A pack adds an effect to the unit's own lists of
// effects (a sound's, shift and T3, and the master's, on the mixer) with one ask of a new kind, OP1F_ASK_EFFECT: the
// owner picks it there as any effect, switches it on and off with the unit's own key, turns its four values with the
// four knobs, aims an LFO at them, and saves it with the sound. Each effect stands on one of eight of the unit's own
// effects, which the unit keeps in the sound's file with its four knobs inside that effect's own ranges and switched
// off: on a unit without the pack, and on the original firmware, such a sound plays with no effect. The base keeps one
// list of every effect the packs registered, and any pack may run one of them inside its own sound work (a chain of
// effects, a lane of a mixer). Level 7 gains the master as a place for values (OP1F_KEEP_MASTER). What base 27's header
// said follows and holds.
//
// Step R4c: what a pack shows the base, and what the base offers a pack, at levels 6 and 7, for base.pack 27. A sibling
// of module/build_r4b_card.h, which stays as it was for base 26: every declaration of it stands here at the same place
// with the same meaning; no word, kind or mark is added, and op1f_level_7 is the newest mark. What changes is what a
// pack meets, for every pack alike, and the words that say it. While the unit's own notice lies over a page that
// stands in for a screen of the firmware, a pack paints as usual; the base then darkens the whole frame and draws the
// unit's notice over it, as the unit does over its own sequencers. A page that stays with its mode is set aside, not
// closed, while another page takes the lent screen in another mode, and waits for its mode again when that page goes.
// And op1f_value_set answers OP1F_NOT_NOW for the tape while a tape the unit loaded has not been told yet. What base
// 26's header said follows and holds, but where these words say otherwise.
//
// Step R4b: what a pack shows the base, and what the base offers a pack, at levels 6 and 7, for base.pack 26, the first
// base that serves level 7. A sibling of base 24's header for pack authors, which stays as it was for base 24: every word of it
// stands here at the same place with the same meaning, and three things are added, for every pack alike. A flag of
// op1f_page_show, OP1F_PAGE_STAYS, by which a pack's page stays with its mode while the unit visits another mode and
// shows again at once when the unit comes back. A page that stands in for a screen of the firmware gives way while
// the unit's own notice lies over it: the notice shows alone, and no pack is handed a canvas meanwhile. Neither needs
// a mark: a base before 26 refuses the flag, and a pack paints only with a canvas. And, for level 7, what `changed`
// tells of a tape the unit has just made, new or copied (OP1F_KEPT_MADE). What base 24's header said follows and
// holds.
//
// Step R4: what a pack shows the base, and what the base offers a pack, at levels 6 and 7. A sibling of
// module/build_r3_card.h, which stays as it was for the packs built against level 5: every word of levels 1 to 5
// stands here at the same place with the same meaning, and levels 6 and 7 add behind it. It holds, too, what base
// 21's header (base 21's header for pack authors) says of a base that holds nothing made for one pack: no folder name is the
// base's, no page made for one pack is opened over a pack's page, no pack is asked first for a picture by its name;
// and its two additions, the mark op1f_bare_1 and the count op1f_svg_served.
//
// The words. The loader is our piece inside the firmware file: at the start it reads the pack files, places them
// and joins them by their names. The base is the shared pack, the file base.pack. A pack that wants something of
// the base carries a card: a small table in its own body that says what it wants. The pack file's header names the
// card's place in its last word; tools/pack_build.py writes the card's source from the pack's recipe (`card`) and
// the header's word (`build3`). The loader hands the base the cards of the packs that run, in the order of their
// files' names, and the base serves each pack through its card and knows none of them by name.
//
// Level 1: a call once a frame, pictures the pack carries for screens of the firmware, a picture of the pack's own,
// and six helpers, so that a pack with a card names no address of the firmware. A picture such a pack carries is a
// picture as it is, or instructions of either kind by which the unit makes it from its own pictures, up to eight of
// them in a set.
//
// Level 2: a page of the pack's own, with keys and knobs. Only one page is on the screen at a time, so the base
// lends the one it has: a pack makes a document from a picture of its own (op1f_picture), finds its parts by their
// names (op1f_node), opens and closes its page through the base (op1f_page_open, op1f_page_close) and dresses it
// from its frame function. A pack never names a screen's number. And every key and knob event is offered to the
// packs before the firmware's own code for the mode: first to the pack whose page is shown, then to every card that
// has an input function, in the order of the files' names, until one takes it. A taken event does not reach the
// firmware; one that nobody takes goes on as it always did. A pack picks its own keys, anywhere: a combination in a
// mode, or a key on another screen. Nobody keeps a list of them: where two packs pick the same keys, the pack of the
// earlier file gets them. The base offers a key to the packs before the mode's own code, where our own features
// stand, so a pack that takes a key one of them uses has it first. And while a pack's page is shown, every key and
// knob it does not take still goes to the mode's own code, which acts on the screen the page hides: in the mixer
// the other knobs move levels and pans nobody sees, over the effect train they move effects one hears. A pack that
// wants its page to own the knobs takes all four while its page is shown.
//
// Level 3: folders of the pack's own on the unit's disk, files read and written there through the base, each folder
// shown to the computer in the disk mode if the pack asks, and text on the pack's page.
//
//   Folders: none, one or several. Most packs need none: a pack whose card says no folder gets none, and nothing of
//   the disk is touched for it. A pack that keeps something (its settings, files the computer brings) lists its
//   folders in its card, up to eight. Each has
//     a name     what the computer shows in the disk mode, beside synth, drum, tapes, mixdown, packs and logs;
//     a place    where the folder lies on the unit's disk: user/pf/ and the place, a folder of its own;
//     shown      whether the computer sees it. A folder that is not shown is a pack's private folder (its settings).
//   tools/pack_build.py writes the list from the recipe and fills what the recipe leaves out: a folder's name is the
//   pack's own when the pack has one folder and does not name it; its place is its name; it is shown unless the
//   recipe says not. A pack names a folder to the helpers by its number in that list, from 0.
//   The base makes each folder at its first frame (user/pf/ and the place, with the slash behind: the folder maker
//   makes the part before each slash), and says one line a folder. A name or a place is one to fifteen characters
//   of A-Z, a-z, 0-9, space, '_', '-' and '.', not beginning with a space, a dot or a dash and not ending with a
//   space or a dot; the tool refuses any other and the base does not use it. Where two folders want one thing, the
//   earlier keeps it, in the order of the packs' file names and then of each pack's list, capitals counted as small
//   letters (the computer's disk cannot keep two names that differ only in capitals):
//     a name the firmware's (synth, drum, tapes, mixdown), the loader's (packs), the base's (logs, since base 34) or an earlier
//       folder's: the folder is not shown, and its line says so; the pack still has it on the disk;
//     a place an earlier folder has: the folder is not the pack's, its line says so, and the helpers answer
//       OP1F_NO_FOLDER for it.
//   In the disk mode the computer sees a shown folder's files, every name the disk holds there but those beginning
//   with a dot and the folders inside it, which are not shown; it may read them, bring new ones and delete them
//   (a delete takes the file off the disk). The firmware builds what the computer sees once, when the disk mode
//   starts: a file a pack writes while the disk mode is open is seen at the next disk mode.
//
//   Files: op1f_list, op1f_read and op1f_write work on the files of a pack's own folder, by their names. A pack's
//   file is bytes: the base reads and writes them as they are. A write goes to a file of the base's in tmp/ first
//   and is then renamed over the pack's file, as the firmware writes its own files, so a file is the old one or the
//   new one, never half of each; and it is held by the file's size afterwards, since the firmware does not say when
//   a rename fails. Every write that fails, and the first ones that land, are said on the log by the pack's name.
//   While the disk mode is open (the frame's `disk`), the computer owns the folders: a write is refused with
//   OP1F_NOT_NOW, and a read sees what the disk holds. A pack that keeps its settings in memory reads its file again
//   when `disk` goes back to 0, since the computer may have brought a new one.
//
//   Text: op1f_text writes a text into a part of a document op1f_picture made, in the firmware's own letters, as the
//   firmware's lists show theirs. The part is a placeholder in the pack's picture: a group (<g id="...">) holding a
//   path with a stroke, whose top-left is where the text begins and whose stroke colour the letters take. The
//   letters are small letters only, the firmware's font having no capitals of its own: a capital is shown as its
//   small letter, and a character the font has not as a question mark.
//
// Level 4: what a page needs. Pages that stack: a page shown over another in the same mode lies over it, and the one
// under it shows again when it closes; a page of the base's own, black, for a pack that paints its page itself; text
// set left, centred or to the right, its width measured, and the text moved as a part; painting on the frame's
// picture with boxes, lines, blocks of pixels and text in the base's own small font; a file of a pack's folder
// removed; and, for an input function, the thread an event came on, and a key watched: a pack may see a key's down
// and up and still let the key go on to the others and to the firmware.
//
//   Painting. Each frame the screen is drawn whole, and then the base calls the packs' frame functions: the frame's
//   `canvas` is that frame's picture, already drawn. What a pack paints on it lies over everything for
//   that frame and is gone at the next, so a pack paints again at every frame. Only from the pack's own frame
//   function, with the `canvas` it was handed in that call: any other call paints nothing and is counted, and the
//   base says the count on the log by the pack's name. A pack that paints its whole page opens the base's blank page
//   (op1f_page_show with no document) and paints on it: the screen behind is black, every frame. While the unit's own
//   notice lies over a page that stands in for a screen of the firmware (level 5, OP1F_SHOWN_COVERED), a pack paints
//   as usual: from base 27 on the base then darkens the frame, what the pack painted included, and draws the unit's
//   notice over it, after every frame function. (Base 26 handed no canvas in such a frame.)
//
//   The asks. A card of level 4 may carry a list of things it asks of the base. Level 4 defines no kind of ask yet:
//   a later level adds kinds (a sequencer, an effect, an engine, a point of the audio path, a sound's file) with their
//   helpers, and never a field of the card. A base that does not know a kind uses the card and leaves that ask aside,
//   with one line.
//
// Level 5: sequencers, and notes heard. The card's list of asks gets its first two kinds; the card itself, and what a
// frame function and an input function are handed, stay as level 4 has them.
//
//   A sequencer. A pack adds a sequencer of its own to the unit's list: its ask hands over a name and up to five
//   functions, and the pack changes no place of the firmware. The base puts the name at the end of the list of
//   sequencers, for the synth and the drum or for the synth alone. While the owner has chosen it for an instrument
//   and switched it on, the base calls the pack at every pulse of the clock and for every key of the keyboard and
//   every MIDI note that goes down (and for the up of each one the pack took: a key it lets the instrument play is
//   ended by the instrument, and the pack is not told), plays the notes the pack asks for, ends the ones it left
//   sounding when the sequencer stops, and shows a page of the pack's in place of the sequencer's screen. The unit
//   keeps the owner's choice by the sequencer's name, and the base keeps it across a start without the pack. Several
//   packs may each add sequencers, sixteen in all; one is chosen for the synth and one for the drum at a time, as
//   with the firmware's own seven. Where two packs ask for one name, the earlier keeps it, in the order of the files'
//   names; the later pack still runs, without that sequencer.
//
//   The unit's own notice. When the owner switches the sequencer off while its screen is up, the unit shows its own
//   notice ("sequencer off") for a moment. From base 27 on, while that notice is up over a page that stands in for the
//   sequencer's screen, the page stays and the pack paints as usual; after every frame function the base darkens the
//   whole frame and draws the unit's own notice over it, as the unit does over its own sequencers: the page shows
//   dark under the notice. The ask's `shown` says OP1F_SHOWN_COVERED meanwhile, and the frame's `page` still names
//   the pack. A pack has nothing to do for it. (Under bases 20 to 25 the page lay over the notice and hid it; base 26
//   put a page of its own in the page's place and handed no pack a canvas, so the notice showed on black.)
//
//   Notes heard. Any pack may ask to be told every note the instrument is asked to begin and to end, whoever asks:
//   the keyboard, MIDI, a sequencer of the firmware's or of a pack's. It listens only: a pack that wants to change
//   what is played is a sequencer. What it hears are the asks, not the sound. The instrument also ends notes by
//   itself (when the unit changes instrument or a sound is loaded, when a seventh note takes a voice), and no call
//   comes for those; an end may come twice, or for a note that never began; and a begin comes also where the
//   instrument then plays nothing (a note already sounding, a sound being loaded). A pack that keeps a list of
//   sounding notes takes it as an upper bound, and clears it when the frame's `mode` changes.
//
// Level 6: a place in the sound's path, working memory, and pictures that take the place of the unit's own. Three
// kinds of ask more; the card, and what a frame function and an input function are handed, stay as level 4 has them.
//
//   A sound stage. A pack's function is handed the sound, once a block of 64 frames, at one of three points: an
//   instrument after its effect (the synth's and the drum's sound, each with a call of its own that says which), the
//   unit's sum before the master effect, and the unit's sum after it. The function may change the sound in place.
//   At a point any number of packs: first the stages that change the sound, in the order of the files' names and then
//   of each card's asks, then those that only listen, in the same order. A stage that only listens hears what the
//   others made, and is handed a copy of it, so that nothing it does to the copy is heard. Each stage says what one
//   call costs it at most, in the processor's cycles, and the base holds it to that: a stage whose calls go well over
//   is switched off until the next start, and the sound then goes past it untouched.
//
//   Working memory. A pack asks for a block of memory, up to 32 MiB from base 41 (16 MiB before). The base takes it
//   at its first frame, from the unit's spare memory first and then from its heap, clears it to 0 over the frames that
//   follow, and only then hands it over; it is never given back while the unit runs. Where it cannot be had, the base says so on the log by the pack's name, and the pack runs without it.
//   A stage may wait for a memory of its own card: it is not called before that memory is handed over, and never
//   when it was refused.
//
//   Pictures that take a place. A card of level 6 or later takes the place of a picture of the unit only for the names
//   its ask of that kind lists: any other picture it carries is its own alone, whatever its name, and a screen of the
//   unit that asks for that name gets the unit's own. A card of levels 1 to 5 is asked as level 1 says, as before.
//
// Level 7: values a pack keeps in the unit's own files, with a sound (in its preset) and with a tape, each as a member
// of its own at the top of the file, under a name the pack's ask lists, read and set as JSON text (OP1F_ASK_KEEPS
// below). Base 26, the first base of level 7, adds two things that any pack may use and that need no mark: the flag
// OP1F_PAGE_STAYS of op1f_page_show, by which a page stays with its mode (below), and the page standing in for the
// sequencer's screen that gives way to the unit's own notice (level 5, "The unit's own notice": from base 27 on the
// base darkens the page and draws the notice over it).
//
// Level 8: effects. One kind of ask more; the card, and what a frame function and an input function are handed, stay
// as level 4 has them.
//
//   An effect in the unit's lists. A pack's effect shows in the unit's own list of effects, among the unit's own
//   effects in the order of their names, for every sound of the synth and the drum (shift and T3) and for the master
//   (the mixer's list), and the owner picks it there as he picks any effect. It then plays where the unit plays its
//   own: on the sound that plays, or on the unit's sum; the unit's own key switches it on and off, and T3 shows its
//   page (level 5's page that stands in, or the base's blank page with its name). Each effect stands on one of eight
//   effects of the unit's (`rides`): the unit keeps that effect's name in the sound's file, with its four knobs inside
//   that effect's ranges, switched off, and the base keeps which pack's effect plays and whether it is on, beside the
//   sound in its preset and for the slot in its own store. So a sound saved with a pack's effect plays dry on a unit
//   without the pack and on the original firmware, and plays the pack's effect again when the pack is back. The four
//   knobs, the unit's LFOs and its random key move the effect's values as they move the unit's own effect's knobs, by
//   that effect's knob travel and steps; the base maps each knob onto the value's range in the pack's numbers, and the
//   LFO pages name the values by the pack's names. One effect may play at several places; only one sound plays at a
//   time, so at most two instances run at once: the sound's and the master's, each with working memory of its own if
//   the effect asks for it.
//
//   The list, and an effect run inside another pack. The base keeps one list of every effect the packs registered.
//   Any pack may read it (op1f_rack_list), ask which one rides a sound or the master (op1f_rack_at), make an effect
//   ready at a place of its own (op1f_rack_ready) and run it
//   there from its own sound work (op1f_rack_run): a chain of effects offers a pack's effects beside the unit's own on
//   each of its links, a mixer's lane beside its other choices. The effect cannot tell a run inside from a place of
//   the unit's but by its block's `place`.
//
//   Values for the master. Level 7's values may be kept with the master's effect too (OP1F_KEEP_MASTER), in the
//   base's store: a setting an effect keeps beyond its four values (a mode, a pattern) for the master.
//
// A pack that uses level 3 needs the name op1f_level_3, the mark of a base that offers it, a pack that uses level 4
// the name op1f_level_4, a pack that uses level 5 the name op1f_level_5, a pack that uses level 6 the name
// op1f_level_6, a pack that uses level 7 the name op1f_level_7, and a pack that uses level 8 the name op1f_level_8;
// the card's source names it, so nothing is written by hand. A base of level 6 offers op1f_level_1 to op1f_level_5
// too, a base of level 7 op1f_level_1 to op1f_level_6, and a base of level 8 op1f_level_1 to op1f_level_7: a pack
// built for an earlier level runs on it as it is. Where no pack offers the mark the loader leaves the pack out and
// says so.
//
// A base that holds nothing made for one pack offers one mark more, op1f_bare_1: it knows no pack by its name, asks
// no pack's name, keeps no folder name for a pack and opens no page made for one pack over a pack's (its own top
// page, which no pack opens, is the base's and the same for every pack: see the frame's `page`). A pack that does by
// itself what an older base did for it by name (its own page, its own folders) needs op1f_bare_1, so that it is
// left out under such a base and the work is never done twice. The name sorts before op1f_level_1. A base of level 6
// or 7 or 8 offers it too.
//
// A card only grows. A later level adds fields behind the last one and raises `bytes`; a base reads the part it
// knows and takes a field the card is too short for as 0. What a frame function is handed grows the same way.
//
// The threads. A frame function runs on the display thread. An input function runs on the thread that handles keys,
// never on the display thread; for the keys of the keyboard (the ones that play notes) the firmware may hand a key
// in at once on the thread that brought it, which can be the audio thread. So an input function does what the audio
// thread may do: it writes no line on the log, it waits for nothing, it calls nothing of the firmware's, and it comes
// back quickly. It counts, and the frame function says it. The two share single words, never a structure: either can
// find the other half way through its work. Level 3's files and text are the frame function's alone: the base
// answers OP1F_NOT_NOW (op1f_text: 0) to a call it gets while it is not calling that pack's frame function, and to
// a call from any other thread while it is (it knows the display thread by its stack), so that nothing of the disk
// and no text is touched from the thread that handles keys or from the audio thread. A file is
// read or written while the frame function waits: the picture stands still for as long as it takes, some
// milliseconds for a small file. Read a file once and keep what it says; write it when something changed, not at
// every frame. Level 4's text and painting are the frame function's too (the display thread), and so is
// op1f_remove; op1f_page_show is taken from the frame function and from the input function, as op1f_page_open is.
// From level 4 an input function is told the thread (the input's `thread`): every turn and every key outside 13 to
// 53 come on the firmware's key thread, where a handler may do what the mode's own code does there; the keys 13 to
// 53 (the keys that play notes, and shift among them) may come on the audio thread, and for them the rules above
// stand.
//
// Level 5's calls come on other threads still. A sequencer's `tick` and `octave` come on the firmware's sequencer
// thread; its `key` on the thread that brings the key (the key thread, the audio thread, a MIDI handler's); its `run`
// on the key thread, a MIDI handler's or the thread of the start; a `note` of the notes heard on whatever thread asks
// for the note. For all of these the rules of an input function stand: no line on the log, no wait, nothing of the
// firmware's, quickly back; they count, and the frame function says it. One of them may come while another, or the
// frame function, stands interrupted: what they share is single words, or anything inside a section of op1f_mask.
// `shown` and `playing` come on the display thread, outside the pack's frame function: they keep what they are told
// in single words and do nothing else (no painting, no text, no file, no page: those are the frame function's).
//
// Level 6's `process` comes on the audio thread, once a block, while the unit's sound waits for it. For it the rules of
// an input function stand, and more: it allocates nothing, it calls nothing of the base's but op1f_memory, op1f_stage,
// op1f_mask and op1f_unmask, and it comes back within what it said it costs. It runs on the audio thread's own stack,
// below the unit's own frames: it uses at most OP1F_STAGE_STACK_MOST bytes of it, its own frame and those of what it
// calls together, so no large array is a local of it: a delay line, a table or a buffer of the pack's own lies in its
// working memory (OP1F_ASK_MEMORY) or in its data. It shares with the frame function single
// words, or what it reads and writes inside a section of op1f_mask of a few microseconds. Level 7's `changed` comes on
// the display thread, outside the pack's frame function, as `shown` does: it notes what it is told and does nothing
// else, and the frame function then reads and sets the values.
//
// Level 8's `process` (an effect's) comes on the audio thread, once a block, where the unit runs its own effect; the
// rules of a stage's `process` stand for it whole, with op1f_rack_run beside the four helpers it may call, and with its
// own limit of cycles (OP1F_EFFECT_CYCLES_MOST). Its `reset` comes on the display thread, outside the pack's frame
// function, as `shown` does: it clears the pack's working memory for a place and does nothing else. op1f_rack_run comes
// from a pack's own sound work on the audio thread (a stage's `process`, or an effect's) and runs another pack's effect
// there, on that thread.
//
// Nothing here names an address of the firmware. The file is compiled for the unit and, with OP1F_HOST defined, by
// the PC's compiler for the tests. The PC's build must be one with addresses of four bytes, as the unit's are: the
// sizes and places below are held when the file is compiled, and a build they do not hold for stops.

#ifndef OP1F_BUILD_R6D_CARD_H                          // R6e: base 30's guard, for the same declarations
#define OP1F_BUILD_R6D_CARD_H
#define OP1F_BUILD_R6E_CARD_H
#define OP1F_BUILD_R6_CARD_H                           // R6d: so that module/build_r6_base.h brings the base's shared names and not level 9's words again
#define OP1F_BUILD_R5_CARD_H                           // R6: so that module/build_r5_base.h brings the base's shared names and not level 8's words again

// The name a function or an object has in the linked pack. The module's compiler takes it as written here; the
// PC's compiler needs none, and the tests' stand-ins are found by their C names.
#ifdef OP1F_HOST
#define OP1F_NAMED(x)
#else
#define OP1F_NAMED(x) asm(x)
#endif

// OP1F_CARD_MARK is a card's first word. OP1F_CARD_LEVEL_1_BYTES, OP1F_CARD_LEVEL_2_BYTES and OP1F_CARD_LEVEL_3_BYTES
// are the sizes of a card of level 1, 2 and 3. OP1F_CARDS_MOST is how many cards the base's list holds: as many as
// the loader takes pack files. OP1F_RELEASE_BYTES is the room of the release text a base carries under the name
// op1f_release: the text and zeros behind it. OP1F_FOLDERS_MOST is how many folders a card may list,
// OP1F_FOLDER_TEXT the room of a folder's name and of its place (fifteen characters and the end), OP1F_FILE_NAME
// the room of a file's name in a pack's folder (thirty-nine characters and the end).
enum { OP1F_CARD_MARK = 0x44524143 /* "CARD" */, OP1F_CARD_LEVEL_1_BYTES = 44, OP1F_CARD_LEVEL_2_BYTES = 48, OP1F_CARD_LEVEL_3_BYTES = 56, OP1F_CARDS_MOST = 32,
       OP1F_RELEASE_BYTES = 16, OP1F_FOLDERS_MOST = 8, OP1F_FOLDER_TEXT = 16, OP1F_FILE_NAME = 40 };

// Level 4. OP1F_CARD_LEVEL_4_BYTES is the size of a card of level 4; OP1F_ASKS_MOST is how many asks a card may list,
// OP1F_ASK_BYTES_MOST the most bytes one ask's table may have.
enum { OP1F_CARD_LEVEL_4_BYTES = 64, OP1F_ASKS_MOST = 16, OP1F_ASK_BYTES_MOST = 4096 };

// Level 5. A card of level 5 is a card of level 4's size: OP1F_CARD_LEVEL_5_BYTES. OP1F_SEQUENCERS_MOST is how many
// sequencers the packs may add in all, OP1F_NOTES_MOST how many asks may hear the notes, OP1F_KIND_NAME the room of an
// ask's name (fifteen characters and the end).
enum { OP1F_CARD_LEVEL_5_BYTES = 64, OP1F_SEQUENCERS_MOST = 16, OP1F_NOTES_MOST = 8, OP1F_KIND_NAME = 16 };

// What level 3's helpers answer when they do not do what was asked (each is less than 0):
//   OP1F_NO_FILE     op1f_read, op1f_remove: the folder holds no file of that name
//   OP1F_TOO_LARGE   op1f_read: the file is larger than the room handed in (nothing is read); op1f_path: the room
//                    handed in is too small for the path
//   OP1F_NOT_NOW     the call did not come from this pack's frame function, or (op1f_write, op1f_remove) the disk mode
//                    is open
//   OP1F_NO_FOLDER   the card is not one the base has in use, or the folder's number is not one of its folders the
//                    base made
//   OP1F_BAD_NAME    a file's name is empty, longer than thirty-nine characters, holds a slash or a character that
//                    is not plain, or begins with a dot
//   OP1F_FAILED      the disk did not do it: the line on the log says which step
enum { OP1F_NO_FILE = -1, OP1F_TOO_LARGE = -2, OP1F_NOT_NOW = -3, OP1F_NO_FOLDER = -4, OP1F_BAD_NAME = -5, OP1F_FAILED = -6 };

struct Op1fCard;

// What a card's frame function is handed, the same for every card of a frame.
//   bytes    the size of what is handed: 28 at level 1, 32 at level 2, 36 at level 3, 40 at level 4, 48 on base 33
//            (an Op1fFrameHeld, at the end of this file). A later base may hand more; read what you know
//   frame    the number of the frame, counted by the base
//   ms       milliseconds since the base's first frame: what op1f_ms answers. It moves once a frame
//   mode     the mode the unit is in, by the firmware's own number: 0 synth, 1 drum, 2 tape, 3 mixer. A pack with a
//            sequencer (level 5) also sees 7 here: the sequencer's screen is up
//   screen   the number of the screen that is shown
//   shift    not 0 while shift is held
//   popup    not 0 while the power popup is on the screen: the last moment to say something on the log
//   page     level 2: the card whose page the GUI shows now, 0 when it shows none. Compare it with your own card's
//            address: it is yours when they are the same. The base takes a page asked for at its next frame and the
//            GUI shows it at the frame after, from which on `page` names it; it stops when the page is closed or when
//            the mode changes. Level 4: while a page shown with op1f_page_show lies over another, `page` names the one on top.
//            A page of the base's own (its top page, which asks the owner to confirm something) may lie over a pack's
//            page for a moment: the pack's page is still the one `page` names, and no key or knob reaches any pack
//            until it is gone; from base 38 `canvas` is 0 from the frame it is asked for until it is gone, so that
//            nothing a pack paints hides it. From base 26 on, a page shown with OP1F_PAGE_STAYS is not closed when the mode changes:
//            while the unit is in another mode `page` is 0, and it names the page again once the unit is back in
//            the page's mode
//   disk     level 3: not 0 while the disk mode is open (the COM key, the computer connected): the computer owns the
//            folders and op1f_write answers OP1F_NOT_NOW. When it goes back to 0 the computer may have brought,
//            changed or deleted files in a shown folder
//   canvas   level 4: this frame's picture as the display will show it, already drawn, for the op1f_paint_ helpers,
//            which take it; 0 when the base offers none (base 26 only: also for a frame in which the unit's own
//            notice lies over a page standing in; see OP1F_SHOWN_COVERED. From base 38 also while the base's own top
//            page is asked for or up; see `page`). It lives for the call only: never keep
//            it, and never write it yourself (its layout is the base's to know). What a pack paints lies over
//            everything for this frame and is gone at the next: paint again at every frame (base 33: unless the
//            page holds its picture; see "Base 33" at the end)
struct Op1fFrame { unsigned bytes, frame, ms, mode, screen, shift, popup; const Op1fCard* page; unsigned disk; void* canvas; };   // 40 bytes at level 4

// What happened, for an input function (level 2).
//   OP1F_DOWN        a key went down
//   OP1F_DOWN_SHIFT  a key went down while shift was held. The firmware hands these on apart, and so does the base
//   OP1F_UP          a key came up. An up goes where its down went: to the pack that took the down, whatever its
//                    input function answers, and never to another; to the firmware where the firmware had the down.
//                    So a pack sees the up of every key whose down it took, and of no other
//   OP1F_TURN        a knob was turned
enum { OP1F_DOWN = 1, OP1F_DOWN_SHIFT = 2, OP1F_UP = 3, OP1F_TURN = 4 };

// What an input function answers, besides 0 (let the event go on) and any other number (take it):
//   OP1F_SEEN        level 4: the event goes on to the other packs and to the firmware as if the answer had been 0,
//                    and the pack is handed that key's up too, before the up goes where its down went. For a turn it
//                    is the same as 0. A base of level 3 or earlier takes it as any answer not 0: the event is taken.
//                    So a pack that answers it needs op1f_level_4
enum { OP1F_SEEN = 2 };

// The thread an event came on (the input's `thread`, level 4).
//   OP1F_KEY_THREAD  the firmware's key thread: every turn, and every key outside 13 to 53 (the keys under the
//                    screen, the mode keys, the help and metronome keys, the knobs' presses and clicks). There a
//                    handler may do what the mode's own code does there
//   0                the keys 13 to 53: the keys that play notes, and shift (38) among them. They may come on the
//                    audio thread: a handler of such a key does only what the audio thread may do (see "The threads"
//                    above)
enum { OP1F_KEY_THREAD = 1 };

// What an input function is handed (level 2), one event at a time.
//   bytes    the size of what is handed: 36 at level 2, 40 at level 4. A later base may hand more; read what you know
//   what     OP1F_DOWN, OP1F_DOWN_SHIFT, OP1F_UP or OP1F_TURN
//   key      the key's number as the firmware counts its keys (0 the help key, 1 the metronome key, 2 to 5 the
//            synth, drum, tape and mixer keys, 6 to 9 the four keys under the screen, 38 shift, 54 to 57 the knobs'
//            clicks, 61 to 64 the knobs pressed down and let go); for a turn, the knob: 0 blue, 1 the second, 2 the
//            third, 3 red. The firmware makes a click (54 to 57, a down and then an up) when a knob that was pressed
//            comes up without having been turned
//   turn     for a turn: 1024 a step of the knob, more than 0 one way and less the other, as the firmware's own pages
//            take it: a value goes up for more than 0. 0 for a key
//   mode     the mode the unit is in: 0 synth, 1 drum, 2 tape, 3 mixer; and, as in the frame, 7 while the sequencer's
//            screen is up
//   screen   the number of the screen that is shown
//   shift    not 0 while shift is held
//   mine     not 0 when this pack's page is the one the base shows
//   record   the firmware's own record of a key that went down, sixteen bytes: the key's number, the value (127, or
//            how hard a key of the keyboard was struck), and two words of the clock at the press. 0 for an up and a
//            turn, which the firmware hands on as numbers. It lives only for the call (for a knob's click it stands
//            in the firmware's own stack): copy what you need, never keep the pointer
//   thread   level 4: OP1F_KEY_THREAD or 0, by the key's number, as above
struct Op1fInput { unsigned bytes, what, key; int turn; unsigned mode, screen, shift, mine; const unsigned* record; unsigned thread; };   // 40 bytes at level 4

// One of a pack's folders (level 3), constant data in the pack's body, written by tools/pack_build.py from the
// recipe. Each text is zero padded and ended within its sixteen bytes.
//   name     what the computer shows in the disk mode
//   place    where the folder lies on the unit's disk, inside user/pf/
//   shown    not 0 for a folder the computer sees in the disk mode
struct Op1fFolder { char name[OP1F_FOLDER_TEXT]; char place[OP1F_FOLDER_TEXT]; unsigned shown; };   // 36 bytes

// One thing a pack asks of the base (level 4), constant data in the pack's body, written by tools/pack_build.py from
// the recipe's `asks`. Level 4 defines no kind; level 5 defines two, a sequencer and the notes heard; level 6 three
// more, a sound stage, working memory and pictures that take a place; level 7 one, values kept in the unit's files
// (below). A later level adds kinds (an effect, an engine), and their helpers, and never a field of the card.
//   kind     what is asked; 0 is no kind
//   bytes    the size of what `what` points at, at most OP1F_ASK_BYTES_MOST
//   what     a table of that kind's form in the pack's body, or 0
struct Op1fAsk { unsigned kind, bytes; const void* what; };   // 12 bytes

// A pack's card: constant data in the pack's body, written by tools/pack_build.py from the recipe under the name
// op1f_card_ and the pack's name in small letters, digits and underscores (op1f_card_wink). Its addresses are the
// pack's own and move with it; each is 0 where the pack has no such thing.
//   frame     called once a frame on the display thread, in the order of the packs' file names, before the base
//             dresses its own screens. It is handed the frame (above) and answers nothing. It must come back
//             quickly, every time: the picture stands still for as long as it runs. The base times every call and
//             prints the time on the log by the pack's name. A function that never comes back stops the display
//             for good, and no line names the pack. A function written in assembly keeps the registers the
//             calling convention says a function keeps
//   pictures  the pack's directory of pictures (tools/pack_build.py `pictures`): pictures for screens of the
//             firmware, by the file names the firmware asks for, and the pack's own. The cards are asked in their
//             order, each pack's pick first: the first pack that has a name serves it. A name the
//             firmware never asks for is the pack's alone. No picture may be larger than a megabyte: the base does
//             not use a card whose directory holds one
//   pick      asked before the pack's directory is looked into: handed the name a screen asks for, it answers the
//             name to look for in this pack's directory, or 0 for nothing of this pack's now. With no such function
//             the directory is looked into by the name itself. It is asked every time the firmware asks for a
//             picture: while the firmware makes its screens at the start, before the first frame, and again later,
//             when a tape is loaded and when a page of the base is opened. A later call is not always on the
//             display thread, and may come while the pack's own frame function stands interrupted. So it only
//             reads; what it shares with the frame function is single words, never a structure, which it could
//             find half written; and it takes no time.
//             Level 6: for a card that says level 6 or later and is of level 6's size, a screen of the firmware is
//             served from the pack's directory, or `pick` is asked, only for a name its ask of kind OP1F_ASK_PLACES
//             lists; a name it does not list is never served to a screen by this pack, whatever the pack carries.
//             The pack's own request (op1f_picture) still finds any picture of its directory, by any name
//   input     level 2, read only from a card that says level 2 or later: offered every key and knob event, on the
//             thread that handles keys (see "The threads" above),
//             before the firmware's code for the mode. It answers not 0 to take the event: then the firmware never
//             sees it, and no pack after this one is asked. It answers 0 to let it go on. It is asked first when the
//             pack's page is the one shown, else in the order of the files' names. An up is not offered: it goes where
//             its down went. Level 4, from a card that says level 4 or later and is of level 4's size: it may answer
//             OP1F_SEEN (above) to see a key and let it go on
//   folders   level 3, read only from a card that says level 3 or later and is of level 3's size: the pack's list of
//             folders (above), 0 for none
//   folder_count  level 3: how many folders the list holds, 0 to OP1F_FOLDERS_MOST; 0 for none
//   asks      level 4, read only from a card that says level 4 or later and is of level 4's size: the pack's list of
//             asks (above), 0 for none. The base does not use a card whose list is not in order (more than
//             OP1F_ASKS_MOST, a count with no list or a list with no count) or does not lie in its pack (the list,
//             or an ask's table with its bytes, outside the pack's body, or not on a word). Level 5: an ask whose
//             table lies in its place but is not in order for its kind (its size, its name, a flag the base does not
//             know, a function that is not the pack's) is left aside with a line, and the card is used
//   ask_count level 4: how many asks the list holds, 0 to OP1F_ASKS_MOST; 0 for none
struct Op1fCard {
    unsigned mark, bytes, level, version;        // the mark; 44 at level 1, 48 at level 2, 56 at level 3, 64 at levels 4 to 7; the highest level used; the pack's version
    char name[16];                               // the pack's name, zero padded
    void (*frame)(const Op1fFrame* now);         // +32: once a frame, on the display thread; 0 for none
    const void* pictures;                        // +36: the pack's directory of pictures; 0 for none
    const char* (*pick)(const char* name);       // +40: which of its pictures a name stands for now; 0: the name itself
    int (*input)(const Op1fInput* event);        // +44, level 2: a key or a knob; not 0 when the pack took it; 0 for none
    const Op1fFolder* folders;                   // +48, level 3: the pack's folders; 0 for none
    unsigned folder_count;                       // +52, level 3: how many
    const Op1fAsk* asks;                         // +56, level 4: the pack's asks; 0 for none
    unsigned ask_count;                          // +60, level 4: how many, 0 to OP1F_ASKS_MOST
};

// The list the base offers under the name op1f_cards, in its zeroed data, and the loader fills once the packs are
// joined: one slot for each pack that runs and has a card, in the order of the files' names. `first` is the pack's
// first address and `end` the one behind its last (its body and its zeroed data), so that the base can hold every
// address of a card to the pack it came with. `count` is the slots filled; `more` is the cards that found no slot.
// A pack with a card has no business with the list: it is between the loader and the base.
struct Op1fCardSlot { const Op1fCard* card; unsigned first, end; };
struct Op1fCards { unsigned count, more; Op1fCardSlot slots[OP1F_CARDS_MOST]; };   // 392 bytes

// Level 5. The kinds of ask a base of level 5 knows.
//   OP1F_ASK_SEQUENCER  a sequencer: what `what` points at is an Op1fSequencer
//   OP1F_ASK_NOTES      the notes heard: what `what` points at is an Op1fNotes
// Kinds to come keep the same form: a head (below), then the functions the base calls for that kind.
enum { OP1F_ASK_SEQUENCER = 1, OP1F_ASK_NOTES = 2 };

// What `shown` is told (the head's function, below): bits, 0 when the page is not on the screen.
//   OP1F_SHOWN_UP       the thing's page is the one on the screen
//   OP1F_SHOWN_OFF      the thing is switched off (a sequencer: its instrument's sequencer is off)
//   OP1F_SHOWN_COVERED  the unit's own notice lies over the page (a sequencer: the firmware's "sequencer off"): paint
//                       as usual. From base 27 on the base darkens the whole frame after every frame function and
//                       draws the unit's notice over it, as over the unit's own sequencers (base 26 put a page of its
//                       own that draws nothing in the page's place and handed no pack a canvas)
enum { OP1F_SHOWN_UP = 1, OP1F_SHOWN_OFF = 2, OP1F_SHOWN_COVERED = 4 };

// The head of every kind's table (level 5): constant data in the pack's body, like the card, written by
// tools/pack_build.py from the recipe's `asks`.
//   bytes  the table's size as the pack was built: a later level grows a kind's table behind, never inside
//   name   the thing's name: 1 to 15 characters of a-z, 0-9, '-' and '_', zero padded. For a sequencer it is what
//          the owner sees in the list of sequencers and what the unit saves as the choice; for a kind with nothing
//          to show, what the base's lines on the log call it
//   flags  the kind's flags; a bit the base does not know makes it leave the ask aside
//   shown  for a kind with a page: called on the display thread, outside the pack's frame function, at each frame
//          at which what it says changed: `how` is OP1F_SHOWN_UP and the bits beside it while the thing's page is
//          the one on the screen, 0 when it no longer is. `where` says which of the thing's places (a sequencer: its
//          instrument, 0 the synth, 1 the drum). It comes before the frame functions of the same frame: from the
//          frame at which it says OP1F_SHOWN_UP, the frame's `page` is the pack's card. It keeps what it is told and
//          does no more. 0 for none; 0 for every kind of levels 6 and 7, which have no page
struct Op1fKindHead { unsigned bytes; char name[OP1F_KIND_NAME]; unsigned flags; void (*shown)(unsigned where, unsigned how); };   // 28 bytes

// A sequencer's flags.
//   OP1F_SEQ_SYNTH_ONLY  not in the drum's list. One for the drum only says so in a word of its own, not here (base 86)
//   OP1F_SEQ_ALL_MIDI    MIDI notes beyond the keyboard's two octaves come to `key` too. Without it such a note is
//                        dropped while this sequencer is on, as with those of the firmware's own that do not take them
enum { OP1F_SEQ_SYNTH_ONLY = 1, OP1F_SEQ_ALL_MIDI = 2 };

// Which clock leads (the tick's `clock`): the unit's own, the tape's while it plays, or one from outside over MIDI.
enum { OP1F_CLOCK_OWN = 0, OP1F_CLOCK_TAPE = 1, OP1F_CLOCK_MIDI = 2 };

// What `tick` is handed, once a pulse of the clock, 96 pulses a quarter note.
//   bytes    the size of what is handed: 32 at level 5. A later base may hand more; read what you know
//   host     0 the synth, 1 the drum: the instrument the unit is on, the only one whose sequencer ticks
//   pulse    the firmware's own count of pulses, 0 to 47
//   count    the base's count of this sequencer's ticks since it was switched on or last stopped, from 0. It is not
//            set back when the firmware's count is
//   tempo    beats a minute in hundredths (12000 is 120)
//   us       microseconds a pulse at that tempo
//   clock    OP1F_CLOCK_OWN, OP1F_CLOCK_TAPE or OP1F_CLOCK_MIDI
//   jumped   not 0 when the firmware set its count back since the last tick (the tape started, a key restarted it)
struct Op1fTick { unsigned bytes, host, pulse, count, tempo, us, clock, jumped; };   // 32 bytes

// Where a key came from (the key's `from`).
enum { OP1F_FROM_KEYS = 0, OP1F_FROM_MIDI = 1 };

// What `key` is handed: a key of the keyboard or a MIDI note, before the instrument plays it: every down, and the up
// of each down this sequencer took. Where its `key` answered 0 for a down, the instrument plays the note and ends it
// itself when the key comes up, and the sequencer is not told of that up: a sequencer that wants to know how long a
// key is held takes the key and plays the note itself (op1f_note_on at the down, op1f_note_off at the up), as the
// firmware's own sequencers do; or it lets the key play and asks to hear the notes as well.
//   bytes     the size of what is handed: 32 at level 5
//   what      OP1F_DOWN, or OP1F_UP for a key or note whose down it took
//   host      0 the synth, 1 the drum
//   key       the keyboard's key, 0 to 23 from the left; for a MIDI note, the note - 53 (with OP1F_SEQ_ALL_MIDI it
//             may be below 0 or above 23). An up is matched to its down by `key`: the octave may have moved between
//             the two, and `note` with it
//   note      the note the instrument would play for it now, the octave counted, 0 to 127
//   velocity  1 to 127 for a down, 0 for an up
//   shift     not 0 when the key went down while shift was held; 0 for an up
//   from      OP1F_FROM_KEYS or OP1F_FROM_MIDI
struct Op1fKey { unsigned bytes, what, host; int key; unsigned note, velocity, shift, from; };   // 32 bytes

// `run`'s `how`.
//   OP1F_RUN_ON    the sequencer was switched on
//   OP1F_RUN_STOP  stop sounding now: it was switched off, another sequencer was chosen for its instrument, or the
//                  unit changes instrument. A STOP may come twice, or with nothing sounding. Once the pack's `run`
//                  has come back the base ends every note the pack left sounding. A sequencer that is still on is
//                  ticked again when its instrument is the unit's again
enum { OP1F_RUN_STOP = 0, OP1F_RUN_ON = 1 };

// A sequencer: what its ask points at. `tick` or `key` must be there; the other three may be 0. What a sequencer
// keeps (its settings, its patterns) is its own, in the pack's folders.
//   tick     called each pulse while the sequencer is on, its instrument is the one the unit is on and no sound is
//            being loaded
//   key      called for a key of the keyboard or a MIDI note while the sequencer is on. For a down it answers not 0 to
//            take the key: the instrument does not play it, and the key's up comes to `key` too. It answers 0 to let
//            the instrument play it as usual: then no up comes for it (above). What it answers for an up is not used
//   run      called when the sequencer is switched on and when it must stop sounding (above)
//   octave   called at the pulse after an octave key, while on, with the steps the octave moved. It answers not 0 (or
//            is not there) to have the notes of the keys held on the keyboard follow the move now, 0 to leave them.
//            The notes the pack began never move by themselves. The octave keys are 36 and 37 as the firmware counts
//            its keys: a pack that wants to see them go down itself watches them from its input function (OP1F_SEEN)
//   playing  asked when the unit draws its "playing" mark: not 0 shows it. Not there: 1
struct Op1fSequencer {
    Op1fKindHead head;                                // +0
    void (*tick)(const Op1fTick* now);                // +28
    int  (*key)(const Op1fKey* event);                // +32
    void (*run)(unsigned host, unsigned how);         // +36
    int  (*octave)(unsigned host, int steps);         // +40
    int  (*playing)(unsigned host);                   // +44
};   // 48 bytes at level 5

// What a pack that hears the notes is told (the note's `what`).
enum { OP1F_NOTE_ENDS = 0, OP1F_NOTE_BEGINS = 1 };

// A note's flags: for op1f_note_on and op1f_note_off, and in what a pack that hears the notes is handed.
//   OP1F_NOTE_NO_MIDI  not sent out over MIDI as well
enum { OP1F_NOTE_NO_MIDI = 1 };

// What a pack that hears the notes is handed, one note at a time, as the instrument is asked and before it plays.
//   bytes     the size of what is handed: 24 at level 5
//   what      OP1F_NOTE_BEGINS or OP1F_NOTE_ENDS
//   host      0 the synth, 1 the drum: the instrument the unit is on, which is asked. Another number while the unit
//             is on neither: the note then goes out over MIDI only
//   note      0 to 127
//   velocity  1 to 127 for a note that begins, 0 for one that ends
//   flags     OP1F_NOTE_NO_MIDI when the note is not sent out over MIDI as well
struct Op1fNote { unsigned bytes, what, host, note, velocity, flags; };   // 24 bytes

// The notes heard: what its ask points at. The head's `flags` is 0 and its `shown` is 0: there is nothing to show.
//   note     called for each note, on whatever thread asks for it. It answers nothing and changes nothing: it may
//            not begin or end a note itself
struct Op1fNotes {
    Op1fKindHead head;                                // +0
    void (*note)(const Op1fNote* event);              // +28
};   // 32 bytes at level 5

// Levels 6 and 7. The kinds of ask a base of level 6 knows, beside level 5's two, and the kind level 7 adds. Each table
// begins with level 5's head: its `name` is what the base's lines call the ask, its `shown` is 0 (none of these has a
// page), and its `flags` is 0 but where a kind says otherwise.
//   OP1F_ASK_STAGE   level 6: a function in the sound's path: what `what` points at is an Op1fStage
//   OP1F_ASK_MEMORY  level 6: working memory: an Op1fMemory
//   OP1F_ASK_PLACES  level 6: the pictures of the unit this pack's pictures take the place of: an Op1fPlaces
//   OP1F_ASK_KEEPS   level 7: values kept in the unit's files: an Op1fKeeps
// A card of level 6 or 7 is a card of level 4's size: OP1F_CARD_LEVEL_6_BYTES, OP1F_CARD_LEVEL_7_BYTES.
enum { OP1F_ASK_STAGE = 3, OP1F_ASK_MEMORY = 4, OP1F_ASK_PLACES = 5, OP1F_ASK_KEEPS = 6 };
enum { OP1F_CARD_LEVEL_6_BYTES = 64, OP1F_CARD_LEVEL_7_BYTES = 64 };

// Level 6: a sound stage.
//
// The points of the sound's path (a stage's `point`, and the block's):
//   OP1F_AT_INSTRUMENT  an instrument after its effect. The synth's sound and the drum's each come to the stage in a
//                       call of their own, the block's `host` saying which
//   OP1F_AT_MASTER_IN   the unit's whole sum, before the master effect
//   OP1F_AT_MASTER_OUT  the unit's whole sum, after the master effect
// At each point the unit's own code still works on the buffers after the stages, as it did before them.
enum { OP1F_AT_INSTRUMENT = 1, OP1F_AT_MASTER_IN = 2, OP1F_AT_MASTER_OUT = 3 };

// A stage's flag, in its head's `flags`.
//   OP1F_STAGE_LISTENS  it reads the sound and never changes it: it is called after every stage at its point that
//                       changes the sound, and is handed a copy of the buffers, so that what it writes there is never
//                       heard. A pack that wants to change the sound leaves this flag out
enum { OP1F_STAGE_LISTENS = 1 };

// The budget, in the processor's cycles (a block of 64 frames has some 580,000):
//   OP1F_STAGE_CYCLES_MOST  the most one stage may declare for one call
//   OP1F_STAGE_CYCLES_ALL   bases 75 and before: the most all stages together may declare for a block (a stage at the
//                           instrument, called twice a block, counted twice); a stage past it was left aside at the
//                           start. Base 76 refuses no stage for what it declares: every stage starts
//   OP1F_STAGE_CYCLES_OFF   a call that takes more than this switches its stage off at once
//   OP1F_STAGE_OVER_CALLS   bases 75 and before: a stage was switched off when, within one second, this many of its
//                           calls took more than twice what it declared and more than what it declared and
//                           OP1F_STAGE_CYCLES_SPARE. Base 76 switches a stage, an effect, an engine or a wave off for
//                           no declared cost: when the unit's whole sound runs out of time (eight blocks within 512
//                           over 90 % of a block's time), the part whose measured cost grew the most goes, the
//                           heaviest when none grew (module/build_b76_guard.h)
//   OP1F_STAGE_CYCLES_SPARE bases 75 and before: the allowance a call had beyond what it declared before it counted
//                           as over (the time measured includes the interrupts the unit served meanwhile)
//   OP1F_STAGES_MOST        how many stages the packs may ask in all
//   OP1F_STAGE_STACK_MOST   the most bytes of stack one call of `process` may use, with what it calls (see "The threads")
// An ask beyond OP1F_STAGE_CYCLES_MOST or OP1F_STAGES_MOST is left aside at the start with a line, and its card is used.
// A stage switched off stays off until the next start, with a line on the log by its pack's name and the red box.
enum { OP1F_STAGE_CYCLES_MOST = 116000, OP1F_STAGE_CYCLES_ALL = 174000, OP1F_STAGE_CYCLES_OFF = 290000, OP1F_STAGE_OVER_CALLS = 8,
       OP1F_STAGES_MOST = 16, OP1F_STAGE_CYCLES_SPARE = 20000, OP1F_STAGE_STACK_MOST = 1024 };

// What `process` is handed, once a block, at its point (for a stage at the instrument, once for each instrument).
//   bytes     the size of what is handed: 36 at level 6. A later base may hand more; read what you know
//   point     the stage's point, OP1F_AT_...
//   host      0 the synth, 1 the drum, 2 the unit's sum (both master points)
//   frames    64, the frames of the block
//   left      the left buffer, `frames` words of 32 bits, signed, each a Q1.31 fraction: full scale is -2^31 to
//             2^31 - 1. A stage that changes the sound writes its sound here, in place, and holds it at full scale
//             (a sum that wraps is a loud click); a stage that listens is handed a copy
//   right     the right buffer, the same
//   period    the length of a 96th of a beat at the unit's tempo, in samples at 44,100 a second times 2^18 (about
//             60,211,200 at 120 beats a minute). The word is large: times 96 it no longer fits in 32 bits. A beat is
//             (period x 3) >> 13 samples, which fits above 5 beats a minute; a sixteenth (period >> 6) x 24 >> 12
//             samples. No division
//   playing   not 0 while the tape plays
//   block     how many times this stage was called before at this point and host: 0 at its first call
// It lives for the call only: never keep it, nor the buffers' addresses.
struct Op1fBlock { unsigned bytes, point, host, frames; int* left; int* right; unsigned period, playing, block; };   // 36 bytes at level 6

// A sound stage: what its ask points at.
//   point    OP1F_AT_INSTRUMENT, OP1F_AT_MASTER_IN or OP1F_AT_MASTER_OUT
//   cycles   what one call takes at most, in the processor's cycles: 1 to OP1F_STAGE_CYCLES_MOST. The base times every
//            call, interrupts served during it included, and from base 76 switches the stage off for no declared
//            cost: only when the unit's sound runs out of time and this stage grew or took the most (the guard,
//            module/build_b76_guard.h), or when one call takes more than OP1F_STAGE_CYCLES_OFF; until the next start,
//            or from base 85 until the owner brings it back from PERFS: its `block` then counts from 0 again, as at
//            its first call.
//            Packs and tools may still read it. Bases 75 and before held it as a rule (OP1F_STAGE_CYCLES_ALL,
//            OP1F_STAGE_OVER_CALLS)
//   memory   the number of the card's ask of kind OP1F_ASK_MEMORY that this stage needs, from 0, plus 1; 0 for none.
//            The stage is not called before that memory was handed over, and never when it was refused
//   process  called once a block on the audio thread (see "The threads" above); it answers nothing. Not 0. It uses at
//            most OP1F_STAGE_STACK_MOST bytes of stack: a buffer larger than a few words is no local of it
struct Op1fStage {
    Op1fKindHead head;                                // +0
    unsigned point, cycles, memory;                   // +28
    void (*process)(const Op1fBlock* now);            // +40
};   // 44 bytes at level 6

// Level 6: working memory. From base 41 the base hands out the unit's spare memory first, and the unit's heap only for
// an ask that no longer fits there; a base before 41 gave 16 MiB for one ask and for all asks together, all from the
// heap, and 16 asks (a pack that counts on more names the mark op1f_memory_2).
//   OP1F_MEMORY_MOST        the most one ask may have (before base 41: 16 MiB, for one ask and all asks together)
//   OP1F_MEMORY_SPARE       the unit's spare memory in bytes, that the base hands out first for packs' working memory:
//                           63.75 MiB (95.75 MiB from base 41 to base 49; the base keeps 32 MiB of those for the OS heap
//                           when that runs out)
//   OP1F_MEMORY_HEAP_MOST   base 41: the most all asks together take from the heap
//   OP1F_MEMORY_KEPT        what the unit keeps free of its heap: an ask after which less would stay free there is
//                           refused
//   OP1F_MEMORY_ALIGN_MOST  the most an ask's alignment may be
//   OP1F_MEMORIES_MOST      how many asks of this kind the packs may make in all (before base 41: 16)
enum { OP1F_MEMORY_MOST = 32 << 20, OP1F_MEMORY_KEPT = 8 << 20, OP1F_MEMORY_ALIGN_MOST = 4096, OP1F_MEMORIES_MOST = 64,
       OP1F_MEMORY_SPARE = 66846720, OP1F_MEMORY_HEAP_MOST = 16 << 20 };

// Working memory: what its ask points at. The head's `flags` is 0.
//   bytes  1 to OP1F_MEMORY_MOST
//   align  where the block begins: on a multiple of `align`, a power of two from 4 to OP1F_MEMORY_ALIGN_MOST
// The base takes the memory at its first frame, in the order of the files' names and then of each card's asks, and
// clears it to 0 over the frames that follow (a quarter of a megabyte a frame); op1f_memory answers it from then on.
struct Op1fMemory {
    Op1fKindHead head;                                // +0
    unsigned bytes, align;                            // +28
};   // 36 bytes at level 6

// Level 6: pictures that take a place. OP1F_PLACES_MOST is how many names one ask may list, OP1F_PLACE_NAME the room
// of one (twenty-three characters and the end).
enum { OP1F_PLACES_MOST = 256, OP1F_PLACE_NAME = 24 };

// From base 31: pictures that give way. The bit of a places ask's head `flags`:
//   OP1F_PLACES_GIVES_WAY  this ask's pictures give way: a screen is handed one of them only when no pack serves that
//                          name firmly (from an ask of places without the bit). A screen's picture is served by the
//                          first pack, in the order of the files' names, that has it and does not give way; only when
//                          none does, by the first that gives way. A card may carry one firm ask of places and then
//                          one that gives way, in that order, with no name in both lists. Bases 24 to 30 take the
//                          first ask of places and stop: they leave the giving-way ask aside with a line on the log,
//                          the card runs, and its giving-way pictures are not served there
enum { OP1F_PLACES_GIVES_WAY = 1 };

// Pictures that take a place: what its ask points at; at most one firm such ask a card and, from base 31, one that
// gives way after it. The head's `flags` is 0, or OP1F_PLACES_GIVES_WAY on the ask that gives way.
//   count  how many names the list holds, 1 to OP1F_PLACES_MOST
//   names  the pack's own list of `count` names, constant data in the pack's body, on a word: the names of the unit's
//          own pictures, as a screen of the unit asks for them (each ending in .svg, zero padded within its
//          OP1F_PLACE_NAME bytes), whose place this pack's pictures of the same names take. A name a screen asks for
//          that is not in the list is never served by this pack
struct Op1fPlaces {
    Op1fKindHead head;                                // +0
    unsigned count;                                   // +28: how many names, 1 to OP1F_PLACES_MOST
    const char (*names)[OP1F_PLACE_NAME];             // +32: the pack's own list of `count` names, each zero padded
};   // 36 bytes at level 6

// Level 7: values kept in the unit's files. The kinds of value a base of level 7 keeps: whole numbers from -2147483648
// to 2147483647, true and false, null, texts (with no zero character in them), and lists and objects of these, nested
// up to four deep, an object naming each of its members once. A number with a fraction or an exponent is not one of
// them: op1f_value_set answers OP1F_BAD_VALUE for it, and a member of a file that holds one is not taken from the file
// (the file keeps it as the unit alone keeps it). An object's members come back in the order of their names once the
// value has been through a file. The values of one slot, or of the tape, take at most 4 KiB in the base (about as much
// as their text; a list of small numbers, two bytes a number): op1f_value_set answers OP1F_TOO_LARGE beyond.
//
// Where a value is kept: a key's `files` (bits), and `where` in the helpers and in `changed`.
//   OP1F_KEEP_SYNTH  with the synth's sounds: in a preset of the synth, and with each of its slots
//   OP1F_KEEP_DRUM   with the drum's sounds, the same
//   OP1F_KEEP_TAPE   with the tape, in its own file
enum { OP1F_KEEP_SYNTH = 1, OP1F_KEEP_DRUM = 2, OP1F_KEEP_TAPE = 4 };

// What `changed` says (its `how`):
//   OP1F_KEPT_LOADED   a sound was loaded onto the slot from a preset, or a tape was loaded (from base 26 on, a tape
//                      switched to: one the unit has just made is OP1F_KEPT_MADE below)
//   OP1F_KEPT_ENGINE   the slot's engine changed: the values stay the slot's
//   OP1F_KEPT_SAVED    the values were written: into a preset of the slot's sound, or into the tape's file
//   OP1F_KEPT_START    the start: the slot's values as the base kept them, or none
//   OP1F_KEPT_DROPPED  the start: the values the base kept for the slot did not fit the sound on it, and were let go
//   OP1F_KEPT_MADE     (from base 26 on; for the tape alone) a tape the unit has just made was loaded: a new tape (the
//                      tape list's T3), which holds no value, or a copy of one (shift and T3), which holds the
//                      original's values as its file does. It is told in place of OP1F_KEPT_LOADED for such a load: read
//                      the values as after OP1F_KEPT_LOADED, and set what the pack keeps of the tape's own state as the
//                      unit sets its own for a new tape or a copy (the levels and pans of its tracks back to their start,
//                      for instance), where a tape switched to (OP1F_KEPT_LOADED) is taken as it was left
enum { OP1F_KEPT_LOADED = 1, OP1F_KEPT_ENGINE = 2, OP1F_KEPT_SAVED = 3, OP1F_KEPT_START = 4, OP1F_KEPT_DROPPED = 5 };
enum { OP1F_KEPT_MADE = 6 };

// OP1F_KEY_BYTES is the room of a member's name (thirty-one characters and the end), OP1F_KEYS_MOST how many members an
// ask may list, OP1F_VALUE_MOST the most bytes of a value's text. OP1F_BAD_VALUE is what op1f_value_set answers for a
// text that is not JSON or a kind of value the base cannot write.
enum { OP1F_KEY_BYTES = 32, OP1F_KEYS_MOST = 8, OP1F_VALUE_MOST = 2048, OP1F_BAD_VALUE = -7 };

// One member a pack keeps.
//   name   its name at the top of the file: 1 to 31 characters of a-z, 0-9 and '_', zero padded. A name the unit's own
//          file already has is never written: choose one of the pack's own (its name and a word)
//   files  where it is kept: OP1F_KEEP_ bits, not 0
struct Op1fKeptKey { char name[OP1F_KEY_BYTES]; unsigned files; };   // 36 bytes

// Values kept in the unit's files: what its ask points at; at most one such ask a card. The head's `flags` is 0.
//   changed  called on the display thread, before the frame functions of the frame, outside the pack's frame function:
//            `where` OP1F_KEEP_SYNTH, OP1F_KEEP_DRUM or OP1F_KEEP_TAPE; `which` the slot, 0 to 7 (0 for the tape);
//            `how` above. It notes and does nothing else: the frame function then reads the values with
//            op1f_value_get. 0 for none
//   count    how many keys follow, 1 to OP1F_KEYS_MOST
//   keys     the members
// A pack cannot make the unit save: its values are written when the unit writes the file, the preset when the owner
// saves it, the tape when the unit writes the tape, as with the unit's own members.
struct Op1fKeeps {
    Op1fKindHead head;                                                   // +0
    void (*changed)(unsigned where, unsigned which, unsigned how);       // +28
    unsigned count;                                                      // +32
    Op1fKeptKey keys[OP1F_KEYS_MOST];                                    // +36
};   // 324 bytes at level 7

// Level 7, from level 8: the master as a place for values. A card of level 8 may name OP1F_KEEP_MASTER in a key's
// `files`: the value is kept with the master's effect, in the base's own store on the unit's disk (the unit keeps no
// file of the master's own a pack may write in), across a start; `which` is 0 for it. A card of a level before 8
// takes the bit as no place, and a key with nothing else is left aside; a base before 28 leaves aside any key that
// names it.
enum { OP1F_KEEP_MASTER = 8 };

// Level 8: effects. The kind of ask a base of level 8 knows, beside those of levels 5 to 7. A card of level 8 is a
// card of level 4's size: OP1F_CARD_LEVEL_8_BYTES.
//   OP1F_ASK_EFFECT  an effect in the unit's lists of effects: what `what` points at is an Op1fEffect
enum { OP1F_ASK_EFFECT = 7 };
enum { OP1F_CARD_LEVEL_8_BYTES = 64 };

// Where an effect plays: a place (`place` in the block and in the helpers; `where` in the head's `shown`).
//   0 to 7                   a sound of the synth, by its slot
//   OP1F_PLACE_DRUM + slot   a sound of the drum, by its slot (8 to 15)
//   OP1F_PLACE_MASTER        the master (16)
//   OP1F_PLACE_HOSTED + n    run inside a pack's own sound work, at that pack's place `n` (op1f_rack_run; 32 to 39,
//                            up to 63 at a host given places past 7, base 81)
enum { OP1F_PLACE_DRUM = 8, OP1F_PLACE_MASTER = 16, OP1F_PLACE_HOSTED = 32 };

// An effect's flags, in its head's `flags`.
//   OP1F_EFFECT_MONO   the effect works on one buffer: the base hands it the mean of the two sides in `left`, and
//                      copies `left` to both sides after the call
//   OP1F_EFFECT_TAILS  while the place's effect is switched off, the effect is still called every block, with `on` 0,
//                      after the unit's own sound and before level 6's stages there, so that what it holds (an echo, a
//                      hall) can ring out; without the flag, an effect switched off is not called and the sound passes
//                      dry
enum { OP1F_EFFECT_MONO = 1, OP1F_EFFECT_TAILS = 2 };

// The limits:
//   OP1F_EFFECT_VALUES_MOST  how many values an effect has: one for each of the four knobs at most
//   OP1F_EFFECT_CYCLES_MOST  the most one call of an effect's `process` may declare, in the processor's cycles: about
//                            what the costliest of the unit's own effects takes. It is not counted in level 6's sum
//                            (an effect takes the place of the unit's own effect there, which costs as much)
//   OP1F_EFFECTS_MOST        how many effects the packs may register in all: 128 from base 49, 16 before
//   OP1F_EFFECT_STATE_MOST   the most working memory one instance of an effect may ask
//   OP1F_RACK_PLACES         how many places of its own a pack may run effects at (op1f_rack_run's `which`); from
//                            base 81 up to op1f_rack_places for the first four packs that ask past 7 ("Base 81")
//   OP1F_NOT_HERE            what the helpers answer when the place does not ride this effect, or when no instance is
//                            ready there
// An ask beyond a limit is left aside at the start with a line, and its card is used.
enum { OP1F_EFFECT_VALUES_MOST = 4, OP1F_EFFECT_CYCLES_MOST = 84000, OP1F_EFFECTS_MOST = 128, OP1F_EFFECT_STATE_MOST = 8 << 20,
       OP1F_RACK_PLACES = 8, OP1F_NOT_HERE = -8 };

// One value of an effect: a knob of the unit's, in the pack's own numbers.
//   name   what the LFO pages and the pack's page show: 1 to 15 characters of a-z, 0-9, ' ', '-' and '_', zero padded
//   low, high  the value's range in the pack's numbers: low < high, high - low at most 65535. The base maps it onto the
//          unit's own knob of the effect the pack's stands on, both ways: the knob's whole travel is the whole range
//   start  its value when the owner picks the effect, inside the range
struct Op1fParam { char name[16]; int low, high, start; };   // 28 bytes

// What an effect's `process` is handed, once a block.
//   bytes    the size of what is handed: 44 at level 8. A later base may hand more; read what you know
//   place    where it plays now: a place above (0 to 16), or OP1F_PLACE_HOSTED + n when a pack runs it
//   frames   64, the frames of the block
//   left     the left buffer, `frames` words of 32 bits, signed, Q1.31 as a stage's (level 6), changed in place and held
//            to full scale; with OP1F_EFFECT_MONO the mean of the two sides
//   right    the right buffer, the same; with OP1F_EFFECT_MONO the same buffer as `left`
//   values   the effect's values in the pack's own numbers, `count` of them, as the knobs, the LFOs and the unit's
//            random key left them for this block (the unit's knob words mapped onto each value's range)
//   on       1; 0 only for an effect with OP1F_EFFECT_TAILS while the place's effect is switched off
//   fresh    1 at the first call after the place's effect was made anew: picked, a sound loaded, another slot
//            played, the unit started; or, for a run inside a pack, when that pack says so. Clear what the call keeps
//            (or let `reset` have done it)
//   period   the length of a 96th of a beat, as a stage's block has it (level 6): no division
//   playing  not 0 while the tape plays
//   state    this place's working memory (its `state_bytes`, cleared to 0 when it was given), or 0 when the effect
//            asks none
// It lives for the call only: never keep it, nor the buffers' addresses.
struct Op1fEffectBlock { unsigned bytes, place, frames; int* left; int* right; const int* values;
                         unsigned on, fresh, period, playing; void* state; };   // 44 bytes at level 8

// An effect: what its ask points at.
//   head         level 5's head: `name` is what the unit's lists show (1 to 15 characters of a-z, 0-9, ' ', '-' and
//                '_': no name of the unit's own effects, and none an earlier pack registered); `flags` OP1F_EFFECT_...;
//                `shown(where, how)` is told when the effect's page comes on the screen and goes: `where` the place
//                whose page is up, `how` OP1F_SHOWN_UP, with OP1F_SHOWN_OFF while that place's effect is switched off,
//                and 0 when the page leaves the screen. The page is level 5's page that stands in
//                (op1f_page_stand_in, this ask's number), or the base's blank page with the effect's name
//   rides        the unit's own effect this one stands on, zero padded: "delay", "grid", "punch", "phone",
//                "spring", "nitro", "cwo" or "terminal". The unit keeps that effect's name in the sound's file, its four
//                knobs inside that effect's ranges, switched off; the knobs' travel and steps are that effect's. Pick
//                the one nearest in character
//   cycles       what one call of `process` takes at most, 1 to OP1F_EFFECT_CYCLES_MOST. The base times every call
//                as it times a stage's (level 6). From base 76 it switches an effect off for no declared cost: only
//                when the unit's sound runs out of time and this effect grew or took the most, or when one call takes more
//                than OP1F_STAGE_CYCLES_OFF (bases 75 and before: also over twice this, as level 6 said). Switched
//                off, it is so at that place, and the place then passes the sound dry, until an effect is picked there
//                again (base 38; before, until the next start; inside a pack, until the pack's place picks it again
//                after another)
//   state_bytes  the working memory one instance needs, 0 to OP1F_EFFECT_STATE_MOST: 0 for none. The base gives up
//                to two instances for the unit's places (one for the sound that plays, one for the master), and one
//                for each place a pack runs the effect at, from level 6's memory and inside its limits, each the
//                first time it is needed, cleared, never given back to the heap (base 38: a pack's place that has not
//                run it for two frames leaves it to the next place that asks, the same effect first, cleared again over
//                the frames). A place whose memory is refused passes the sound
//                dry, with a line, and its page says so
//   state_align  where the memory begins: on a multiple of it, a power of two from 4 to OP1F_MEMORY_ALIGN_MOST
//   process      the effect, called once a block on the audio thread (see "The threads" above). Not 0
//   reset        called on the display thread at the frame after a place's effect was made anew, before the next
//                call of `process` there: `place` and that place's working memory. Until it has returned, the place
//                passes the sound dry. 0 for none: `fresh` then says it in the next block
//   count        how many values follow, 1 to OP1F_EFFECT_VALUES_MOST: value n is turned by knob n + 1 (blue, ochre,
//                grey, red)
//   params       the values
// The effect names no address of the unit's and changes no place of the firmware. It needs op1f_level_8.
struct Op1fEffect {
    Op1fKindHead head;                                              // +0
    char rides[16];                                                 // +28
    unsigned cycles;                                                // +44
    unsigned state_bytes, state_align;                              // +48, +52
    void (*process)(const Op1fEffectBlock* now);                    // +56
    void (*reset)(unsigned place, void* state);                     // +60
    unsigned count;                                                 // +64
    Op1fParam params[OP1F_EFFECT_VALUES_MOST];                      // +68
};   // 180 bytes at level 8

// The base's list of every effect the packs registered (op1f_rack_list), one entry for each, in the order of their
// numbers: the order of the packs' file names, then of each card's asks (the unit's lists show them by name).
//   bytes   the size of an entry: 20 at level 8
//   id      the effect's number in the unit's lists (the unit's own are below it)
//   pack    the name of the pack that registered it
//   effect  its table, as its pack wrote it: its name, flags, the effect it stands on, its values, its cost
//   rides   the number of the unit's own effect it stands on, in the unit's own order of its effects
struct Op1fRackEntry { unsigned bytes, id; const char* pack; const Op1fEffect* effect; unsigned rides; };   // 20 bytes at level 8

// How a pack hands the values of an effect it runs (op1f_rack_run's `form`):
//   OP1F_RACK_WORDS   `values` holds four words as the unit keeps a knob of the effect it stands on (a value shifted
//                     left by sixteen, inside that knob's range): a pack that keeps the unit's own words (a chain of
//                     the unit's effects, with the unit's LFOs on them) hands them as they are, and the base maps them
//   OP1F_RACK_VALUES  `values` holds the effect's values in its own numbers, `count` of them, each held to its range
enum { OP1F_RACK_WORDS = 0, OP1F_RACK_VALUES = 1 };

// What a pack hands op1f_rack_run.
//   bytes   the size of what is handed: 36 at level 8
//   id      the effect's number in the list (an entry's `id`)
//   form    OP1F_RACK_WORDS or OP1F_RACK_VALUES
//   frames  64
//   left, right  the pack's two buffers, Q1.31, changed in place
//   values  as `form` says
//   on      1, or 0 for an effect with OP1F_EFFECT_TAILS that the pack has switched off and lets ring out
//   fresh   1 when the pack starts the effect anew at this place (a chain rebuilt, a sound changed): the effect
//           clears what it keeps. The base hands 1 by itself at the first run after op1f_rack_ready made the instance
struct Op1fRackRun { unsigned bytes, id, form, frames; int* left; int* right; const int* values; unsigned on, fresh; };   // 36 bytes at level 8

// Level 9: synth engines.
// The kind of ask a base of level 9 knows, beside those of levels 5 to 8. A card of level 9 is a card of level 4's
// size: OP1F_CARD_LEVEL_9_BYTES.
//   OP1F_ASK_ENGINE  a synth engine in the unit's list of engines: what `what` points at is an Op1fEngine
enum { OP1F_ASK_ENGINE = 8 };
enum { OP1F_CARD_LEVEL_9_BYTES = 64 };

// An engine's flags, in its head's `flags`.
//   OP1F_ENGINE_STEREO  the engine renders two channels: `out` then holds 2 x `frames` words, left and right in turn
//                       for each frame (left first); without it, `frames` words, one channel, which the unit pans
enum { OP1F_ENGINE_STEREO = 1 };
// Base 85: an input engine (module/build_r6d_engines.cpp, "Base 85: input engines"). With OP1F_ENGINE_INPUT the engine
// rides the unit's amp engine (its catalog row "amp") in place of dsynth, and plays the live input: the unit's amp path
// calls `render` once a block, not once a voice, whatever the keys do, with no envelope, and plays what it leaves through
// the sound's effect and its LFO. What `render` is handed then:
//   voice     0, always
//   frames    64, at `rate` 44,100
//   out       the input block itself, as the unit received it from the input its input page picks (the mic, the line in,
//             USB, the radio): 2 x 64 words, left and right in turn (left first), Q1.31. Read it, then write the sound
//             over it, every word: two channels always, whatever OP1F_ENGINE_STEREO says
//   step, velocity  0: there is no note
//   events    OP1F_VOICE_FRESH when the engine was just handed the sound, else 0; never a note's begin or end
//   state     the engine's working memory: `voice_bytes`, given once, not six times
// `cycles` is the cost of that one render a block. The sounds of an input engine are "type": "amp" sounds. The unit's amp
// page, on which the engine's page stands in, turns knob words 1 to 4 only (shift turns them in finer steps): values 5
// to 8 move only by the LFOs and by the pack's own page (op1f_param_set). A card with an input engine names the mark
// op1f_input_engines_1 (the pack tool adds it), so that a base before 85, which would play it as a keyed engine on
// dsynth, leaves the pack out. A sound that names an input engine whose pack is not on the unit plays as the unit's amp.
enum { OP1F_ENGINE_INPUT = 2 };
enum { OP1F_INPUT_FRAMES = 64, OP1F_INPUT_RATE = 44100 };

// A voice's events since its last block (`events`, bits).
//   OP1F_VOICE_BEGINS  a note began on this voice
//   OP1F_VOICE_ENDS    the note was let go: the unit's envelope goes on, and the voice keeps being rendered until it
//                      has faded
//   OP1F_VOICE_FRESH   the voice has just been handed to this engine (picked, a sound loaded, another sound played,
//                      the unit started): forget what it held. A voice may be rendered before any OP1F_VOICE_BEGINS
//                      (a note that began just before the engine was picked): render silence until one comes
// More than one may come in one block (a short note: BEGINS and ENDS together).
enum { OP1F_VOICE_BEGINS = 1, OP1F_VOICE_ENDS = 2, OP1F_VOICE_FRESH = 4 };

// The limits:
//   OP1F_ENGINE_VALUES_MOST  how many values an engine has: one for each of the four knobs, with and without shift
//   OP1F_ENGINE_CYCLES_MOST  the most one call of `render` may declare, for one voice, in the processor's cycles. It is
//                            not counted in level 6's sum (the engine takes the place of the unit's own engine, which
//                            costs as much)
//   OP1F_ENGINES_MOST        how many engines the packs may register in all: 128 from base 46, 8 before
//   OP1F_ENGINE_SOUNDS_MOST  how many sounds one engine's list may hold
//   OP1F_ENGINE_SOUND_MOST   the most bytes one sound's text may have
//   OP1F_ENGINE_VOICE_MOST   the most working memory one voice may ask (the base gives it six times, one a voice)
//   OP1F_ENGINE_OFF          a render that takes more than this switches the engine off at once
// An ask beyond a limit is left aside at the start with a line, and its card is used.
enum { OP1F_ENGINE_VALUES_MOST = 8, OP1F_ENGINE_CYCLES_MOST = 40000, OP1F_ENGINES_MOST = 128, OP1F_ENGINE_SOUNDS_MOST = 32,
       OP1F_ENGINE_SOUND_MOST = 2048, OP1F_ENGINE_VOICE_MOST = 1 << 20, OP1F_ENGINE_OFF = 120000 };

// What `render` is handed, once a block, for one voice that sounds.
//   bytes     the size of what is handed: 52 at level 9. A later base may hand more; read what you know
//   slot      the synth sound the voice plays, 0 to 7
//   voice     the voice, 0 to 5
//   frames    128, the frames of one render
//   rate      the frames a second they stand for: 88,200
//   out       the voice's sound, written whole by `render`: `frames` words of 32 bits, signed, each a Q1.31 fraction
//             (full scale is -2^31 to 2^31 - 1), or with OP1F_ENGINE_STEREO 2 x `frames` words, left and right in turn.
//             The unit applies its own envelope, the velocity, the pan and the mix afterwards: never apply them here
//   values    the engine's values in the pack's own numbers, `count` of them, as the knobs, the LFOs, MIDI and the
//             unit's random key left them for this block
//   step      the pitch: how far one frame advances the phase of a wave at the note's frequency, a whole cycle being
//             2^32 (the frequency is step x 88,200 / 2^32), glide and pitch bend applied; one value for the block. The
//             note A4 (440 Hz) with no bend is 21,426,141
//   velocity  the note's velocity, 0 (softest) to about 0x7f000000 (hardest): MIDI's 0 to 127 in the top byte
//   events    OP1F_VOICE_... since the voice's last block
//   period    the length of a 96th of a beat, as a stage's block has it (level 6): no division
//   playing   not 0 while the tape plays
//   state     this voice's working memory (its `voice_bytes`, cleared to 0 when it was given), or 0 when the engine
//             asks none
// It lives for the call only: never keep it, nor `out`'s address.
struct Op1fVoiceBlock { unsigned bytes, slot, voice, frames, rate; int* out; const int* values;
                        unsigned step; int velocity; unsigned events, period, playing; void* state; };   // 52 bytes at level 9

// One of the engine's own sounds, written once into the unit's sound list.
//   name   the file's name without ".json": 1 to 23 characters of a-z, 0-9, ' ', '-' and '_', zero padded; no two of
//          one engine alike
//   text   the sound's file, `bytes` long: one JSON object as the unit writes a synth sound, with "type": "dsynth",
//          "knobs" eight whole numbers from 0 to 32767 (the knob words as the unit keeps them: value 1 to 8 of the
//          engine at the top of each knob's travel is 32767), and only the members the unit's own sounds hold (from base
//          89 the base's op1f_effect, op1f_lfo and op1f_more too: see "Base 89" at the end); the
//          base adds "op1f_engine" with the engine's name at the top when it is missing. At most OP1F_ENGINE_SOUND_MOST
//          bytes. A text the base cannot hold to this is not written, with a line, and the engine runs
struct Op1fSound { char name[24]; const char* text; unsigned bytes; };   // 32 bytes

// A synth engine: what its ask points at.
//   head         level 5's head: `name` is what the engine list and the sound list's folder show (1 to 15 characters
//                of a-z, 0-9, ' ', '-' and '_': no name of the unit's own engines, nor "sampler" or "fazer", and none
//                an earlier pack registered); `flags` OP1F_ENGINE_...; `shown(where, how)` is told when the engine's
//                page comes on the screen and goes: `where` the slot whose page is up, `how` OP1F_SHOWN_UP, with
//                OP1F_SHOWN_OFF while the engine is switched off for its cost, and 0 when the page leaves the screen
//   cycles       what one call of `render` takes at most, for one voice, 1 to OP1F_ENGINE_CYCLES_MOST. The base times
//                every call, interrupts served during it included. From base 76 an engine is switched off for no
//                declared cost: only when the unit's sound runs out of time and this engine grew or took the most, or when
//                one render takes more than OP1F_ENGINE_OFF (bases 75 and before: also more than twice this and more
//                than this and OP1F_STAGE_CYCLES_SPARE in OP1F_STAGE_OVER_CALLS calls within one second); then until
//                the next start, and its sounds are then silent
//   voice_bytes  the working memory one voice needs, 0 to OP1F_ENGINE_VOICE_MOST: 0 for none. The base gives six, one a
//                voice, at its first frame, from level 6's memory and inside its limits (the six together count as one
//                ask), cleared, never given back. Refused, the engine's sounds are silent, with a line, and its page
//                says so. A table every voice shares (a wavetable) is the pack's own data, or an ask of kind
//                OP1F_ASK_MEMORY
//   voice_align  where each voice's memory begins: on a multiple of it, a power of two from 4 to OP1F_MEMORY_ALIGN_MOST
//   render       the engine, called once a block for each voice that sounds, on the audio thread. Not 0
//   reset        called on the display thread at the frame after a voice was handed to the engine, before that voice's
//                next `render`: the slot, the voice and its working memory. Until it has returned, the voice is
//                silent. 0 for none: OP1F_VOICE_FRESH then says it in the voice's next block, which renders at once.
//                An engine whose voice holds much (a string's delay line) clears it here
//   count        how many values follow, 1 to OP1F_ENGINE_VALUES_MOST: values 1 to 4 are turned by knobs 1 to 4 (blue,
//                ochre, grey, red) on T1, values 5 to 8 by the same knobs with shift
//   params       the values (level 8's Op1fParam): each value's name, its range in the pack's own numbers, and its value
//                when the owner picks the engine. The base maps a value onto the unit's own knob both ways: the
//                knob's whole travel is the value's whole range
//   sounds       how many of the engine's own sounds follow, 0 to OP1F_ENGINE_SOUNDS_MOST
//   sound        the sounds, or 0 for none
// The engine names no address of the unit's and changes no place of the firmware. It needs op1f_level_9.
struct Op1fEngine {
    Op1fKindHead head;                                              // +0
    unsigned cycles;                                                // +28
    unsigned voice_bytes, voice_align;                              // +32, +36
    void (*render)(const Op1fVoiceBlock* now);                      // +40
    void (*reset)(unsigned slot, unsigned voice, void* state);      // +44
    unsigned count;                                                 // +48
    Op1fParam params[OP1F_ENGINE_VALUES_MOST];                      // +52
    unsigned sounds;                                                // +276
    const Op1fSound* sound;                                         // +280
};   // 284 bytes at level 9

#ifdef __GNUC__
#define OP1F_PLACE_IN(type, field) __builtin_offsetof(type, field)
#else
#include <stddef.h>
#define OP1F_PLACE_IN(type, field) offsetof(type, field)
#endif
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4, "a card is laid out for words and addresses of four bytes, as the unit's are");
// Level 3's sizes of what a frame function is handed and of a card are held by the places of level 4's words behind
// them: `canvas` at +36 is level 3's 36 bytes, `asks` at +56 a card of level 3's 56.
static_assert(sizeof(Op1fFrame) == 40, "what a frame function is handed is 40 bytes at level 4");
static_assert(OP1F_PLACE_IN(Op1fFrame, popup) == 24 && OP1F_PLACE_IN(Op1fFrame, page) == 28 && OP1F_PLACE_IN(Op1fFrame, disk) == 32,
              "levels 1 and 2's 32 bytes stand as they were, and the disk behind them");
static_assert(OP1F_PLACE_IN(Op1fFrame, canvas) == 36, "level 3's 36 bytes stand as they were, and the canvas behind them");
// Level 2's size of what an input function is handed is held by the place of level 4's `thread` behind it.
static_assert(sizeof(Op1fInput) == 40 && OP1F_PLACE_IN(Op1fInput, record) == 32, "what an input function is handed is 40 bytes at level 4");
static_assert(OP1F_PLACE_IN(Op1fInput, thread) == 36, "level 2's 36 bytes stand as they were, and the thread behind them");
static_assert(sizeof(Op1fFolder) == 36, "a folder of a card's list is 36 bytes");
static_assert(sizeof(Op1fAsk) == 12, "an ask is 12 bytes");
static_assert(sizeof(Op1fCard) == OP1F_CARD_LEVEL_4_BYTES, "a card of level 4 is 64 bytes");
static_assert(OP1F_PLACE_IN(Op1fCard, frame) == 32, "a card's frame function stands at +32");
static_assert(OP1F_PLACE_IN(Op1fCard, pictures) == 36, "a card's directory of pictures stands at +36");
static_assert(OP1F_PLACE_IN(Op1fCard, pick) == 40, "a card's choice among its pictures stands at +40");
static_assert(OP1F_PLACE_IN(Op1fCard, input) == OP1F_CARD_LEVEL_1_BYTES, "a card's input function stands at +44, behind level 1");
static_assert(OP1F_PLACE_IN(Op1fCard, folders) == OP1F_CARD_LEVEL_2_BYTES && OP1F_PLACE_IN(Op1fCard, folder_count) == 52, "a card's folders stand at +48, behind level 2");
static_assert(OP1F_PLACE_IN(Op1fCard, asks) == OP1F_CARD_LEVEL_3_BYTES && OP1F_PLACE_IN(Op1fCard, ask_count) == 60, "a card's asks stand at +56, behind level 3");
static_assert(sizeof(Op1fCardSlot) == 12, "a slot of the list of cards is 12 bytes");
static_assert(sizeof(Op1fCards) == 8 + 12 * OP1F_CARDS_MOST && sizeof(Op1fCards) == 392, "the list of cards is 392 bytes");
static_assert(sizeof(Op1fCard) == OP1F_CARD_LEVEL_5_BYTES, "a card of level 5 is a card of level 4's size, 64 bytes");
static_assert(sizeof(Op1fKindHead) == 28 && OP1F_PLACE_IN(Op1fKindHead, name) == 4 && OP1F_PLACE_IN(Op1fKindHead, flags) == 20 && OP1F_PLACE_IN(Op1fKindHead, shown) == 24,
              "the head of an ask's table is 28 bytes");
static_assert(sizeof(Op1fTick) == 32 && sizeof(Op1fKey) == 32, "a tick and a key are 32 bytes each at level 5");
static_assert(sizeof(Op1fSequencer) == 48 && OP1F_PLACE_IN(Op1fSequencer, tick) == 28 && OP1F_PLACE_IN(Op1fSequencer, playing) == 44,
              "a sequencer's table is 48 bytes at level 5, its functions behind the head");
static_assert(sizeof(Op1fNote) == 24, "a note heard is 24 bytes at level 5");
static_assert(sizeof(Op1fNotes) == 32 && OP1F_PLACE_IN(Op1fNotes, note) == 28, "the table of the notes heard is 32 bytes at level 5");
static_assert(sizeof(Op1fCard) == OP1F_CARD_LEVEL_6_BYTES && sizeof(Op1fCard) == OP1F_CARD_LEVEL_7_BYTES, "a card of level 6 or 7 is a card of level 4's size, 64 bytes");
static_assert(sizeof(Op1fBlock) == 36 && OP1F_PLACE_IN(Op1fBlock, left) == 16 && OP1F_PLACE_IN(Op1fBlock, right) == 20 && OP1F_PLACE_IN(Op1fBlock, period) == 24 &&
              OP1F_PLACE_IN(Op1fBlock, block) == 32, "what a stage is handed is 36 bytes at level 6");
static_assert(sizeof(Op1fStage) == 44 && OP1F_PLACE_IN(Op1fStage, point) == 28 && OP1F_PLACE_IN(Op1fStage, cycles) == 32 && OP1F_PLACE_IN(Op1fStage, memory) == 36 &&
              OP1F_PLACE_IN(Op1fStage, process) == 40, "a stage's table is 44 bytes at level 6, behind the head");
static_assert(sizeof(Op1fMemory) == 36 && OP1F_PLACE_IN(Op1fMemory, bytes) == 28 && OP1F_PLACE_IN(Op1fMemory, align) == 32, "a memory's table is 36 bytes at level 6");
static_assert(sizeof(Op1fPlaces) == 36 && OP1F_PLACE_IN(Op1fPlaces, count) == 28 && OP1F_PLACE_IN(Op1fPlaces, names) == 32, "the table of the places is 36 bytes at level 6");
static_assert(sizeof(Op1fKeptKey) == 36 && OP1F_PLACE_IN(Op1fKeptKey, files) == 32, "a kept member is 36 bytes");
static_assert(sizeof(Op1fKeeps) == 324 && OP1F_PLACE_IN(Op1fKeeps, changed) == 28 && OP1F_PLACE_IN(Op1fKeeps, count) == 32 && OP1F_PLACE_IN(Op1fKeeps, keys) == 36,
              "the table of the values kept is 324 bytes at level 7");
static_assert(OP1F_STAGE_CYCLES_MOST * 3 <= OP1F_STAGE_CYCLES_ALL * 2 && OP1F_STAGE_CYCLES_ALL < OP1F_STAGE_CYCLES_OFF, "a fifth of a block, three tenths, a half");
static_assert(sizeof(Op1fCard) == OP1F_CARD_LEVEL_8_BYTES, "a card of level 8 is a card of level 4's size, 64 bytes");
static_assert(sizeof(Op1fParam) == 28 && OP1F_PLACE_IN(Op1fParam, low) == 16 && OP1F_PLACE_IN(Op1fParam, start) == 24, "a value of an effect is 28 bytes");
static_assert(sizeof(Op1fEffectBlock) == 44 && OP1F_PLACE_IN(Op1fEffectBlock, left) == 12 && OP1F_PLACE_IN(Op1fEffectBlock, values) == 20 &&
              OP1F_PLACE_IN(Op1fEffectBlock, on) == 24 && OP1F_PLACE_IN(Op1fEffectBlock, state) == 40, "what an effect is handed is 44 bytes at level 8");
static_assert(sizeof(Op1fEffect) == 180 && OP1F_PLACE_IN(Op1fEffect, rides) == 28 && OP1F_PLACE_IN(Op1fEffect, cycles) == 44 &&
              OP1F_PLACE_IN(Op1fEffect, state_bytes) == 48 && OP1F_PLACE_IN(Op1fEffect, process) == 56 && OP1F_PLACE_IN(Op1fEffect, reset) == 60 &&
              OP1F_PLACE_IN(Op1fEffect, count) == 64 && OP1F_PLACE_IN(Op1fEffect, params) == 68, "an effect's table is 180 bytes at level 8, behind the head");
static_assert(sizeof(Op1fRackEntry) == 20 && OP1F_PLACE_IN(Op1fRackEntry, effect) == 12, "an entry of the list of effects is 20 bytes at level 8");
static_assert(sizeof(Op1fRackRun) == 36 && OP1F_PLACE_IN(Op1fRackRun, left) == 16 && OP1F_PLACE_IN(Op1fRackRun, values) == 24 &&
              OP1F_PLACE_IN(Op1fRackRun, fresh) == 32, "what a pack hands op1f_rack_run is 36 bytes at level 8");
static_assert((int)OP1F_EFFECT_CYCLES_MOST < (int)OP1F_STAGE_CYCLES_OFF && (int)OP1F_EFFECT_STATE_MOST <= (int)OP1F_MEMORY_MOST, "an effect's limits lie inside level 6's");
static_assert(sizeof(Op1fCard) == OP1F_CARD_LEVEL_9_BYTES, "a card of level 9 is a card of level 4's size, 64 bytes");
static_assert(sizeof(Op1fVoiceBlock) == 52 && OP1F_PLACE_IN(Op1fVoiceBlock, out) == 20 && OP1F_PLACE_IN(Op1fVoiceBlock, state) == 48,
              "what render is handed is 52 bytes at level 9");
static_assert(sizeof(Op1fSound) == 32 && OP1F_PLACE_IN(Op1fSound, text) == 24, "a sound of an engine is 32 bytes");
static_assert(sizeof(Op1fEngine) == 284 && OP1F_PLACE_IN(Op1fEngine, cycles) == 28 && OP1F_PLACE_IN(Op1fEngine, render) == 40 &&
              OP1F_PLACE_IN(Op1fEngine, count) == 48 && OP1F_PLACE_IN(Op1fEngine, params) == 52 && OP1F_PLACE_IN(Op1fEngine, sounds) == 276 &&
              OP1F_PLACE_IN(Op1fEngine, sound) == 280,
              "an engine's table is 284 bytes at level 9");
static_assert((int)OP1F_ENGINE_CYCLES_MOST < (int)OP1F_ENGINE_OFF && (int)OP1F_ENGINE_VOICE_MOST * 6 <= (int)OP1F_MEMORY_MOST, "an engine's limits lie inside level 6's");

// op1f_text_set's alignment (level 4): the text begins at the placeholder's left (OP1F_LEFT), is centred on it
// (OP1F_CENTRE), or ends at its right (OP1F_RIGHT).
enum { OP1F_LEFT = 0, OP1F_CENTRE = 1, OP1F_RIGHT = 2 };

// A colour for the op1f_paint_ helpers, from its red, green and blue, each 0 to 255: the display's sixteen bits a
// pixel, five of red, six of green, five of blue. The unit's own colours are the field palette's; its knobs, for
// instance, blue OP1F_COLOUR(0x3c, 0x60, 0x87), ochre OP1F_COLOUR(0x8a, 0x65, 0x3c), grey OP1F_COLOUR(0xa2, 0xa4, 0xa6)
// and red OP1F_COLOUR(0xe5, 0x28, 0x17): take them, and their light and dark ones, from the unit's own palette.svg.
#define OP1F_COLOUR(r, g, b) ((((unsigned)(r) & 0xf8u) << 8) | (((unsigned)(g) & 0xfcu) << 3) | (((unsigned)(b) & 0xffu) >> 3))

// What the base offers a pack with a card. Each is a name the pack needs once it calls it, and the loader joins it
// to the base's function. Every one of these names sorts behind op1f_level_1 to op1f_level_8, and the loader looks
// for a pack's needed names in their order: a pack whose base is too old is left out for the mark, which says what is
// missing, not for a helper.

// A line on the unit's log. `level`: 1 an error, 2 a warning, 3 for information. `file`: a source path; the log
// shows the name between its last slash and its dot in front of the line, and a bare word shows nothing. `line`: a
// number shown with that name. `format` and what follows it: as printf takes them. Answers nothing. From the frame
// function, never from an input function: an input function may run on the audio thread. A line every frame fills
// the log.
extern "C" void op1f_log(int level, const char* file, int line, const char* format, ...) OP1F_NAMED("op1f_log");

// The clock: milliseconds since the base's first frame. It moves once a frame. From any thread.
extern "C" unsigned op1f_ms() OP1F_NAMED("op1f_ms");

// The document of one of the firmware's screens, by the screen's number: the picture the firmware made for that
// screen, whose parts the next three work on. Answers 0 for a number outside 1 to 85, for a number no screen has,
// and for a screen that has no document yet: ask again at a later frame. Display thread.
extern "C" void* op1f_screen(int number) OP1F_NAMED("op1f_screen");

// A part of a document, by the name it has in the picture (its id). Answers the part, or 0 when the document has
// none of that name; 0 too for no document or no name. Display thread.
extern "C" void* op1f_node(void* document, const char* name) OP1F_NAMED("op1f_node");

// A part shown (`on` not 0) or hidden (0), with everything inside it. `part` is one op1f_node answered, never 0.
// Answers nothing. Display thread.
extern "C" void op1f_show(void* part, int on) OP1F_NAMED("op1f_show");

// A part moved, turned or scaled: its matrix set. `matrix` is nine whole numbers in 1024ths, [a, b, 0, c, d, 0,
// e, f, 1024]: the six numbers of a picture's matrix(a b c d e f), so [1024, 0, 0, 0, 1024, 0, 1024 x, 1024 y,
// 1024] is a move of x and y pixels. `part` is one op1f_node answered, never 0. Answers nothing. Display thread.
extern "C" void op1f_move(void* part, const int* matrix) OP1F_NAMED("op1f_move");

// One of the pack's own pictures, by its name in the pack's own directory and nobody else's, made into a document
// as the firmware makes one of a file. `card` is the pack's own card, one the base has in use. Answers the
// document, or 0 when the card is not in use, the pack carries no picture of that name, or it could not be made.
// Ask once for a picture and keep the answer, also where the answer was 0: each call for a picture the pack
// carries reads the pack's file and takes memory, and one that cannot be made is an error line on the log at
// every call. The base keeps the first eight documents a card made: those are the ones op1f_page_open and
// op1f_text take. Display thread.
extern "C" void* op1f_picture(const Op1fCard* card, const char* name) OP1F_NAMED("op1f_picture");

// The count of the pictures the base has served from the packs' files since the start: each picture a screen of the
// firmware or a pack asked for that a pack's file answered and the firmware's parser took. It only grows. A word a
// pack may read, from any thread, for a line of its own; never write it. A pack that reads it may ask for it weakly,
// so that it runs under a base that does not offer it.
extern "C" unsigned op1f_svg_served OP1F_NAMED("op1f_svg_served");

// Level 2. The pack's page opened, in the mode the unit is in, with a document op1f_picture made: the base shows it
// from the next frame on, in place of whatever the mode would show, until it is closed. `card` is the pack's own
// card, one the base has in use; a pack with no input function may open a page too, from its frame function, and
// the keys then go on to the firmware as they always did. The page opened last is the one shown: another
// pack's page that was open is closed. The page is closed when the mode changes and by op1f_page_close. Answers
// not 0 when the base took the request, 0 when it did not (no such card, no document, the base not ready yet). A
// request taken can still be dropped before the page is ever shown, with no line: when the mode changes before the
// base's next frame. The frame's `page` is what says the page shows. `document` must be one op1f_picture made for
// this card: since
// level 3 the base answers 0 for any other. From the frame function or the input function. The document stays the
// pack's: the base never frees it, and the pack may dress it at every frame, shown or not.
extern "C" int op1f_page_open(const Op1fCard* card, void* document) OP1F_NAMED("op1f_page_open");

// Level 2. The pack's page closed, when it is the one open; nothing otherwise. The mode's own screen comes back.
// From the frame function or the input function. From level 4's base on, a close is seen by the firmware's next
// request for a screen, so the mode's own screen is back at the next frame; and where the page lay over another shown
// with op1f_page_show, that page shows again in its place. From base 26 on, a page that stays with its mode
// (OP1F_PAGE_STAYS) is closed by it in any mode, the one it waits for or another.
extern "C" void op1f_page_close(const Op1fCard* card) OP1F_NAMED("op1f_page_close");

// Level 4. The pack's page shown, in the mode the unit is in, over whatever page was there: pages stack. When the
// page on top closes (op1f_page_close by its pack), the page under it shows again; a mode change closes them all (but
// from base 26 on the page on top when it was asked with OP1F_PAGE_STAYS, below).
// A page opened with
// op1f_page_open behaves as it always did: a page shown over it closes it. `document` is one this card made with
// op1f_picture, or 0 for the base's own blank page: black, the whole screen, for a pack that paints its page itself
// on the frame's `canvas`; the same page for every pack, and its text is not a pack's to set. `flags` is 0, or from
// base 26 on OP1F_PAGE_STAYS (below); a base before 26 knows no flag. Answers 1 when the base took the request, 0 when
// it did not: the card not in use, a document this card did not make, a flag the base does not know, or the blank
// page not to be made (the log says so once). Taken is not shown: the frame's `page` says it. From the frame function
// or the input function.
extern "C" int op1f_page_show(const Op1fCard* card, void* document, unsigned flags) OP1F_NAMED("op1f_page_show");

// A flag of op1f_page_show (from base 26 on; any pack may ask it, and it needs no mark).
//   OP1F_PAGE_STAYS  the page stays with its mode. When the unit goes to another mode the page is not closed: its
//                    document stays under the screen the base lends, and when the unit comes back to the page's mode
//                    the firmware's own request for a screen shows the page at once, with no frame of the mode's own
//                    screen between (the synth key back from the mixer shows the page, not the synth's first page).
//                    While the unit is in another mode the frame's `page` is 0, and keys and knobs go as they go with
//                    no page. While it waits in another mode and anything else takes the lent screen (another
//                    pack's page, or a page standing in for a screen of the firmware, level 5), from base 27 on it is
//                    set aside, not closed: when that page goes it waits for its mode again, and the unit coming back
//                    to its mode shows it at once, straight from the other page too. (Base 26 closed it then.) It is
//                    closed, with a line on the log:
//                      by its pack, op1f_page_close, in any mode, waiting or set aside;
//                      when the instrument the unit is on (the synth or the drum) has changed while it waited: a page
//                        of the synth's does not come back after the drum;
//                      from base 27 on, when it is set aside and another page that stays is set aside in its place.
//                    One page stays at a time: the page shown when the mode changes, if it was asked with the flag.
//                    The pages kept under it close then, as always; a page shown over it in its own mode lies over it
//                    as over any page, and it is the page on top when the mode changes that stays. The base's top page
//                    (which asks the owner to confirm something) lies over it and leaves it as it found it. A page its
//                    own pack asks for while it waits (with this function or op1f_page_open) is the pack's page from
//                    then on, in the mode the unit is in, and stays with that mode only if asked with the flag. A page
//                    asked without the flag closes when the mode changes, as it always did.
// A base before 26 answers 0 for any flag and takes nothing: a pack that may run on such a base asks again without the
// flag when it is answered 0; its page then closes when the mode changes, and the pack asks for it again when the unit
// is back in the mode (at its first frame there, not after some frames, so that the mode's own screen shows for one
// frame and no more).
enum { OP1F_PAGE_STAYS = 1 };

// Level 3. The path on the unit's disk of a file of one of the pack's folders (`name`), or of the folder itself
// (`name` 0: with the slash behind), written into `out` with its end. Answers the path's characters, or less than
// 0: OP1F_NO_FOLDER, OP1F_BAD_NAME, OP1F_TOO_LARGE (`room` too small; nothing written). For a line on the log or a
// page; the helpers below take the folder and the name, never a path. From any thread, once the base's first frame
// has made the folders.
extern "C" int op1f_path(const Op1fCard* card, unsigned folder, const char* name, char* out, unsigned room) OP1F_NAMED("op1f_path");

// Level 3. The names of the files in one of the pack's folders, in the order the disk lists them: each name and a
// zero behind it, one after another in `names`, as many as fit whole in `room`. Folders inside the folder and names
// that begin with a dot are left out, and so is a name of more than thirty-nine characters. Answers how many names
// it wrote, or less than 0: OP1F_NOT_NOW, OP1F_NO_FOLDER, OP1F_FAILED. From the pack's own frame function only.
extern "C" int op1f_list(const Op1fCard* card, unsigned folder, char* names, unsigned room) OP1F_NAMED("op1f_list");

// Level 3. A file of one of the pack's folders read whole into `buffer`. Answers the bytes read (0 for an empty
// file), or less than 0: OP1F_NO_FILE (no line), OP1F_TOO_LARGE (the file has more than `room` bytes: nothing is
// read), OP1F_NOT_NOW, OP1F_NO_FOLDER, OP1F_BAD_NAME, OP1F_FAILED. From the pack's own frame function only.
extern "C" int op1f_read(const Op1fCard* card, unsigned folder, const char* name, void* buffer, unsigned room) OP1F_NAMED("op1f_read");

// Level 3. `bytes` bytes of `data` written as a file of one of the pack's folders, in place of what the file held,
// or as a new file. Answers `bytes` when the file landed (its size held afterwards), or less than 0: OP1F_NOT_NOW
// (also while the disk mode is open), OP1F_NO_FOLDER, OP1F_BAD_NAME, OP1F_FAILED (the line says which step: the
// temporary file opened, written, renamed over the pack's file, or the size afterwards). From the pack's own frame
// function only. At most a megabyte.
extern "C" int op1f_write(const Op1fCard* card, unsigned folder, const char* name, const void* data, unsigned bytes) OP1F_NAMED("op1f_write");

// Level 4. A file of one of the pack's folders taken off the disk. Answers 0 when the file is gone, or less than 0:
// OP1F_NO_FILE (the folder held no file of that name), OP1F_NOT_NOW (not from the pack's own frame function, or the
// disk mode is open), OP1F_NO_FOLDER, OP1F_BAD_NAME, OP1F_FAILED (the disk did not take it off; the line says so).
// From the pack's own frame function only.
extern "C" int op1f_remove(const Op1fCard* card, unsigned folder, const char* name) OP1F_NAMED("op1f_remove");

// Level 3. A text written into a part of a document op1f_picture made (any card's, one the base keeps): the part, a
// placeholder group of the pack's picture (above), becomes a text at its first use and stays one; the text is set
// again only when it changed. `width`: the text is shortened with a mark where it is wider than so many pixels, 0
// for the screen's width. An empty text shows nothing. Answers 1 when the text is in place, 0 when it is not: no
// such document or part, a part that is no group with a stroke, the base's room for texts full (sixty-four on a base
// of level 3; on a base of level 4, 256 for one pack and 512 for all), or a call that did not come from a frame
// function. From a frame function only. On a base of level 4 it is op1f_text_set with OP1F_LEFT.
extern "C" int op1f_text(void* document, const char* part, const char* text, int width) OP1F_NAMED("op1f_text");

// Level 4. op1f_text with an alignment: `align` OP1F_LEFT (the text begins at the placeholder's left), OP1F_CENTRE
// (centred on it) or OP1F_RIGHT (it ends at its right). A part's alignment is the one of its first use: a later call
// with another alignment sets the text and keeps the first alignment, and the log says so; a pack that wants a part
// in two alignments uses two placeholders. Answers as op1f_text, and 0 for any other `align`. From a frame function
// only.
extern "C" int op1f_text_set(void* document, const char* part, const char* text, int width, unsigned align) OP1F_NAMED("op1f_text_set");

// Level 4. The width in pixels of the text a part holds, as it was laid out: 0 for an empty text, -1 when no text of
// that part was made (by op1f_text or op1f_text_set). The width is the letters' own, without their stroke: a text
// of one upright stroke measures 0. From a frame function only.
extern "C" int op1f_text_width(void* document, const char* part) OP1F_NAMED("op1f_text_width");

// Level 4. The text a part became, as a part: op1f_move moves it, op1f_show shows and hides it. Answers 0 when no
// text of that part was made. A text moved by a matrix needs nothing more. From a frame function only.
extern "C" void* op1f_text_node(void* document, const char* part) OP1F_NAMED("op1f_text_node");

// Level 4: painting on the frame's picture. `canvas` is the frame's `canvas`, handed in the same call; the picture is
// 480 pixels wide and 224 tall, x from the left and y from the top, and everything is cut where it leaves it. A
// colour is OP1F_COLOUR's, its low sixteen bits used. Each helper paints only from the pack's own frame function and
// with this frame's canvas: any other call paints nothing and is counted, and the base says the count on the log by
// the pack's name. A `canvas` of 0 (the frame offers none) paints nothing and is not counted.

// A filled box, `w` pixels wide and `h` tall, its top-left at (x, y). Nothing for a `w` or an `h` of 0 or less.
extern "C" void op1f_paint_box(void* canvas, int x, int y, int w, int h, unsigned colour) OP1F_NAMED("op1f_paint_box");

// A line from (x0, y0) to (x1, y1), both ends painted, drawn with a square pen `width` pixels wide (1 to 16) whose
// middle follows the line. Nothing for another width, and nothing for an end outside -32,768 to 32,767.
extern "C" void op1f_paint_line(void* canvas, int x0, int y0, int x1, int y1, int width, unsigned colour) OP1F_NAMED("op1f_paint_line");

// A block of pixels put at (x, y): `w` by `h` pixels of sixteen bits, row by row from the top, `stride` pixels from
// the start of one row to the start of the next. A pixel equal to `key` (0 to 65,535) is left out, so that what lies
// under it shows; a `key` of -1 leaves none out. Nothing for a `w` or an `h` of 0 or less or more than 480, for
// `pixels` 0, or for another key.
extern "C" void op1f_paint_block(void* canvas, int x, int y, int w, int h, const unsigned short* pixels, int stride, int key) OP1F_NAMED("op1f_paint_block");

// A colour laid over what is there through a block of cover, its top-left at (x, y): `w` by `h` bytes, row by row from
// the top, `stride` bytes from the start of one row to the start of the next, each saying how much of `colour` lies
// over its pixel, 0 none and 255 all, so that a pack paints letters and shapes with soft edges of its own. Each of the
// pixel's three parts is mixed by itself: the part + (((the colour's part - the part) x weight) >> 8), the weight being
// the cover + (cover >> 7), 0 to 256; 0 leaves the pixel as it is and 255 gives the colour exactly. Nothing for a `w`
// or an `h` of 0 or less or more than 480, or for `cover` 0.
extern "C" void op1f_paint_mask(void* canvas, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned colour) OP1F_NAMED("op1f_paint_mask");

// A text in the base's own font, its top-left at (x, y): seven pixels tall and five wide a character, with one
// pixel of space after each but the last, every pixel of the font a square of `scale` by `scale` (1 to 8). The
// characters are the plain ones, capitals and small letters, digits and signs; any other is a question mark. At most
// 128 characters; the rest is not painted. Answers the width in pixels the text takes, (6 x characters - 1) x scale,
// the same whether it was painted, cut or not painted at all, so that a pack measures a text with it; 0 for no text,
// an empty one or a scale outside 1 to 8.
extern "C" int op1f_paint_text(void* canvas, int x, int y, const char* text, unsigned colour, int scale) OP1F_NAMED("op1f_paint_text");

// Level 5: notes out, for a pack with a sequencer. `card` is the pack's own card.

// A note begun on the instrument the unit is on, as a key does, and sent out over MIDI on the unit's own MIDI
// settings unless `flags` says OP1F_NOTE_NO_MIDI. `note` 0 to 127, `velocity` 1 to 127. Only from the pack's `tick`,
// `key`, `run`, `octave` and its input function, while the base is calling them, and only while the instrument the
// unit is on is one whose chosen sequencer is this card's: any other call plays nothing and is counted, and the base
// says the count on the log by the pack's name. Never from the frame function, and never from a `note` of the notes
// heard. The base keeps a list of the notes a pack began on each instrument; when the sequencer stops (switched off,
// another chosen, the unit changing instrument) it ends every one the pack left, once the pack's `run` has come back.
// Answers 1 when the note was handed on, 0 when not: the card not in use, a note above 127, a velocity of 0 or above
// 127, a note this pack already has sounding (end it first), or a call from elsewhere. Handed on is not heard: the
// synth has six voices and a seventh note takes one of them, and while a sound is being loaded the instrument plays
// nothing. A note a pack began is not moved by the octave keys: a pack that wants its notes to follow ends and begins
// them in `octave`.
extern "C" int op1f_note_on(const Op1fCard* card, unsigned note, unsigned velocity, unsigned flags) OP1F_NAMED("op1f_note_on");

// A note this pack began ended. From the same calls as op1f_note_on. Answers 1 when the end was handed on, 0 when
// not: the card not in use, a note this pack has not sounding, or a call from elsewhere. While a sustain pedal is
// held the instrument may let the note ring until the pedal comes up; for the base it has ended.
extern "C" int op1f_note_off(const Op1fCard* card, unsigned note, unsigned flags) OP1F_NAMED("op1f_note_off");

// A sounding note of this pack's moved in pitch, on the synth: `cents` hundredths of a semitone, up for more than 0
// and down for less, -4800 to 4800 (beyond: the nearer of the two), 0 back to the note itself. The note keeps its
// number: it is ended with op1f_note_off as it was begun. Where the instrument plays the same note for a key as well,
// that one moves with it. From the same calls as op1f_note_on. Answers 1 when the pitch was set, 0 when not: the unit
// is not on the synth, a note this pack has not sounding, or a call from elsewhere.
extern "C" int op1f_note_bend(const Op1fCard* card, unsigned note, int cents) OP1F_NAMED("op1f_note_bend");

// Level 5, from base 51. A note begun at a pitch: op1f_note_on with the note's pitch handed over, `cents` from its own
// pitch as op1f_note_bend takes them (-4800 to 4800, beyond: the nearer of the two). The pitch goes to the unit's
// note-on with the note, rather than behind it as a bend, which a note that did not get a free voice can lose. 0 hands
// over the note's own pitch from the table. The same checks, list, counts and answers as op1f_note_on; on the drum a
// base 51 to 68 answers 0 and plays nothing, and from base 69 it plays the pad (section "Base 69"). The note keeps its
// number: end it with op1f_note_off; op1f_note_bend moves it as any other on the synth. Under an older base a pack that
// calls it is left out ("nobody offers the name it needs").
extern "C" int op1f_note_on_at(const Op1fCard* card, unsigned note, unsigned velocity, unsigned flags, int cents) OP1F_NAMED("op1f_note_on_at");

// The mark of a base that offers op1f_note_on_at (a constant 1), for a pack that would rather need the part by its
// mark, as the other parts after level 10 are needed. The call is a needed name by itself.
extern "C" const unsigned op1f_note_at_1 OP1F_NAMED("op1f_note_at_1");

// Level 5. The clock's count set back to its start, as the firmware's own sequencers do when a first key goes down,
// where the firmware allows it (not while a clock from outside leads). From the same calls as op1f_note_on, with the
// same refusals. Answers 1 when it was set back, 0 when not. The next tick's `pulse` starts again and its `jumped`
// says so; its `count` goes on.
extern "C" int op1f_seq_restart(const Op1fCard* card) OP1F_NAMED("op1f_seq_restart");

// Level 5. A short section in which nothing else of the unit runs: for what a pack shares between its calls on
// different threads (a queue its `key` fills and its `tick` empties). op1f_mask answers what op1f_unmask must be
// handed. A few microseconds between the two, and never a call of the base's or a wait inside. From any thread.
extern "C" unsigned op1f_mask() OP1F_NAMED("op1f_mask");
extern "C" void op1f_unmask(unsigned was) OP1F_NAMED("op1f_unmask");

// Level 5. The document that stands in for the firmware's screen of one of the pack's asks while that screen would be
// up (a sequencer: the sequencer's screen of an instrument whose chosen sequencer it is): one this card made with
// op1f_picture, or 0 for the base's blank page, on which the pack paints from its frame function. `ask` is the ask's
// number in the card's list, from 0. It takes effect at the next frame and stands until it is called again with
// another document, whatever the page does in between; which instrument's screen the page stands in for at a moment
// is what the ask's `shown` says in `where`. Until a pack calls it, the base's blank page stands in with the ask's
// name on it. The pack does not open
// or close this page: the base does, and the ask's `shown` says when it is on the screen. A page a pack shows over it
// (op1f_page_show) lies over it, and it shows again when that one closes. While it is on the screen the frame's `page`
// is this card, and every key and knob is offered to this pack's input function first, as for any page. While the
// unit's own notice lies over it (the ask's `shown` says OP1F_SHOWN_COVERED) the page stays and its pack paints as
// usual; from base 27 on the base darkens the frame and draws the notice over it (base 26 put a page of its own that
// draws nothing in its place). Answers 1, or 0: the card not in use, no such ask of a kind with a page, a document
// this card did not make, or a call that did not come from the pack's frame function. From the frame function.
extern "C" int op1f_page_stand_in(const Op1fCard* card, unsigned ask, void* document) OP1F_NAMED("op1f_page_stand_in");

// Level 6. Whether the base calls one of the pack's stages: 1 when it does, 0 when it does not: the ask was left aside
// at the start, it waits for its memory, its memory was refused, it was switched off, or it is no stage of a card the
// base has in use. `ask` is the ask's number in the card's list, from 0. From any thread.
extern "C" int op1f_stage(const Op1fCard* card, unsigned ask) OP1F_NAMED("op1f_stage");

// Level 6. The memory an ask of kind OP1F_ASK_MEMORY was given, cleared to 0 and on its alignment; or 0: not handed
// over yet (the base clears it over the frames after its first), refused, or no such ask of a card the base has in
// use. `ask` is the ask's number in the card's list, from 0. Once it answers a block it always answers the same
// block. From any thread, the audio thread among them. Each call looks through the cards: a stage asks until it is
// answered and then keeps the block, rather than asking at every block.
extern "C" void* op1f_memory(const Op1fCard* card, unsigned ask) OP1F_NAMED("op1f_memory");

// On-demand working memory. All calls are confined to the card's frame
// function. Request once (same size and alignment rules as a memory ask).
// A positive ticket reserves a block. Poll ready in later frames for its
// zeroed address. Release may also cancel a request while it is clearing.
// Before release, detach every reader, including audio callbacks. The ticket
// and address expire together. See docs/level-6.md for errors and reuse.
enum { OP1F_DYNAMIC_BLOCKS_MOST = 64, OP1F_MEMORY_PAGE_BYTES = 1 << 20, OP1F_MEMORY_PAGE_ALIGN = 32 };
extern "C" const unsigned op1f_memory_dynamic_1 OP1F_NAMED("op1f_memory_dynamic_1");
extern "C" int op1f_memory_request(const Op1fCard* card, unsigned bytes, unsigned align) OP1F_NAMED("op1f_memory_request");
extern "C" void* op1f_memory_ready(const Op1fCard* card, int ticket) OP1F_NAMED("op1f_memory_ready");
extern "C" int op1f_memory_release(const Op1fCard* card, int ticket) OP1F_NAMED("op1f_memory_release");

// Optional short cache. Park a ready block only after detaching all readers.
// On success the address expires immediately. Resume within two seconds for
// a fresh ticket to the same data, 0 on eviction or expiry, negative on error.
extern "C" int op1f_memory_park(const Op1fCard* card, int ticket) OP1F_NAMED("op1f_memory_park");
extern "C" int op1f_memory_resume(const Op1fCard* card, int ticket) OP1F_NAMED("op1f_memory_resume");

// One independent page per active track, channel or work item.
static inline int op1f_memory_page(const Op1fCard* card) {
    return op1f_memory_request(card, OP1F_MEMORY_PAGE_BYTES, OP1F_MEMORY_PAGE_ALIGN);
}

// Level 7. The text of a value the pack keeps: `where` OP1F_KEEP_SYNTH, OP1F_KEEP_DRUM or
// OP1F_KEEP_TAPE, `which` the slot (0 for the tape), `key` one of its ask's keys. Writes the value's JSON text, ended
// with a zero, into `out`, and answers its bytes; or less than 0: OP1F_NO_FILE (no value there), OP1F_TOO_LARGE (`room`
// is too small; nothing written), OP1F_NOT_NOW (not from the pack's frame function), OP1F_BAD_NAME (a key the pack's
// ask does not list for that kind of file). From the pack's own frame function only.
extern "C" int op1f_value_get(const Op1fCard* card, unsigned where, unsigned which, const char* key, char* out, unsigned room) OP1F_NAMED("op1f_value_get");

// Level 7. A value set (`text`, a JSON text of at most OP1F_VALUE_MOST bytes), or taken away (`text` 0). It is written
// at the unit's next save of that sound or tape, and kept for the slot across a start. A value taken away is not
// written again; a preset of the drum or the synth sampler that held it keeps what it held. Answers 0, or less than 0:
// OP1F_BAD_VALUE (not JSON, or a kind of value the base cannot write), OP1F_TOO_LARGE (a text longer than
// OP1F_VALUE_MOST, or the slot's or the tape's room for values, 4 KiB, would be passed), OP1F_NOT_NOW (not from the
// pack's frame function; or (from base 27 on) for the tape, a tape was loaded and the pack has not been told yet (try
// again at the next frame: `changed` tells the load first); or another thread wrote the slot meanwhile), OP1F_BAD_NAME.
// From the pack's own frame function only.
extern "C" int op1f_value_set(const Op1fCard* card, unsigned where, unsigned which, const char* key, const char* text) OP1F_NAMED("op1f_value_set");

// Level 8. The value `index` (0 to count - 1) of this pack's effect (its ask `ask`) at `place`, in the pack's own
// numbers, into `out`. Answers 0, or less than 0: OP1F_NOT_HERE (that place does not ride this effect now),
// OP1F_BAD_NAME (no such ask of kind OP1F_ASK_EFFECT, or no such value), OP1F_NOT_NOW (not from the pack's frame
// function or its input function). From the frame function and the input function.
extern "C" int op1f_param_get(const Op1fCard* card, unsigned ask, unsigned place, unsigned index, int* out) OP1F_NAMED("op1f_param_get");

// Level 8. The value set: held to its range, mapped onto the unit's own knob and written as the knob would write it,
// so that the sound plays it at the next block and the unit's own save keeps it. A place of a sound also keeps it in
// the sound itself; the master, in the base's store. Answers 0, OP1F_NOT_HERE, OP1F_BAD_NAME, or OP1F_NOT_NOW (not
// from the pack's frame function). From the frame function only: an input function notes the turn it takes and the
// frame function sets the value.
extern "C" int op1f_param_set(const Op1fCard* card, unsigned ask, unsigned place, unsigned index, int value) OP1F_NAMED("op1f_param_set");

// Level 8. The effect a place of the unit's rides now (a sound's slot, 0 to 15, or OP1F_PLACE_MASTER): its id in the
// list (an entry's `id`), or 0 when the place plays one of the unit's own effects or none. Any pack may ask it: a page
// that shows a sound's effect names it. From the frame function and the input function.
extern "C" unsigned op1f_rack_at(const Op1fCard* card, unsigned place) OP1F_NAMED("op1f_rack_at");

// Level 8. The list of every effect the packs registered, the base's, the same from the first frame to the end:
// `count` set to how many entries it holds (0 to OP1F_EFFECTS_MOST; a base before 49 holds 16 at most, so a pack reads
// `count` and keeps no copy sized by this number). Answers the first entry, or 0 when no effect is registered (or
// `card` is not one the base uses). From the frame function and the input function. Any pack may read it: a pack that
// offers effects of its own (a chain, a lane) offers these beside them.
extern "C" const Op1fRackEntry* op1f_rack_list(const Op1fCard* card, unsigned* count) OP1F_NAMED("op1f_rack_list");

// Level 8. An instance of the effect `id` made ready at the pack's own place `which` (0 to OP1F_RACK_PLACES - 1, a
// place of the pack's own: a wagon, a lane), so that op1f_rack_run can run it there. The first time a place asks for an
// effect, the effect's working memory is taken (level 6's machinery and limits) and cleared over the frames that
// follow; it is kept for that place and that effect (base 38: until no place of any pack has run it for two frames;
// then the next place that asks may take it over, the same effect first, its memory cleared again over the frames, and
// OP1F_NOT_NOW meanwhile; 64 at most for all packs), and taken again when the place asks for it again. When the place
// held another effect, or none, the effect's `reset` is called for it first (the
// display thread). Answers 0 when the instance is ready, OP1F_NOT_NOW while its memory is being made ready (ask again
// at the next frame), OP1F_BAD_NAME (no such effect), OP1F_TOO_LARGE or OP1F_FAILED (its memory was refused: a line
// says why; the place stays dry), or OP1F_NOT_HERE (the effect was switched off for its cost at that place; from base
// 38 the place gets another go when it asks for another effect and then this one again, or asks for it again after
// neither asking for it nor running anything there for more than two frames). From the
// frame function only. Asking again with the same effect each frame costs a few comparisons.
extern "C" int op1f_rack_ready(const Op1fCard* card, unsigned which, unsigned id) OP1F_NAMED("op1f_rack_ready");

// Level 8. The effect `run->id` run once at the pack's place `which`, on the pack's buffers, from the pack's own sound
// work on the audio thread: the effect's `process` is called with a block whose `place` is OP1F_PLACE_HOSTED + `which`
// and whose `state` is that place's instance. Timed and held to the effect's declared cost as a place of the unit's
// is; switched off at that place when it goes over (a line at the next frame), until it is picked there again after
// another or after a pause in the place's asks (base 38; before, until the next start). Answers 0 when it
// ran, or less than 0, the buffers then untouched: OP1F_NOT_HERE (no instance of that effect is ready at that place,
// or it was switched off), OP1F_BAD_NAME (no such effect, or a run that is not in order). It writes no line and waits
// for nothing.
extern "C" int op1f_rack_run(const Op1fCard* card, unsigned which, const Op1fRackRun* run) OP1F_NAMED("op1f_rack_run");

// Base 85: a run switched off, brought back by its host. An effect run at a pack's own place (above) that the base
// switched off (one call over the limit, or, from base 76, the guard of the unit's whole sound) stays off until it is
// picked there again after another, or after a pause in the place's asks. From base 85 a host may show it and bring it
// back at the owner's word, as the base's PERFS page does for every part of a pack (and the unit's own key does for an
// effect at a sound's place or the master's: the base switches the place's effect off there as the owner would).
//   op1f_rack_off   answers 1 while the effect prepared at the host's place `which` (its last op1f_rack_ready there)
//                   is switched off by the base, or marked by the guard to be at its next run; 0 while it runs, or
//                   when nothing is prepared there; OP1F_BAD_NAME (no such card or `which`). It changes nothing and
//                   counts as no ask: the pause rule of op1f_rack_ready does not see it. From the frame function and
//                   the input function.
//   op1f_rack_again gives that effect another go at once: switched off first if the guard marked it, then its `reset`
//                   told at its place and its next run `fresh`, as after a pause in the place's asks; the red box
//                   hears it is back at the next frame, and a line says so. Answers 0 when done or nothing was off;
//                   OP1F_NOT_HERE (nothing prepared at `which`), OP1F_BAD_NAME (no such card or `which`), OP1F_NOT_NOW
//                   (not from the host's frame function). From the frame function only.
// A host that also runs on an older base takes the three names as optional (weak) ones on its own declarations and
// offers nothing of the kind while the mark's address is 0.
extern "C" int op1f_rack_off(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_rack_off");
extern "C" int op1f_rack_again(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_rack_again");

// The mark of a base that carries out op1f_rack_off and op1f_rack_again (a constant 1).
extern "C" const unsigned op1f_rack_back_1 OP1F_NAMED("op1f_rack_back_1");

// Level 8. The places that ride this pack's effect (its ask `ask`) now: bit n for place n (bit 16 the master). From
// the frame function and the input function.
extern "C" unsigned op1f_riding(const Op1fCard* card, unsigned ask) OP1F_NAMED("op1f_riding");

// Level 9. The three helpers above answer for an ask of kind OP1F_ASK_ENGINE as for one of kind OP1F_ASK_EFFECT, the
// place being a synth sound's slot (0 to 7) and the values the engine's (up to eight): op1f_riding answers bit n for
// slot n.

// The mark of a base of level 9 (a constant 9): a pack with an ask of this kind names it, as its card's source does.
extern "C" const unsigned op1f_level_9 OP1F_NAMED("op1f_level_9");

// Level 10. The value `index` (0 to count - 1) of this pack's effect or engine (its ask `ask`) at `place` as the sound
// plays it now, in the pack's own numbers, into `out`: the value the audio last used, with the unit's LFOs (and any
// pack's offsets on the unit's knob words) applied, where op1f_param_get answers the value as set. Where the place has
// not played in the last few blocks (eight; about 12 ms: no voice of a synth sound for an engine; for an effect, its
// sound not the one that plays, or its effect not called), it answers the value as set, as op1f_param_get does.
// Answers 0, or less than 0: OP1F_NOT_HERE (that place does not ride it now), OP1F_BAD_NAME (no such ask of kind
// OP1F_ASK_EFFECT or OP1F_ASK_ENGINE, or no such value), OP1F_NOT_NOW (not from the pack's frame function or its input
// function). From the frame function and the input function. A page that shows its values draws these, and turns them
// with op1f_param_set as before. It waits for nothing and takes no mask.
extern "C" int op1f_param_heard(const Op1fCard* card, unsigned ask, unsigned place, unsigned index, int* out) OP1F_NAMED("op1f_param_heard");

// The mark of a base of level 10 (a constant 10): a pack that calls op1f_param_heard names it.
extern "C" const unsigned op1f_level_10 OP1F_NAMED("op1f_level_10");

// Base 32: options. Up to here every word is base 31's; this part only adds behind it, and a pack built for base 31 or
// earlier is not touched by it.
//
// A pack that has things the owner may want to set (a full-screen drawing on or off, a speed, a number of steps)
// declares them in one ask of kind OP1F_ASK_OPTIONS, on a card of level 6 or later: up to eight options, each a switch
// (off or on), a list of up to eight words or a number, with the one it starts at, and the place it shows in. The base
// keeps the values for the whole unit in a file of its own (user/pf/.options, a line `<pack>/<option>=<value>` each),
// never in the unit's own settings, and hands them to the pack: op1f_option(card, i) from any thread, and `changed` when
// the owner changes one. A pack with a page of its own (`open`) sets its options from its own page with
// op1f_option_set(card, i, position).
//
// Where the owner sees them: in the unit's own settings (shift + COM, then T1), drawn and turned as the unit's own items
// are (the ochre knob picks a line, the red knob changes it; the names ochre, the chosen one light grey, the values
// red):
//   KEYBOARD, SYSTEM, MIDI  an option of that category, after the unit's own lines. The right side shows seven lines in
//                           all, so KEYBOARD takes four of the packs', SYSTEM one, MIDI two, in the order of the packs'
//                           file names; an option that finds its category full shows on its pack's page under PACKS
//                           instead (the log says so)
//   PACKS                   the row the base adds behind the unit's six: its right side lists the packs that have an
//                           option on their page or a page of their own (`open`), a name a line. The ochre knob picks a
//                           pack; its press opens the pack's own page (`open`), or, for a pack without one, shows that
//                           pack's options in the same right side, where the ochre knob picks and the red knob changes.
//                           More than seven lines: the seven around the chosen one
//
// The kind of ask a base 32 knows beside levels 5 to 9's, for a card of level 6 or later. A base that does not know it
// (base 31 or earlier) leaves the ask aside, with its line for kinds it does not know, and uses the card: a pack reads its
// options through op1f_option imported as optional, and takes the first of each where the name is 0.
//   OP1F_ASK_OPTIONS  the pack's options: what `what` points at is an Op1fOptions
enum { OP1F_ASK_OPTIONS = 10 };   // not 9: packs out there ask for options as 10, and 9 is proposed for files per tape

// An option's kind (Op1fOption.kind).
//   OP1F_OPTION_SWITCH  off (0) or on (1); shown "off" and "on"; `count` 2
//   OP1F_OPTION_LIST    one of `count` words (2 to 8), from 0; shown as the word
//   OP1F_OPTION_NUMBER  a whole number from low to high: low and high are signed bytes (-128 to 127, high above low)
//                       in choices[0][0] and choices[0][1]; `count` 0; `first` the starting number's distance from low;
//                       shown as the number
enum { OP1F_OPTION_SWITCH = 0, OP1F_OPTION_LIST = 1, OP1F_OPTION_NUMBER = 2 };
// Where it is kept and where it shows (Op1fOption.where, one byte: the first of each list OR the second).
//   bits 0 to 3, where it is kept: OP1F_OPTION_UNIT the same value whatever the tape (the only place base 32 keeps);
//     OP1F_OPTION_TAPE reserved for a value kept with each tape: base 32 keeps it for the unit
//   bits 4 to 7, its category: OP1F_OPTION_IN_PACKS its pack's page under PACKS, OP1F_OPTION_IN_KEYBOARD,
//     OP1F_OPTION_IN_SYSTEM, OP1F_OPTION_IN_MIDI after the unit's own lines there. A category base 32 does not know
//     shows under PACKS
enum { OP1F_OPTION_UNIT = 0, OP1F_OPTION_TAPE = 1, OP1F_OPTION_KEPT = 0x0f,
       OP1F_OPTION_IN_PACKS = 0x00, OP1F_OPTION_IN_KEYBOARD = 0x10, OP1F_OPTION_IN_SYSTEM = 0x20, OP1F_OPTION_IN_MIDI = 0x30,
       OP1F_OPTION_CATEGORY = 0xf0 };
enum { OP1F_OPTIONS_MOST = 8, OP1F_CHOICES_MOST = 8, OP1F_OPTION_NAME = 16, OP1F_CHOICE_NAME = 8 };
// The two sizes of the table: without `open` (the first packs that asked for options) and with it.
enum { OP1F_OPTIONS_BYTES_FIRST = 708, OP1F_OPTIONS_BYTES = 712 };

// One option: its name (1 to 15 characters, zero padded; the unit shows it in its own capitals), its kind, how many
// choices (2 for a switch, 2 to 8 for a list, 0 for a number), the one it starts at, where it is kept and shows, and
// for a list the words of its choices (1 to 7 characters each), for a number its low and high.
struct Op1fOption {
    char name[OP1F_OPTION_NAME];                        // +0
    unsigned char kind, count, first, where;            // +16
    char choices[OP1F_CHOICES_MOST][OP1F_CHOICE_NAME];  // +20: a list's words; a number's low and high; a switch's zeros
};   // 84 bytes

// The options: what its ask points at; one such ask a card, its `bytes` OP1F_OPTIONS_BYTES (or
// OP1F_OPTIONS_BYTES_FIRST: no `open`). The head's `flags` is 0 and its `shown` 0.
//   changed  called on the display thread, outside the pack's frame function, before the frame functions of the frame
//            after the owner changed option `option`; `value` is what op1f_option answers for it from then on (a
//            position: a number's distance from its low). Like level 7's `changed`, it notes what it is told and
//            does no more. Not called for a value the pack set itself (op1f_option_set). 0 for none
//   count    how many options follow, 1 to OP1F_OPTIONS_MOST
//   open     0, or the pack's own page of settings: called on the display thread, outside the pack's frame function,
//            before the frame functions of the frame after the owner pressed the ochre knob on the pack's name under
//            PACKS; the pack opens its page then (op1f_page_open) and closes it when it is done. With `open`, the base
//            shows none of the pack's options under PACKS: the page is the pack's, and it sets them with
//            op1f_option_set. Its options of KEYBOARD, SYSTEM and MIDI show there as ever
// The base leaves the ask aside, with a line, when an option is not in order (a kind it does not know, a count or a
// first outside its kind's, a name not 1 to 15 characters) or `changed` or `open` is not a function of the pack.
struct Op1fOptions {
    Op1fKindHead head;                                  // +0
    void (*changed)(unsigned option, unsigned value);   // +28
    unsigned count;                                     // +32
    Op1fOption options[OP1F_OPTIONS_MOST];              // +36
    void (*open)();                                     // +708: in a table of OP1F_OPTIONS_BYTES only
};   // 712 bytes
static_assert(sizeof(Op1fOption) == 84 && sizeof(Op1fOptions) == (unsigned)OP1F_OPTIONS_BYTES &&
              OP1F_PLACE_IN(Op1fOptions, options) == 36 && OP1F_PLACE_IN(Op1fOptions, open) == (unsigned)OP1F_OPTIONS_BYTES_FIRST,
              "the table of options is 712 bytes, `open` at +708");

// The value of the card's option `option` (from 0, in the ask's order) as a position, 0 to 255 for every kind and never
// below 0 for a real option: a switch 0 or 1, a list its word's number from 0, a number its distance from its low (the
// pack adds its own low: the number is low + the position). Before the base has read its file it answers the option's
// start (`first`); for a card the base does not use, a card with no such ask (or one left aside), or an option it does
// not list, OP1F_BAD_NAME. From any thread: it reads one byte.
extern "C" int op1f_option(const Op1fCard* card, unsigned option) OP1F_NAMED("op1f_option");

// Sets the card's option `option` to `value`, a position as op1f_option answers it (a number's distance from its low).
// A pack with `open` sets its options from its own page with it: the base shows none of them under PACKS. From the
// pack's own frame function only (the display thread): elsewhere OP1F_NOT_NOW. A card the base does not use, a card
// with no such ask (or one left aside), an option it does not list, or a value past the option's last (a switch 1, a
// list its count - 1, a number high - low): OP1F_BAD_NAME. Else 0: the value is kept, the base's file written as after
// a change in the settings (about a second and a half later), a line of the settings that shows it written again;
// `changed` is not called (the pack set it).
extern "C" int op1f_option_set(const Op1fCard* card, unsigned option, unsigned value) OP1F_NAMED("op1f_option_set");

// The mark of a base that carries out an ask of kind OP1F_ASK_OPTIONS (a constant 1).
extern "C" const unsigned op1f_options_1 OP1F_NAMED("op1f_options_1");

// Base 33: a page that holds its picture. Up to here every word is base 32's; this part only adds behind it, and a pack
// built for base 32 or earlier is drawn as before. Op1fFrame stays as it was (so that a pack that compares `bytes` with
// its size keeps its meaning): base 33 hands an Op1fFrameHeld, the frame and two words behind it, and says 48 in
// `bytes`. Read the two words with op1f_frame_held and op1f_frame_picture, which answer for an older base too.
//
// In every frame the firmware clears the picture to black and draws the page's document at 77 into it, and the packs
// paint over that. A page that changes little from frame to frame (a few numbers, a moving dot) may ask the base to
// leave that out: then the firmware draws nothing of the page in the frame, and the frame costs the page only what the
// pack repaints. The display has two pictures and draws into them in turn, so a held picture is two frames old: it is
// the picture of the last frame with the same `picture`, with everything painted into it then. What a pack painted
// stays until it is painted over.
//
// How a pack holds its picture:
//   - its frame function calls op1f_page_hold in every frame the hold should go on, while its page is the one shown.
//     A frame without the ask is followed by a whole picture;
//   - in each frame it reads `held` (op1f_frame_held, below). 0: the page was drawn whole, so it paints all of its own, as on base 32. 1: it
//     repaints what changed since the frame with the same `picture` (two frames before): what it painted into the
//     other picture in the frame between is not in this one;
//   - the base draws the page whole by itself, for the next three frames, whenever the picture could be other than
//     the one kept: the page comes on the screen, or another document comes under 77; the base changes the document
//     (op1f_show and op1f_move where they change a part, op1f_text and op1f_text_set, a picture made with op1f_picture);
//     one of the unit's popups, the base's notice or its top page lies over the page, or the power popup is up; the
//     base paints the ask's name on a stand-in's blank page; the pack asks it (`redraw`). The pack needs to know none
//     of these: it reads `held`;
//   - a change the base cannot see (anything a pack changes in its picture by other means than those helpers) is said
//     with `redraw`.
// Something that moves over a held picture leaves its old place painted: keep what lies under it with op1f_paint_copy
// before painting it, and paste that back with op1f_paint_block (a `key` of -1) in the frame with the same `picture`.

// What base 33 hands a frame function: the frame, and behind it
//   held     1 when the firmware drew nothing of the page in this frame (the page asked to hold its picture with
//            op1f_page_hold): the canvas holds the picture of two frames before, with everything painted into it then;
//            0 when the page was drawn whole
//   picture  which of the display's two pictures this frame's canvas is, 0 or 1. It alternates frame by frame: a held
//            canvas is the one of the last frame with the same `picture`
struct Op1fFrameHeld { Op1fFrame frame; unsigned held, picture; };   // 48 bytes on base 33
static_assert(sizeof(Op1fFrameHeld) == 48 && OP1F_PLACE_IN(Op1fFrameHeld, held) == 40 && OP1F_PLACE_IN(Op1fFrameHeld, picture) == 44,
              "base 33 hands a frame function 48 bytes: level 4's 40 and two words behind them");

// `held` of the frame a frame function is handed: 0 on a base older than 33 (every picture is drawn whole there).
static inline unsigned op1f_frame_held(const Op1fFrame* now) {
    return now && now->bytes >= (unsigned)sizeof(Op1fFrameHeld) ? ((const Op1fFrameHeld*)now)->held : 0u;
}

// `picture` of the frame a frame function is handed: 0 or 1; 0 on a base older than 33.
static inline unsigned op1f_frame_picture(const Op1fFrame* now) {
    return now && now->bytes >= (unsigned)sizeof(Op1fFrameHeld) ? ((const Op1fFrameHeld*)now)->picture : 0u;
}

// Asks the base to keep the page's picture in the next frame: the firmware's clearing and drawing of the page are left
// out, and that frame's `held` says 1 (unless the base draws whole for a reason above). From the card's frame function,
// while its page is the one shown (the frame's `page` is `card`); ask it in every frame the hold should go on.
// `redraw` not 0: the next two frames at the least are drawn whole, for a change the base cannot see. Answers 1 when
// the ask is taken, 0 when not: another page shown, or a call from elsewhere than the card's frame function.
extern "C" int op1f_page_hold(const Op1fCard* card, unsigned redraw) OP1F_NAMED("op1f_page_hold");

// Copies `w` by `h` pixels of this frame's picture from its (x, y) into `pixels`, row by row from the top, `stride`
// pixels from one row's start to the next: the layout op1f_paint_block takes back (with a `key` of -1). The pixels of
// the block that lie outside the picture are not written. The paint helpers' rules (above): only from the pack's own
// frame function and with this frame's canvas, else nothing and counted; nothing for a `w` or an `h` of 0 or less or
// more than 480, or for `pixels` 0. Answers 1 when anything was copied, 0 when not.
extern "C" int op1f_paint_copy(void* canvas, int x, int y, int w, int h, unsigned short* pixels, int stride) OP1F_NAMED("op1f_paint_copy");

// The mark of a base whose page may hold its picture (a constant 1): a pack that calls op1f_page_hold or op1f_paint_copy
// names it.
extern "C" const unsigned op1f_hold_1 OP1F_NAMED("op1f_hold_1");

// Base 35: layers (step R11, 2026-11-24). Up to here every word is the earlier bases'; this part only adds behind it,
// and a pack built for base 34 or earlier runs as before: an effect without the flag below rides as level 8 says, and
// nothing here is offered unasked.
//
// What base 35 adds. A pack's effect may be a layer (OP1F_EFFECT_LAYER): it shows in the unit's lists of effects as
// any pack's effect, but where it rides, the unit's own effect stays under it and plays as always, whatever the owner,
// a pack or MIDI puts there, and the layer's `process` (if it has one) comes after it. A new kind of ask, OP1F_ASK_LFO,
// is the same for a sound's list of LFOs: a row that rides over the unit's own LFO and never reaches the firmware.
// Three helpers start and end a layer's ride and choose its page (op1f_layer_start, op1f_layer_end, op1f_layer_page),
// and the mark op1f_layer_1 says them; no new level (level stays 10). And for every ride, layer or not, the unit's
// list opens with its cursor on the pack's row.
//
// For every ride, from base 35 on: the unit's list of effects (shift and T3, and the mixer's) opens with its cursor on
// the row of the pack's effect the place rides, where an older base opened it on the row of the unit's effect it stands
// on. Nothing to ask for: it is the base's.
//
// A layer. An effect whose head's `flags` holds OP1F_EFFECT_LAYER does not stand on one of the unit's effects: it lies
// over whichever the place holds. The owner meets it so:
//   - the list: its row shows among the unit's own and the packs' effects, by its name, for every sound of the synth and
//     the drum and for the master, and the list opens with its cursor on it while the place rides it;
//   - the pick: the unit's list picks as its cursor moves, so a walk to the layer's row passes other rows and puts each
//     on the place. When the cursor stops on the layer's row, the place rides it, and the base puts back under it the
//     unit's own effect as the place held it when the list opened: its type, its eight knob words and its switch. A
//     walk off the row ends the ride; coming back to it starts it again over the effect of the list's opening;
//   - the sound: the unit's own effect plays as always, switched by the unit's own key, its knobs the unit's, moved by
//     the unit's LFOs; then the layer's `process`, once a block where the place plays, after the unit's effect when that
//     is on and where it would have played when it is off (`on` in the block says which). A layer may have no
//     `process` (0): it is then a row, a ride, a member and a page, and its sound work, if any, is the pack's own (a
//     stage of level 6, or an effect it runs through op1f_rack_run);
//   - the unit's effect under it may change while it rides: another of the unit's effects put there by a pack, by the
//     owner's own pages or by MIDI. The ride goes on over the new one. It ends by a pick of another row in the list, by a
//     sound loaded onto the place without the base's member naming it (or with another), or by op1f_layer_end;
//   - the file: the unit's own effect is saved as the owner left it, its switch too (never forced off), and the base's
//     member op1f_effect names the layer. Without the pack, under an older base, or on the original firmware, the sound
//     plays the unit's own effect as saved. The master the same, its ride in the base's store;
//   - the page: T3 on a place that rides a layer shows the unit's own effect's page, as if no layer were there, until
//     the pack chooses its own (op1f_layer_page): then level 5's page that stands in (op1f_page_stand_in, the ask's
//     number), or the base's blank page with the layer's name until the pack gives one. The pack may switch between the
//     two from its frame function, as often as it likes.
// A layer's table is level 8's Op1fEffect, read so: `rides` all zeros; `count` 0 (the knobs are the unit's effect's: no
// value of the layer's is on them, the helpers op1f_param_get, op1f_param_set and op1f_param_heard answer OP1F_BAD_NAME
// for it, and the LFO pages name the unit's effect's knobs); `process` 0 or a function, and `cycles` 0 with no
// `process`, else as level 8 has it; `reset`, `state_bytes` and `state_align` as level 8 has them. op1f_riding and
// op1f_rack_at answer for a layer as for any effect; op1f_rack_ready answers OP1F_BAD_NAME for it (a layer runs only
// over a place of the unit's). Its name follows level 8's rule, and is no LFO's of the unit's nor any pack's LFO's.
//
// An effect's flag, beside OP1F_EFFECT_MONO and OP1F_EFFECT_TAILS (a base before 35 leaves aside an effect that has it,
// with its line for a table not in order, and uses the card).
//   OP1F_EFFECT_LAYER  the effect lies over the unit's own effect where it rides, as above. OP1F_EFFECT_TAILS means
//                      nothing for it (its `process` is called every block where the place plays); OP1F_EFFECT_MONO
//                      holds
enum { OP1F_EFFECT_LAYER = 4 };
//
// For a layer's `process`, the block's `on` is 1 when the unit's own effect under it ran in this block (it is switched
// on), 0 when it did not; `values` is 0. Everything else of Op1fEffectBlock is as level 8 has it. Its `fresh` is 1 at
// the first call after a ride began (a pick, a load, op1f_layer_start, a start) and after the unit's effect under it was
// made anew (another of its effects put there, another sound played).
//
// LFOs. A layer of a sound's list of LFOs (shift and T4 on the synth), one ask of kind OP1F_ASK_LFO. Everything said of
// an effect's layer above holds for it, with the LFO in the place of the effect: the row in the list of LFO kinds, its
// cursor, the pick that puts back under it the unit's own LFO as the place held it when the list opened (its kind, its
// eight words, its switch), the unit's own LFO playing under it as always and changing without ending the ride, the
// three ways it ends, the file (the unit's own LFO saved as left, and the base's member op1f_lfo, beside op1f_effect
// and op1f_engine, naming the layer), and the page on T4 (the unit's own LFO's page until op1f_layer_page chooses the
// pack's). An LFO layer has no function on the audio thread, but its wave (base 47): the unit's LFO acts in many
// places of a voice, and a pack that moves the sound itself does it through level 6's stages. The row never reaches
// the firmware: no pick, no file, no catalog the unit writes ever holds its name (the unit resets a whole sound whose LFO it does not know).
// The places: a synth sound's slot, 0 to 7; with OP1F_LFO_DRUM also a drum sound's, OP1F_PLACE_DRUM + slot (8 to 15),
// from base 37 on. Never the master: the master has no LFO.
//
// The kind of ask a base 35 knows beside levels 5 to 9's and OP1F_ASK_OPTIONS, for a card of level 8 or later. A base
// that does not know it (34 or earlier) leaves the ask aside, with its line for kinds it does not know, and uses the
// card.
//   OP1F_ASK_LFO  a layer of a sound's list of LFOs: what `what` points at is an Op1fLfo
enum { OP1F_ASK_LFO = 11 };   // not 9 (proposed for files per tape) nor 10 (options)
//
// An LFO layer's flags, in its head's `flags`.
//   OP1F_LFO_DRUM  a drum sound may ride the layer too (from base 37 on; bases 35 and 36 let synth sounds alone
//                  ride and accept the flag). The row shows in the drum's list of LFOs either way (the unit builds the
//                  drum's list from the same rows as the synth's); without the flag, a pick of it on a drum sound starts
//                  no ride, hands the unit nothing, and the drum's LFO stays as the list's cursor left it
// The limits:
//   OP1F_LFOS_MOST  how many LFO layers the packs may register in all; an ask beyond it is left aside with a line
enum { OP1F_LFO_DRUM = 1 };
enum { OP1F_LFOS_MOST = 8 };

// An LFO layer: what its ask points at.
//   head  level 5's head: `name` is what the list of LFO kinds shows (1 to 15 characters of a-z, 0-9, ' ', '-' and '_':
//         none of the unit's LFO kinds, "tremolo", "value", "random", "element", "midi", "velocity", nor a name an
//         earlier pack registered for an LFO; the lists of effects and of LFOs are separate, so an effect's name may be
//         an LFO's, though the pack tool refuses one name for an effect and an LFO layer of the same card); `bytes` 28 at base 35 (base 47: 36 with a wave); `flags` OP1F_LFO_...;
//         `shown(where, how)` is told when the layer's own page comes on the screen and goes, as an effect's: `where`
//         the place, `how` OP1F_SHOWN_UP, with OP1F_SHOWN_OFF while the unit's LFO under it is switched off, and 0 when
//         the page leaves the screen. Not told while the unit's own LFO page shows
// The base leaves the ask aside, with a line, when it is not in order. The layer names no address of the unit's and
// changes no place of the firmware. It needs op1f_layer_1.
struct Op1fLfo { Op1fKindHead head; };   // 28 bytes at base 35
static_assert(sizeof(Op1fLfo) == 28, "an LFO layer's table is the head, 28 bytes at base 35");

// The helpers. Each takes the card, the ask's number in its list (from 0: an ask of kind OP1F_ASK_EFFECT with
// OP1F_EFFECT_LAYER, or of kind OP1F_ASK_LFO) and a place. op1f_riding, op1f_param_get and the others of level 8 serve
// an ask of kind OP1F_ASK_LFO too: op1f_riding answers bit n for place n, the value helpers OP1F_BAD_NAME.

// Starts the layer's ride at `place` (0 to 15, or OP1F_PLACE_MASTER for an effect), as a pick of its row would, but over
// the unit's own effect or LFO as the place holds it now: nothing of the unit's is put back or changed. A ride of
// another pack's effect or layer there ends first (as a pick of another row would); the base's member is written, and
// `fresh` says it at the next block. For what a pack brings back of its own (a sound it kept before the layer was
// there). Answers 0 when the place rides it, also when it rode it already; or less than 0: OP1F_BAD_NAME (no such
// layer of the card, or a place it cannot ride: the master for an LFO, a drum's place for an LFO without
// OP1F_LFO_DRUM or under base 35 or 36), OP1F_NOT_NOW (not from the pack's frame function; or a sound loaded onto the place is not told yet: try
// again at the next frame). From the frame function only. Base 37's LFO layers: a load in the very frame of the call
// may not be counted yet, so the start answers 0 and the ride ends at the next frame as "a sound without it was
// loaded"; start an LFO layer's ride a few frames after a load (lfo 12 waits 4).
extern "C" int op1f_layer_start(const Op1fCard* card, unsigned ask, unsigned place) OP1F_NAMED("op1f_layer_start");

// Ends the layer's ride at `place`: the base's member taken away, the unit's own effect or LFO left as it is, playing
// as it plays (its switch, its knobs, its type). Answers 0, OP1F_NOT_HERE (the place does not ride it), OP1F_BAD_NAME,
// OP1F_NOT_NOW (not from the pack's frame function). From the frame function only.
extern "C" int op1f_layer_end(const Op1fCard* card, unsigned ask, unsigned place) OP1F_NAMED("op1f_layer_end");

// Which page T3 (an effect) or T4 (an LFO) shows for a place that rides the layer: OP1F_LAYER_PAGE_UNIT, the unit's own
// page of the effect or LFO under it, as if no layer were there (where every ride of the layer starts); or
// OP1F_LAYER_PAGE_OWN, the layer's own: the document op1f_page_stand_in gave for the ask, or the base's blank page with
// its name. It holds for every place that rides the layer, until it is called again. While one of the two pages is on
// the screen the other takes its place when the unit next asks which screen to show. While the layer's own page is up,
// every key and knob is offered to the pack's input function first, as for any page; while the unit's page is up, the
// pack's input function is offered them as a card's without a page. Answers 1, or 0: no such layer of the card,
// `which` not one of the two, or a call from elsewhere than the pack's frame function.
enum { OP1F_LAYER_PAGE_UNIT = 0, OP1F_LAYER_PAGE_OWN = 1 };
extern "C" int op1f_layer_page(const Op1fCard* card, unsigned ask, unsigned which) OP1F_NAMED("op1f_layer_page");

// The mark of a base that carries out layers (a constant 1): a pack with an effect that has OP1F_EFFECT_LAYER, an ask
// of kind OP1F_ASK_LFO, or a call of the three helpers above names it, so that a base before 35 leaves it out.
extern "C" const unsigned op1f_layer_1 OP1F_NAMED("op1f_layer_1");

// Base 36: a held page whose parts the firmware draws again. Up to here every word is the earlier bases' (base 35's
// layers last); this part only adds behind it, and a pack that does not call it is drawn as before.
//
// A page held with op1f_page_hold may not change its document: any change makes the base draw it whole. A page whose
// parts keep moving asks instead with op1f_page_parts, and names in the same frame each rectangle of its picture that
// changed and the parts of its document that lie there (op1f_page_redraw). In the next frame, when the base holds the
// page, the firmware draws, for each rectangle in turn, the page's document cut to that rectangle with only the named
// parts shown: each named part with everything under it as its own display says, and the groups that hold it; every
// other part of the document is left out of that drawing. Outside the rectangles the picture stays as it was two
// frames before (the frame with the same `picture`). When the base draws whole instead (base 33's list), the names are
// not used. So the page's look is the firmware's own, and a frame costs what the named parts cost to draw (about the
// same as in a whole picture, part for part: the cut saves little), plus a little a rectangle.
//   - name what changed since the frame with the same `picture`: where a part was and where it is now;
//   - name everything that lies in a rectangle, its ground first among them: the base does not clear a rectangle, and a
//     part not named is missing there for that frame;
//   - only parts of the page's own document, as op1f_node or op1f_text_node answered them, and not one twice in one
//     rectangle;
//   - in a frame where the page asks op1f_page_parts, the changes its card makes from its frame function (op1f_show,
//     op1f_move, and op1f_text and op1f_text_set on the document under 77) no longer make the base draw whole;
//     everything else in base 33's list still does, and so does a frame with more rectangles or parts than below, a
//     rectangle refused, or rectangles named in a frame that then does not ask;
//   - a page that asks changes its document only from its frame function: around each drawing the base hides and
//     shows parts itself and puts back what it found.

// The most a frame may name: rectangles, and parts in all its rectangles together.
enum { OP1F_REDRAWS_MOST = 8, OP1F_REDRAW_PARTS_MOST = 160 };

// Asks the base to hold the page's picture in the next frame and to draw again only the rectangles named in this frame
// with op1f_page_redraw (none named: the picture is held as it is). In place of op1f_page_hold, from the card's frame
// function while its page is the one shown, in every frame the asking should go on. Answers 1 when the ask is taken,
// 0 when not (another page shown, or a call from elsewhere).
extern "C" int op1f_page_parts(const Op1fCard* card) OP1F_NAMED("op1f_page_parts");

// Names a rectangle to draw again in the next frame: `w` by `h` pixels from (x, y), cut to the picture, and the
// `count` parts of the page's document drawn in it. From the card's frame function while its page is the one shown,
// before or after op1f_page_parts in the same frame (named without the ask, the frame is drawn whole). Answers 1 when
// taken; 0 when not (another page shown, a call from elsewhere, a rectangle of nothing once cut to the picture, no
// parts, more than OP1F_REDRAWS_MOST rectangles or OP1F_REDRAW_PARTS_MOST parts in this frame, a part that is 0): the
// next frame is then drawn whole.
extern "C" int op1f_page_redraw(const Op1fCard* card, int x, int y, int w, int h, void* const* parts, unsigned count) OP1F_NAMED("op1f_page_redraw");

// The mark of a base whose held page's parts the firmware draws again (a constant 1). A pack that must have it names it;
// a pack that also runs without it asks for op1f_page_parts and op1f_page_redraw weakly and calls them only when their
// address is not 0.
extern "C" const unsigned op1f_parts_1 OP1F_NAMED("op1f_parts_1");

// Base 39: a sound's sample (step R17, 2026-11-25). Up to here every word is the earlier bases' (base 36's parts last);
// this part only adds behind it, and a pack that does not call it runs as before. No new level, kind of ask or field of
// the card: level stays 10.
//
// Every synth sound and every drum sound has a sample of its own, whatever it plays: the unit's sampler plays it, and
// the unit's drop key on the sampler's page puts what the tape has lifted into it. From base 39 a pack's engine can have
// the same. op1f_sample_drop asks the unit to put what is lifted into the sample of a synth sound that plays one of the
// card's own engines; the unit does the work in its own turn, as for its sampler, and keeps it over a restart as it
// keeps the sampler's. op1f_sample_get reads any sound's sample, its engine or not.
//
// How, in order: on the key's down, fade your voices on that sound (the unit mutes nothing); on its up, ask, from the
// input function; in the frame function read op1f_sample_get until `done` is your ticket; read `answer` and `dropped`,
// play again. What the unit never lets happen: two drops at once (one for the whole unit, any pack's); a cut that would
// not fit (it is refused, never cut by the base); a drop into a sound that does not play the card's engine; anything of
// the pack's running in the unit's turn. Several lifted tracks are mixed as the unit mixes them for its sampler, and a
// cut longer than the sound's `capacity` is cut there by the unit, as for its sampler: `answer` says how much was put in.
//
// Two answers more, beside level 3's and level 8's (the header had none below -8).
//   OP1F_BUSY   a drop is under way (any pack's), or the unit has clipboard work waiting: ask again later
//   OP1F_EMPTY  no cut of the tape is lifted (nothing, or a copied sound)
enum { OP1F_BUSY = -9, OP1F_EMPTY = -10 };

// A sound's sample, as op1f_sample_get hands it (36 bytes at base 39; a later base may hand more: read `bytes`).
//   bytes     what the base wrote
//   data      the sample, 16-bit, left and right in turn when stereo. It stays where it is for the run: hand it to your
//             `render` through your own words. A sample read while the unit writes it sounds wrong, never faults
//   stereo    1 or 0, as the unit holds it for the sound
//   room      the frames its memory holds at that channel count (264,600 stereo, 529,200 mono for a synth sound):
//             a drop never passes it
//   capacity  the unit's own frames for the sound (what a sound's load sets; a sound never loaded says a little more
//             than `room`): a drop puts in at most this many
//   dropped   the frames of the last drop here, or put back at the start; 0 after a sound is loaded there
//   ticket    the drop into this place under way, queued or running; 0 when none
//   done      the ticket of the last drop into this place that ended; 0 when none since the start
//   answer    how `done` ended: the frames put in (0 or more), or a refusal in the unit's turn (less than 0)
struct Op1fSample {
    unsigned bytes;
    const short* data;
    unsigned stereo, room, capacity, dropped, ticket, done;
    int answer;
};
static_assert(sizeof(Op1fSample) == 36 && OP1F_PLACE_IN(Op1fSample, dropped) == 20 && OP1F_PLACE_IN(Op1fSample, answer) == 32,
              "a sound's sample, 36 bytes at base 39");

// Asks the unit to put what the tape has lifted into the sample of synth sound `place` (0 to 7), which must play the
// card's engine `ask` (its ask of kind OP1F_ASK_ENGINE, by its number in the card's list). Only inside the card's own
// input function, for an event on the key thread (the event's `thread`, level 4); any key or knob of the pack's own.
// It waits for nothing. Answers the ticket, 1 or more: the unit does it in its own turn; watch `done`. Or less than 0,
// and nothing is asked of the unit:
//   OP1F_NOT_NOW    not in this card's input function for an event on the key thread; the disk mode is open; the
//                   sound's sample is being put back after a start
//   OP1F_BAD_NAME   no ask of kind engine with that number; a place that is not a synth sound's (a drum sound's place,
//                   OP1F_PLACE_DRUM + slot, on base 39). From base 43 a drum sound's place is taken when the ask is the
//                   card's drum engine (OP1F_ASK_DRUM_ENGINE, below): the drum sampler's own drop, in the unit's turn
//   OP1F_NOT_HERE   the sound does not play that engine now, or a sound loaded there is not told yet
//   OP1F_BUSY       a drop is under way (any pack's), or the unit has clipboard work waiting
//   OP1F_EMPTY      no cut of the tape is lifted (nothing, or a copied sound)
//   OP1F_TOO_LARGE  the cut, as the sound takes it, would pass its memory (`room`)
//   OP1F_FAILED     the sound's sample is not where it should be; a lifted track the unit cannot render; the unit did
//                   not take the job. The log says which
// In its own turn the unit checks again: `answer` is then the frames put in, or OP1F_NOT_HERE, OP1F_EMPTY,
// OP1F_TOO_LARGE, OP1F_NOT_NOW or OP1F_FAILED, with nothing put in and nothing written.
extern "C" int op1f_sample_drop(const Op1fCard* card, unsigned ask, unsigned place) OP1F_NAMED("op1f_sample_drop");

// Fills `out` for any synth sound's place (0 to 7) or drum sound's (OP1F_PLACE_DRUM + slot). Answers 0, or less than 0:
// OP1F_BAD_NAME (another place, the card not in use), OP1F_NOT_NOW (not from the card's frame function), OP1F_FAILED
// (the sample is not where it should be: only `bytes` written). From the frame function only. It calls nothing of the
// unit's: it reads the base's words and three of the sound's.
extern "C" int op1f_sample_get(const Op1fCard* card, unsigned place, Op1fSample* out) OP1F_NAMED("op1f_sample_get");

// The mark of a base whose packs may drop a lifted cut into their engine's sound and read any sound's sample (a
// constant 1). A pack that must have it names it; under a base before 39 the loader then leaves the pack out. A pack
// that also runs without it asks for op1f_sample_drop and op1f_sample_get weakly and calls them only when their address
// is not 0.
extern "C" const unsigned op1f_sample_1 OP1F_NAMED("op1f_sample_1");

// Base 43: a drum engine. Up to here every word is the earlier bases' (base 39's sample last); this part only adds
// behind it, and a pack that does not ask for it is not touched by it.
//
// A pack may add an engine of its own to the drum's engine list (shift and T1 in the drum's mode), as level 9 lets a
// pack add a synth engine that rides dsynth. A drum engine rides the unit's drum sampler and makes no sound of its own:
// the drum sampler plays on under it (the kit, its sample, the keys' points, the saving and loading of the kit stay the
// unit's), and the engine is the pack's page on T1 and a name in the list and in the sound's file. An ask of kind
// OP1F_ASK_DRUM_ENGINE, on a card of level 8 or later. The owner meets it so:
//   - the engine's name stands in the drum's engine list among the unit's own (dbox, the drum sampler), where the unit
//     sorts it by its name, as a pack's synth engine stands in the synth's;
//   - picked on a drum sound that plays the drum sampler, the sound goes on playing the drum sampler as it was, and T1
//     shows the pack's page: the document op1f_page_stand_in gave for the ask, or the base's blank page with the ask's
//     name until it gives one. Picked on a sound that plays another engine (dbox), nothing changes and the base says a
//     line: pick the drum sampler there first;
//   - every key and knob (the four knobs, shift, the keyboard's keys) goes to the pack's input function first, as for any
//     page; what it does not take goes to the unit as it would on the drum sampler's own page;
//   - another screen of the drum (T2 to T4, shift and T1, another mode) takes the page off as for any page that stands
//     in, and T1 brings it back; the drum sampler (one of its kits), dbox, or a sound loaded that does not name the
//     engine, picked on that drum sound, ends the ride and shows the unit's own page;
//   - the sound's file keeps the engine's name in the base's member op1f_engine, as a synth sound's does; loaded again,
//     the sound rides the engine again. Without the pack, or on a stock unit, the same file loads as the drum sampler
//     with its kit and its keys' points.
// Base 47: the base registers up to OP1F_DRUM_ENGINES_MOST drum engines of packs in all (1 before, the first card's).
// Any card may hold one, or several on one card, each ask an engine with its own name. They are registered in the
// list's order (the packs' file names) and each card's asks in theirs, as ids 32 to 159 of the drum's catalog; each
// drum sound rides one of them at a time, and another one picked on it takes its place. An ask whose name the drum's
// engine list already shows (one of the unit's own, or an engine registered before it), or one past the most, is left
// aside with a line, and that pack runs without it. MIDI's CC 111 reaches the ids up to 127 only: the first 96.
//
// The kind of ask a base 43 knows beside the earlier ones, for a card of level 8 or later. A base that does not know it
// (42 or earlier) leaves the ask aside, with its line for kinds it does not know, and uses the card.
//   OP1F_ASK_DRUM_ENGINE  a drum engine: what `what` points at is an Op1fDrumEngine
#define OP1F_BUILD_R21_DRUM_H
enum { OP1F_ASK_DRUM_ENGINE = 12 };   // after OP1F_ASK_LFO (11); 9 stays proposed for files per tape

// The limit:
//   OP1F_DRUM_ENGINES_MOST  how many drum engines the packs may register in all: base 47: 128 drum engines of packs in
//                           all, 1 before
enum { OP1F_DRUM_ENGINES_MOST = 128 };

// A drum engine: what its ask points at; its `bytes` 28 at base 43 (a later base may read more).
//   head  level 5's head: `name` is the engine's name in the drum's engine list and in the sound's file, and what the
//         base's blank page shows until the pack gives a document (1 to 15 characters of a-z, 0-9, space, - and _;
//         never one of the unit's own: dbox, drum, drums, sampler, drum sampler, drum_sampler, synth); `flags` 0;
//         `shown(where, how)` is told when the page comes on the screen and goes: `where` the drum sound's place
//         (OP1F_PLACE_DRUM + slot, 8 to 15), `how` OP1F_SHOWN_UP, and 0 when the page leaves the screen. Another drum
//         sound that rides the engine, picked while the page is up, is told with its own `where`
// The ask names no address of the unit's and changes no place of the firmware. It needs op1f_drum_engine_1.
// The drop (base 39's op1f_sample_drop) takes a drum sound's place, OP1F_PLACE_DRUM + slot, with this ask's number,
// while that drum sound rides the engine: the unit puts the lifted cut into the drum sampler's sample in its own turn,
// as the drum sampler's page does, with the synth's checks and answers; `dropped`, `ticket`, `done` and `answer` of
// op1f_sample_get are a drum place's too. The unit keeps the drum sampler's sample over a restart itself. A drop does
// what the drum sampler page's own drop does, no more.
//
// A pack that writes into its drum sound's sample itself (a cut pasted behind the kit's material, say) asks the unit
// to keep it, as the unit keeps a dropped cut: op1f_sample_changed(card, ask, place), with the drum engine's ask and
// the drum place, from the card's input function for an event on the key thread only, as a drop. A pack that wrote
// the sample in its frame function asks at the next key event of its page. In the unit's turn the base marks the drum
// sound changed (what the drum's own drop does after its import); nothing is imported.
// It answers a ticket, 1 or more (watch op1f_sample_get's `done`; `answer` 0 when marked), or less than 0, with nothing
// asked of the unit: OP1F_NOT_NOW (not in the card's input function for an event on the key thread; the disk mode
// open), OP1F_BAD_NAME (not a drum place, or
// not the card's drum engine ask), OP1F_NOT_HERE (the sound does not ride it now), OP1F_BUSY (a drop or mark under
// way, or clipboard work waiting), OP1F_FAILED (the unit took nothing).
extern "C" int op1f_sample_changed(const Op1fCard* card, unsigned ask, unsigned place) OP1F_NAMED("op1f_sample_changed");
struct Op1fDrumEngine { Op1fKindHead head; };   // 28 bytes at base 43
static_assert(sizeof(Op1fDrumEngine) == 28, "a drum engine's table is the head, 28 bytes at base 43");

// The mark of a base that adds a pack's drum engine to the drum's engine list (a constant 1). A pack with an ask of
// kind OP1F_ASK_DRUM_ENGINE names it, so that a base before 43 leaves it out.
extern "C" const unsigned op1f_drum_engine_1 OP1F_NAMED("op1f_drum_engine_1");

// Base 44 (hasis, on top of base 43): lists whose words the pack names while it runs. Up to here every word is the
// earlier bases'; this part only adds behind it, and a pack built for base 43 or earlier is not touched by it.
//
// A list of fixed words lives in the pack's card, which nothing changes while the unit runs: it cannot list what is
// only known then (the looks other packs hand the pack at their first frame, say). An option of kind
// OP1F_OPTION_WORDS asks the pack for its words instead: a function of the pack, word(choice), answers the word of each
// choice from 0 (1 to 15 characters the unit's letters draw), and 0 past the last; at most OP1F_WORDS_MOST choices
// are asked for. The base calls it on the display thread only (its frame work, the settings' draw, a turn, and
// op1f_option_set from the pack's frame function); it answers from what the pack holds and does no more.
//
// Where it stands: behind the table's `count` options, in the places a base 43 or earlier leaves unread
// (options[count] and on, one after another, as long as their kind is OP1F_OPTION_WORDS). So an older base sees only
// the `count` options before them and runs the ask as it was; for it the pack's op1f_option(card, i) of such an option
// answers OP1F_BAD_NAME (the pack does without it there); an ask of such options only has `count` 0, which an older
// base leaves aside. In order, base 44 takes `count` + these options together,
// at most OP1F_OPTIONS_MOST; their numbers for op1f_option, op1f_option_set and `changed` follow `count`'s.
//
// Such an option: its name, kind OP1F_OPTION_WORDS, `count` 0, `first` the choice it starts at, `where` 0 (it shows on
// its pack's page under PACKS, kept for the unit), and in its choices' first four bytes the function word (the rest
// zero). Its value is a choice's number, as a list's; the 4th knob steps through the words the function gives at that
// moment. The file keeps the chosen WORD (`<pack>/<option>=<word>`), not its number: at the first frame, before the
// packs hand over their parts, the base takes `first`; at every frame after, while the word kept is not the word of
// the value, it looks for it among the words and, found, takes its number and tells `changed`. A word that is not
// there (its pack taken away) keeps its line in the file until the owner chooses another.
enum { OP1F_OPTION_WORDS = 3, OP1F_WORDS_MOST = 32 };
typedef const char* (*Op1fOptionWord)(unsigned choice);

// Base 44: hosted pages. Up to here every word is the earlier bases' (base 44's lists of words last); this part
// only adds behind it, and a pack built for base 43 or earlier runs as before: a host that does not call the three helpers
// below, and an effect that does not declare wagons, are not touched by it.
//
// Words. A host is a pack that runs another pack's effect at a place of its own, `which` (op1f_rack_ready,
// op1f_rack_run): a chain's wagon, a mixer's lane. An instance is one of the base's 64 records of such runs: a host, its
// `which` and an effect. Each instance has a number n, 0 to 63, which no other instance of any host has while it lives.
//
// What base 44 adds. A host may say which of the unit's places a run plays for (op1f_rack_place), keep for each wagon
// the settings the effect's pack writes for it (op1f_rack_kept), and show the effect's own page for a wagon in the place
// of its own page (op1f_rack_page). An effect's pack may declare that it knows wagons: each instance then gets its own
// place number and its own kept settings. The mark op1f_hosted_1 says these helpers; no new level (level stays 10).
//
// For a host (from its frame function only).
//
// The effect at the host's `which` plays for the unit's `place` (0 to 15, or OP1F_PLACE_MASTER; OP1F_PLACE_NONE for
// none, as before base 44), and `kept` is that wagon's kept text for its effect (what op1f_rack_kept gave; 0 or "" for
// none; a JSON object of at most OP1F_HOSTED_KEPT_MOST bytes). Call it before op1f_rack_ready whenever the wagon at
// `which` changes: a start, another sound played, a wagon moved there, a train loaded. The next op1f_rack_ready at
// `which` takes the text for its effect; a ready of another effect at `which` with no call between drops it. Answers 0,
// or less than 0: OP1F_BAD_NAME (no such card, `which` or place, or a text that is not a JSON object), OP1F_TOO_LARGE
// (a longer text, or 64 places of all hosts hold a place or a text already), OP1F_NOT_NOW (not from the pack's frame
// function). What the effect's pack is told of its place: "Declared or not", below.
enum : unsigned { OP1F_PLACE_NONE = 0xffffffffu };
enum { OP1F_HOSTED_KEPT_MOST = 44 };
extern "C" int op1f_rack_place(const Op1fCard* card, unsigned which, unsigned place, const char* kept) OP1F_NAMED("op1f_rack_place");

// The kept text the effect's pack wrote for the instance at `which`, when it changed since the last call: written into
// `out` with a zero behind it, and its bytes answered (2 or more: an object, "{}" when it holds no member any more). 0:
// unchanged. Or less than 0: OP1F_NOT_HERE (no instance at `which`, or its effect does not declare wagons),
// OP1F_TOO_LARGE (`room` too small for it and its zero: nothing written, and the next call answers it again),
// OP1F_BAD_NAME, OP1F_NOT_NOW (not from the pack's frame function). The host saves it with the wagon, and hands it back
// by op1f_rack_place. Ask it once a frame.
extern "C" int op1f_rack_kept(const Op1fCard* card, unsigned which, char* out, unsigned room) OP1F_NAMED("op1f_rack_kept");

// The page of the effect at `which`, for the place on the screen while it rides the host's layer `ask` (an effect of
// the card with OP1F_EFFECT_LAYER): T3's page becomes the effect's own page for that instance (its page that stands
// in, or the base's blank page with its name), a third choice beside OP1F_LAYER_PAGE_UNIT and _OWN. It comes up
// whatever the layer's page choice is, UNIT or OWN. Call it once a frame while the host wants that page; a frame
// without the call, or op1f_layer_page, ends it. `words` is four ints, in
// and out, as OP1F_RACK_WORDS has them (the unit's knob words of the effect the pack's stands on): in, the instance's
// four words as the host keeps them (as set, not moved by an LFO); out, the words the page changed since the last
// call (the effect's op1f_param_set at the instance's place, or a knob turn no pack took, moved as the unit's knob of
// the effect it stands on would move it), the others as they came in. The host applies them to its wagon and keeps them
// as it keeps a turn. Answers a mask: bits 0 to 3 the words changed, with OP1F_HOSTED_PAGE_UP while the page is on the
// screen; or less than 0: OP1F_NOT_HERE (no ready instance at `which`, the place on the screen does not ride the
// layer, or the effect does not declare wagons and the place op1f_rack_place lent the instance rides no layer of the
// card: "Declared or not", below), OP1F_BAD_NAME (no such layer of the card, `which`, or `words` 0), OP1F_NOT_NOW (not
// from the pack's frame function). While the page is up, a knob's turn, click or press that no pack took is not handed to the unit (it would
// move the unit's effect under the layer): a turn moves the instance's word, a click or a press is dropped.
// OP1F_HOSTED_PAGE_READY comes with the mask while the page stands now at the place on the screen (its type's screen
// asked there), up or lying under another page (the host's own, the base's top page or another pack's): a host that
// draws its own page over the unit's closes that page then, and the page comes up (a base before this bit never sets
// it).
enum { OP1F_HOSTED_PAGE_UP = 256, OP1F_HOSTED_PAGE_READY = 512 };
extern "C" int op1f_rack_page(const Op1fCard* card, unsigned ask, unsigned which, int* words) OP1F_NAMED("op1f_rack_page");

// For an effect's pack: the declaration of wagons. An effect knows wagons when its table is OP1F_EFFECT_HOSTED_BYTES
// long (or more) and the word at OP1F_EFFECT_HOSTED_AT holds OP1F_HOSTED_WAGONS. It is a field behind level 8's 180
// bytes and the picture's word at +180 (op1f_wagon_art.h; 0 for no picture), not a flag: a base before 44 reads level
// 8's table and runs the effect as a plain effect, so a pack built for base 44 runs on base 43 and 44 too. The pack tool
// writes it: "wagons": true in the effect's ask. A shorter table, or 0 there, is the fallback below. A layer's is read
// as 0.
enum { OP1F_EFFECT_HOSTED_AT = 184, OP1F_EFFECT_HOSTED_BYTES = 188, OP1F_HOSTED_WAGONS = 1 };
//
// Declared or not.
//   - Declared. Every instance of the effect plays at its own place, OP1F_PLACE_HOSTED + n (32 to 95): `place` in
//     `process` and `reset`, `where` in `shown`, and `place` in op1f_param_get, op1f_param_heard and op1f_param_set,
//     which answer that instance's values (op1f_param_set while its page is up; OP1F_NOT_HERE otherwise). Its kept text:
//     op1f_value_get and op1f_value_set with `where` OP1F_KEEP_HOSTED and `which` n read and write a member of the
//     instance's object, its name `key` (1 to 31 characters of a-z, 0-9 and '_', which the pack's ask of kind
//     OP1F_ASK_KEEPS need not list), its value a JSON text of the kinds level 7 keeps; the whole object at most
//     OP1F_HOSTED_KEPT_MOST bytes (op1f_value_set answers OP1F_TOO_LARGE beyond). The host keeps it with the wagon, in
//     its files and its saved trains. When the host hands another text, a pack whose card has an ask of kind
//     OP1F_ASK_KEEPS with `changed` is told changed(OP1F_KEEP_HOSTED, n, 0) at the next frame, before its frame function.
//     Without a host that calls op1f_rack_place the text is still the instance's, until another effect takes the place.
//   - Not declared (every effect pack written before base 44): the fallback, only meant for packs written before base
//     44. Do not rely on it in new work: it will eventually be deprecated or removed, and a pack that relies on it then
//     loses its page on wagons, nothing worse. While the place a host lent the instance (op1f_rack_place) rides a layer
//     of the host's own card (checked at each use, for a sound's place or the master's alike; a pick of another effect
//     there ends it), the base answers the effect's pack as if that place rode the effect: `process` and `reset` get the
//     place (not OP1F_PLACE_HOSTED + which; when the ride begins or ends, `reset` is told the new place before the next
//     `process` there, and `fresh` comes with that block); op1f_riding has its bit for as long as the wagon is lent;
//     `shown` its `where`; op1f_param_get, op1f_param_heard and op1f_param_set at the place answer the instance whose
//     page is up, else the first lent instance of that effect there (op1f_param_set answers OP1F_NOT_HERE while no
//     hosted page is up; op1f_param_get without a page answers the values of its last run). op1f_value_get and
//     op1f_value_set at that place stay the sound's own: two wagons of one sound with the same effect share them.
//     op1f_rack_at(place) still answers the layer. Without op1f_rack_place, or while its lent place rides no layer of
//     the host's card, every run is as base 44 has it: OP1F_PLACE_HOSTED + which, and no page.
enum { OP1F_KEEP_HOSTED = 16 };

// The mark of a base that carries out hosted pages (a constant 1): a host that calls the three helpers above names it,
// so that a base before 44 leaves it out. An effect that declares wagons needs no mark.
extern "C" const unsigned op1f_hosted_1 OP1F_NAMED("op1f_hosted_1");

// Base 47: an LFO layer's wave (2026-11-27). Up to here every word is the earlier bases' (base 44's hosted
// pages last); this part only adds behind it, and an LFO layer without a wave is base 35's. No new level or kind of ask:
// level stays 10.
//
// A wave. An LFO layer's table (OP1F_ASK_LFO) may be an Op1fLfoWave: the head with `bytes` OP1F_LFO_WAVE_BYTES, then a
// function `wave` and its cost `cycles`. The base reads the part it knows: a table of 36 bytes or more whose `wave` is
// not 0 carries a wave; any other table of 28 or more is a plain layer, as before (a `wave` of 0: `cycles` is not read). The base calls `wave` on the audio thread, once a block, for every place that
// rides the layer and whose sound the instrument's block plays now: a synth sound's slot (0 to 7), a drum sound's
// (8 to 15) with OP1F_LFO_DRUM, never the master. It comes before the place's effect plays that block. It may move the
// four knob values of the place's effect and the eight values of a pack's engine the place plays, for that block
// only. The knob stays where it is: the base writes no stored word, and the saved sound is as the owner left it.
//
// The call. Once a block where the place plays, whether its effect is switched on or not (`on` says which). Not while
// the place does not ride the layer, nor while another place's sound plays, nor while the wave is switched off for its
// cost. The block lives for the call only: read it and write its values inside the call, keep no pointer to it.
//
// What it is handed.
//   - The effect's part. For a pack's effect the place rides: `effect_values` are the pack's own values, in its own
//     numbers, and `effect_low`, `effect_high` its ranges. For the unit's own effect (alone, or under a pack's effect
//     layer): each value is the upper half of the knob's word, and the range is that knob's row. `effect_count` 0 when
//     the base cannot reach the knobs in this block (the effect played already, or its rows are not in order). The
//     effect on and its object made before the waves, a second of the sound's blocks in a row: the log says so once.
//   - The engine's part. For a pack's engine on a synth slot: its values in its numbers, its ranges, `engine_count`
//     its count. 0 for the unit's own engines, for the envelope and for a drum sound.
//   - A value beyond its count is not read. The base holds every written value to its range.
//
// The move. A value written lasts one block: the next call is handed the value as set again. An effect's move plays
// in the same block. An engine's plays at the next block (the voices of that block rendered before the call): about
// 1.45 ms late, and dropped when the wave was not called in the block after. Only a value written other than as handed
// counts as a move; a knob left as handed keeps its word to the last bit.
//
// `fresh` is 1 at the first call after a ride began (a pick, a load, op1f_layer_start, a start), and when the call
// before at that place was not in the instrument's block just before (another sound played, or the place was silent).
//
// The cost. `cycles` is the most one call takes, 1 to OP1F_WAVE_CYCLES_MOST. A call that takes more than
// OP1F_STAGE_CYCLES_OFF switches the wave off at once; from base 76 so does the unit's sound running out of time when
// this wave grew or took the most (bases 75 and before: OP1F_STAGE_OVER_CALLS calls in one second over twice `cycles` and over
// `cycles` and OP1F_STAGE_CYCLES_SPARE). Off, it is never called and moves nothing, until
// its row is picked again in a list of LFOs (any place) or the next start.
//
// The mark op1f_wave_1. A base 35 to 46 reads a 36-byte LFO table as a plain layer and never calls the wave: the row,
// the ride and the page are there, the moves are not. A card with a wave names the mark, so that such a base leaves
// the pack out.
//   OP1F_LFO_WAVE_BYTES     an LFO table with a wave, its head's `bytes`
//   OP1F_WAVE_BYTES         the block as base 47 hands it (a later base may hand more: read `bytes`)
//   OP1F_WAVE_CYCLES_MOST   the most a wave may declare
enum { OP1F_LFO_WAVE_BYTES = 36, OP1F_WAVE_BYTES = 184, OP1F_WAVE_CYCLES_MOST = 8000 };

struct Op1fWaveBlock;

// An LFO layer with a wave: what its ask points at.
//   head    as Op1fLfo's, `bytes` OP1F_LFO_WAVE_BYTES
//   wave    the function, in the pack, on an even address
//   cycles  its cost, 1 to OP1F_WAVE_CYCLES_MOST
struct Op1fLfoWave {
    Op1fKindHead head;
    void (*wave)(Op1fWaveBlock* now);
    unsigned cycles;
};

// What a wave is handed.
//   bytes         what the base wrote: 184 at base 47
//   place         0 to 7 a synth sound's slot, 8 to 15 a drum sound's (OP1F_PLACE_DRUM + slot)
//   frames        the block's frames, 64
//   period        a 96th of a beat, in samples times 2^18, as an effect's block has it
//   playing       1 while the tape plays
//   fresh         see above
//   blocks        the instrument's blocks since the start (the synth and the drum count their own)
//   on            1 when the place's effect is switched on
//   effect_count  0 to 4: the effect's values handed
//   effect_values in and out; effect_low, effect_high their ranges
//   engine_count  0 to 8: the engine's values handed
//   engine_values in and out; engine_low, engine_high their ranges
struct Op1fWaveBlock {
    unsigned bytes, place, frames, period;
    unsigned playing, fresh, blocks, on;
    unsigned effect_count;
    int effect_values[4], effect_low[4], effect_high[4];
    unsigned engine_count;
    int engine_values[8], engine_low[8], engine_high[8];
};
static_assert(sizeof(Op1fLfoWave) == OP1F_LFO_WAVE_BYTES && OP1F_PLACE_IN(Op1fLfoWave, wave) == 28 && OP1F_PLACE_IN(Op1fLfoWave, cycles) == 32,
              "an LFO layer with a wave is 36 bytes at base 47");
static_assert(sizeof(Op1fWaveBlock) == OP1F_WAVE_BYTES && OP1F_PLACE_IN(Op1fWaveBlock, on) == 28 && OP1F_PLACE_IN(Op1fWaveBlock, effect_values) == 36 &&
              OP1F_PLACE_IN(Op1fWaveBlock, engine_count) == 84 && OP1F_PLACE_IN(Op1fWaveBlock, engine_high) == 152,
              "what a wave is handed is 184 bytes at base 47");

// The mark of a base that calls an LFO layer's wave (a constant 1). A card with a wave names it (the pack tool writes
// the word), so that a base before 47 leaves the pack out.
extern "C" const unsigned op1f_wave_1 OP1F_NAMED("op1f_wave_1");

// Level 7, from base 55. A sound file of one of the pack's folders put on a synth or drum slot as the unit's own sound
// list puts a sound: user/pf/<place>/<name>.json read by the list's own load job, and, for a sampler or drum kit, its
// recording <name>.raw beside it. `kind` OP1F_KEEP_SYNTH or OP1F_KEEP_DRUM, `slot` 0 to 7, `name` one to thirty-four
// characters by the folders' rules for a file's name (the base adds .json). The engine and its page follow on every
// slot, not only the one shown. From any of the pack's callbacks that the frame, input and changed calls are: it only
// queues (sixteen at most) and the key thread posts the job. Answers 1 queued; 0 not now (the queue is full, or the
// disk mode is open); or less than 0: OP1F_NO_FILE (no such file), OP1F_BAD_NAME, OP1F_NO_FOLDER, OP1F_BAD_VALUE (a
// kind or slot out of range). The job's end is told as for a sound the user picks: changed(kind, slot,
// OP1F_KEPT_LOADED).
extern "C" int op1f_sound_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot) OP1F_NAMED("op1f_sound_load");

// Level 7, from base 55. The sound of a synth or drum slot written into one of the pack's folders as
// <name>.json (the slot's document with the base's members: the packs' values kept with the sound) and, for a sampler
// (synth) or drum kit (drum) only, its recording <name>.raw beside it, so that op1f_sound_load puts it back as it was;
// for any other type a stale <name>.raw is removed. Each file is written to a temporary file and renamed over the
// pack's. A recording's copy takes a frame of its own. `flags` OP1F_SOUND_KEEP_RECORDING: the recording is not copied
// again when the base knows the slot's recording is the one it loaded from that same <name>.raw and nothing has written
// it since. From the pack's own frame function only. Answers 1 written; 0 not now, nothing written: ask again at a
// later frame (the disk mode open; a load of that slot queued, or posted and not yet applied; a list job of any slot,
// the unit's or the base's, running or waiting, or seen at either of the last two frames; the unit writing that slot's
// entry of its slots file; the slot's recording not yet written to its file; the slots file giving no sound for the
// slot; another save copied a recording in this frame); or less than 0: OP1F_NO_FILE (a sampler or drum kit whose
// recording file is missing or empty: nothing written or removed), OP1F_NOT_NOW (not from the pack's frame function),
// OP1F_BAD_NAME, OP1F_NO_FOLDER, OP1F_BAD_VALUE, OP1F_FAILED (the line says which step).
enum { OP1F_SOUND_KEEP_RECORDING = 1 };
extern "C" int op1f_sound_save(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, unsigned flags) OP1F_NAMED("op1f_sound_save");

// The mark of a base that offers op1f_sound_load and op1f_sound_save (a constant 1).
extern "C" const unsigned op1f_sounds_1 OP1F_NAMED("op1f_sounds_1");

// Base 55: the tape view (module/build_r48_tape_view.cpp). Up to here every word is the earlier parts' (the sound
// files last); this part only adds behind it. No new level or kind of ask.
//
// One record the base holds: where each tape track is drawn on the tape screen now, and how tape time maps to columns.
// A pack that draws the tracks elsewhere or at another time scale says so (op1f_tape_view_say); a pack that draws on
// the tracks reads it (op1f_tape_view) and places its marks by it. Neither knows the other. With no pack saying
// anything the record holds the stock tape screen's own layout. The record is about the tape screen only: a reader
// still checks, as before, that the tape screen is showing and that no pack's page is over it.
//
// The rules.
//   1. What is said holds for the frame it is said in and for the next one (Op1fFrame.frame N and N + 1). After that
//      the base answers with the stock layout for that part again: a pack that stops drawing so just stops saying.
//   2. The parts are apart: one pack may say the rows and another the time scale (and, from base 61, a third the
//      ruler). The latest saying of a part wins (frame functions run in file-name order, so of two packs in one frame
//      the later file).
//   3. A reader whose frame function runs before the sayer's sees what was said in the frame before (rule 1); a change
//      of layout reaches it one frame late.
//   4. Columns and tape frames: use op1f_tape_view_column and op1f_tape_view_at (below), which hold every sum inside
//      32 bits and need no division of the pack's. A pack that wants its own sums: with W = frames256 >> 8 and
//      F = frames256 & 255, the frame at column c is place + n x W + ((n x F) >> 8) for n = c - head; marks are drawn
//      only inside left to right - 1. The reader reads the tape's place itself (in frames).
//   5. The stock answer (nobody said the part). From base 61 (the mark op1f_tape_view_2): rows, tracks 1 to 4 on the
//      tape screen's four bands (top rows 187, 195, 203, 211, 7 rows each), tracks 5 to 8 rows 0; ruler, the tape
//      screen's time ruler (top row 170, 11 rows); time, read from the tape screen each frame: left 0, right 480,
//      frames256 44,100 x 256 / the columns a second the tape screen draws now (so it follows the screen's zoom), and
//      head the column where the tape's place lies among the clips drawn in this frame: the column nearest 239.5 +
//      (place - the time at the screen's centre) x the columns a second, a half going up, and so does up to 1/32 of
//      a column under a half, so a view settled on the place reads 240. The play head line stays at columns 239 and
//      240; head is 240 while the clips sit on it, and for a few frames after the tape jumps (a loop's return,
//      say), while the clips are still moving to the line, it is where the place lies among them. In
//      a frame where what the base reads is out of its range, or rule 8 would refuse the answer: head 240, frames256
//      282240. Bases 55 to 60 answered: tracks 1 to 4 at top rows 166, 173, 180, 187, 5 rows each, no ruler (bytes
//      60); head 240, left 0, right 480, frames256 282240 (1,102.5 frames a column, 40 columns a second at any tempo
//      and zoom) in every frame.
//   6. The record says where the tracks' bands are, nothing about who paints last. A pack whose marks must lie over
//      another pack's paint of the whole screen paints them from a late function (base 61, op1f_late_join, below).
//   7. The log: one line for a card's first say of a part (the base keeps up to 16 cards a part across fall backs; a
//      further card's say is taken without a line);
//      one line for a fall back to stock only when the part had been said in at least 60 frames in a row, and after
//      such a line the part's next say has its line again. A sayer that flickers logs its first say and nothing after.
//   8. A say that would have a reader paint outside the picture is refused, and nothing changes: rows, a track (or,
//      for the ruler part of base 61, the ruler) with rows under 0, or rows above 0 with top under 0 or top + rows
//      above 224;
//      time, left under 0, right above 480, right not above left, frames256 under 256 or 8388608 (2^23) and above,
//      head under -4096 or above 4096.
//   9. From base 61 the ruler is a part of its own, OP1F_TAPE_VIEW_RULER, with its own hold, fall back and log lines
//      as the other two. A say reads view->ruler only when `parts` names it, and then view->bytes must be 64 or more
//      (else the say is refused and nothing changes); a say of the rows or the time never reads or changes the ruler,
//      whatever bytes says. Bases 55 to 60 refuse the bit as unknown, and with it the whole say: a pack names the
//      ruler only when op1f_tape_view_2's address is not 0.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base: there it uses its own numbers for the stock tape screen. The mark's address is not 0 on base 55 on. The second
// mark's is not 0 on base 61 on: the stock rows are the tape screen's own bands, the stock time follows the tape
// screen, the record holds the ruler (bytes 64; the part OP1F_TAPE_VIEW_RULER), and op1f_tape_view_column sets the
// column also when it answers 0.
// A pack that finds op1f_tape_view_1 and not op1f_tape_view_2 is on a base 55 to 60, with rule 5's older answer.
extern "C" const char op1f_tape_view_1 OP1F_NAMED("op1f_tape_view_1");
extern "C" const char op1f_tape_view_2 OP1F_NAMED("op1f_tape_view_2");

struct Op1fTapeTrack { short top, rows; };     // the first screen row of the track's band and how many rows it takes;
                                               // rows 0: the track is not shown now
struct Op1fTapeView {
    unsigned bytes;            // 64 from base 61, 60 before: this record's size (a later base may add to its end: read
                               // past 60 only when bytes says so)
    unsigned rows_said;        // 0: track[] is the stock tape screen's own; else Op1fFrame.frame of the frame it was
                               // said in
    unsigned time_said;        // the same for the time part (head, left, right, frames256)
    int head;                  // time: the column the tape's place is drawn at
    int left, right;           // time: the tracks' area, its first column and the one after its last
    unsigned frames256;        // time: tape frames (44,100 a second) a column, x 256; never 0
    Op1fTapeTrack track[8];    // rows: tape tracks 1 to 8
    Op1fTapeTrack ruler;       // the ruler part, base 61 on (bytes 64): the band of the tape screen's time ruler,
                               // where a pack hangs its flags off it
};                             // 28 + 32 + 4 = 64 bytes
static_assert(sizeof(Op1fTapeTrack) == 4 && OP1F_PLACE_IN(Op1fTapeTrack, rows) == 2, "a tape track's band is 4 bytes at base 55");
static_assert(sizeof(Op1fTapeView) == 64 && OP1F_PLACE_IN(Op1fTapeView, rows_said) == 4 && OP1F_PLACE_IN(Op1fTapeView, time_said) == 8 &&
              OP1F_PLACE_IN(Op1fTapeView, head) == 12 && OP1F_PLACE_IN(Op1fTapeView, left) == 16 && OP1F_PLACE_IN(Op1fTapeView, right) == 20 &&
              OP1F_PLACE_IN(Op1fTapeView, frames256) == 24 && OP1F_PLACE_IN(Op1fTapeView, track) == 28 &&
              OP1F_PLACE_IN(Op1fTapeView, ruler) == 60,
              "the tape view is 60 bytes at base 55, the ruler behind them from base 61");

enum { OP1F_TAPE_VIEW_ROWS = 1, OP1F_TAPE_VIEW_TIME = 2 };
enum { OP1F_TAPE_VIEW_RULER = 4 };         // base 61 on: only when op1f_tape_view_2's address is not 0 (rule 9)

// What holds in this frame. Never 0. Display thread only (a frame function, a page's paint). The record is the
// base's: read it, do not keep the pointer's contents across frames.
extern "C" const Op1fTapeView* op1f_tape_view(void) OP1F_NAMED("op1f_tape_view");

// A pack that draws the tracks elsewhere, or at another time scale, says so from its frame function, in every frame
// in which it draws them so. `parts` names what it says, any of three: OP1F_TAPE_VIEW_ROWS (track[] is read),
// OP1F_TAPE_VIEW_TIME (head, left, right and frames256 are read), OP1F_TAPE_VIEW_RULER (base 61 on: ruler is read,
// and view->bytes must be 64 or more); the parts not named are left as they are. view->bytes is 60 or more (a later
// base takes a record of base 55's 60 bytes still). 0 when taken; not 0 when refused (card 0, view 0 or view->bytes
// under 60, parts 0 or unknown bits, the ruler named with bytes under 64, or a part rule 8 refuses), and then
// nothing changes.
extern "C" int op1f_tape_view_say(const Op1fCard* card, unsigned parts, const Op1fTapeView* view) OP1F_NAMED("op1f_tape_view_say");

// The column a tape frame is drawn at, the tape's place being `place` frames: head + (frame - place) x 256 /
// frames256, rounded to the nearest (a half away from the head), held within 8192 columns of the head. 1 when it lies
// in left to right - 1, 0 when it is outside; from base 61 *column is set in both cases (a frame further than 8192
// columns away is set at head - 8192 or head + 8192), so that a mark may slide in from the edge; bases 55 to 60 left
// *column alone when they answered 0. A pack that tests the answer, not a value it left in *column, behaves the same
// on every base. column 0: refused, answers 0. By the record that holds in this frame; display thread only.
extern "C" int op1f_tape_view_column(unsigned frame, unsigned place, int* column) OP1F_NAMED("op1f_tape_view_column");

// The tape frame drawn at a column, the tape's place being `place` frames: place + floor((column - head) x
// frames256 / 256), the column held within 8192 of the head; 0 for a column before the tape's start. By the record
// that holds in this frame; display thread only. It rounds down and op1f_tape_view_column to the nearest: where a
// column covers fewer than two tape frames (frames256 under 512) the column of the frame at column c may be c - 1.
extern "C" unsigned op1f_tape_view_at(int column, unsigned place) OP1F_NAMED("op1f_tape_view_at");

// Base 56: the tape gain (module/build_b56_tape_gain.cpp). Up to here every word is the earlier parts' (the tape view
// last); this part only adds behind it. No new level or kind of ask.
//
// Any number of packs lower the tape's tracks at once, each with a function of its own; the base multiplies what they
// ask into one gain a track. What is heard changes, and so what the album records; never what is recorded on the
// tape, lifted or dropped.
//
// The rules.
//   1. A pack joins once, from its frame function: op1f_tape_gain_join(card, fn). 1 when fn is on the list (joined
//      now, or already); 0 when card or fn is 0 or the list is full (OP1F_TAPE_GAIN_JOINS functions). There is no
//      leave: a pack with nothing to say leaves its gains full.
//   2. The base calls fn(gains) on the audio thread once a block of 64 frames while the tape moves, before the tape's
//      block is read; on a stopped tape no block is read and nothing is called. gains[0..7] are tape tracks 1 to 8,
//      Q1.31, each 0x7fffffff (full, as recorded) on entry. fn writes the gain it wants for a track in this block, 0
//      (silent) to 0x7fffffff; a gain below 0 counts as 0, and a gain never raises a track. Every function is handed
//      the same eight words, set full again before each call; it keeps no pointer to them past its return.
//   3. In fn the audio thread's rules hold, as in a level 6 stage: no line logged, no float, no division but by powers
//      of two, no 64-bit arithmetic, no call of the base or the firmware, no wait; a few hundred cycles at most. It
//      reads its own words (single words, where another thread writes them) and writes gains[0..7], nothing else.
//   4. The functions' gains are multiplied, in the order they joined, into one gain a track. Tracks 1 to 4: the base
//      multiplies it into the tape's own gain of that track for this block, which also carries a held track key's
//      solo, so the solo, these gains and anything else that lowers the tracks there multiply. Tracks 5 to 8: the
//      stock tape has none; the gains are offered through op1f_tape_gain to a pack that adds tape tracks.
//   5. A pack that adds tape tracks may offer its own way to lower all of them, with the same function type (8 tracks'
//      op1f_track_gain_join). A track lowered through both ways is lowered twice: a pack hands its function to one of
//      the two, never both (where the other way is offered, that one; else this one).
//   6. The log: one line when a card's function joins, one when the list is full.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_tape_gain_join is 0 and its gains are not heard. The mark's address is not 0 on base 56 on.
extern "C" const char op1f_tape_gain_1 OP1F_NAMED("op1f_tape_gain_1");

enum { OP1F_TAPE_GAIN_TRACKS = 8, OP1F_TAPE_GAIN_JOINS = 8 };

// A pack's function: this block's gain of each of the eight tracks, written into gains[0..7] (rule 2).
typedef void (*Op1fTapeGainFn)(int* gains);

// A pack's function joins the list (rule 1). From a frame function (the display thread); a pack calls it once, or
// every frame until it answers 1: a second call with the same function changes nothing.
extern "C" int op1f_tape_gain_join(const Op1fCard* card, Op1fTapeGainFn fn) OP1F_NAMED("op1f_tape_gain_join");

// Where the base keeps each track's gain of the last block that reached the place, the product of the joined
// functions' (tracks 1 to 8, Q1.31; a track nobody lowers is full, and all eight are full until a function has
// joined). Written on the audio thread once a block while the tape moves, and only then: once a function has joined,
// a stopped tape leaves the last block's gains there, so a pack that shows or applies them checks that the tape
// moves. Never 0, and the same address always: ask once, keep the pointer, read single words on any thread.
// For a pack that adds tape tracks: tracks 5 to 8's are its to apply; tracks 1 to 4's are applied by the base.
extern "C" const volatile int* op1f_tape_gain(void) OP1F_NAMED("op1f_tape_gain");

// Base 59: extra sounds (module/build_b59_extra.cpp). Up to here every word is the earlier parts' (the tape gain
// last); this part only adds behind it. No new level or kind of ask.
//
// A pack plays notes on synth or drum sounds other than the one the unit is on: up to four such "extras" at once,
// rendered beside the unit's own sound in the same audio block and added to it. What the unit itself plays is never
// touched: when the sound block grows too costly, the extras lose first.
//
// A sound is one number: 0 to 7 the synth's sounds 1 to 8, 8 to 15 the drum's sounds 1 to 8, whichever instrument the
// unit is on. A drum sound takes the notes 53 to 76 (its 24 keys) and plays each at its sound's own octave; a synth
// sound plays note numbers as pitches (the octave keys do not move it). The extras' notes pass no dispatcher: no other
// pack hears them, and no MIDI goes out.
//
// The rules.
//   1. A pack joins from its frame function: op1f_extra_join(card). 1 when the card is on the list (joined now, or
//      already); 0 when card is 0 or the list holds OP1F_EXTRA_PACKS packs. A pack may call it every frame until it
//      answers 1. There is no leave. At the first join of any pack the base asks for the extras' memory (the delay's
//      and cwo's lines, each extra's String lines); until it is there, a note that needs it is refused
//      (OP1F_EXTRA_WHY_NOT_READY) and op1f_extra_state()->ready is 0. `ready` is 1 once every ask is answered, given
//      or refused: a note that needs memory the unit refused is refused with OP1F_EXTRA_WHY_NO_MEMORY until the
//      restart. A sound on a pack's engine needs a set of voices for each extra, asked once a start for each extra and
//      engine: within a second of the first join for the engines the synth's sounds play then, else at the first note
//      for that extra on that engine; that note is refused with OP1F_EXTRA_WHY_NOT_READY, and the notes from a moment
//      later on play. A set of voices the unit refused is told with OP1F_EXTRA_WHY_PACK_ENGINE.
//   2. op1f_extra_note_on(card, sound, note, velocity) and op1f_extra_note_off(card, sound, note), from any function
//      of the pack on any thread: a frame function, an input function, a sequencer's tick, key, run and octave, a
//      listener of the notes heard (the audio thread too). They only put the note on the base's list of waiting notes
//      and return; the audio block takes the list at its next block. 1 when the note is on the list; 0 when refused
//      at the call: the card has not joined, sound above 15, note above 127 or not a key of a drum sound, a velocity
//      of 0 or above 127, or the list is full (32 notes). On the list is not heard: rule 4 tells a note on that could
//      not sound. When a note off finds the list full, the base lets every extra go, so that no note is left on.
//   3. A note belongs to the sound: two packs that play the same note on the same sound share one note, and either
//      one's note off ends it. op1f_extra_stop(card) ends every note this pack has on any extra, the waiting ones too
//      (for a sequencer's run(OP1F_RUN_STOP)): the notes whose latest note on was this pack's; a note another pack
//      played later on the same sound stays that pack's. The same threads as rule 2; 1 when taken, 0 when the card
//      has not joined. Notes ended so are not told by rule 4. A note on for a note that is already held is handed to
//      the unit's note on again; the note is then the pack's whose note on came last, and the base keeps it as one
//      note, which one note off ends.
//   4. Every note on a pack put on the list that does not sound until its own note off is told once, by a record in
//      the pack's ring of 16: OP1F_EXTRA_REFUSED when it never began, OP1F_EXTRA_LET_GO when it had begun and the base
//      ended it (the load guard let it go or faded its extra out; the unit went onto its sound; the sound was loaded,
//      changed or built again), with the reason (OP1F_EXTRA_WHY_*). A shared note's record goes to the pack whose note
//      on came last. A ring that is ended is not a note, and a note off that finds no note is not told.
//      op1f_extra_lost(card, out), from any thread: 1 and *out the oldest record not read yet; 0 when there is none,
//      the card has not joined or out is 0. A ring that overflowed drops its oldest records, and the next read answers
//      one record with how OP1F_EXTRA_MISSED (sound, note and why 0) and ends every note you put on the list before
//      it, as op1f_extra_stop does: take every note of yours as ended.
//   5. Four extras at once. A note on for a fifth sound takes the extra idle longest, else ends one that only rings,
//      else is refused (OP1F_EXTRA_WHY_TAKEN). A sound's long release or echo holds its extra meanwhile; an extra's
//      echo tail is 11.9 s at most. The extra is let go when the unit goes onto its sound.
//   6. The load guard: when the whole sound block takes too long, notes go missing, oldest first: an echo tail first,
//      then a new note does not start and the note held longest is let go, then one extra is faded out. A new note on
//      an extra that already sounds needs room for what one of its voices cost in its last block; a note that starts
//      an extra needs more. A sound the guard let go stays set up: its next note asks the room of a note that starts
//      an extra already set up, not a new setup.
//   7. An extra plays its sound's own stock effect and stock LFO. A pack's effect on an extra's sound plays dry, and a
//      pack's parts that run inside the render or the note functions step aside while op1f_extra_now is not 0. A sound
//      that rides a pack's effect layer plays, as an extra, the stock effect under the layer. A sound whose effect or
//      layer names a pack that is not installed plays as an extra what the unit plays for it: the stock effect as the
//      sound's own switch stands.
//   8. op1f_extra_state(): what is free, read as single words on any thread (Op1fExtraState below). The address is
//      never 0 and always the same: ask once, keep the pointer.
//   9. The log: one line a join, one when the list is full, the extras' counts and the guard's now and then (through
//      the quiet gate), one when a pack's ring of lost notes overflowed, and one when the extras rest for an install
//      and when they play again.
//  10. While packs are being installed (from the first file the install page sends until the unit restarts, or until
//      no transfer has run for two seconds without a restart), the extras rest: each extra that sounds is faded out
//      in one block and its notes are told (OP1F_EXTRA_LET_GO), every note waiting or put on the list meanwhile is
//      refused (OP1F_EXTRA_WHY_INSTALL), and op1f_extra_state()->room reads 0.
//  11. A sound on a pack's synth engine plays as an extra beside another sound on the same engine (the unit's own, or
//      another extra) only once its pack has said, by op1f_extra_engine_twice(card, name), that the engine keeps a
//      note's whole state in the voice memory `render` is handed: without it such a note is refused, or the extra let
//      go (OP1F_EXTRA_WHY_TWICE). Alone on its engine, an extra plays on any pack's engine.
//  12. op1f_extra_engine_twice(card, name), from the pack's frame function only: the engine `name` of this card keeps
//      everything of a note in its voice memory (nothing in statics kept by voice number), so it may sound on several
//      sounds at once: the unit's own and the extras. 1 when noted (now or already); 0 when card or name is 0 or the
//      card has no engine of that name registered. A pack may call it every frame until it answers 1. There is no
//      leave; one line in the log the first time.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_extra_join is 0 and no extra plays. The mark's address is not 0 on base 59 on.
extern "C" const char op1f_extra_1 OP1F_NAMED("op1f_extra_1");

enum { OP1F_EXTRA_PACKS = 8 };                         // packs that may join
// How a note of a pack was lost (Op1fExtraLost.how)
enum { OP1F_EXTRA_REFUSED = 1,                         // the note never began
       OP1F_EXTRA_LET_GO = 2,                          // it had begun, and the base ended it before its note off
       OP1F_EXTRA_MISSED = 3 };                        // records were dropped (the pack did not read them): the read that answers it ends every note you put on the list before it, as op1f_extra_stop does
// Why (Op1fExtraLost.why, and the words in the log).
enum { OP1F_EXTRA_WHY_QUEUE = 1,        // the base's list of waiting notes, or an extra's, is full
       OP1F_EXTRA_WHY_ENGINE = 2,       // the sound's engine plays no notes (AMP)
       OP1F_EXTRA_WHY_TWICE = 3,        // the sound is on a pack's engine that already plays and has not said it may play twice (rule 11)
       OP1F_EXTRA_WHY_LIVE = 4,         // the unit is on that sound
       OP1F_EXTRA_WHY_NOTES = 5,        // the extra holds 32 notes
       OP1F_EXTRA_WHY_NO_MEMORY = 6,    // the unit has no memory left for what this sound needs as an extra: it lasts until the restart
       OP1F_EXTRA_WHY_PACK_ENGINE = 7,  // the sound's pack engine is gone, switched off or has no memory for that extra's set of voices; or a drum sound that rides a drum engine that sounds (base 63)
       OP1F_EXTRA_WHY_NOT_READY = 8,    // the extras' memory is not there yet: try again in a moment
       OP1F_EXTRA_WHY_LOAD = 9,         // the load guard: no room for one more note, or it let this note go, or it faded the extra out
       OP1F_EXTRA_WHY_TAKEN = 10,       // every extra is taken by another sound
       OP1F_EXTRA_WHY_INSTALL = 11,     // packs are being installed: the extras rest until the restart (rule 10)
       OP1F_EXTRA_WHY_STOPPED = 12 };   // the sound was loaded, changed or built again while the note sounded
// A lost note (rule 4): the sound and the note as the pack played them.
struct Op1fExtraLost { unsigned char sound, note, how, why; };      // 4 bytes
// What is free. Written by the base, read by anyone as single words on any thread.
struct Op1fExtraState {
    unsigned bytes;       // this record's size, 60 in base 59; a later base may add words behind
    unsigned most;        // how many extras sound at once (4)
    unsigned ready;       // 1 once every ask for the extras' memory is answered, given or refused (rule 1)
    int live;             // the sound the unit is on, 0 to 15: never an extra
    int sound[4];         // each extra's sound, 0 to 15; -1 while that extra is free (only the first `most` are used)
    unsigned notes[4];    // the notes each extra holds
    unsigned free;        // how many more sounds could get an extra now (empty, idle or only ringing ones)
    unsigned room;        // not 0 while one more note has room under the load guard
    unsigned load;        // the sound block's load as the guard sees it: 256 at the guard's budget
};

// A pack joins the list (rule 1). From a frame function (the display thread: it logs and asks for memory).
extern "C" int op1f_extra_join(const Op1fCard* card) OP1F_NAMED("op1f_extra_join");
// A note on and a note off for an extra sound (rule 2). Any thread; no firmware call, no log, no wait.
extern "C" int op1f_extra_note_on(const Op1fCard* card, unsigned sound, unsigned note, unsigned velocity) OP1F_NAMED("op1f_extra_note_on");
extern "C" int op1f_extra_note_off(const Op1fCard* card, unsigned sound, unsigned note) OP1F_NAMED("op1f_extra_note_off");
// Every note of this pack on the extras ended, the waiting ones too (rule 3). Any thread.
extern "C" int op1f_extra_stop(const Op1fCard* card) OP1F_NAMED("op1f_extra_stop");
// The oldest lost note not read yet (rule 4). Any thread.
extern "C" int op1f_extra_lost(const Op1fCard* card, Op1fExtraLost* out) OP1F_NAMED("op1f_extra_lost");
// What is free (rule 8). Any thread.
extern "C" const volatile Op1fExtraState* op1f_extra_state(void) OP1F_NAMED("op1f_extra_state");
// This card's engine `name` may sound on several sounds at once (rule 12). From a frame function.
extern "C" int op1f_extra_engine_twice(const Op1fCard* card, const char* name) OP1F_NAMED("op1f_extra_engine_twice");
// On the audio thread: 0 while the unit's own sound renders; the extra's sound + 1 (1 to 8 a synth sound, 9 to 16 a
// drum sound) from before an extra's notes and render until after them. A pack's part that runs inside the render or
// the note functions reads it and steps aside while it is not 0. (It counts from 1, so that 0 is the unit's own
// sound; the state record and the calls count sounds from 0.) Read only. A pack declares the name weak and takes an
// address of 0 as "always 0", so that it still runs on an older base.
extern "C" const volatile unsigned op1f_extra_now OP1F_NAMED("op1f_extra_now");

// Base 57: a hosted page anywhere. Up to here every word is the earlier parts' (the tape gain last); this part only
// adds behind it, and a pack that never calls the helper below sees base 56. No new level or kind of ask.
//
// A host (base 44's words: a pack that runs another pack's effect at a place of its own, `which`) may show the
// effect's own page over its own page in any mode, with the knobs routed to that effect: a tape pack's slots, a
// mixer's lanes, not only T3 of a sound or the master (op1f_rack_page).
//
// The page of the instance at `which`, over the host's own page. Call it from the host's frame function, once a frame
// while the host wants the page. It ends at a frame without the call, a mode change, the host's own page closing (its
// op1f_page_close, or a page of another pack taking its place), the instance at `which` going away or changing, and a
// call of op1f_rack_page or op1f_rack_page_show for another instance (one hosted page at a time).
//   - Only for an instance whose effect declares wagons (OP1F_HOSTED_WAGONS: it plays at OP1F_PLACE_HOSTED + n); for
//     any other OP1F_NOT_HERE, and nothing shown: the host shows the four values itself (no fallback here).
//   - The host's own page must be open (op1f_page_open or op1f_page_show; the frame that asks for it counts), the page
//     shown or right under the hosted page; else OP1F_NOT_NOW, and nothing shown.
//   - The page is what T3's hosted page shows: the document the effect's pack set with op1f_page_stand_in for its ask,
//     else the base's blank page with the effect's name. The base puts it at the next frame over the host's page as a
//     page shown with op1f_page_show lies over another (whatever the host's page's kind), so the base's top page, the
//     unit's popups and notices, and another pack's page shown later lie over it as over any pack's page; when it
//     ends, the page under it shows again. While it is the page on the screen the frame's `page` names the effect's
//     card, and the effect's ask's `shown` is told its `where` (OP1F_PLACE_HOSTED + n) and how; 0 when it goes.
//     A host that turns to another wagon has the new effect's page in the old one's place, in the same frame.
//   - The effect's pack's own page wins: while it has a page of its own in the mode (shown, kept under another, or
//     asked for), the hosted page is not put; when it opens one (op1f_page_open, op1f_page_show) while the hosted page
//     stands, the hosted page ends. Its op1f_page_close leaves the hosted page alone (that page is not its own).
//   - Input while it is the page on the screen: the four knobs' turns, clicks (54 to 57) and presses (61 to 64), shift
//     included, go first to the effect's pack, as on T3; a turn no pack takes moves the instance's word (as
//     op1f_rack_page has it), a click or a press no pack takes is dropped. Every other key goes first to the host, as
//     if its own page were on top (`mine` 1), then to the other packs and the unit: the host may take its page back
//     with a key of its choice, by no longer calling.
//   - `words`: four ints, in and out, exactly as op1f_rack_page's.
// Answers a mask: bits 0 to 3 the words changed, OP1F_HOSTED_PAGE_UP while it is the page on the screen,
// OP1F_HOSTED_PAGE_READY while it stands (the page shown, or under another page); or less than 0: OP1F_NOT_HERE (no
// ready instance at `which`, or its effect does not declare wagons), OP1F_BAD_NAME (no such card or `which`, or
// `words` 0), OP1F_NOT_NOW (not from the pack's frame function, or the host's page is not open). The first call for
// an instance answers neither bit: the page comes up at the next frame. (The same holds for op1f_rack_page's first
// call right after a hosted page anywhere.)
extern "C" int op1f_rack_page_show(const Op1fCard* card, unsigned which, int* words) OP1F_NAMED("op1f_rack_page_show");

// The mark of a base that carries out op1f_rack_page_show (a constant 1), as op1f_hosted_1 is for base 44's helpers:
// a host that calls it names it, so that a base before 57 leaves it out.
extern "C" const unsigned op1f_hosted_2 OP1F_NAMED("op1f_hosted_2");

// Base 58: sound sets, level 7's sound files extended (module/build_b55_sounds.cpp). Up to here every word is the
// earlier parts' (a hosted page anywhere last); this part only adds behind it. Sets of sounds and recordings moved,
// not copied. From base 58 every `name` of the sound calls
// (op1f_sound_load and op1f_sound_save too) may be <sub>/<file>: one sub folder of one to sixteen of a-z 0-9 _ -, the
// file as before; a save (op1f_sound_save, op1f_sound_set_save, op1f_sound_give) makes the sub folder when it is
// missing.
//
// A kind's eight sounds written as one file <name>.json, shaped as the unit's own slots file of that kind
// (user/synth_slots.json, user/drum_slots.json): its eight documents, each with the base's members; the slots file read
// once. Touches no recording. From the pack's own frame function only, called once a frame until it answers 1: from
// base 79 the base does the work in steps, one a frame (the slots file read, one element of it parsed with the slot's
// values, the write, the rename), and the file is the slots as read at the first step; a save with no call at a frame
// is dropped, and its next call starts it again. Answers 1 written; 0 not now or not yet (the work under way; another
// set save under way and called at the last frame; the disk mode open; a list job of any slot running or waiting, or
// seen at either of the last two frames; a load of a slot of that kind queued, or posted and not yet applied; the unit
// writing an entry of that kind's slots file; the slots file giving no set; a hold seen at any step starts the work
// again); or less than 0: OP1F_NOT_NOW (not from the pack's frame function), OP1F_BAD_NAME, OP1F_NO_FOLDER,
// OP1F_TOO_LARGE, OP1F_BAD_VALUE, OP1F_FAILED.
extern "C" int op1f_sound_set_save(const Op1fCard* card, unsigned folder, const char* name, unsigned kind) OP1F_NAMED("op1f_sound_set_save");
//
// The slot's own recording file (user/audio/synth/synth_N.raw, user/audio/drum/drum_N.raw) renamed to <name>.raw in the
// pack's folder, replacing one there: nothing is copied. The slot keeps playing its sound; its own file is absent until
// a load puts one there. From the pack's own frame function only. Answers 1 moved; 0 not now (as op1f_sound_save:
// the slot's recording not yet written to its file among them); OP1F_NO_FILE: the slot has no recording file (a type
// with none, or the file is gone or empty; nothing is touched); or less than 0 as op1f_sound_set_save.
extern "C" int op1f_sound_give(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot) OP1F_NAMED("op1f_sound_give");
//
// As op1f_sound_load, but the sound is element [slot] of the set <name>.json (as op1f_sound_set_save writes it), and a
// sampler's or kit's recording is the stock-named file beside the set, synth_N.raw or drum_N.raw, N the slot. `flags`
// 0, or OP1F_SOUND_TAKE_FILE: where the load keeps the recording in the slot's own file, the base renames that file
// there instead of copying it, so it is gone from the pack's folder afterwards (when the load is stopped by a newer one,
// or the rename is not made, the recording is copied as without the flag and the pack's file stays; when the pack's file
// for the slot is not beside the set at the call and the slot's own recording file is there: such a call from the frame
// function only (OP1F_NOT_NOW otherwise), one a frame (0 for the others), and when the slot's sound and the set's sound
// for it both have a recording, the slot's own recording file is renamed beside the set first and taken back by the
// load, OP1F_FAILED with nothing queued when that rename is not made; with neither file the sound loads with no
// recording). With
// OP1F_SOUND_TAKE_FILE it answers 0 while a load of that slot is queued, posted and not applied, or a list job of that
// slot runs or waits or was seen at either of the last two frames. Answers otherwise as op1f_sound_load; the end told
// by changed(kind, slot, OP1F_KEPT_LOADED). A file that is not a set loads as with op1f_sound_load.
enum { OP1F_SOUND_TAKE_FILE = 2 };
extern "C" int op1f_sound_set_load(const Op1fCard* card, unsigned folder, const char* name, unsigned kind, unsigned slot, unsigned flags) OP1F_NAMED("op1f_sound_set_load");
//
// Whether a load of a slot that a pack asked for (op1f_sound_load, op1f_sound_set_load) has not ended: 1 while it is
// queued, posted, its job runs, or its recording is not yet renamed or copied into the slot's own file with the job's
// last write for the slot done; 0 once it has ended (or none was asked); less than 0: OP1F_BAD_VALUE (a kind or slot out
// of range). changed(kind, slot, OP1F_KEPT_LOADED) comes when the sound is on the slot, before that end: a pack that
// moves recordings waits for 0 before it counts a slot done. Reads only; from any of the pack's callbacks.
extern "C" int op1f_sound_busy(int kind, int slot) OP1F_NAMED("op1f_sound_busy");

// The mark of a base that offers op1f_sound_set_save, op1f_sound_give, op1f_sound_set_load, op1f_sound_busy and names
// with a sub folder (a constant 1).
extern "C" const unsigned op1f_sounds_2 OP1F_NAMED("op1f_sounds_2");

// Base 60: the effects hidden (module/build_b60_effect_hide.cpp). Up to here every word is the earlier parts' (sound
// sets last); this part only adds behind it. No new level or kind of ask.
//
// Any number of packs leave the unit's own effects out of the unit's effect lists, each with a function of its own that
// says which; the base leaves out what any of them hides, and answers op1f_effect_shown for a pack that makes a list of
// the unit's effects of its own. A sound that uses a hidden effect still loads, plays, shows its page and saves: hidden
// is out of the list only. A pack's effect has a row of its own in the lists and is never hidden this way.
//
// The rules.
//   1. The unit's effects by the firmware's number, the `type` of these calls: 0 delay, 1 grid, 2 punch, 3 phone,
//      4 spring, 5 mother, 6 nitro, 7 cwo, 8 vocoder, 9 terminal, 10 fazer (OP1F_EFFECT_TYPES of them).
//   2. A pack joins once, from its frame function: op1f_effect_hide_join(card, fn). 1 when fn is on the list (joined
//      now, or already); 0 when card or fn is 0 or the list is full (OP1F_EFFECT_HIDE_JOINS functions). There is no
//      leave: a pack that hides nothing answers 0 for every type.
//   3. fn(type) answers not 0 to hide the unit's effect `type`, 0 to leave it to the others. The base asks it while the
//      unit makes its effect list (on the thread that opens the list) and in op1f_effect_shown (on the caller's thread),
//      for the types the list can show. It reads its own words (single words, where another thread writes them) and
//      answers; no line logged, no file, no call of the base or the firmware, no wait.
//   4. The unit's effect list is the one list of effects it shows for a synth sound (shift + T3), a drum sound and the
//      master on the mixer. It is made once and kept, and made again at its next opening after a function joins or
//      op1f_effect_hide_changed. A pack whose answers change calls op1f_effect_hide_changed() from its frame function.
//   5. The list never shows the vocoder, and shows fazer only while the unit has it unlocked, whatever the functions
//      answer. When every effect the list could show is hidden and no pack's effect has a row, the list hides nothing,
//      so that it is never empty.
//   6. op1f_effect_shown(type): 1 when the unit's effect list shows the unit's effect `type` as things stand, 0 when it
//      leaves it out (a joined function hides it, the vocoder, fazer while locked); a type past the unit's (rule 1): 1.
//      From any thread; it asks the joined functions.
//   7. The log: one line when a card's function joins, one when the list is full.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_effect_hide_join and op1f_effect_shown are 0 and nothing is hidden by the base. The mark's address is
// not 0 on base 60 on.
extern "C" const char op1f_effect_hide_1 OP1F_NAMED("op1f_effect_hide_1");

enum { OP1F_EFFECT_TYPES = 11, OP1F_EFFECT_HIDE_JOINS = 8 };

// A pack's function: not 0 to hide the unit's effect `type` (rules 1 and 3).
typedef int (*Op1fEffectHideFn)(unsigned type);

// A pack's function joins the list (rule 2). From a frame function (the display thread); a pack calls it once, or
// every frame until it answers 1: a second call with the same function changes nothing.
extern "C" int op1f_effect_hide_join(const Op1fCard* card, Op1fEffectHideFn fn) OP1F_NAMED("op1f_effect_hide_join");

// A joined function's answers changed: the unit's effect list is made again at its next opening (rule 4). From a frame
// function. Nothing while no function has joined.
extern "C" void op1f_effect_hide_changed(void) OP1F_NAMED("op1f_effect_hide_changed");

// Whether the unit's effect list shows the unit's effect `type` (rule 6).
extern "C" int op1f_effect_shown(unsigned type) OP1F_NAMED("op1f_effect_shown");

// Base 61: the late paint call (module/build_b61_late.cpp). Up to here every word is the earlier parts' (the effects
// hidden last); this part only adds behind it. No new level or kind of ask.
//
// The base calls the cards' frame functions in the list's order (the packs' file names). A pack that paints marks on a
// stock screen (the tape's, say) from its frame function is covered by a pack later in that order that paints the
// whole screen. A late function is called after every card's frame function, so what it paints lies over theirs.
//
// The rules.
//   1. A pack joins once, from its frame function: op1f_late_join(card, fn). 1 when fn is on the list for that card
//      (joined now, or already: a second call with the same card and function changes nothing); 0 when card or fn is
//      0, the card is not one of the cards the base serves, or the list holds OP1F_LATE_JOINS functions. There is no
//      leave: a function with nothing to paint in a frame returns at once.
//   2. Each frame, after every card's frame function and before the unit's own popups are drawn over a pack's page,
//      the base calls each joined function, in the order joined, with the same Op1fFrame the frame functions got; but
//      only for a card whose frame function was called in this frame: a card switched off or left out is passed by,
//      and so is every card in a frame in which the base calls no frame function. A function joined during these calls
//      is called from the next frame on.
//   3. Inside it everything a frame function may do holds the same way: the paint helpers on the frame's canvas, the
//      text, the files, the log, the page's calls. The base counts the call as one of the card's own, as for its frame
//      function, and adds its time to the card's frame call in the base's measure (the log's "frame call" line: a
//      frame's call is the frame function's time and its late functions' together), so every rule the base keeps per
//      card holds. Two late functions paint in the order they joined: the later one's marks lie over the earlier one's.
//   4. Display thread only: op1f_late_join from the pack's frame function; fn is called on the display thread, and
//      must return promptly as a frame function must.
//   5. The log: one line when a card's function joins, one the first time the list is found full.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_late_join is 0 and the pack paints from its frame function instead. The mark's address is not 0 on
// base 61 on.
extern "C" const char op1f_late_1 OP1F_NAMED("op1f_late_1");

enum { OP1F_LATE_JOINS = 16 };

// A pack's late function: this frame's paint over every card's frame function's, with the frame's record (rule 2).
typedef void (*Op1fLateFn)(const Op1fFrame* frame);

// A pack's function joins the list (rule 1). From the pack's frame function (the display thread).
extern "C" int op1f_late_join(const Op1fCard* card, Op1fLateFn fn) OP1F_NAMED("op1f_late_join");
// Base 63: a drum engine that sounds. Up to here every word is the earlier bases' (base 61's late paint call last); this part
// only adds behind it, and a drum engine that does not ask for it (its head's flags 0, its table the head alone) runs as
// on bases 43 to 62: a page and a name, the drum sampler's own sound under it.
//
// A drum engine may play the drum sound's notes itself, as a synth engine (level 9) plays a synth sound's. Its table is
// then an Op1fDrumVoices (48 bytes: the head, then the cost, the memory and the two functions), and its head's flags
// hold OP1F_DRUM_ENGINE_VOICES. While a drum sound rides it, the unit's drum sampler keeps everything around the voices:
// the 24 keys and their records, the eight voices and which note takes which, the play mode group's cut, the velocity,
// the sequencers and MIDI, the drum's level, the sound's effect (T3) and LFO (T4), the file. The voices themselves are
// the pack's: the base hands each sounding voice's block to `render` in place of the drum sampler's own render, which is
// then not called at all (it costs nothing). Everything the engine sounds goes through the drum's level, the sound's
// effect and the mixer as the kit's sound does.
//   - The sound's file keeps the engine's name (op1f_engine) and the drum sampler's kit as on base 43. Loaded without the
//     pack, or on a stock unit, it plays its kit: the drum sampler's own sound, from its own sample and points. A pack
//     whose engine plays something else may leave a kit there that sounds near enough (its own sounds dropped into the
//     sample), or a silent one.
//   - Picked on a drum sound, the engine's voices stand in at once; a note already sounding on the drum sampler ends.
//     Another pick (a kit, dbox, an engine of a page only) gives the drum sampler its voices back at the next frame;
//     a note the engine was playing then ends.
//   - The engine plays the unit's own drum sound only. A pack's extra (base 59) on a drum sound that rides it is
//     refused, OP1F_EXTRA_WHY_PACK_ENGINE, as long as the sound rides it.
//
// The engine's flags, in its head's `flags`:
//   OP1F_ENGINE_STEREO       (level 9's, 1) `render` fills two channels: `out` holds 2 x `frames` words, left and right
//                            in turn. Without it, `frames` words, one channel, which the base puts on both sides
//   OP1F_DRUM_ENGINE_VOICES  the engine renders the drum sound's voices: its table is an Op1fDrumVoices
enum { OP1F_DRUM_ENGINE_VOICES = 2 };

// A voice's events beside level 9's (OP1F_VOICE_BEGINS, OP1F_VOICE_ENDS, OP1F_VOICE_FRESH):
//   OP1F_VOICE_CUT  the unit cut the voice short: a key of the play mode group struck while it sounds (the drum
//                   sampler's choke), or the voice taken for another note. The drum sampler fades such a voice out within
//                   a few milliseconds; a drum engine ends it as soon as it can without a click
// OP1F_VOICE_ENDS is the key let go (the drum sampler's gate and loop play modes end there; one shot plays on). Which
// of them the unit says for a play mode is the unit's: the engine reads the key's play mode in `values` if it cares.
enum { OP1F_VOICE_CUT = 8 };

// The limits:
//   OP1F_DRUM_VOICES          the drum's voices, 8: `voice` 0 to 7, eight blocks of working memory
//   OP1F_DRUM_KEYS            the keys of a drum sound, 24: `key` 0 to 23 (F2 to E4 on the keyboard's middle octave)
// The cost, the memory and the switch-off are level 9's: OP1F_ENGINE_CYCLES_MOST a voice's render, OP1F_ENGINE_VOICE_MOST
// a voice's memory, OP1F_ENGINE_OFF.
enum { OP1F_DRUM_VOICES = 8, OP1F_DRUM_KEYS = 24 };

// What `render` is handed, once a block, for one voice that sounds. Level 9's Op1fVoiceBlock word for word, and `key`
// behind it.
//   bytes     56 at base 63. A later base may hand more; read what you know
//   slot      the drum sound the voice plays, 0 to 7
//   voice     the voice, 0 to 7
//   frames    128, the frames of one render
//   rate      88,200
//   out       the voice's sound, written whole by `render`: `frames` words, signed Q1.31, or with OP1F_ENGINE_STEREO
//             2 x `frames`, left and right in turn. Unlike a synth engine's, nothing of the key is applied afterwards:
//             the drum sampler applies the key's gain, pan, fade and the velocity inside its own render, which this one
//             replaces, so an engine that wants them applies them itself. The drum's level, the sound's effect and the
//             mixer come after
//   values    the struck key's eight words as the unit plays them this block (its LFO applied): 0 pitch (semitones in the
//             top seven bits, `>> 25`, a fine part below), 1 start, 2 end (Q31 fractions of the sample's room), 3 play
//             mode (`>> 29`: 0 gate, 1 one shot, 2 group, 3 loop), 4 direction (reverse from 0x40000000; the fade's mode
//             in its two low bits), 5 pan, 6 fade (attack or release), 7 gain; 5 to 7 as the drum sampler page's knobs
//             leave them (0 to 0x7fffffff, the middle the knob's middle)
//   step      the drum sampler's playing rate for the key's pitch and the note, one value for the block: 2^27 with the
//             key's pitch 0 and the sound's octave 0 (a sample at its own speed), twice that an octave up
//   velocity  the note's velocity, 0 (softest) to about 0x7f000000 (hardest): MIDI's 0 to 127 in the top byte
//   events    OP1F_VOICE_... since the voice's last block
//   period    the length of a 96th of a beat, as a stage's block has it (level 6)
//   playing   not 0 while the tape plays
//   state     this voice's working memory (`voice_bytes`, cleared when given), or 0 when the engine asks none
//   key       the struck key, 0 to 23
// It lives for the call only: never keep it, nor `out`'s address. `render` answers not 0 while the voice still sounds,
// and 0 once it has ended (silence from this block on): the unit then takes the voice for the next note. A voice whose
// note has not begun (OP1F_VOICE_FRESH without OP1F_VOICE_BEGINS: handed over while the drum sampler sounded) renders
// silence and answers 0.
struct Op1fDrumVoiceBlock { unsigned bytes, slot, voice, frames, rate; int* out; const int* values;
                            unsigned step; int velocity; unsigned events, period, playing; void* state; unsigned key; };   // 56 bytes at base 63

// A drum engine that sounds: what its ask points at.
//   head         base 43's head, its `flags` OP1F_DRUM_ENGINE_VOICES, with OP1F_ENGINE_STEREO when `render` fills two
//                channels; `bytes` 48
//   cycles       what one call of `render` takes at most, for one voice, 1 to OP1F_ENGINE_CYCLES_MOST; timed and held
//                to it as a synth engine's (level 9): over it as level 9 says, the engine is switched off until the next
//                start and the drum sounds that ride it are silent. Eight voices may sound at once
//   voice_bytes  the working memory one voice needs, 0 to OP1F_ENGINE_VOICE_MOST; the base gives eight at its first frame,
//                from level 6's memory and inside its limits (one ask), cleared, never given back. Refused, the
//                engine's drum sounds are silent, with a line
//   voice_align  where each voice's memory begins: on a multiple of it, a power of two from 4 to OP1F_MEMORY_ALIGN_MOST
//   render       the engine, once a block for each voice that sounds, on the audio thread, one voice after another.
//                The rules of level 9's `render`: no waiting, allocating, logging, files, calls of the base or the
//                firmware; at most OP1F_STAGE_STACK_MOST bytes of stack; every word of `out` written. Not 0
//   reset        called on the display thread at the frame after a voice was handed to the engine, before that voice's
//                next `render`: the drum slot, the voice and its working memory. Until it has returned, the voice is
//                silent. 0 for none: OP1F_VOICE_FRESH says it in the voice's next block
// The ask names no address of the unit's and changes no place of the firmware. A card with such an ask names the mark
// op1f_drum_voices_1 beside op1f_drum_engine_1, so that a base before 63 leaves the pack out (it would take the ask
// for a page and let the drum sampler sound under it).
struct Op1fDrumVoices {
    Op1fKindHead head;                                              // +0
    unsigned cycles;                                                // +28
    unsigned voice_bytes, voice_align;                              // +32, +36
    unsigned (*render)(const Op1fDrumVoiceBlock* now);              // +40
    void (*reset)(unsigned slot, unsigned voice, void* state);      // +44
};
static_assert(sizeof(Op1fDrumVoices) == 48 && sizeof(Op1fDrumVoiceBlock) == 56, "base 63's drum engine that sounds");

// The mark of a base that lets a drum engine sound (a constant 1).
extern "C" const unsigned op1f_drum_voices_1 OP1F_NAMED("op1f_drum_voices_1");

// Base 65: more values (2026-12-08). Up to here every word is the earlier bases' (base 63's drum engine that sounds
// last); this part only adds behind it, and a pack whose tables have no more values runs as on base 63.
//
// An engine has eight values on the knobs, an effect four, a drum engine that sounds none of its own: what the unit
// keeps of each is its own engine's or effect's knob words. A pack that needs more (a filter's envelope, a second
// oscillator's shape, a mode) kept them in its own memory and its own level 7 values, where no LFO could reach them.
// From base 65 an engine (level 9), an effect (level 8) or a drum engine that sounds (base 63) may declare up to
// OP1F_MORE_MOST more values beside its knob values. The base keeps them for each place as it keeps the knob values:
//   - their starts when the owner picks the engine or the effect at a place;
//   - their values written with the sound (the base's own member "op1f_more", below) and kept for the place across a
//     start, the master's effect's in the base's store;
//   - handed to `render` and `process` every block, in the pack's own numbers, with the moves of the place's LFO
//     applied;
//   - handed to an LFO layer's wave (base 47) to move, as it moves the knob values.
// The pack shows them and turns them on its own page: no knob of the unit's turns them (op1f_more_get, op1f_more_set,
// op1f_more_heard below). They are the pack's values like the knob values: never a knob word of the unit's, never in
// a file of the unit's but the base's own member.
//
// The tables. An engine's, an effect's or a drum engine's table that has more values is its table as its level has it,
// then an Op1fMoreTable, with the head's `bytes` the size of the whole:
//   Op1fEngineMore      an Op1fEngine (284 bytes), then the tail: OP1F_ENGINE_MORE_BYTES, 292
//   Op1fEffectMore      an Op1fEffect (180 bytes), base 44's two words behind it (the wagon's picture at +180, the
//                       declaration of wagons at +184, OP1F_EFFECT_HOSTED_AT: 0 for none), then the tail:
//                       OP1F_EFFECT_MORE_BYTES, 196. An effect may declare wagons and more values together; an
//                       effect layer has no values of its own, so no more values either
//   Op1fDrumVoicesMore  an Op1fDrumVoices (48 bytes, OP1F_DRUM_ENGINE_VOICES in its flags), then the tail:
//                       OP1F_DRUM_VOICES_MORE_BYTES, 56. A drum engine of a page only has no more values
// The tail:
//   count   how many more values follow, 0 to OP1F_MORE_MOST; 0 is a table with none
//   values  `count` Op1fParam (level 8's: name, low, high, start), as the knob values have them: a name of 1 to 15
//           characters of a-z, 0-9, ' ', '-' and '_', no two of the table alike (the knob values' names counted); low <
//           high, high - low at most 65535; start inside the range. Not 0 when `count` is not
// A base before 65 reads the table its level knows and never the tail: a card with more values names op1f_more_1 (the
// pack tool writes the word), so that such a base leaves the pack out. A table whose tail breaks a rule above is
// used without its more values, with a line at the start; the rest of the card is used.
//
// The more values' numbers are their places in the tail: value 0 is `values[0]`. A later version of the pack adds
// values at the end and never moves one, as with the knob values: a sound keeps them by number.
//
// Kept with the sound. The base's own member "op1f_more" at the top of a synth or drum sound's file, beside
// "op1f_engine" and "op1f_effect", written when the unit writes the file, and kept for the slot across a start:
//   {"engine": {"name": "<engine>", "values": [v0, v1, ...]}, "effect": {"name": "<effect>", "values": [...]}}
// each part there only while the slot's engine or effect has more values. A part is taken back when its name is the
// engine or effect the loaded sound rides: each whole number in the list held to its value's range, a value the list
// does not hold (a shorter list, a member that is not a whole number) at its start. A part of a pack that is away is
// kept as it was loaded and written back as it was, so that the values come back with the pack. The master's effect's
// values are kept the same way in the base's store, as the base keeps the master's own member. Picking another engine
// or effect at a place puts its more values at their starts. The unit and a unit without open-field leave the member
// as it is.
//
// Handed to the pack. `render` and `process` are handed a longer block, with the same first words:
//   Op1fVoiceBlockMore      a synth engine's: level 9's Op1fVoiceBlock, then `more` and `more_count`; `bytes`
//                           OP1F_VOICE_MORE_BYTES, 60
//   Op1fDrumVoiceBlockMore  a drum engine's: base 63's Op1fDrumVoiceBlock, then the same two; `bytes` 64
//   Op1fEffectBlockMore     an effect's: level 8's Op1fEffectBlock, then the same two; `bytes` 52
//     more        the more values in the pack's own numbers, `more_count` of them, as set and moved for this block. It
//                 lives for the call only, as the block does
//     more_count  the table's count
// A block of these sizes is handed only to a table that has more values; any other is handed the block of its level,
// as on base 63. An effect run inside a pack (op1f_rack_run) is handed its more values at their starts.
//
// Moved by an LFO layer's wave. The wave's block (base 47) grows the same way: Op1fWaveBlockMore is base 47's
// Op1fWaveBlock, then the more values of the place's effect and of its engine, `bytes` OP1F_WAVE_MORE_BYTES, 216:
//   effect_more_count  0 to OP1F_MORE_MOST: the effect's more values handed (0 for an effect of the unit's own, or one
//                      with none)
//   effect_more        the values, in and out, in the pack's own numbers; effect_more_low, effect_more_high their
//                      ranges
//   engine_more_count  0 to OP1F_MORE_MOST: the more values of the pack's engine the place plays, a synth slot's
//                      engine or a drum slot's drum engine that sounds; 0 for every other
//   engine_more        in and out; engine_more_low, engine_more_high their ranges
// The base hands this block to every wave on base 65, whatever its pack was built for: a wave built for base 47 reads
// what it knows. The pointers lead to the base's own copy for the call: write the values there, inside the call. As
// with the knob values, a value written lasts one block and is held to its range; an effect's move plays in the same
// block, an engine's (synth or drum) at its next render, about 1.45 ms later; only a value written other than as
// handed counts as a move.
//
// The limits:
//   OP1F_MORE_MOST  how many more values one table may declare
enum { OP1F_MORE_MOST = 64 };
enum { OP1F_ENGINE_MORE_BYTES = 292, OP1F_EFFECT_MORE_BYTES = 196, OP1F_DRUM_VOICES_MORE_BYTES = 56 };
enum { OP1F_VOICE_MORE_BYTES = 60, OP1F_DRUM_VOICE_MORE_BYTES = 64, OP1F_EFFECT_BLOCK_MORE_BYTES = 52, OP1F_WAVE_MORE_BYTES = 216 };

// The tail of a table with more values.
struct Op1fMoreTable { unsigned count; const Op1fParam* values; };   // 8 bytes

// The tables with more values: what the ask points at, the head's `bytes` the size below.
struct Op1fEngineMore { Op1fEngine engine; Op1fMoreTable more; };              // 292 bytes
struct Op1fEffectMore { Op1fEffect effect; unsigned wagon_picture, wagons; Op1fMoreTable more; };   // 196 bytes
struct Op1fDrumVoicesMore { Op1fDrumVoices voices; Op1fMoreTable more; };      // 56 bytes

// The blocks handed to a table with more values: the level's block, then the more values.
struct Op1fVoiceBlockMore { Op1fVoiceBlock block; const int* more; unsigned more_count; };            // 60 bytes
struct Op1fDrumVoiceBlockMore { Op1fDrumVoiceBlock block; const int* more; unsigned more_count; };    // 64 bytes
struct Op1fEffectBlockMore { Op1fEffectBlock block; const int* more; unsigned more_count; };          // 52 bytes

// What a wave is handed from base 65: base 47's block, then the more values.
struct Op1fWaveBlockMore {
    Op1fWaveBlock wave;                                                            // +0, 184 bytes
    unsigned effect_more_count;                                                    // +184
    int* effect_more;                                                              // +188
    const int* effect_more_low;                                                    // +192
    const int* effect_more_high;                                                   // +196
    unsigned engine_more_count;                                                    // +200
    int* engine_more;                                                              // +204
    const int* engine_more_low;                                                    // +208
    const int* engine_more_high;                                                   // +212
};

// The more values of a block, or 0 and a count of 0 when the block is shorter (a base before 65, or a table with none).
// For `render` and `process`: op1f_more_of_voice(now, &count), and the same for a drum voice, an effect, a wave.
static inline const int* op1f_more_of_voice(const Op1fVoiceBlock* now, unsigned* count) {
    if (now->bytes < (unsigned)OP1F_VOICE_MORE_BYTES) { *count = 0; return 0; }
    const Op1fVoiceBlockMore* m = (const Op1fVoiceBlockMore*)now;
    *count = m->more_count;
    return m->more;
}
static inline const int* op1f_more_of_drum_voice(const Op1fDrumVoiceBlock* now, unsigned* count) {
    if (now->bytes < (unsigned)OP1F_DRUM_VOICE_MORE_BYTES) { *count = 0; return 0; }
    const Op1fDrumVoiceBlockMore* m = (const Op1fDrumVoiceBlockMore*)now;
    *count = m->more_count;
    return m->more;
}
static inline const int* op1f_more_of_effect(const Op1fEffectBlock* now, unsigned* count) {
    if (now->bytes < (unsigned)OP1F_EFFECT_BLOCK_MORE_BYTES) { *count = 0; return 0; }
    const Op1fEffectBlockMore* m = (const Op1fEffectBlockMore*)now;
    *count = m->more_count;
    return m->more;
}
static inline Op1fWaveBlockMore* op1f_more_of_wave(Op1fWaveBlock* now) {
    return now->bytes < (unsigned)OP1F_WAVE_MORE_BYTES ? (Op1fWaveBlockMore*)0 : (Op1fWaveBlockMore*)now;
}

static_assert(sizeof(Op1fMoreTable) == 8, "the tail of a table with more values is 8 bytes");
static_assert(sizeof(Op1fEngineMore) == OP1F_ENGINE_MORE_BYTES && OP1F_PLACE_IN(Op1fEngineMore, more) == 284,
              "an engine with more values is 292 bytes, its tail behind level 9's 284");
static_assert(sizeof(Op1fEffectMore) == OP1F_EFFECT_MORE_BYTES && OP1F_PLACE_IN(Op1fEffectMore, wagons) == OP1F_EFFECT_HOSTED_AT &&
              OP1F_PLACE_IN(Op1fEffectMore, more) == 188,
              "an effect with more values is 196 bytes, its tail behind base 44's 188");
static_assert(sizeof(Op1fDrumVoicesMore) == OP1F_DRUM_VOICES_MORE_BYTES && OP1F_PLACE_IN(Op1fDrumVoicesMore, more) == 48,
              "a drum engine that sounds with more values is 56 bytes, its tail behind base 63's 48");
static_assert(sizeof(Op1fVoiceBlockMore) == OP1F_VOICE_MORE_BYTES && OP1F_PLACE_IN(Op1fVoiceBlockMore, more) == 52 &&
              sizeof(Op1fDrumVoiceBlockMore) == OP1F_DRUM_VOICE_MORE_BYTES && OP1F_PLACE_IN(Op1fDrumVoiceBlockMore, more) == 56 &&
              sizeof(Op1fEffectBlockMore) == OP1F_EFFECT_BLOCK_MORE_BYTES && OP1F_PLACE_IN(Op1fEffectBlockMore, more) == 44,
              "the blocks with more values: the level's block, then two words");
static_assert(sizeof(Op1fWaveBlockMore) == OP1F_WAVE_MORE_BYTES && OP1F_PLACE_IN(Op1fWaveBlockMore, effect_more_count) == 184 &&
              OP1F_PLACE_IN(Op1fWaveBlockMore, engine_more_count) == 200 && OP1F_PLACE_IN(Op1fWaveBlockMore, engine_more_high) == 212,
              "what a wave is handed is 216 bytes from base 65");

// The helpers. `ask` is the number of the pack's ask whose table has more values (an engine, an effect or a drum engine
// that sounds), `place` where it plays: a synth sound's slot 0 to 7, a drum sound's OP1F_PLACE_DRUM + slot, the master
// OP1F_PLACE_MASTER (an effect only), `index` a more value's number, 0 to the tail's count - 1.
//
// The value as set, in the pack's own numbers, into `out`. Answers 0, or less than 0: OP1F_NOT_HERE (that place does
// not ride this engine or effect now), OP1F_BAD_NAME (no such ask with more values, no such value, or no such place for
// it), OP1F_NOT_NOW (not from the pack's frame function or its input function). From the frame function and the input
// function.
extern "C" int op1f_more_get(const Op1fCard* card, unsigned ask, unsigned place, unsigned index, int* out) OP1F_NAMED("op1f_more_get");

// The value set: held to its range, handed from the next block on, written with the sound at the unit's next save of
// it (the master's in the base's store) and kept for the place across a start. Answers 0, OP1F_NOT_HERE, OP1F_BAD_NAME,
// or OP1F_NOT_NOW (not from the pack's frame function). From the frame function only: an input function notes the
// turn it takes and the frame function sets the value.
extern "C" int op1f_more_set(const Op1fCard* card, unsigned ask, unsigned place, unsigned index, int value) OP1F_NAMED("op1f_more_set");

// The value as the pack's `render` or `process` was last handed it, the LFO's moves applied, in the pack's own numbers;
// when the place has not played in the last few blocks (eight, as op1f_param_heard has it), the value as set. Answers as
// op1f_more_get. From the frame function and the input function; it waits for nothing and takes no mask.
extern "C" int op1f_more_heard(const Op1fCard* card, unsigned ask, unsigned place, unsigned index, int* out) OP1F_NAMED("op1f_more_heard");

// The mark of a base that keeps and hands more values (a constant 1). A card with a table that has more values names
// it (the pack tool writes the word), so that a base before 65 leaves the pack out.
extern "C" const unsigned op1f_more_1 OP1F_NAMED("op1f_more_1");

// Base 65: the unit's LFO reaches more values (2026-12-08). Up to here every word is the earlier sections'; this part only
// adds behind them.
//
// The LFO page (T4) of a synth or drum sound reaches the more values of the sound's pack engine (a synth slot's engine,
// a drum slot's drum engine that sounds) and of its pack effect, for the LFO kinds that pick one parameter to move:
// value, element and velocity (the red knob walks on past the last parameter into the more values, and back; a red tap
// steps through them after the last parameter) and random (the red tap alone). The page shows the more value's name.
// The LFO's move then goes to that value: offset = move * (high - low) >> 15, `move` the LFO's output from -32768 to
// 32767, added to the value as set and to any LFO layer wave's move (base 47), held to [low, high], for that one block's
// `render` or `process`; op1f_more_heard answers it too. The unit's parameter under the LFO's last lane stays still
// while a more value is chosen. The midi and tremolo kinds are as they were.
//
// The choice, one per place 0 to 15 (the master has no LFO page of its own):
//   0                                  none: the LFO moves the unit's parameters as before
//   OP1F_LFO_MORE_ENGINE + index       more value `index` of the place's engine (OP1F_LFO_MORE_ENGINE 1: 1 to 64)
//   OP1F_LFO_MORE_EFFECT + index       more value `index` of the place's effect (65 to 128, OP1F_LFO_MORE_LAST)
// It holds while it fits: the place's LFO of the value, element, velocity or random kind, its destination the choice's
// part (the engine or the effect), its parameter at the target's last one (random: the last alone, not "all"), and the
// part riding a table with more than `index` more values. A set that does not fit answers OP1F_BAD_VALUE; a choice that
// stops fitting (the LFO's kind, destination or parameter changed elsewhere, a sound loaded) is dropped; picking another
// engine or effect drops its part's choice. Kept with the sound: the part of the base's member "op1f_more" (section "Base 65: more values") holds
// "lfo": index while its choice is set, at most one part of a sound:
//   {"engine": {"name": "<engine>", "values": [v0, v1, ...], "lfo": 1}}
// and a loaded part's "lfo" is taken with its values (a whole number below the table's count; else no choice). A part
// of a pack that is away keeps its "lfo" and writes it back as loaded. A base before 65 skips the key.
enum { OP1F_LFO_MORE_ENGINE = 1, OP1F_LFO_MORE_EFFECT = 65, OP1F_LFO_MORE_LAST = 128, OP1F_LFO_MORE_NOT_THE_PLACES = 255 };

// The choice of the place's own LFO (the one the LFO page shows) into *choice: 0, or OP1F_BAD_NAME (place not 0..15),
// OP1F_NOT_NOW (not from the pack's frame or input function).
extern "C" int op1f_lfo_more_get(const Op1fCard* card, unsigned place, unsigned* choice) OP1F_NAMED("op1f_lfo_more_get");
// The choice set (0 drops it), as the owner would on the page: 0, OP1F_BAD_NAME, OP1F_BAD_VALUE (not one of the place's
// ride now, or not fitting the place's LFO now: above), OP1F_NOT_NOW (not from the frame or input function). Kept with
// the sound. A pack that swaps LFOs of its own in and out of the place's own (the lfo pack's lamp) gets the choice of
// the LFO leaving and sets the arriving one's, after its words are in place.
extern "C" int op1f_lfo_more_set(const Op1fCard* card, unsigned place, unsigned choice) OP1F_NAMED("op1f_lfo_more_set");
// The audio thread, right before a pack calls the apply of an LFO object of the value, element, velocity or random kind
// itself: the next such call with `block` is place's, with `choice` (its stock word at the last single lane for the
// choice to play, as for the place's own); OP1F_LFO_MORE_NOT_THE_PLACES: the call's words are not the place's own
// (another effect's words swapped in): the base leaves the call to stock. Taken by that call; the next mark replaces it.
extern "C" void op1f_lfo_more_call(unsigned place, const void* block, unsigned choice) OP1F_NAMED("op1f_lfo_more_call");
// The mark of a base whose LFO page reaches more values (a constant 1). A pack that should run on older bases names
// these weakly (`&op1f_lfo_more_call != 0`).
extern "C" const unsigned op1f_more_2 OP1F_NAMED("op1f_more_2");

// Base 66: a sound that goes first. Up to here every word is the earlier bases' (base 65's more values and LFO page
// last); this part only adds behind it, and a pack that never calls it plays as on base 65.
//
// 13. op1f_extra_first(card, sound), from any function of the pack on any thread: this pack's one sound that goes first
//     (0 to 15, as in rule 2; any other number, -1, for none). 1 when noted; 0 when the card has not joined (rule 1).
//     A later call replaces the sound; each pack marks one. When the load guard (rule 6) would refuse a note on of
//     that sound for room, the oldest tails of the other extras end early, oldest first, only as many as the note's
//     room needs: a tail is a voice that still sounds with its key up, its release ringing. A synth sound's tail fades
//     in one block (1.45 ms, the unit's own fall when it takes a voice for another note) and is freed; its sound and
//     its held notes go on. A drum sampler's (type 9) tail is ended only in its one-shot and group modes, where a key
//     up alone does not end the sample, by the unit's own choke at that key's release rate, and only when that fade
//     is over within three blocks; in its other modes a key up already fades the sample, and a dbox (type 10) has no
//     faster end than its own decay: neither is ended. An extra counts a tail for what one more voice costs it, which
//     it learns once it has played one voice and several; until then its tails are not ended. The note waits on the
//     base's list meanwhile and starts once the tails are silent: one or two blocks later (3 ms) for synth tails, up
//     to four (6 ms) for drum ones. Never a voice whose key is held, never the unit's own sound, never a tail of
//     another sound that goes first. When the tails there are cannot free the note's room, or after four blocks, the
//     note is refused as before (rule 4, OP1F_EXTRA_WHY_LOAD). A sequencer marks the part it most needs
//     heard, a melody over a bass's tails, and marks none when that part plays on the unit's own sound. The log's
//     guard line counts the tails shortened. Declare the name weak: on an older base its address is 0 and nothing
//     goes first.
extern "C" int op1f_extra_first(const Op1fCard* card, int sound) OP1F_NAMED("op1f_extra_first");

// Base 68: a part of a file. op1f_read reads a file whole, which holds the frame function (and so the display) for as
// long as the file takes: tens of megabytes take seconds. op1f_read_part reads a part of a file of one of the pack's
// folders, so that a pack loads a large file a piece a frame, behind a page or popup that says how far it is.
//   `bytes` bytes of the file `name` of the pack's folder `folder` (names and folders as op1f_read's) from byte
//   `offset` into `buffer`. Answers the bytes read: `bytes`, fewer at the file's end, 0 at or past its end. Or less
//   than 0: OP1F_NO_FILE (no line), OP1F_TOO_LARGE (`bytes` over OP1F_READ_PART_FRAME, or no buffer), OP1F_NOT_NOW
//   (not from the pack's own frame function, the disk mode open, or the frame's allowance spent: nothing is read, ask
//   again at a later frame), OP1F_NO_FOLDER, OP1F_BAD_NAME, OP1F_FAILED (the open, the seek or the read failed; a line).
//   A pack reads at most OP1F_READ_PART_FRAME bytes a frame, all its calls of that frame together: a call that asks
//   for more than is left of it reads nothing and answers OP1F_NOT_NOW. Each call opens and closes the file; nothing
//   is held between calls, so the file may be written or taken away between two. From the pack's own frame function
//   only. A pack that calls it names the mark op1f_read_part_1 (its call does), so a base before 68 leaves it out.
enum { OP1F_READ_PART_FRAME = 256 << 10 };
extern "C" int op1f_read_part(const Op1fCard* card, unsigned folder, const char* name, unsigned offset, void* buffer, unsigned bytes) OP1F_NAMED("op1f_read_part");

// The mark of a base that offers op1f_read_part (a constant 1).
extern "C" const unsigned op1f_read_part_1 OP1F_NAMED("op1f_read_part_1");

// Base 69: op1f_note_on_at on the drum. Up to here every word is the earlier bases' (base 68's part of a file last);
// this part only adds behind it, and on the synth op1f_note_on_at plays as on base 51.
//   On the drum, op1f_note_on_at (level 5) plays the pad `note` of the kit that is loaded, as op1f_note_on does, raised
//   or lowered by `cents` to the nearest whole semitone (a half away from 0): the drum takes whole semitones, so -49 to
//   49 cents play the pad as it is. The semitones are held so that with twelve for each step of the drum sound's
//   octave (its octave keys, -4 to 4) they stay within -48 to 47: at the octave 0 the whole -48 to 47, at +2 at most
//   23; at the top octave, +4, the pad plays as it is or lower. On an emulated unit a kit of samples followed the
//   offset, and one of the unit's drum sounds made by an engine with no samples kept its pitch. The kit is not changed. The same checks, list, counts and answers as op1f_note_on; end the note with
//   op1f_note_off of the same pad. op1f_note_bend still answers 0 on the drum. When a synth sound is loaded while such a
//   note sounds, the unit begins its held notes again, and the pad then plays without the offset.
//   From base 69 a pack that calls op1f_note_on_at while the unit is on the drum plays the pad there, where a base 51
//   to 68 answered 0 and played nothing. A pack that needs op1f_note_on_at on the drum names the mark
//   op1f_note_at_drum_1, so a base 51 to 68 leaves it out.

// The mark of a base whose op1f_note_on_at plays on the drum too (a constant 1).
extern "C" const unsigned op1f_note_at_drum_1 OP1F_NAMED("op1f_note_at_drum_1");

// Base 71: the tape's place and a capture (module/build_b71_tape_capture.cpp). Up to here every word is the earlier
// bases' (base 69's op1f_note_on_at on the drum last); this part only adds behind it. No new level or kind of ask.
//
// A pack reads where the tape is, where its loop's ends are and what it does; and it takes what the master hears of
// one stock tape track, after the master effect, into a buffer of its own, frame by frame as the tape plays it. The
// base only listens: the pack plays the tape itself, or leaves that to the owner.
//
// The rules.
//   1. op1f_tape_now(now), from any thread, the audio thread included: it reads a few words, takes no lock and calls
//      nothing. The caller sets now->bytes to its record's size, 32 or more; the base fills at most that many bytes
//      and sets `bytes` to what it filled. 0 when filled; not 0 when `now` is 0 or `bytes` is under 32 (nothing is
//      written). While the loop is on and the tape goes back to its start at its end, `place` is inside the loop as
//      the tape plays it: a place at or past loop_out is given as loop_in + (place - loop_out) modulo the loop's
//      length, so `place` is below loop_out then. After a stop the tape may play between two frames (`fraction` not
//      0) until the loop's return or a jump. The values are read one after the other: on another thread than the
//      audio thread, `place` and `blocks` may belong to two blocks 1.5 ms apart.
//   2. op1f_tape_capture(card, capture), from the pack's frame function. 0: taken. OP1F_TAPE_CAPTURE_REFUSED, with a
//      line in the log that says why, and nothing changed: no card or no record, `bytes` under 32, `track` over 3,
//      `frames` 0, a flag this base does not know, from + frames past the tape's end (OP1F_TAPE_FRAMES), `buffer` 0 or
//      not on 4 bytes, `room` under 8 x frames, the tape records, the disk mode is open, the loop is on and the range
//      runs over the loop's end (from < loop_out < from + frames: the tape would never play it in order), or eight
//      other packs keep the state of a capture of theirs (rule 6). OP1F_TAPE_CAPTURE_BUSY: a capture, this card's or
//      another's, waits or runs (one at a time on the unit). The base keeps a copy of the record, so the pack may
//      reuse the record at once; the buffer is the base's to write until the capture is done, failed or ended.
//   3. Once taken the capture waits. From the next block on, while the tape moves, the base lowers the three other
//      stock tracks to silence, after every pack's tape gain (base 56), and says 0 for tracks 5 to 8 in
//      op1f_tape_gain()'s words (they fall silent only when the pack that plays them applies those words: 8 tracks
//      up to version 21 does not, so they are heard in the capture); with OP1F_TAPE_CAPTURE_QUIET it also leaves out the synth's and the drum's sound
//      after their effects and their stages, extra sounds (base 59) included, but never while the tape records (a
//      recording fails the capture, rule 4, and keeps the synth and the drum from its first block on). It runs when
//      three things hold: the tape has moved OP1F_TAPE_CAPTURE_SETTLE + `lead` frames since it was taken (64 frames a
//      block it moves, whatever its speed), it moves forward at normal speed on a whole frame (or comes back to a
//      whole frame at the loop's return; between two frames too with OP1F_TAPE_CAPTURE_BETWEEN), and it reaches
//      frame `from`. Then each frame the master hears after the master effect, after every pack's stage there (as a
//      listening stage hears it), goes into `buffer` at 2 x (frame - from), left then right, Q1.31 as a stage's
//      block, until frame from + frames - 1. The capture follows the tape frame by frame, across the loop's return in
//      the middle of a block too.
//      The settle is the time the other tracks take to fade out. It does not wait for the master effect: a delay or
//      reverb on the master still rings with what played before the take, and that ring is in the first frames. For
//      a master effect with a long tail, give a `lead` as long as the tail.
//      When it begins: the first time the tape reaches `from` after it has moved SETTLE + `lead` frames since the
//      take. With the loop on and from = loop_in, that is the first pass that starts at least SETTLE + `lead` frames
//      after the take: a take made while the tape stands at the loop's start waits one pass and takes the second (a
//      later one when the loop is shorter than SETTLE + `lead` frames). With the loop off, the tape must be playing
//      at least SETTLE + `lead` frames before it reaches `from`; else the capture waits until the tape comes to
//      `from` again. To hear the loop as it sounds when it has played once already (an echo's tail from its end into
//      its start), give a `lead` of a pass's length.
//      Between frames: after a stop the tape plays between two frames (op1f_tape_now's `fraction` not 0) until the
//      loop's return or a jump. Without OP1F_TAPE_CAPTURE_BETWEEN a capture does not begin there: with the loop on it
//      begins after the loop's return, with the loop off it waits for a jump. With OP1F_TAPE_CAPTURE_BETWEEN it
//      begins there too, and frame f of the buffer is the sample the tape reads `fraction` sixty-fourths of a frame
//      after frame f.
//   4. Then it is done: *frames says `frames`, and the other tracks, the synth and the drum are heard again from the
//      block it ended. Once its last frame is written and the tape follows on (or stops) after it, it is done even
//      when the tape records, another tape is loaded or the disk mode opens right after that last frame. It fails,
//      keeping the frames written so far, when the tape stops or winds while it runs
//      (OP1F_TAPE_CAPTURE_STOPPED), when the tape's place does not follow on while it runs (a jump, the loop's ends
//      moved, the loop's return inside the range: OP1F_TAPE_CAPTURE_JUMPED), when the tape leaves normal forward speed
//      while it runs (OP1F_TAPE_CAPTURE_SPEED), when the tape records while it waits or runs
//      (OP1F_TAPE_CAPTURE_RECORDED), or when another tape is loaded or the disk mode opens (OP1F_TAPE_CAPTURE_LEFT).
//      While it waits the place may go anywhere: only a running capture fails on a jump. When the place does not
//      follow on right after the block that began the capture, it waits again, its frames forgotten. Waiting has no
//      time limit: the pack ends it when the owner gives up.
//   5. op1f_tape_capture_state(card, frames), from any thread: the card's state (OP1F_TAPE_CAPTURE_NONE and the rest
//      below), and, when `frames` is not 0, the frames written into the buffer so far. A done or failed capture keeps
//      its state until the card ends it or takes a new one.
//   6. op1f_tape_capture_end(card), from the pack's frame function: the card's capture ends, in any state; its state
//      is OP1F_TAPE_CAPTURE_NONE after it, and the base writes no more into its buffer. The base keeps the states of
//      eight packs' captures at most: a pack ends its capture once it has read what it needs.
//   7. What frame f of the buffer holds: what the master hears at the sample the tape plays frame f (a fraction of a
//      frame later with OP1F_TAPE_CAPTURE_BETWEEN, rule 3). The tape's own playback, the track's level and pan in the
//      mixer, any pack's tape gain on that track, the loop's crossfade at its return, the master effect and the stages
//      after it are all in it; in the first frames, a master effect's tail of what played before the take too (rule 3).
//   8. The log: one line when a capture is taken, one when it is refused (and why), one when it is done or fails.
//      Nothing is said on the audio thread.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_tape_capture is 0 and nothing is captured. The mark's address is not 0 on base 71 on.
extern "C" const char op1f_tape_capture_1 OP1F_NAMED("op1f_tape_capture_1");

enum { OP1F_TAPE_FRAMES = 15876000,                    // the tape's length in frames: 6 minutes at 44,100 a second
       OP1F_TAPE_CAPTURE_SETTLE = 4096 };              // frames the tape moves after a take before a capture may begin: the other tracks fade out over that time (a master effect's tail may ring on: rule 3)

// The tape now (rule 1). Op1fTapeNow.flags:
enum { OP1F_TAPE_LOOP = 1,                             // the loop is on
       OP1F_TAPE_PLAYS = 2,                            // the tape plays (or records: it moves forward under the play key)
       OP1F_TAPE_RECORDS = 4,                          // it records
       OP1F_TAPE_WINDS = 8,                            // it winds
       OP1F_TAPE_REVERSE = 16,                         // it runs backwards
       OP1F_TAPE_NORMAL = 32,                          // it moves forward at normal speed, one frame a frame
       OP1F_TAPE_MOVES = 64 };                         // it moves: it plays, winds, or still slows down after a stop
struct Op1fTapeNow {
    unsigned bytes;      // in: the record's size, 32 or more; out: the bytes filled
    unsigned place;      // the tape's place in frames: the first frame of the block the tape reads next (inside the loop, below loop_out, while the tape goes back to the loop's start at its end: rule 1)
    unsigned fraction;   // the place's sixty-fourths of a frame, 0 to 63 (0 whenever the tape stands on a whole frame; after the loop's return it is 0)
    unsigned loop_in;    // the loop's first frame
    unsigned loop_out;   // the frame after the loop's last: the loop plays loop_in to loop_out - 1, and the frame after loop_out - 1 is loop_in
    unsigned flags;      // OP1F_TAPE_LOOP and the rest above
    unsigned track;      // the selected track: 0 to 3 for tracks 1 to 4 (4 to 7 with a pack that adds tracks)
    unsigned blocks;     // blocks of 64 frames the tape has read since the start: it grows while the tape moves
};                       // 32 bytes

// The capture (rules 2 to 8). Op1fTapeCapture.flags:
enum { OP1F_TAPE_CAPTURE_QUIET = 1,                   // the synth's and the drum's sound left out while it waits and runs
       OP1F_TAPE_CAPTURE_BETWEEN = 2 };                // it may begin while the tape plays between two frames, after a stop (rule 3)
struct Op1fTapeCapture {
    unsigned bytes;      // 32 or more
    unsigned track;      // 0 to 3: tape track 1 to 4
    unsigned from;       // the first frame
    unsigned frames;     // how many: from to from + frames - 1
    unsigned lead;       // frames the tape moves, the other tracks lowered, before the capture may begin, beyond OP1F_TAPE_CAPTURE_SETTLE (a master effect's tail: rule 3)
    unsigned flags;      // OP1F_TAPE_CAPTURE_QUIET, OP1F_TAPE_CAPTURE_BETWEEN
    int* buffer;         // 2 x frames words: left, right, left, right... Q1.31, as a stage's block
    unsigned room;       // the buffer's size in bytes: 8 x frames or more
};                       // 32 bytes
// What op1f_tape_capture answers (0: taken).
enum { OP1F_TAPE_CAPTURE_REFUSED = 1, OP1F_TAPE_CAPTURE_BUSY = 2 };
// The states op1f_tape_capture_state answers.
enum { OP1F_TAPE_CAPTURE_NONE = 0,                     // the card has no capture (never taken, or ended)
       OP1F_TAPE_CAPTURE_WAITING = 1,                  // taken: the other tracks are lowered; it waits for the lead and for frame `from`
       OP1F_TAPE_CAPTURE_RUNNING = 2,                  // frames go into the buffer; *frames how many so far
       OP1F_TAPE_CAPTURE_DONE = 3,                     // all `frames` frames are in the buffer
       OP1F_TAPE_CAPTURE_STOPPED = -1,                 // it ran, and the tape stopped (or wound) before the last frame
       OP1F_TAPE_CAPTURE_JUMPED = -2,                  // it ran, and the tape's place did not follow on
       OP1F_TAPE_CAPTURE_SPEED = -3,                   // it ran, and the tape left normal forward speed
       OP1F_TAPE_CAPTURE_RECORDED = -4,                // the tape recorded, while it waited or ran
       OP1F_TAPE_CAPTURE_LEFT = -5 };                  // another tape was loaded, or the disk mode opened

// The tape now (rule 1). Any thread.
extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now");
// A capture taken (rule 2). From the pack's frame function: 0 taken, else OP1F_TAPE_CAPTURE_REFUSED or _BUSY.
extern "C" int op1f_tape_capture(const Op1fCard* card, const Op1fTapeCapture* capture) OP1F_NAMED("op1f_tape_capture");
// The card's state, and the frames written so far (rule 5). Any thread.
extern "C" int op1f_tape_capture_state(const Op1fCard* card, unsigned* frames) OP1F_NAMED("op1f_tape_capture_state");
// The card's capture ends, in any state (rule 6). From the pack's frame function.
extern "C" void op1f_tape_capture_end(const Op1fCard* card) OP1F_NAMED("op1f_tape_capture_end");

// Base 72: a write into a tape track (module/build_b72_tape_write.cpp). Up to here every word is the earlier bases'
// (base 71's tape place and capture last); this part only adds behind it. No new level or kind of ask.
//
// A pack writes frames of its own into one of tape tracks 1 to 4 over a range, as one step of the unit's own undo:
// tape and the undo key bring back what the track held there, as after the unit's own edits. A capture's buffer
// (base 71) goes back as it came.
//
// The rules.
//   1. op1f_tape_write(card, write), from the pack's frame function. 0: taken. OP1F_TAPE_WRITE_REFUSED, with a line
//      in the log that says why, and nothing changed: no card or no record, `bytes` under 24, `track` over 3, `frames`
//      0, from + frames past the tape's end (OP1F_TAPE_FRAMES), `buffer` 0 or not on 4 bytes, a flag this base does
//      not know, the tape records, winds, plays or still slows down after the stop key (about two seconds: until
//      op1f_tape_now no longer shows OP1F_TAPE_MOVES), the disk mode is open, no tape is loaded, or eight other packs keep the
//      state of a write of theirs (rule 6). OP1F_TAPE_WRITE_BUSY, with a line: a write, this card's or another's, or a
//      capture (base 71) waits or runs: one at a time on the unit. So, from base 72 on, a capture taken while a write
//      waits or runs answers OP1F_TAPE_CAPTURE_BUSY too. The base keeps a copy of the record, so the pack may reuse the
//      record at once; the buffer it reads later (rule 2).
//   2. Once taken the write waits for the key thread's next turn, which the base asks for at once: it comes within
//      milliseconds. There the whole write is made in one go: the frames of `buffer`, word 2 x (frame - from) left and
//      the next right, Q1.31 as a stage's block, replace what the track holds over frames from to from + frames - 1,
//      as they are: no level, no fade at the range's ends. Keep the buffer as it is while the state is
//      OP1F_TAPE_WRITE_WAITING.
//   3. Done (OP1F_TAPE_WRITE_DONE): the track plays the new frames from then on. Tape and the undo key bring back
//      what it held, the redo key the write again, as for the unit's own edits; like them, the write may let the
//      oldest undo steps go to make its room. Nothing else changes: the other tracks, the track outside the range,
//      the clips, the mixer, the effects, the unit's clipboard. Until the unit has saved the tape, which it does by
//      itself once it is idle, a power cut leaves the track as it was.
//   4. Not written, each with a line in the log, the track as it was: OP1F_TAPE_WRITE_UNIT_BUSY (the unit's own edits
//      were at work or one was queued, the tape still held audio the unit had not yet saved, which it does by itself
//      once idle, or another pack's edit holds the undo step: ask again later), OP1F_TAPE_WRITE_MOVED (the tape
//      played, recorded or wound before the turn), OP1F_TAPE_WRITE_ROOM (the tape has not room enough for the write
//      even with every older undo step let go: the base then lets none go), OP1F_TAPE_WRITE_FAILED (the write itself
//      failed and was undone; until the next edit, the unit's redo key would bring back the part written: tell the
//      owner not to press it), OP1F_TAPE_WRITE_LEFT (another tape was loaded, or the disk mode opened).
//   5. op1f_tape_write_state(card), from any thread: the card's state (OP1F_TAPE_WRITE_NONE and the rest below). A
//      done or failed write keeps its state until the card ends it or takes a new one.
//   6. op1f_tape_write_end(card), from the pack's frame function: the card's state goes back to OP1F_TAPE_WRITE_NONE,
//      and a write that still waits is withdrawn: nothing is written. When the key thread has already begun it, it
//      runs to its end and the state stays OP1F_TAPE_WRITE_WAITING until then (a fraction of a second), then NONE:
//      free or change the buffer once the state is not WAITING. The base keeps the states of eight packs' writes at
//      most: a pack ends its write once it has read the state.
//   7. The log: one line when a write is taken or refused (and why), one when it is done, not written or withdrawn.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_tape_write is 0 and nothing is written. The mark's address is not 0 on base 72 on.
extern "C" const char op1f_tape_write_1 OP1F_NAMED("op1f_tape_write_1");

struct Op1fTapeWrite {
    unsigned bytes;      // 24 or more
    unsigned track;      // 0 to 3: tape track 1 to 4
    unsigned from;       // the first frame written
    unsigned frames;     // how many: from to from + frames - 1
    const int* buffer;   // 2 x frames words: left, right, left, right... Q1.31, as a capture's buffer came
    unsigned flags;      // 0: none yet
};                       // 24 bytes
// What op1f_tape_write answers (0: taken).
enum { OP1F_TAPE_WRITE_REFUSED = 1, OP1F_TAPE_WRITE_BUSY = 2 };
// The states op1f_tape_write_state answers.
enum { OP1F_TAPE_WRITE_NONE = 0,                       // the card has no write (never taken, or ended)
       OP1F_TAPE_WRITE_WAITING = 1,                    // taken: the key thread writes it at its next turn
       OP1F_TAPE_WRITE_DONE = 2,                       // the track holds the frames, as one step of the unit's undo
       OP1F_TAPE_WRITE_UNIT_BUSY = -1,                 // the unit's own edits were at work or queued, the tape's audio not yet saved, or another pack's edit holds the undo step
       OP1F_TAPE_WRITE_MOVED = -2,                     // the tape played, recorded or wound before the turn
       OP1F_TAPE_WRITE_ROOM = -3,                      // the tape has not room enough
       OP1F_TAPE_WRITE_FAILED = -4,                    // the write failed and was undone
       OP1F_TAPE_WRITE_LEFT = -5 };                    // another tape was loaded, or the disk mode opened

// A write taken (rules 1 and 2). From the pack's frame function: 0 taken, else OP1F_TAPE_WRITE_REFUSED or _BUSY.
extern "C" int op1f_tape_write(const Op1fCard* card, const Op1fTapeWrite* write) OP1F_NAMED("op1f_tape_write");
// The card's state (rule 5). Any thread.
extern "C" int op1f_tape_write_state(const Op1fCard* card) OP1F_NAMED("op1f_tape_write_state");
// Back to OP1F_TAPE_WRITE_NONE, a waiting write withdrawn (rule 6). From the pack's frame function.
extern "C" void op1f_tape_write_end(const Op1fCard* card) OP1F_NAMED("op1f_tape_write_end");

// Base 73: paint under the unit's notices (module/build_b73_under.cpp). Up to here every word is the earlier bases'
// (base 72's write into a tape track last); this part only adds behind it. No new level or kind of ask.
//
// On a screen of the unit's, a frame function paints after the unit has drawn the whole picture, its popups and
// notices included (the octave, the count-in, undo, save, help, the sequencer's notice, the countdown to switch off):
// what it paints lies over them. An under function is called before they are drawn, so they lie over its paint as
// over the unit's own screen.
//
// The rules.
//   1. A pack joins once, from its frame function: op1f_under_join(card, fn). 1 when fn is on the list for that card
//      (joined now, or already: a second call with the same card and function changes nothing); 0 when card or fn is
//      0, the card is not one of the cards the base serves, or the list holds OP1F_UNDER_JOINS functions. There is no
//      leave: a function with nothing to paint in a frame returns at once.
//   2. Each frame, on any screen (the unit's own included), after the unit has drawn the screen and before every
//      card's frame function, the base calls each joined function, in the order joined, with the same Op1fFrame the
//      frame functions get; but only for a card whose frame function is called in this frame: a card switched off or
//      left out is passed by, and so is every card in a frame in which the base calls no frame function. A function
//      joined during these calls is called from the next frame on.
//   3. The order of a frame on a screen of the unit's: the screen, the under functions, the unit's own popups and
//      notices, the frame functions, the late functions (base 61), so frame and late functions still paint over the
//      popups there. While a card whose function joined has its frame function called, the base holds the unit's
//      popups and notices back on every screen and draws them after the under functions; the screen shown itself is
//      never held back. The hold is asked at the end of a frame for the next one, so in the first frame of a card
//      switched on, its function's paint may lie over a popup once. Over a pack's page (77) the order stays the one
//      the base keeps there: the page, the under functions, the frame functions, the late functions, then the base's
//      notice and the unit's popups over them all.
//   4. Inside it everything a frame function may do holds the same way: the paint helpers on the frame's canvas, the
//      text, the files, the log, the page's calls. The base counts the call as one of the card's own, as for its frame
//      function, and adds its time to the card's frame call in the base's measure (the log's "frame call" line), so
//      every rule the base keeps per card holds. Two under functions paint in the order they joined: the later one's
//      marks lie over the earlier one's, and every frame function's over both.
//   5. Display thread only: op1f_under_join from the pack's frame function; fn is called on the display thread, and
//      must return promptly as a frame function must.
//   6. The log: one line when a card's function joins, one the first time the list is found full; the first eight
//      times each of the unit's popups is drawn over the paint under it, one line of the base's.
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_under_join is 0 and the pack paints from its frame function instead. The mark's address is not 0 on
// base 73 on.
extern "C" const char op1f_under_1 OP1F_NAMED("op1f_under_1");

enum { OP1F_UNDER_JOINS = 16 };

// A pack's under function: this frame's paint under the unit's popups and notices, with the frame's record (rule 2).
typedef void (*Op1fUnderFn)(const Op1fFrame* frame);

// A pack's function joins the list (rule 1). From the pack's frame function (the display thread).
extern "C" int op1f_under_join(const Op1fCard* card, Op1fUnderFn fn) OP1F_NAMED("op1f_under_join");

// Base 77: the room the unit's sound has free (module/build_b75_usage.cpp). Up to here every word is the earlier bases'
// (base 73's under functions last); this part only adds behind it. No new level or kind of ask.
//
// op1f_sound_free(), from the display thread (a pack's frame function, or its key or page functions): per mille of a
// sound block (580,498 cycles: 64 frames at 44.1 kHz) that the unit has free under the guard's line (900 per mille),
// the same figure the settings' PERFS page shows as FREE. The base works it out every four seconds (from base
// 88 also once another sound came into play, other effects run or a heavier moment came): the heaviest
// moment it saw of the sound in play (up to base 87: of any sound), replayed with what runs now (each part that runs at
// the larger of its share in that moment and its second heaviest block of the last four seconds), with the tape and the
// master effect at their heaviest beside any sound. A pack that adds sound work while the unit plays (an effect, a
// voice, a wave) asks it before it adds, and refuses only what the unit cannot take: the guard of the unit's whole
// sound switches off, by measure, a part whose cost grows past what the block holds. Before the first measure it
// answers the whole line (900).
//
// A pack that uses it takes these names as optional (weak) ones on its own declarations, so it still runs on an older
// base, where op1f_sound_free is 0 and the pack keeps its own rule. The mark's address is not 0 on base 77 on.
extern "C" const unsigned op1f_sound_free_1 OP1F_NAMED("op1f_sound_free_1");
extern "C" unsigned op1f_sound_free() OP1F_NAMED("op1f_sound_free");

// Base 78: a drum engine's own rides (module/build_r21_drum.cpp). Up to here every word is the earlier bases' (base
// 77's room the sound has free last); this part only adds behind it. No new level or kind of ask.
//
// A pack learns which drum sounds ride its own drum engine, and may put a drum sound on it by itself (a pack whose
// engine works on every kit, say, with the owner's consent in its settings). It learns nothing of any other engine:
// which one a sound rides, or whose it is.
//   1. op1f_riding (level 8) answers for an ask of kind OP1F_ASK_DRUM_ENGINE too: bit n is set while drum sound n
//      (0 to 7) rides that engine and plays the drum sampler, and the sound loaded there last has been read back (a
//      sound loaded and not read back yet answers 0 until the base's next frame reads it). From where it is called for
//      the other kinds; it reads single words and waits for nothing. On a base before 78 it answers 0 for such an ask.
//   2. op1f_drum_engine_pick(card, ask, slot): the ride of drum sound `slot` (0 to 7) on the card's drum engine `ask`,
//      as the drum's engine list begins it when the owner picks the engine's row, for a sound that plays the drum
//      sampler and rides no engine. The sound stays as it is: no kit is loaded or asked again, and the list's grace
//      after a pick is not given, so a sound loaded there afterwards rides what its file names. The base writes the
//      member op1f_engine at its next frame and tells the more values (base 65) as for a pick. It says no line.
//      Answers 0 when the sound rides the engine (now, or already), or less than 0, nothing changed:
//        OP1F_NOT_NOW    not from the card's frame function; the drum's sound list shows; a sound loaded on that
//                        slot is not read back yet. Ask again at a later frame
//        OP1F_NOT_HERE   the sound rides another engine, or plays another of the unit's engines (dbox)
//        OP1F_BAD_NAME   the card not in use; no such ask, not of kind OP1F_ASK_DRUM_ENGINE, or not registered (left
//                        aside at the start); a slot past 7
//      From the card's frame function only (the display thread). Any pick of the owner's on that sound (the list, MIDI)
//      or a sound loaded there afterwards decides as it does after the list's pick of the engine.
//
// A pack that also runs on an older base takes these names as optional (weak) ones on its own declarations, and uses
// them only while the mark's address is not 0:
//   extern "C" const unsigned op1f_drum_rides_1 OP1F_NAMED("op1f_drum_rides_1") __attribute__((weak));
//   extern "C" int op1f_drum_engine_pick(const Op1fCard*, unsigned, unsigned) OP1F_NAMED("op1f_drum_engine_pick") __attribute__((weak));
extern "C" int op1f_drum_engine_pick(const Op1fCard* card, unsigned ask, unsigned slot) OP1F_NAMED("op1f_drum_engine_pick");

// The mark of a base whose op1f_riding answers for a drum engine ask and that offers op1f_drum_engine_pick (a constant 1).
extern "C" const unsigned op1f_drum_rides_1 OP1F_NAMED("op1f_drum_rides_1");

// Base 79: the tapes on the unit, and sub folders (module/build_b79_tapes.cpp, module/build_r2_folders.cpp). Up to here
// every word is the earlier bases' (base 78's drum engine's own rides last); this part only adds behind it. No new level
// or kind of ask.
//
// A pack that keeps values with the tape (level 7) learns which places of the unit's tape list hold a tape, which one
// is loaded, and its own value in each, so that it can let go of what it keeps for a tape that is gone; and any pack
// may keep files in sub folders of its own folders (level 3). With no new name, base 58's op1f_sound_set_save does its
// work in steps over frames (above, at its own words), so that a drum set's save no longer holds one frame for about a
// tenth of a second (module/build_b55_sounds.cpp).
//
// The tapes (the mark op1f_tapes_1).
//   1. op1f_tape_place(card, place, key, out, text, room) answers for one place of the unit's tape list, `place` 0 for
//      the first, as the unit's index of its tapes (user/tape_index.json) holds it. `out`, when not 0: `places` the
//      index's places (8); `there` 1 when the place holds a tape; `loaded` 1 when it is the tape loaded now; `label` the
//      tape's label as the index has it (cut to fifteen characters, with its end; empty when the place holds no tape).
//   2. `key` 0: no value is read, and the call answers 0. Otherwise `key` is a key of one of the card's own asks of
//      values kept (level 7) whose `files` hold OP1F_KEEP_TAPE: a pack reads its own values only. `text` (`room` bytes)
//      gets the value's JSON text, in the form op1f_value_get gives: for the tape loaded, the value the base holds now
//      (what op1f_value_get answers, whatever the tape's file still says); for another place that holds a tape, the
//      member `key` at the top of that tape's file, as the unit last wrote it; for a place that holds no tape, nothing.
//      A tape deleted on the unit leaves its file behind with the members it held: those are never read. A tape made
//      anew holds none; a copy holds its original's, as its file does. A tape closed and another opened at its place
//      with no frame between them may, until the new tape's load reaches the base, answer the closed tape's value: a
//      pack that must be sure reads its tape's value after OP1F_KEPT_LOADED or OP1F_KEPT_MADE is told.
//   3. Answers the text's bytes, 0 for no such value, or less than 0:
//        OP1F_NOT_NOW    not from the card's frame function; the disk mode open; no tape open (while the unit makes a
//                        copy, or between one tape's close and the next's open); a tape load not yet told to the
//                        packs (changed tells it at the next frame), one that
//                        came during the call, or one whose values the base has not taken yet (asked for the loaded
//                        tape's value). Ask again at a later frame
//        OP1F_BAD_VALUE  `place` past the index's last (`out->places` is set)
//        OP1F_BAD_NAME   `key` not one of the card's own kept with the tape
//        OP1F_TOO_LARGE  `room` too small for the text (nothing written)
//        OP1F_FAILED     the index, or the tape's file, not there or not as the unit writes it (a line says so, once)
//   4. A call reads the index and at most one tape's file, whole, on the display thread: a pack asks for one place a
//      frame, not for every place in one frame. From the card's frame function only.
//
// Sub folders (the mark op1f_sub_folders_1).
//   5. The `name` of op1f_path, op1f_read, op1f_write and op1f_remove (op1f_read_part's too, which takes the names
//      op1f_read takes) may be <sub>/<file>: one sub folder of one to sixteen of a-z 0-9 _ - (the sound calls' rule,
//      base 58), the file's name as before. op1f_write makes the sub folder when it is missing. Such a path has at most
//      80 characters. Before base 79 such a name answers OP1F_BAD_NAME; a plain name is taken as before.
//   6. op1f_folders(card, folder, names, room): the sub folders of one of the pack's folders whose names are a sub
//      folder's, as op1f_list hands names: each name and a zero behind it, as many as fit whole in `room`. Answers how
//      many it wrote, or less than 0 as op1f_list.
//   7. op1f_list_in(card, folder, sub, names, room): the files of one sub folder, as op1f_list hands them. Answers how
//      many it wrote, or less than 0 as op1f_list, and OP1F_NO_FILE (no such sub folder), OP1F_BAD_NAME (`sub` not a
//      sub folder's name).
//   8. op1f_remove_folder(card, folder, sub): the sub folder taken off the disk when it holds nothing. Answers 0 when it
//      is gone; more than 0, the number of entries it still holds (nothing is removed); or less than 0: OP1F_NO_FILE (no
//      such sub folder), OP1F_NOT_NOW (not from the pack's frame function, or the disk mode is open), OP1F_NO_FOLDER,
//      OP1F_BAD_NAME, OP1F_FAILED (the folder is still there afterwards; a line says so).
//   From the pack's own frame function only. The disk mode does not show a pack's sub folders or their files, as it
//   never showed a folder inside a pack's folder.
//
// A pack that also runs on an older base takes these names as optional (weak) ones on its own declarations, and uses
// them only while the mark's address is not 0 (an older base answers OP1F_BAD_NAME to a name with a sub folder):
//   extern "C" const unsigned op1f_tapes_1 OP1F_NAMED("op1f_tapes_1") __attribute__((weak));
//   extern "C" int op1f_tape_place(const Op1fCard*, unsigned, const char*, Op1fTapePlace*, char*, unsigned) OP1F_NAMED("op1f_tape_place") __attribute__((weak));
//   extern "C" const unsigned op1f_sub_folders_1 OP1F_NAMED("op1f_sub_folders_1") __attribute__((weak));
//   extern "C" int op1f_remove_folder(const Op1fCard*, unsigned, const char*) OP1F_NAMED("op1f_remove_folder") __attribute__((weak));
// and op1f_folders and op1f_list_in the same way.
struct Op1fTapePlace {
    unsigned places;     // the index's places
    unsigned there;      // 1: the place holds a tape
    unsigned loaded;     // 1: the tape loaded now
    char label[16];      // its label, cut, with its end; empty when not there
};                       // 28 bytes
static_assert(sizeof(Op1fTapePlace) == 28 && OP1F_PLACE_IN(Op1fTapePlace, label) == 12, "base 79's record of a tape's place");
extern "C" int op1f_tape_place(const Op1fCard* card, unsigned place, const char* key, Op1fTapePlace* out, char* text, unsigned room) OP1F_NAMED("op1f_tape_place");

// The mark of a base that offers op1f_tape_place (a constant 1).
extern "C" const unsigned op1f_tapes_1 OP1F_NAMED("op1f_tapes_1");

extern "C" int op1f_folders(const Op1fCard* card, unsigned folder, char* names, unsigned room) OP1F_NAMED("op1f_folders");
extern "C" int op1f_list_in(const Op1fCard* card, unsigned folder, const char* sub, char* names, unsigned room) OP1F_NAMED("op1f_list_in");
extern "C" int op1f_remove_folder(const Op1fCard* card, unsigned folder, const char* sub) OP1F_NAMED("op1f_remove_folder");

// The mark of a base whose file calls take a name with a sub folder and that offers op1f_folders, op1f_list_in and
// op1f_remove_folder (a constant 1).
extern "C" const unsigned op1f_sub_folders_1 OP1F_NAMED("op1f_sub_folders_1");

// Base 80: a key's press handed on later (module/build_b80_key_pass.cpp). Up to here every word is the earlier bases'
// (base 79's tapes and sub folders last); this part only adds behind it. No new level or kind of ask.
//
// A pack that took a key's down in its input function (answered not 0) may hand that press to the unit later, as if it
// had not taken it: a key that does one thing when held with another key and the unit's own thing when pressed alone
// takes the press, and hands it on when the key is let go with no other key pressed meanwhile.
//   1. op1f_key_pass(card, event): `event` names the press, a key's OP1F_DOWN or OP1F_DOWN_SHIFT (the pack's own copy of
//      the event it took serves; the base reads its `what` and `key`). The base keeps its own copy of the firmware's
//      record of the press (the pack's `record` pointer is long gone) and at the call does with it what an answer of 0
//      at the press would have done, as things stand at the call, but for the other packs, which are not offered it
//      again: in order, the base's top page (while it is up and takes the key), T1 back to the list of packs (while a
//      pack's settings show under PACKS), the LFO page's red tap, the hosted page (a knob's click or press dropped while
//      it is up); and where none takes it, the unit's own key-down function, plain or shifted as the press came. The
//      unit's handling runs inside the call, on the caller's thread: what it starts (a sequencer, a page, a sound) may
//      call the pack's other functions before op1f_key_pass comes back. Its time is counted to no pack.
//   2. What the unit sees: the press arrives later than the key went down, at the hand-on, with the press's own clock in
//      its record. Then the key's up: an up goes where its down went, so once the down was handed on the up goes where
//      the press went (the unit, the top page, the LFO page; the hosted page drops it), after the pack that took the
//      down was told it as before (its answer to the up does not matter, as before). A pack never hands on an up: the
//      press it hands on is always followed by its own up, and an up the unit never had the down of is never handed to
//      it. A new down of the key before that up has the owed up sent first.
//   3. From the card's own input function only: in the call that tells it that key's up (OP1F_UP of the same key), on
//      whichever thread it came; or in any call whose event came on the key thread (the input's `thread`
//      OP1F_KEY_THREAD), for a key outside 13 to 53. A press is handed on at most once, and not after its up has gone
//      by: the base lets the press go at the up, whether it was handed on or not.
//   4. Answers 0 when the press was handed on (to the unit or one of the base's takers in 1), or less than 0, nothing
//      handed:
//        OP1F_NOT_NOW    not from the card's own input function, or not from a call that may hand that key on (3)
//        OP1F_BAD_NAME   the card not in use; `event` 0, a turn or an up; a key past 64
//        OP1F_EMPTY      no press of that key is kept for this card: it did not take the down (another pack did, or the
//                        unit; or it answered OP1F_SEEN), it handed it on already, or the up has gone by
//   An input function's rules stand: the call waits for nothing of the base's, and the unit's handling is what the unit
//   does at a press on that thread.
//
// A pack that also runs on an older base takes these names as optional (weak) ones on its own declarations, and uses
// them only while the mark's address is not 0 (an older base has no way to hand a press on: such a pack lets the press
// go at the down, with OP1F_SEEN or 0, as before):
//   extern "C" const unsigned op1f_key_pass_1 OP1F_NAMED("op1f_key_pass_1") __attribute__((weak));
//   extern "C" int op1f_key_pass(const Op1fCard*, const Op1fInput*) OP1F_NAMED("op1f_key_pass") __attribute__((weak));
extern "C" int op1f_key_pass(const Op1fCard* card, const Op1fInput* event) OP1F_NAMED("op1f_key_pass");

// The mark of a base that offers op1f_key_pass (a constant 1).
extern "C" const unsigned op1f_key_pass_1 OP1F_NAMED("op1f_key_pass_1");

// Base 81: more places of a pack's own (module/build_r6d_effects.cpp). Up to here every declaration and value is the
// earlier bases' (base 80's key handed on last; two comments above, on OP1F_PLACE_HOSTED and OP1F_RACK_PLACES, name base
// 81); this part only adds behind it. No new level or kind of ask.
//
// A host pack may run effects at up to op1f_rack_places places of its own (`which` 0 to op1f_rack_places - 1) in
// op1f_rack_ready, op1f_rack_run, op1f_rack_place, op1f_rack_kept, op1f_rack_page and op1f_rack_page_show, instead of
// OP1F_RACK_PLACES (8, which stays the number a base before 81 holds).
//   1. Places 0 to 7 are every pack's, as before. Places 8 to op1f_rack_places - 1 go to the first four packs that ask
//      for one: a pack's first op1f_rack_ready or op1f_rack_place past 7 gives it its own table of them, kept until the
//      unit starts again. A fifth pack's op1f_rack_ready or op1f_rack_place past 7 answers OP1F_TOO_LARGE (one line the
//      first time); its places 0 to 7 work.
//   2. Until a pack holds that table, a place past 7 holds nothing: op1f_rack_run, op1f_rack_kept, op1f_rack_page and
//      op1f_rack_page_show answer OP1F_NOT_HERE there, the buffers untouched. A host may still call op1f_rack_place
//      before op1f_rack_ready, as before: past 7 that call takes the table.
//   3. A `which` of op1f_rack_places or more answers OP1F_BAD_NAME, as 8 or more does on a base before 81.
//   4. An effect that does not declare wagons is told OP1F_PLACE_HOSTED + which: 40 to 63 at places 8 to 31. One that
//      declares them keeps its own place, OP1F_PLACE_HOSTED + n (32 to 95).
//   5. All packs together run at most 64 pack effects at once, as before: op1f_rack_ready answers OP1F_FAILED past that,
//      with the line "the base keeps 64 runs inside packs". The unit's processor runs out long before for most effects
//      (the guard switches the heaviest off, base 76).
//
// A pack that also runs on an older base takes the name as an optional (weak) one on its own declaration, and holds to
// 8 places while its address is 0:
//   extern "C" const unsigned op1f_rack_places OP1F_NAMED("op1f_rack_places") __attribute__((weak));
//   static unsigned places_of_mine() { return &op1f_rack_places != 0 ? op1f_rack_places : OP1F_RACK_PLACES; }
extern "C" const unsigned op1f_rack_places OP1F_NAMED("op1f_rack_places");

// Base 82: a label in the unit's lists (module/build_b82_label.h). Up to here every word is the earlier bases' (base
// 81's places of a pack's own last); this part only adds behind it. No new level, kind of ask or mark.
//
// A sequencer, an effect (a layer too), a synth engine, an LFO layer or a drum engine of a pack may carry a label: the
// text its row in the unit's list shows in place of its name ("v-eq" for "veffeq"). The name stays what the thing is
// everywhere else: the base's members kept with the sounds and the master (op1f_effect, op1f_engine, op1f_more), the
// choice of sequencers the base keeps, the folder of an engine's sounds, op1f_rack_list's entries, a host's wagons, the
// lines, and every helper that finds a thing by its name. A sound saved before a pack takes a label plays as before.
//
// Where it stands: behind the kind's latest form, the head's `bytes` the whole. A table that carries a label carries
// every field of that form, 0 where it asks nothing (base 44's two words, a tail of no more values, a wave of 0):
//   a sequencer     level 5's Op1fSequencer (48 bytes), then the label: OP1F_SEQUENCER_LABEL_BYTES, 64
//   an effect       base 65's Op1fEffectMore (196 bytes), then the label: OP1F_EFFECT_LABEL_BYTES, 212
//   a synth engine  base 65's Op1fEngineMore (292 bytes), then the label: OP1F_ENGINE_LABEL_BYTES, 308
//   an LFO layer    base 47's Op1fLfoWave (36 bytes), then the label: OP1F_LFO_LABEL_BYTES, 52
//   a drum engine   base 65's Op1fDrumVoicesMore (56 bytes; a drum engine of a page only: its head, then 0), then the
//                   label: OP1F_DRUM_ENGINE_LABEL_BYTES, 72
// The label: 1 to 15 characters of those its kind's name takes (a-z, 0-9, '-' and '_', and ' ' but for a sequencer),
// zero padded to 16 bytes; a first byte of 0 says none, and the row shows the name.
//
// The rules:
//   1. A label shows only where nothing else of its list shows it or is named so: none of the unit's own rows of that
//      list (the list as the unit's catalog holds it, and the names the base refuses for that kind), no name of another
//      pack's thing in the same list, no label that showed before it. Labels are held in the order of registration (the
//      packs' file names, then each card's asks), so an earlier pack's label shows. A label that is taken, or that is not
//      in order, is left aside with a line ("... the label '<label>' of '<name>' of '<pack>' is left aside: ..."), and
//      its row shows the name. The thing itself is registered as without a label.
//   2. Only the row's text changes. The base knows its rows by their number in the list (`id`), never by their text:
//      where it adds them at each read of the catalog and where it leaves them out of what the unit writes back to its
//      own file. The lists are sorted by what they show, so a label sorts where its text does.
//   3. A sequencer's row is found by the label too where the unit asks for a sequencer by its text; the unit keeps the
//      sequencer's name as the choice.
//   4. A base before 82 reads the table as the form it knows and never reads behind it: the row shows the name. A card
//      with a label names no mark, and runs on every base its other words allow.
// A host pack that shows effects of op1f_rack_list may show an effect's label the same way: an entry's table whose head
// says OP1F_EFFECT_LABEL_BYTES or more carries one at OP1F_EFFECT_LABEL_AT (rule 1 is the base's: the base's row may show
// the name where the label is taken).
enum { OP1F_LABEL_BYTES = 16 };
enum { OP1F_SEQUENCER_LABEL_AT = 48, OP1F_EFFECT_LABEL_AT = 196, OP1F_ENGINE_LABEL_AT = 292, OP1F_LFO_LABEL_AT = 36, OP1F_DRUM_ENGINE_LABEL_AT = 56 };
enum { OP1F_SEQUENCER_LABEL_BYTES = 64, OP1F_EFFECT_LABEL_BYTES = 212, OP1F_ENGINE_LABEL_BYTES = 308, OP1F_LFO_LABEL_BYTES = 52,
       OP1F_DRUM_ENGINE_LABEL_BYTES = 72 };

// The tables with a label: what the ask points at, the head's `bytes` the size below.
struct Op1fSequencerLabelled { Op1fSequencer sequencer; char label[OP1F_LABEL_BYTES]; };       // 64 bytes
struct Op1fEffectLabelled { Op1fEffectMore effect; char label[OP1F_LABEL_BYTES]; };            // 212 bytes
struct Op1fEngineLabelled { Op1fEngineMore engine; char label[OP1F_LABEL_BYTES]; };            // 308 bytes
struct Op1fLfoLabelled { Op1fLfoWave lfo; char label[OP1F_LABEL_BYTES]; };                     // 52 bytes
struct Op1fDrumEngineLabelled { Op1fDrumVoicesMore engine; char label[OP1F_LABEL_BYTES]; };    // 72 bytes
static_assert(sizeof(Op1fSequencerLabelled) == OP1F_SEQUENCER_LABEL_BYTES && OP1F_PLACE_IN(Op1fSequencerLabelled, label) == OP1F_SEQUENCER_LABEL_AT &&
              sizeof(Op1fEffectLabelled) == OP1F_EFFECT_LABEL_BYTES && OP1F_PLACE_IN(Op1fEffectLabelled, label) == OP1F_EFFECT_LABEL_AT &&
              sizeof(Op1fEngineLabelled) == OP1F_ENGINE_LABEL_BYTES && OP1F_PLACE_IN(Op1fEngineLabelled, label) == OP1F_ENGINE_LABEL_AT &&
              sizeof(Op1fLfoLabelled) == OP1F_LFO_LABEL_BYTES && OP1F_PLACE_IN(Op1fLfoLabelled, label) == OP1F_LFO_LABEL_AT &&
              sizeof(Op1fDrumEngineLabelled) == OP1F_DRUM_ENGINE_LABEL_BYTES && OP1F_PLACE_IN(Op1fDrumEngineLabelled, label) == OP1F_DRUM_ENGINE_LABEL_AT,
              "a label stands behind each kind's latest form");

// Base 84. Sequencers hosted by a sequencer (seqhost, module/build_r6_seq.cpp). Up to here every declaration and
// value is the earlier bases' (base 82's label last); this part only adds behind it. Names only: no new level or kind
// of ask, no word of a card changes, and a pack that does not call them is not touched.
//
// A pack may play another pack's sequencer inside its own: a train of note cars whose car is that sequencer, say. It
// never calls the other's table itself: it asks the base, which calls the guest as it calls a chosen sequencer and
// hands the notes the guest begins and ends to the host's sink in place of the instrument. The guest runs as it was
// built, from its own pack, and knows nothing of it: its op1f_note_on and op1f_note_off answer what the sink answers.
//
//   op1f_seq_other   the other packs' sequencers, one by one: their tables (the name is the head's `name`)
//   op1f_guest_tick, op1f_guest_key, op1f_guest_run   one call of the guest's `tick`, `key` or `run`, its notes to the
//                    sink. Only from inside the host's own `tick`, `key`, `run`, `octave` or input function, so the
//                    threads are the host's: a host that runs its cars from one of them at a time (a flag, or a queue
//                    its `key` fills and its `tick` empties) calls its guests from one thread at a time too
//   the sink         called inside the guest's call, as if from the host's own: the notes it plays on with the host's
//                    op1f_note_on are the host's, in the host's list, ended by the base when the host's sequencer stops.
//                    The guest's own notes are in no list of the base's: the host keeps what it was handed, and after the
//                    guest's run(STOP) ends what the guest left sounding
//   one at a time    a guest is in one hosted call at a time, and never while it is the chosen sequencer of the synth or
//                    the drum: a second call meanwhile is refused with OP1F_BUSY. A sequencer is never ticked twice
//
// The guest's `octave` and `playing` are not called. Its page is not shown, the host shows its own, unless the host
// asks for it (op1f_guest_show, below). A guest's op1f_seq_restart answers 0, and so does its op1f_note_bend unless the
// host takes bends (op1f_guest_bends, below). The guest's ticks, keys and notes are said in its own line of the
// period, as when it is chosen. A base before this one has none of these names: a host imports them as optional and
// plays no guest where their address is 0.

// What the sink is handed: `what` OP1F_NOTE_BEGINS or OP1F_NOTE_ENDS, the note 0 to 127, its velocity 1 to 127 (0 for
// an end) and the guest's flags (OP1F_NOTE_NO_MIDI). It answers as op1f_note_on and op1f_note_off would: 1 handed on,
// 0 not (a note the host has already sounding from this guest, an end of one it has not). `context` is the host's own,
// as it handed it to the call.
typedef int (*Op1fNoteSink)(void* context, unsigned what, unsigned note, unsigned velocity, unsigned flags);

// The table of the `which`th sequencer of the other packs, from 0 in the order of the unit's list, the caller's own left
// out; 0 past the last, for a card not in use, and before the packs' sequencers are registered (the unit's first read
// of its list, before the first frame). The table stays where it is while the unit runs. From any thread.
extern "C" const Op1fSequencer* op1f_seq_other(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_seq_other");

// One call of a guest's `tick` (handed `now`, whose `host` says the instrument), `key` (handed `event`) or `run` (handed
// `host` and `how`), its notes to `sink`. Answers what the guest's `key` answered for a down (1 taken, 0 not: then the
// host plays the key on itself and no up comes to the guest, as with a chosen sequencer), 0 for the other two and for
// a guest without that function; or less than 0, and the guest is not called:
//   OP1F_BAD_NAME  `guest` is no table op1f_seq_other answers this card; no sink; a host above 1, or the drum for a
//                  sequencer for the synth only, or the synth for one for the drum only (base 86); no `now` or `event`
//   OP1F_NOT_NOW   not from inside this card's own tick, key, run, octave or input function
//   OP1F_BUSY      the guest is the chosen sequencer of the synth or the drum, or in another hosted call now; or two hosted
//                  calls are running already (a host whose sink hosts another guest, a train of hosted cars: at most two levels
//                  at once), or the base has too few call records free (it keeps three for other threads' calls, apart from the host's own); the two calls at once are counted over all threads
extern "C" int op1f_guest_tick(const Op1fCard* card, const Op1fSequencer* guest, const Op1fTick* now, Op1fNoteSink sink, void* context) OP1F_NAMED("op1f_guest_tick");
extern "C" int op1f_guest_key(const Op1fCard* card, const Op1fSequencer* guest, const Op1fKey* event, Op1fNoteSink sink, void* context) OP1F_NAMED("op1f_guest_key");
extern "C" int op1f_guest_run(const Op1fCard* card, const Op1fSequencer* guest, unsigned host, unsigned how, Op1fNoteSink sink, void* context) OP1F_NAMED("op1f_guest_run");

// A host whose sink takes its guests' bends: from this call on, a guest's op1f_note_bend inside a
// hosted call reaches the sink as `what` OP1F_NOTE_BENDS, the note, and the cents (-4800 to 4800, beyond: the nearer)
// in `velocity` as an int; the sink answers 1 when it moved a note. A guest's op1f_note_on_at reaches the sink as a
// begin and then, when the sink took it and the cents are not 0, as such a bend of the note. Without the call a guest's
// bend answers 0, as before, and its op1f_note_on_at begins a plain note. 1, or OP1F_BAD_NAME for a card that has no
// sequencer. A host that calls it handles OP1F_NOTE_BENDS in its sink.
enum { OP1F_NOTE_BENDS = 2 };
extern "C" int op1f_guest_bends(const Op1fCard* card) OP1F_NAMED("op1f_guest_bends");
// The guest's own page in place of the host's: while the host is the chosen sequencer of the instrument
// the unit is on and its screen is up, the page that stands in for the sequencer's screen is the guest's, told by its
// `shown` and handed the keys and knobs as the page on the screen. Guest 0: the host's own page again. Leaving the
// sequencer's screen ends it. Writes words only: from any call. 1, or OP1F_BAD_NAME (no table of op1f_seq_other's).
extern "C" int op1f_guest_show(const Op1fCard* card, const Op1fSequencer* guest) OP1F_NAMED("op1f_guest_show");

// The mark of a base that offers the names above (a constant 1; its address is not 0 there). A pack that also runs on an
// older base takes the mark and the names as optional (weak) ones, and plays no guest while the mark's address is 0:
//   extern "C" const unsigned op1f_seqhost_1 OP1F_NAMED("op1f_seqhost_1") __attribute__((weak));
//   extern "C" const Op1fSequencer* op1f_seq_other(const Op1fCard*, unsigned) OP1F_NAMED("op1f_seq_other") __attribute__((weak));
//   (the same for op1f_guest_tick, op1f_guest_key, op1f_guest_run, op1f_guest_bends and op1f_guest_show)
extern "C" const unsigned op1f_seqhost_1 OP1F_NAMED("op1f_seqhost_1");

// Base 84: tapes asked for by a pack (module/build_b83_tape_asks.cpp). Up to here every word is the earlier
// bases' (the sequencers hosted last); this part only adds behind it. No new level or kind of ask.
//
// A pack asks the base to load one of the unit's tapes, to make an empty one, to delete one or to name one, as the
// unit's own tape list does; it may leave places out of that list, and say that the loaded tape stands beside another.
// A place is 0 to 7, as op1f_tape_place (base 79) counts them.
//
// The rules.
//   1. op1f_tape_ask(card, ask), from the pack's frame function. 0: taken. OP1F_TAPE_ASK_REFUSED, with a line in the
//      log that says why, and nothing changed: no card or no record, `bytes` under 32, a `what` or a flag this base does
//      not know, a place over 7, a label that is not 1 to 15 printable signs of ASCII (or is "(empty)", the unit's
//      word for no tape), the tape records or winds, the disk mode is open, no tape is loaded, a LOAD or a DELETE of the
//      loaded tape, or eight other packs keep the state of an ask of theirs (rule 8). OP1F_TAPE_ASK_BUSY, with a line:
//      an ask, this card's or another's, a capture (base 71) or a write (base 72) waits or runs: one at a time on the
//      unit; while an ask waits or runs, theirs answer their own BUSY. The base keeps a copy of the record.
//   2. Once taken it waits for the key thread's next turn. While a LOAD or a NEW runs, the screen stands still, the picture
//      before the load on it, and no pack's frame function is called; the sound goes on, the tape is stopped. Where the
//      unit still has work of its own with the tape (an edit, the audio of a recording just stopped, its document being
//      written) the base waits for that first, a second at most, with the screen and the frame functions running.
//   3. LOAD: the tape at `place` is loaded by the unit's own load. A tape that plays is stopped by it. The tape left keeps
//      everything as it is at that moment: its loop, its tempo, its mixer, the packs' values, and its position, which is
//      the one it stands at; of a tape that played, where it was stopped. The screen stays the one it was. A tape loaded
//      gives each pack its `changed`, OP1F_KEPT_LOADED, as any load does.
//      OP1F_TAPE_FOLLOW: the tape loaded takes the tempo, the metronome, the sync and the tape type of the tape left, and
//      keeps them from then on as its own. Everything else of it (the place, the loop, the mixer, the master) is its own.
//   4. NEW: an empty tape in the first free place of the list, with `label`, of the type of the tape loaded now, then loaded
//      as the list's own new tape is: the tempo in use stays. Each pack's `changed` tells OP1F_KEPT_MADE.
//   5. DELETE: the tape at `place` is deleted as the list deletes one. LABEL: the tape at `place` is named `label`.
//      Neither touches the loaded tape's sound or stops it. While the unit's tape list is on the screen its rows are made
//      anew behind every ask that is done, the highlight on the tape it was on, or on the same row where that tape is gone.
//   6. op1f_tape_ask_state(card, &place), from any thread: the card's state. DONE for a LOAD and a NEW comes only once the
//      packs' `changed` has told the load. `place` (may be 0) gets the place the ask was about, for a NEW the place made once
//      it is done; 0xffffffff before that and for a card with no ask.
//   7. Not done, each with a line in the log: OP1F_TAPE_ASK_UNIT_BUSY (the unit had work of its own with the tape; nothing
//      changed but that a tape that played may stand, ask again), OP1F_TAPE_ASK_NO_ROOM (a NEW, and every place holds a tape: nothing changed),
//      OP1F_TAPE_ASK_GONE (the place holds no tape, or the disk mode opened meanwhile: nothing changed),
//      OP1F_TAPE_ASK_FAILED (begun, and the unit does not show it done: look with op1f_tape_place),
//      OP1F_TAPE_ASK_DISK_FULL (a LOAD or a NEW, and under 2 MiB is free on the unit's disk, or that cannot be read: nothing
//      changed. On a full disk the tape left could be lost: say so, and ask again once the owner has made room).
//      More may come: any state below 0 is an ask not done.
//   8. op1f_tape_ask_end(card), from the pack's frame function: the state goes back to NONE, and an ask that still waits
//      is withdrawn. One that runs goes to its end, its state WAITING until then, then NONE. The base keeps the states of
//      eight packs' asks at most: a pack ends its ask once it has read the state.
//   9. op1f_tape_hide(card, places), from the pack's frame function: the places left out of the unit's tape list, a bit a
//      place (bits 0 to 7), in place of what the card said before; 0 for none. 1: held until the card's next word or the
//      next start. 0: refused (not from its frame function, or a bit above 7). The loaded tape's row is always there. The
//      unit still counts a hidden place as taken, and after a delete in the list it loads a hidden tape only when no
//      other is there. A list on the screen is made anew when the places left out change.
//      op1f_tape_hidden(), from any thread: every card's bits together.
//  10. op1f_tape_aside_say(card, aside): 1, the loaded tape stands beside another one (a draft's beside its master's, say);
//      0, it does not any more, as when the pack made it a tape like any other while it stays loaded. From the pack's
//      `changed` when a load is told, or its frame function. The word is the card's own: 0 takes back what that card said
//      and nothing of another's, for a pack knows its own pairs of tapes only. Each load of a tape ends every card's word,
//      before any `changed` is called. op1f_tape_aside(), from any thread: 1 while any card says so. A pack that shows or
//      keeps something of the loaded tape asks it in its frame function, where every `changed` of the load has run.
//  11. op1f_tape_list(&place), from the pack's frame function: not 0 while the unit's tape list is on the screen: 1 its
//      rows, 2 a name being typed there (its left half is the letters' keyboard then), 3 a delete being asked. `place` (may
//      be 0) gets the highlighted row's, 0 to 7; 8 and more for a row another pack added, 0xffffffff for none. 0 otherwise.
//  12. op1f_input_events(), from any thread: a count that goes up by one at every key down and every knob's turn the unit
//      hands in, whoever takes it: a pack before this one, the base's own page, a page that holds the input, or the unit.
//      It is raised before the first pack's input function is called for the event, so in its own input function a pack
//      reads it with that event counted. Key ups, notes a pack or the base makes and a press handed on later
//      (op1f_key_pass) do not count. A pack that answered OP1F_SEEN to a key's down and waits for its up learns from it
//      whether another key or knob came between, also one an earlier pack took and it was never handed.
//  13. The log: one line when an ask is taken or refused, one when it is done, not done or withdrawn, with its time.
//  14. OP1F_TAPE_KEEP_UNDO, of a LOAD and a NEW: the undo steps of the tape left are kept in the asking pack's room,
//      and when a later ask with the flag loads that tape again, it has them back, undo and redo as it was left. The
//      unit forgets them at every load. They go back only on a tape that is what it was: its content is compared first,
//      and where anything differs they are dropped, with a line in the log, and the tape is as the unit loads it. Every
//      history held is dropped when any tape is loaded without the flag (the tape list, the disk mode, a copy, a delete,
//      a new tape, another pack) and at the switch-off; one tape's, when a DELETE names its place.
//  15. op1f_tape_undo_room(card, buffer, bytes), from the pack's frame function: memory of the pack's, on 4 bytes,
//      lent to the base for rule 14 and the base's alone until it is given back with 0, 0. 1: held, or given back. 0,
//      with a line: not from its frame function, no buffer, an ask runs (say it again in a later frame), or four other
//      packs lend one. Another buffer in place of the first, or none, drops what was held; the same one said again
//      changes nothing. A history takes 22,160 bytes for each of its 2 to 8 records (the tape as it is, and each step
//      back or forward), 8,192 more, and what rule 16's parts keep; the longest part's bytes for one record stay free at
//      the end. 512 KiB hold two of the longest, 8 KiB a record from the parts included. Where the room is too small for
//      one more the oldest goes, never that of the tape being loaded; one that has no room even so is not kept, with a
//      line. Without a room nothing is kept.
//  16. op1f_tape_undo_part(card, part), from the frame function, for a pack that keeps something of its own with
//      each undo step. The base calls `take` for each record of the tape left and `put` for each when they go back, on
//      the key thread with the tape's lock held: they copy `each` bytes and do nothing else. `take(0, to)` is also
//      called behind a load, for the compare: what the pack has loaded itself is in its record 0 by then.
//      1: held, until the pack's next word, or 0 for `part`. 0, with a line: refused, or an ask runs. A history held
//      under another set of parts is not put back. Four packs may have a part; the fifth is refused, says it again in
//      later frames if it likes, and until then its bytes are not kept: without chunks of its own its part of a step is
//      then lost behind a switch, so such a pack empties or rebuilds it at the load.
//      OP1F_TAPE_UNDO_CHUNKS, for a pack that keeps audio of the tape in chunks of the tape's own storage, marked as held
//      where the unit marks its own: the part's bytes are then half-words and nothing else, each the number of a chunk
//      that record holds (0 to 8,191) or 0xffff for none. The base holds every mark of every record against the unit's
//      map and these tables, chunk by chunk. One mark that neither names, and no history of that tape is kept, with a
//      line: a step back would lose the audio under it. So such audio is safe whoever joined a part, refused or not.
//
// The mark of a base that offers the names (a constant 1; its address is not 0 there). A pack that also runs on an
// older base takes the mark and the names as optional (weak) ones:
//   extern "C" const unsigned op1f_tape_asks_1 OP1F_NAMED("op1f_tape_asks_1") __attribute__((weak));
//   extern "C" int op1f_tape_ask(const Op1fCard*, const Op1fTapeAsk*) OP1F_NAMED("op1f_tape_ask") __attribute__((weak));
//   (the same for the others)
extern "C" const unsigned op1f_tape_asks_1 OP1F_NAMED("op1f_tape_asks_1");

enum { OP1F_TAPE_LOAD = 1, OP1F_TAPE_NEW = 2, OP1F_TAPE_DELETE = 3, OP1F_TAPE_LABEL = 4 };     // what
enum { OP1F_TAPE_FOLLOW = 1 };                                                                 // flags, of a LOAD
enum { OP1F_TAPE_KEEP_UNDO = 2 };                                                              // flags, of a LOAD and a NEW
struct Op1fTapeAsk {
    unsigned bytes;      // sizeof, 32 or more
    unsigned what;       // OP1F_TAPE_LOAD, _NEW, _DELETE or _LABEL
    unsigned place;      // LOAD, DELETE, LABEL: 0 to 7. NEW: not read
    unsigned flags;      // LOAD: OP1F_TAPE_FOLLOW, OP1F_TAPE_KEEP_UNDO or both. NEW: OP1F_TAPE_KEEP_UNDO. Or 0, as the others
    char label[16];      // NEW, LABEL: 1 to 15 signs and an end
};                       // 32 bytes
// What op1f_tape_ask answers (0: taken).
enum { OP1F_TAPE_ASK_REFUSED = 1, OP1F_TAPE_ASK_BUSY = 2 };
// The states op1f_tape_ask_state answers.
enum { OP1F_TAPE_ASK_NONE = 0,                         // the card has no ask (never taken, or ended)
       OP1F_TAPE_ASK_WAITING = 1,                      // taken, waiting or running
       OP1F_TAPE_ASK_DONE = 2,
       OP1F_TAPE_ASK_UNIT_BUSY = -1,                   // nothing changed: ask again
       OP1F_TAPE_ASK_NO_ROOM = -2,                     // NEW: no free place, nothing changed
       OP1F_TAPE_ASK_GONE = -3,                        // the place holds no tape, or the disk mode opened meanwhile
       OP1F_TAPE_ASK_FAILED = -4,                      // begun, and the unit does not show it done
       OP1F_TAPE_ASK_DISK_FULL = -5 };                 // LOAD, NEW: too little room on the unit's disk, nothing changed

extern "C" int op1f_tape_ask(const Op1fCard* card, const Op1fTapeAsk* ask) OP1F_NAMED("op1f_tape_ask");
extern "C" int op1f_tape_ask_state(const Op1fCard* card, unsigned* place) OP1F_NAMED("op1f_tape_ask_state");
extern "C" void op1f_tape_ask_end(const Op1fCard* card) OP1F_NAMED("op1f_tape_ask_end");
extern "C" int op1f_tape_hide(const Op1fCard* card, unsigned places) OP1F_NAMED("op1f_tape_hide");
extern "C" unsigned op1f_tape_hidden(void) OP1F_NAMED("op1f_tape_hidden");
extern "C" void op1f_tape_aside_say(const Op1fCard* card, int aside) OP1F_NAMED("op1f_tape_aside_say");
extern "C" int op1f_tape_aside(void) OP1F_NAMED("op1f_tape_aside");
extern "C" int op1f_tape_list(unsigned* place) OP1F_NAMED("op1f_tape_list");
extern "C" unsigned op1f_input_events(void) OP1F_NAMED("op1f_input_events");

// What a pack keeps with each of the unit's undo steps (rule 16).
enum { OP1F_TAPE_UNDO_CHUNKS = 1 };                                                            // flags
struct Op1fTapeUndoPart {
    unsigned bytes;                                  // sizeof; 16 for a record without `flags`
    unsigned each;                                   // what it keeps for one record: a multiple of 4, 262,144 at most
    void (*take)(unsigned record, void* to);         // its bytes of undo record 0 to 7 into `to`
    void (*put)(unsigned record, const void* from);  // and back
    unsigned flags;                                  // 0, or OP1F_TAPE_UNDO_CHUNKS: its bytes are half-words, a chunk's number or 0xffff each
};                                                   // 20 bytes
extern "C" int op1f_tape_undo_room(const Op1fCard* card, void* buffer, unsigned bytes) OP1F_NAMED("op1f_tape_undo_room");
extern "C" int op1f_tape_undo_part(const Op1fCard* card, const Op1fTapeUndoPart* part) OP1F_NAMED("op1f_tape_undo_part");

// Base 84: a tape not saved (module/build_b84_map_whole.cpp). Up to here every word is the earlier bases' (the
// tapes asked for by a pack last); this part only adds behind it. No new level or kind of ask.
//
// For a pack that keeps a file of its own beside a tape's map, written when the unit saves that map. Such a file takes the
// good one's place only when it was written whole: written beside it, closed, read back and compared, then renamed. The
// length does not tell a write the full disk lost, and closing the file does not either.
//
// op1f_tape_unsaved(card, place, unsaved), from the thread that writes the file, with the tape's lock held, after each try:
//   1: the pack's file for the loaded tape could not be written whole, and the good one was kept. While that tape stays
//      loaded the base shows DISK FULL: TAPE NOT SAVED (for five seconds, at each failed save of the unit's own), and asks
//      the unit to save the tape again once the disk has room. For a place whose tape is not loaded, a new tape's first
//      files, it shows DISK FULL and asks for nothing.
//   0: written whole. It ends what this card's 1 for that place began. The map's own word and other cards' stay: the tape
//      counts as saved when none of them is left.
// The map itself is the base's own part: a pack that does not write the map says nothing of it. The log line of the pack's
// own file is the pack's. A pack that also runs on an older base takes the name as an optional (weak) one.
extern "C" void op1f_tape_unsaved(const Op1fCard* card, int place, int unsaved) OP1F_NAMED("op1f_tape_unsaved");

// Base 86: a sequencer for the drum only (module/build_r6_seq.cpp). Up to here every word is the earlier bases' (base
// 84's a tape not saved last); this part only adds behind it. No new level, kind of ask or mark.
//
// A sequencer is for the synth and the drum, unless it says otherwise: for the synth only by its head's flag
// OP1F_SEQ_SYNTH_ONLY (level 5), or for the drum only by the flag OP1F_SEQ_DRUM_ONLY in the word `more` behind its label.
//
// The rules:
//   1. One for the drum only is in the drum's list of sequencers and not in the synth's, and the synth never plays it: a
//      synth that was set to it before starts with the unit's own `endless`, with a line. The drum's choice stays.
//   2. The word stands behind the label (base 82): a table that carries it carries the label's sixteen bytes too, 0 for
//      none, and its head's `bytes` is OP1F_SEQUENCER_MORE_BYTES or more. It is not one of the head's flags, for a base
//      leaves aside a sequencer with a flag it does not know: a base before 86 never reads the word, and shows the
//      sequencer in both lists. A bit of `more` a base does not know changes nothing.
//   3. A table that says both, the synth only and the drum only, is for the synth only.
//   4. A host pack may play one for the drum only on the drum and not on the synth (op1f_guest_tick, _key and _run answer
//      OP1F_BAD_NAME there), as it may play one for the synth only on the synth alone.
enum { OP1F_SEQUENCER_MORE_AT = 64, OP1F_SEQUENCER_MORE_BYTES = 68 };
enum { OP1F_SEQ_DRUM_ONLY = 1 };                                                               // a flag of the word `more`
struct Op1fSequencerMore { Op1fSequencerLabelled labelled; unsigned more; };                   // 68 bytes
static_assert(sizeof(Op1fSequencerMore) == OP1F_SEQUENCER_MORE_BYTES && OP1F_PLACE_IN(Op1fSequencerMore, more) == OP1F_SEQUENCER_MORE_AT,
              "the word stands behind the label");

// Base 87: the tape's controls for a pack (module/build_b87_tape_controls.cpp). Up to here every word is the earlier
// bases' (base 86's a sequencer for the drum only last); this part only adds behind it. No new level or kind of ask.
//
// A pack works the tape as the owner's hands do: it sends the tape to a place, sets the loop's ends and switches the loop
// on or off, ends a recording while the tape plays on, and stops the tape. It may do so with whatever the owner or another
// pack began: a recording too. The owner installed the pack, and the pack answers for what it does.
//
// The rules.
//   1. op1f_tape_control(card, control), from the pack's frame function. 0: taken, and it runs within a few milliseconds
//      (an OP1F_TAPE_END_TAKE with a place: when the tape comes there). Below 0: not taken, nothing changed, and the
//      number says why (below, OP1F_TAPE_CONTROL_REFUSED and on). The base keeps a copy of the record. op1f_tape_now
//      (base 71) says where the tape is, what it does and where the loop's ends are.
//   2. `what` is OP1F_TAPE_GO, one or two of the loop's (OP1F_TAPE_SET_LOOP, and OP1F_TAPE_LOOP_ON or
//      OP1F_TAPE_LOOP_OFF), or both together: then the loop comes first and the tape goes to its place right behind it.
//      Or it is OP1F_TAPE_END_TAKE alone, or OP1F_TAPE_STOP alone.
//   3. OP1F_TAPE_GO: the tape goes to frame `place`, 0 to OP1F_TAPE_FRAMES, stopped or playing; one that plays plays on
//      from there. Its sound dips for about 4 ms where the unit still has the new place's sound in memory (it was played
//      a moment ago). Else it is cut off, which may click, and silent until that sound is read: 35 to 80 ms measured on
//      an emulated unit. So a GO is no way to repeat a part in time: use the loop, whose return has no gap. While the
//      loop is on, a place inside its ends stays in the loop; from a place outside them the tape plays on, and into the
//      loop where it comes to it.
//   4. OP1F_TAPE_SET_LOOP: the loop's ends become `loop_in` and `loop_out` (the loop plays loop_in to loop_out - 1), at
//      least OP1F_TAPE_LOOP_LEAST frames apart, loop_out at most OP1F_TAPE_FRAMES. With OP1F_TAPE_LOOP_OFF in the same ask
//      they may lie closer, on one frame too: many a tape holds such a loop, and it can be given back. The switch stays as
//      it was, unless the ask names one. OP1F_TAPE_LOOP_OFF keeps the ends, as the loop key does, and OP1F_TAPE_LOOP_ON
//      takes them up again. None of them moves the tape: one that stands or plays outside the ends stays where it is.
//      The ends are kept with the tape, over a restart too, and the unit's undo does not bring back the ones before: read
//      them first (op1f_tape_now) when they are to come back, and give them back.
//   5. OP1F_TAPE_END_TAKE: the recording that runs ends, whoever began it, and the tape plays on. What was recorded stands
//      on the track as after the unit's own keys, one step of its undo. `place`: OP1F_TAPE_HERE, now; or a frame: the
//      recording runs on and ends when the tape comes there, forward or backwards, over the loop's return too. The unit
//      records in blocks of 64 frames, 1.5 ms: the end lies mostly less than one block before the place, now and then
//      between one and two, and not past it (a faster tape has longer blocks: 128 frames at double speed). The state tells
//      the exact frame. Take it a tenth of a second ahead or more: one taken in the last three blocks, or run while the
//      unit is at other work, ends late, and in a running loop a place that has just gone by is the next pass's.
//      OP1F_TAPE_HERE: a few milliseconds after the ask.
//      The tape's sound goes on without a gap. A recording that counts in has not begun: OP1F_TAPE_CONTROL_NOT_RECORDING
//      for OP1F_TAPE_HERE, while one with a place waits.
//   6. OP1F_TAPE_STOP: the tape stops as with the STOP key, playing, recording or counting in, a recording ended with it.
//      The tape runs out over about two seconds, as after the key (OP1F_TAPE_MOVES in op1f_tape_now until then). On a
//      tape that stands already it does nothing: it never sends the tape back to its start as the key does, and a
//      recording that is armed stays armed.
//   7. op1f_tape_control_state(card, &place), from any thread: OP1F_TAPE_CONTROL_NONE, _WAITING, _DONE, or one of the
//      numbers below 0: it was taken and, when its turn came, not done, nothing changed. `place` (may be 0) gets, once
//      it is done, the frame the tape went to, the frame the recording ended at (the one after its last) or the frame the
//      tape was stopped at; 0xffffffff for a loop's ask and until then. An OP1F_TAPE_END_TAKE and an OP1F_TAPE_STOP are
//      done once what was recorded stands on the track (the base waits for that a second at most): from then on the pack
//      may read it, lift it or go elsewhere.
//   8. One GO or loop ask at a time on the unit: OP1F_TAPE_CONTROL_BUSY for another pack's in that moment, so ask again in
//      the next frame. END_TAKEs do not stand in each other's way: each pack may have one, the first that comes due ends
//      the recording, and the others read OP1F_TAPE_CONTROL_NOT_RECORDING (it is over, whoever ended it). A new ask of a
//      pack takes the place of its own that still waits: so an end is moved to another place by asking again.
//   9. op1f_tape_control_end(card), from the pack's frame function: the state goes back to OP1F_TAPE_CONTROL_NONE, and an
//      ask that still waits is withdrawn (the recording runs on). One that is being carried out goes to its end first: the
//      state is OP1F_TAPE_CONTROL_NONE then, and until then a new ask is OP1F_TAPE_CONTROL_BUSY. The base keeps the states
//      of eight packs at most: a pack says it once it has read the state and asks for nothing more.
//  10. The log: one line for each recording ended and each stop, with the pack's name and the place. Of a GO and a loop
//      the first of each pack; a refusal when it is not the one said last.
//
// A pack that also runs on an older base takes the names as optional (weak) ones; the mark's address is not 0 on the
// bases that have this part.
extern "C" const char op1f_tape_control_1 OP1F_NAMED("op1f_tape_control_1");

enum { OP1F_TAPE_LOOP_LEAST = 128 };                   // the least length in frames of a loop that is not switched off with its ask
enum : unsigned { OP1F_TAPE_HERE = 0xffffffffu };      // `place` of an END_TAKE: now
// what (rule 2)
enum { OP1F_TAPE_GO = 1,                               // to frame `place`
       OP1F_TAPE_SET_LOOP = 2,                         // the loop's ends: `loop_in`, `loop_out`
       OP1F_TAPE_LOOP_ON = 4,
       OP1F_TAPE_LOOP_OFF = 8,                         // the ends stay
       OP1F_TAPE_END_TAKE = 16,                        // the recording ends at `place`, the tape plays on
       OP1F_TAPE_STOP = 32 };                          // as the STOP key
struct Op1fTapeControl {
    unsigned bytes;      // sizeof, 24 or more
    unsigned what;       // the names above
    unsigned place;      // GO: 0 to OP1F_TAPE_FRAMES. END_TAKE: the frame after the recording's last, or OP1F_TAPE_HERE. Else not read
    unsigned loop_in;    // SET_LOOP: the loop's first frame. Else not read
    unsigned loop_out;   // SET_LOOP: the frame after its last. Else not read
    unsigned flags;      // 0: none yet
};                       // 24 bytes
// The states op1f_tape_control_state answers. The numbers below 0 are op1f_tape_control's answers too.
enum { OP1F_TAPE_CONTROL_NONE = 0,                     // the card asked for nothing, or ended it
       OP1F_TAPE_CONTROL_WAITING = 1,                  // taken
       OP1F_TAPE_CONTROL_DONE = 2,
       OP1F_TAPE_CONTROL_REFUSED = -1,                 // the ask is not one this base can do: the log says why. Asking again does not help
       OP1F_TAPE_CONTROL_BUSY = -2,                    // the pack's own ask before is being carried out; another pack's ask, capture (base 71) or write (base 72), a tape being loaded, made or deleted, or an edit of the unit's: ask again
       OP1F_TAPE_CONTROL_WINDS = -3,                   // the tape winds
       OP1F_TAPE_CONTROL_RECORDS = -4,                 // GO, the loop: the tape records
       OP1F_TAPE_CONTROL_NOT_RECORDING = -5,           // END_TAKE: no recording runs, or it was over before the place
       OP1F_TAPE_CONTROL_STANDS = -6,                  // STOP: the tape stands already
       OP1F_TAPE_CONTROL_NEVER = -7,                   // END_TAKE: the tape has passed the place, or its loop returns before it; the recording runs on
       OP1F_TAPE_CONTROL_LEFT = -8 };                  // no tape is loaded, another was loaded meanwhile, or the disk mode is open

// An ask (rules 1 to 6). From the pack's frame function: 0 taken, else a number below 0.
extern "C" int op1f_tape_control(const Op1fCard* card, const Op1fTapeControl* control) OP1F_NAMED("op1f_tape_control");
// The card's state (rule 7). Any thread.
extern "C" int op1f_tape_control_state(const Op1fCard* card, unsigned* place) OP1F_NAMED("op1f_tape_control_state");
// Back to OP1F_TAPE_CONTROL_NONE, a waiting ask withdrawn (rule 9). From the pack's frame function.
extern "C" void op1f_tape_control_end(const Op1fCard* card) OP1F_NAMED("op1f_tape_control_end");

// Base 88: the room the sound in play has free (module/build_b75_usage.cpp). Up to here every word is the earlier bases'
// (base 87's tape controls last); this part only adds behind it. No new level or kind of ask.
//
// From base 88 op1f_sound_free() speaks of the sound in play alone: each of the unit's sixteen sounds keeps its own
// heaviest moment, so what a heavy sound took holds nothing back on another one. The figure follows about a tenth of a
// second after another sound came into play. When a sound gets another engine or another effect, the unit's own or a
// pack's, the base sees it, forgets the share the old one had and measures the new one. It does not see what a pack runs
// inside its own effect: a pack that runs others there (fx train, whose wagons carry the unit's effects and other packs')
// says so itself.
//
// op1f_sound_effect_new(card, sound): what the card's pack runs as the effect of `sound` (0 to 7 the synth's sounds, 8 to
// 15 the drum's, 16 the master) is another one from now on: an effect was put on, taken off, switched or replaced. The
// base drops the share it holds for the effects there, the unit's and the packs', and for the card's own parts there, a
// third of a second (20 frames) after the last such call, so the change must be in the sound by then; it measures them
// anew for a tenth of a second, and op1f_sound_free() answers with the new share from then on, as before until then. For a
// sound that does not play it is done when that sound plays. From the display thread (a pack's frame function). A card
// the base does not use and another number do nothing.
//
// A pack that also runs on an older base takes both names as optional (weak) ones; the mark's address is not 0 on base
// 88 on.
extern "C" const unsigned op1f_sound_effect_new_1 OP1F_NAMED("op1f_sound_effect_new_1");
extern "C" void op1f_sound_effect_new(const Op1fCard* card, unsigned sound) OP1F_NAMED("op1f_sound_effect_new");

// Base 89: an engine's own sounds with an effect, an LFO layer and more values (module/build_r6d_engines.cpp). Up to here
// every word is the earlier bases' (base 88's room last); this part adds no name, no level, no kind of ask and no mark.
//
// The text of an Op1fSound may hold three more members, each as the base writes it into a sound the owner saves:
//   op1f_effect  {"name": "<effect>", "on": 0 or 1}: a pack's effect. `fx_type` names the unit's effect it stands on,
//                `fx_params` holds its knob words, and `fx_active` is false. A layer of the effects has no "on".
//   op1f_lfo     {"name": "<layer>"}: an LFO layer.
//   op1f_more    {"engine": {"name": "<the engine>", "values": [...], "lfo": n}, "effect": {"name": "<effect>", "values":
//                [...]}}: the more values, whole numbers in the pack's own units; one part or both; "lfo", the more value
//                the sound's own LFO moves, left out or in one part.
// A member of another shape refuses the sound, as any member does. The names are not looked up when the sounds are
// written: a sound whose effect's or layer's pack is away loads as a saved one does. A base before 89 refuses the
// members, so there the engine writes none of its sounds, with a line, and the pack runs.

#endif
