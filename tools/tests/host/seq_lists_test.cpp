// Host test of the unit's two lists of sequencers with the packs' in them (module/build_r6_seq.cpp, base 86): the
// sequencer unit itself over tools/tests/host/mock_seq_r5.h, with a catalog of JSON values of the test's own, and a model
// of what the firmware does with it: the synth's list and the drum's made from the catalog's rows, the drum's without the
// rows that say synth_only, each row asked at base 60's place; the row a list opens on; the pick of a row by its number.
// Held: which list each kind of sequencer is in (for both, the synth, the drum; with a label and without; a table that
// says both; a word with a bit the base does not know; a table of an older pack); every row picked is the one played, and
// the list opens on it again; the start with a sequencer chosen that is not for its instrument; the catalog's write
// without the packs' rows. The same openings are asked of the model without the base's part (the firmware's own lookup),
// where they must be wrong: so the test does see the fault. Built once for a 32-bit target (the card holds four-byte
// addresses), with emscripten and node or Visual Studio's compiler for x86: tools/tests/test_seq_lists.py runs it.
// VERBOSE=1 prints the base's lines.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#ifdef _MSC_VER
#define __attribute__(x)                                // the units the base may do without: given below, empty
#endif

typedef unsigned int u32;
typedef unsigned char u8;

// ---- the catalog's JSON values, twelve bytes each, the kind at +4 (what the unit reads of them)
struct Value { u32 w; u8 kind, pad[3]; u32 rest; };
static_assert(sizeof(Value) == 12 && sizeof(void*) == 4, "a value of twelve bytes, on a 32-bit target");
typedef std::vector<Value> List;
typedef std::map<std::string, Value> Members;
enum { V_INT = 1, V_STRING = 4, V_ARRAY = 6, V_OBJECT = 7 };
static Value make(int kind) {
    Value v; memset(&v, 0, sizeof v); v.kind = (u8)kind;
    if (kind == V_ARRAY) v.w = (u32)new List; else if (kind == V_OBJECT) v.w = (u32)new Members;
    return v;
}
static List& list_of(const void* v) { return *(List*)((const Value*)v)->w; }
static Members& members_of(const void* v) { return *(Members*)((const Value*)v)->w; }
static Value copy_of(const Value& v) {
    Value to = v;
    if (v.kind == V_ARRAY) { to = make(V_ARRAY); for (size_t i = 0; i < list_of(&v).size(); ++i) list_of(&to).push_back(copy_of(list_of(&v)[i])); }
    if (v.kind == V_OBJECT) { to = make(V_OBJECT); for (Members::iterator m = members_of(&v).begin(); m != members_of(&v).end(); ++m) members_of(&to)[m->first] = copy_of(m->second); }
    return to;
}
static const Value NOTHING = { 0, 0, { 0, 0, 0 }, 0 };
static Value written;                                   // what the catalog's write handed the firmware
#define OP1F_MOCK_JSON_OWN
static int mock_json_read(const char*, void*) { return 1; }
static int mock_json_write(void*, void* document) { written = copy_of(*(Value*)document); return 1; }
static const void* mock_json_member(const void* v, const char* key) { Members& m = members_of(v); return m.count(key) ? &m[key] : &NOTHING; }
static u32 mock_json_size(const void* v) { return ((const Value*)v)->kind == V_ARRAY ? (u32)list_of(v).size() : 0u; }
static const void* mock_json_element(const void* v, u32 i) { return &list_of(v)[i]; }
static void mock_json_make(void* v, int kind) { *(Value*)v = make(kind); }
static void* mock_json_place(void* v, const char* key) { return &members_of(v)[key]; }
static void* mock_json_append(void* v, const void* one) { list_of(v).push_back(copy_of(*(const Value*)one)); return &list_of(v).back(); }
static void* mock_json_assign(void* to, const void* from) { *(Value*)to = copy_of(*(const Value*)from); return to; }
static void mock_json_destroy(void*) {}
static void mock_json_text(void* v, const char* text) { *(Value*)v = make(V_STRING); ((Value*)v)->w = (u32)text; }
static void mock_json_number(void* v, int n) { *(Value*)v = make(V_INT); ((Value*)v)->w = (u32)n; }
static int mock_json_int(const void* v) { return (int)((const Value*)v)->w; }

#include "../../../module/build_r6_seq.cpp"

extern "C" volatile u32 op1f_usage_seq[256];
volatile u32 op1f_usage_seq[256];
#ifdef _MSC_VER                                         // the units beside this one, which the base links weakly: no rows of theirs
extern "C" void op1f_effects_catalog_read(void*) {}
extern "C" int op1f_effects_row_is(const void*) { return 0; }
extern "C" volatile unsigned op1f_effects_registered; volatile unsigned op1f_effects_registered;
#endif

static int failures;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// ---- the packs' sequencers, in tables of each size
struct Table { Op1fSequencer q; char label[16]; u32 more; };
static_assert(sizeof(Table) == 68, "the table with the word behind the label");
static Table tables[SEQ_MOST];
static Op1fAsk asks[SEQ_MOST];
static Op1fCard cards[SEQ_MOST];
static u32 a_place[2];                                  // an even address inside the "pack", for a function that is never called
static void pack(const char* name, u32 bytes, u32 flags, const char* label, u32 more) {
    u32 k = op1f_cards_2.count++;
    Table* t = &tables[k];
    t->q.head.bytes = bytes; t->q.head.flags = flags; strcpy(t->q.head.name, name);
    t->q.tick = (void (*)(const Op1fTick*))(u32)a_place;
    if (label) strcpy(t->label, label);
    t->more = more;
    asks[k].kind = OP1F_ASK_SEQUENCER; asks[k].bytes = bytes; asks[k].what = t;
    Op1fCard* c = &cards[k];
    c->mark = OP1F_CARD_MARK; c->bytes = OP1F_CARD_LEVEL_5_BYTES; c->level = 5; strcpy(c->name, name); c->asks = &asks[k]; c->ask_count = 1;
    op1f_cards_2.slots[k].card = c; op1f_cards_2.slots[k].first = 0; op1f_cards_2.slots[k].end = 0xffffffffu;
}

// ---- the firmware's side, as our code meets it
struct Str { u32 w0; union { char in[16]; const char* out; } t; u32 size, room; };          // its string object, both forms
static Str string_of(const char* s) {
    Str x; memset(&x, 0, sizeof x);
    x.size = (u32)strlen(s);
    if (x.size < 8) { strcpy(x.t.in, s); x.room = 15; } else { x.t.out = s; x.room = 31; }
    return x;
}
static const char* const STOCK_NAMES[7] = { "pattern", "endless", "tombola", "finger", "sketch", "arpeggio", "hold" };
static Value document;
static void stock_catalog() {
    document = make(V_OBJECT);
    Value rows = make(V_ARRAY);
    for (int i = 0; i < 7; ++i) {
        W32(CATALOG + 8u * (u32)i) = (u32)STOCK_NAMES[i]; W32(CATALOG + 8u * (u32)i + 4u) = (u32)i;
        Value row = make(V_OBJECT);
        mock_json_text(&members_of(&row)["type"], STOCK_NAMES[i]); mock_json_number(&members_of(&row)["id"], i + 1);
        if (i == 6) mock_json_number(&members_of(&row)["synth_only"], 1);
        list_of(&rows).push_back(row);
    }
    members_of(&document)["seq_types"] = rows;
}
static const char* row_text(const Value& row) { return (const char*)members_of(&row)["type"].w; }
struct Row { std::string text; u32 id; bool operator<(const Row& o) const { return text < o.text; } };
typedef std::vector<Row> Rows;
static bool with_the_part = true;                       // false: the model without base 86's part
// A list made from the catalog: the drum's without the rows that say synth_only; a row the place names is passed by.
static Rows made(u32 host) {
    Rows out;
    List& rows = list_of(&members_of(&document)["seq_types"]);
    for (size_t i = 0; i < rows.size(); ++i) {
        Members& m = members_of(&rows[i]);
        if (host == 1 && m.count("synth_only") && m["synth_only"].w) continue;
        Str s = string_of(row_text(rows[i]));
        static u32 drums_list;
        const char* by = with_the_part ? op1f_seq_hide_row(host == 0 ? (u32)&mock_synth_list : (u32)&drums_list, &s) : 0;
        if (by && strcmp(by, row_text(rows[i])) == 0) continue;
        Row r = { row_text(rows[i]), (u32)m["id"].w };
        out.push_back(r);
    }
    std::sort(out.begin(), out.end());
    return out;
}
static const char* name_of_type(u32 type) { const char* ours = op1f_seq_name_of(type); return ours ? ours : STOCK_NAMES[type]; }
// The firmware's lookup of the row to open on: the type's name among the rows of the synth's list; 0 when it is not there.
static u32 stock_row(u32 type) {
    Rows synth = made(0);
    for (size_t i = 0; i < synth.size(); ++i) if (synth[i].text == name_of_type(type)) return synth[i].id;
    return 0;
}
static u32 opens_on(u32 host) {                         // the row's place in the list; the first for a number no row has
    u32 type = W32(TYPE_WORDS + 4u * host), id = with_the_part ? op1f_seq_list_row(type) : stock_row(type);
    Rows rows = made(host);
    for (size_t i = 0; i < rows.size(); ++i) if (rows[i].id == id) return (u32)i;
    return 0;
}
static int unknown_names;
static u32 type_for(u32 host, const char* text) {       // a sequencer's text to its type, on the instrument `host`
    W32(INSTRUMENT) = host;
    Str s = string_of(text);
    int ours = op1f_seq_type_of(&s);
    if (ours >= 0) return (u32)ours;
    for (u32 i = 0; i < 7; ++i) if (strcmp(STOCK_NAMES[i], text) == 0) return i;
    ++unknown_names;                                    // the firmware writes an error and answers `endless`
    return 1;
}
static void pick(u32 host, u32 id) {                    // the row's number to its text in the catalog, that to its type
    List& rows = list_of(&members_of(&document)["seq_types"]);
    for (size_t i = 0; i < rows.size(); ++i)
        if (members_of(&rows[i])["id"].w == id) { W32(TYPE_WORDS + 4u * host) = type_for(host, row_text(rows[i])); return; }
    CHECK(!"a row with a number the catalog does not know");
}
static std::string texts(const Rows& rows) { std::string s; for (size_t i = 0; i < rows.size(); ++i) s += (i ? " " : "") + rows[i].text; return s; }

int main() {
    mock_seq_row = stock_row;
    pack("alfa", 68, 0, "zulu", SEQ_DRUM_ONLY);                                   // the drum's, with a label
    pack("kilo", 68, 0, 0, SEQ_DRUM_ONLY);                                        // the drum's
    pack("lima", 64, 0, "bravo", SEQ_DRUM_ONLY);                                  // both, with a label: the word is past the table's end, never read
    pack("mike", 48, OP1F_SEQ_SYNTH_ONLY, 0, SEQ_DRUM_ONLY);                      // the synth's, the table as it always was
    pack("papa", 48, OP1F_SEQ_ALL_MIDI, 0, SEQ_DRUM_ONLY);                        // both, the same
    pack("tango", 68, OP1F_SEQ_SYNTH_ONLY, 0, SEQ_DRUM_ONLY);                     // says both: the synth's
    pack("uniform", 68, 0, 0, 2);                                                 // a bit this base does not know: both
    stock_catalog();
    op1f_seq_catalog_read("factory", &document);
    CHECK(op1f_seq_registered == 7 && mock_json_size(&members_of(&document)["seq_types"]) == 14);
    op1f_seq_catalog_read("factory", &document);                                 // a second read adds none again
    CHECK(mock_json_size(&members_of(&document)["seq_types"]) == 14);

    // Which list each is in.
    CHECK(texts(made(0)) == "arpeggio bravo endless finger hold mike papa pattern sketch tango tombola uniform");
    CHECK(texts(made(1)) == "arpeggio bravo endless finger kilo papa pattern sketch tombola uniform zulu");
    // The place's answer: the drum's own rows in the synth's list only, by the text they show.
    { Str kilo = string_of("kilo"), alfa = string_of("alfa"), zulu = string_of("zulu"), none = string_of("");
      u32 effects;
      CHECK(op1f_seq_hide_row((u32)&mock_synth_list, &kilo) != 0 && op1f_seq_hide_row((u32)&effects, &kilo) == 0);
      const char* by = op1f_seq_hide_row((u32)&mock_synth_list, &zulu);
      CHECK(op1f_seq_hide_row((u32)&mock_synth_list, &alfa) == 0 && by != 0 && strcmp(by, "zulu") == 0);
      CHECK(op1f_seq_hide_row((u32)&mock_synth_list, &none) == 0 && op1f_seq_hide_row((u32)&mock_synth_list, 0) == 0); }

    // The start, before the first frame: a choice from before the pack said which instrument it is for.
    CHECK(type_for(0, "kilo") == 1 && turned_away[0] == 2 && turned_away[1] == 0 && unknown_names == 0);     // the synth: `endless`, and no error of the firmware's
    CHECK(type_for(1, "kilo") == (u32)TYPE_FIRST + 1 && turned_away[1] == 0);     // the drum keeps it
    CHECK(type_for(1, "mike") == 1 && turned_away[1] == 4 && type_for(0, "mike") == (u32)TYPE_FIRST + 3);
    kept_state = KEPT_READ; strcpy(kept_name[0], "alfa"); strcpy(kept_name[1], "alfa");
    CHECK(type_for(0, "endless") == 1 && put_back[0] == 0);                       // the choice the base kept is not put back for the synth
    CHECK(type_for(1, "endless") == (u32)TYPE_FIRST && put_back[1] == 1);         // and is for the drum
    W32(TYPE_WORDS) = type_for(0, "kilo"); W32(TYPE_WORDS + 4) = type_for(1, "kilo");
    op1f_seq_frame();
    { std::string all;
      for (size_t i = 0; i < mock_said.size(); ++i) all += mock_said[i] + "\n";
      CHECK(all.find("'alfa' of 'alfa' is in the list of sequencers as number 8, for the drum only, shown as 'zulu'\n") != std::string::npos);
      CHECK(all.find("'lima' of 'lima' is in the list of sequencers as number 10, for the synth and the drum, shown as 'bravo'\n") != std::string::npos);
      CHECK(all.find("'tango' of 'tango' is in the list of sequencers as number 13, for the synth only\n") != std::string::npos);
      CHECK(all.find("'uniform' of 'uniform' is in the list of sequencers as number 14, for the synth and the drum\n") != std::string::npos);
      CHECK(all.find("the synth was set to 'kilo', which is for the drum only: it has another now\n") != std::string::npos);
      CHECK(all.find("the synth's sequencer is 'endless'\n") != std::string::npos && all.find("the drum's sequencer is 'kilo'\n") != std::string::npos); }

    // Every row of each list picked, as the knob's turn picks it: the one played is the row's, no name is unknown, and the
    // list opens on it again. Then the same openings without the part: wrong for each row the lookup does not find.
    for (int part = 1; part >= 0; --part) {
        int openings = 0, wrong = 0;
        std::string which;
        for (u32 host = 0; host < 2; ++host) {
            with_the_part = part != 0;
            Rows rows = made(1);                        // without the part only the drum's rows can be picked on both
            if (part) rows = made(host);
            for (u32 i = 0; i < rows.size(); ++i) {
                with_the_part = true;                   // the pick is the same with and without
                if (!part && host == 0 && (rows[i].text == "kilo" || rows[i].text == "zulu")) continue;
                pick(host, rows[i].id);
                u32 type = W32(TYPE_WORDS + 4u * host);
                CHECK(type < 7 ? rows[i].text == STOCK_NAMES[type] : rows[i].id == ID_FIRST + type - TYPE_FIRST);
                with_the_part = part != 0;
                Rows shown = made(host);
                u32 at = opens_on(host);
                ++openings;
                if (shown[at].id != rows[i].id) { ++wrong; which += (host ? " drum:" : " synth:") + rows[i].text; }
            }
        }
        CHECK(unknown_names == 0);
        printf("%s: %d openings, %d on another row%s\n", part ? "with the part" : "without the part", openings, wrong, which.c_str());
        if (part) CHECK(openings == 23 && wrong == 0);
        else CHECK(which == " synth:bravo drum:bravo drum:zulu");
    }
    // With the rows left out of the synth's list and the firmware's lookup alone, the drum's list would open on its first row.
    with_the_part = true;
    pick(1, ID_FIRST + 1);
    CHECK(stock_row(W32(TYPE_WORDS + 4)) == 0 && op1f_seq_list_row(W32(TYPE_WORDS + 4)) == ID_FIRST + 1);

    // A host pack's guest: only on the instrument it is for.
    CHECK(!serves(1, 0) && serves(1, 1) && serves(3, 0) && !serves(3, 1) && serves(4, 0) && serves(4, 1) && serves(5, 0) && !serves(5, 1));

    // The catalog's write: the firmware's seven rows alone.
    op1f_seq_catalog_write(0, &document);
    CHECK(mock_json_size(&members_of(&written)["seq_types"]) == 7 && mock_json_size(&members_of(&document)["seq_types"]) == 14);

    if (failures) { printf("%d failure(s)\n", failures); return 1; }
    printf("sequencer lists host test: ok\n");
    return 0;
}
