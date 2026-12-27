"""Base 81's more places of a pack's own (op1f_rack_places), the tree's side: the header declares the count behind base
80's, the recipe exports it, the effects unit defines it and runs every place through the three helpers, and the docs
name it. The behaviour (places 8 to 31, the fifth pack's answer) is the unit's: an emulated unit's round shows it."""
import json
import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
        return f.read()


def strip_comments(text):
    return re.sub(r"//[^\n]*", "", text)


def body(text, signature):
    """The text between the braces of the function whose definition starts with `signature`."""
    start = text.index(signature)
    open_at = text.index("{", start)
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[open_at + 1:i]
    raise AssertionError("no end of " + signature)


MARK = 'extern "C" const unsigned op1f_rack_places OP1F_NAMED("op1f_rack_places");'
RACK_CALLS = (
    'extern "C" int op1f_rack_ready(',
    'extern "C" int op1f_rack_run(',
    'extern "C" int op1f_rack_place(',
    'extern "C" int op1f_rack_kept(',
    'extern "C" int op1f_rack_page(',
    'extern "C" int op1f_rack_page_show(',
    'extern "C" int op1f_rack_off(',                                      # base 85
    'extern "C" int op1f_rack_again(',
)


class RackPlaces(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.effects = strip_comments(read("module", "build_r6d_effects.cpp"))

    def test_header_declares_the_count_after_base_80(self):
        header = read("module", "build_r6e_card.h")
        self.assertEqual(header.count(MARK), 1)
        at = header.index("// Base 81:")
        self.assertIn(MARK, header[at:])
        self.assertLess(header.index('extern "C" const unsigned op1f_key_pass_1 OP1F_NAMED("op1f_key_pass_1");'), at)
        self.assertLess(header.index("// Base 80:"), at)
        self.assertRegex(header, r"OP1F_RACK_PLACES = 8\b")

    def test_recipe_exports_it_behind_base_80(self):
        recipe = json.loads(read("packs", "base.json"))
        exports = recipe["exports"]
        self.assertEqual(exports.count("op1f_rack_places"), 1)
        self.assertLess(exports.index("op1f_key_pass_1"), exports.index("op1f_rack_places"))

    def test_effects_define_it(self):
        e = self.effects
        self.assertRegex(e, r"const u32 op1f_rack_places = RACK_PLACES_MOST;")
        self.assertRegex(e, r"RACK_PLACES_MOST = 32\b")
        self.assertRegex(e, r"RACK_MORE_TABLES = 4\b")

    def test_every_which_range_check_is_the_most(self):
        for sig in RACK_CALLS:
            b = body(self.effects, sig)
            self.assertIn("RACK_PLACES_MOST", b, sig)
            self.assertIsNone(re.search(r"which\s*>=?\s*\(u32\)RACK_PLACES\b(?!_)", b), sig)
            self.assertIsNone(re.search(r"\bRACK_PLACES\b(?!_)", b), sig)

    def test_places_are_reached_through_the_helpers(self):
        e = self.effects
        for name, helper in (("rack_current", "rack_cur_at"), ("rack_asked", "rack_asked_at"), ("rack_tried", "rack_tried_at")):
            rest = e
            decl = re.findall(r"^static [^\n]*\b%s\[[^\n]*;[^\n]*\n" % name, rest, re.M)
            self.assertEqual(len(decl), 1, name)
            rest = rest.replace(decl[0], "")
            helper_sig = re.search(r"^static [^\n(]*\b%s\(" % helper, rest, re.M).group(0)
            hb = body(rest, helper_sig)
            self.assertRegex(hb, r"\b%s\[" % name)
            rest = rest.replace(hb, "")
            if name == "rack_current":
                for sig in ("static void rack_look() {", "static int rack_idle(u32 i) {"):
                    lb = body(rest, sig)
                    self.assertRegex(lb, r"\b%s\[" % name, sig)
                    self.assertIn("rack_more_current", lb, sig)
                    rest = rest.replace(lb, "")
            self.assertIsNone(re.search(r"\b%s\[" % name, rest), name)

    def test_run_and_take_order(self):
        run = body(self.effects, 'extern "C" int op1f_rack_run(')
        tried = run.index("rack_tried_at(")
        self.assertRegex(run[tried:], r"^[^\n]*\n\s*if \(tried == 0\) return OP1F_NOT_HERE;")
        first_write = run.index("*tried =")
        self.assertLess(run.index("if (tried == 0) return OP1F_NOT_HERE;"), first_write)
        take = body(self.effects, "static EFFECTS_APART int rack_more_take(")
        clear = take.index("rack_more_tried[t][w] = 0;")
        barrier = take.index("BARRIER();")
        write = take.index("rack_more[slot] =")
        self.assertLess(clear, barrier)
        self.assertLess(barrier, write)
        self.assertEqual(take.count("rack_more[slot] ="), 1)

    def test_rack_name_has_no_division(self):
        b = body(self.effects, "static EFFECTS_APART void rack_name(")
        self.assertNotIn("/", b)
        self.assertNotIn("%", b)

    def test_base_85_rack_back_declared_and_exported(self):
        header = read("module", "build_r6e_card.h")
        for line in ('extern "C" int op1f_rack_off(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_rack_off");',
                     'extern "C" int op1f_rack_again(const Op1fCard* card, unsigned which) OP1F_NAMED("op1f_rack_again");',
                     'extern "C" const unsigned op1f_rack_back_1 OP1F_NAMED("op1f_rack_back_1");'):
            self.assertEqual(header.count(line), 1, line)
            self.assertLess(header.index('extern "C" int op1f_rack_run('), header.index(line))
        exports = json.loads(read("packs", "base.json"))["exports"]
        for name in ("op1f_rack_off", "op1f_rack_again", "op1f_rack_back_1"):
            self.assertEqual(exports.count(name), 1, name)
        self.assertNotIn("op1f_effects_back", exports)                   # the base's own, PERFS's (module/build_b85_back.h)
        self.assertRegex(self.effects, r"const u32 op1f_rack_back_1 = 1;")

    def test_base_85_rack_off_writes_nothing(self):
        off = body(self.effects, 'extern "C" int op1f_rack_off(')
        self.assertIn("RACK_PLACES_MOST", off)
        reads = off
        for local in ("int slot = slot_of(card);", "u32 record = rack_cur((u32)slot, which);", "const Budget* b = &racks[record - 1u].budget;"):
            self.assertIn(local, reads)
            reads = reads.replace(local, "")
        self.assertIsNone(re.search(r"(?<![=!<>])=(?!=)", reads), off)  # no store: its locals alone are set
        for word in ("rack_asked", "rack_tried", "budget_rearm", "guard_seen", "guard_off"):
            self.assertNotIn(word, off, word)
        again = body(self.effects, 'extern "C" int op1f_rack_again(')
        self.assertIn("RACK_PLACES_MOST", again)
        self.assertIn("if (!from_frame(slot)) return OP1F_NOT_NOW;", again)
        self.assertIn("return OP1F_NOT_HERE;", again)
        self.assertIn("rack_back(record - 1u, BACK_HOST);", again)

    def test_base_85_backs_switch_off_first_and_rearm_last(self):
        for sig in ("static EFFECTS_APART u32 place_back(", "static EFFECTS_APART u32 rack_back("):
            b = body(self.effects, sig)
            self.assertLess(b.index("guard_seen("), b.index("budget_rearm("), sig)
            self.assertNotIn("STOCK_SET_ACTIVE", b, sig)
            self.assertNotIn("/", b.replace("//", ""), sig)
        place = body(self.effects, "static EFFECTS_APART u32 place_back(")
        # the review: the test of `off`, the on byte and the re-arm in one masked section, the line after it
        self.assertLess(place.index("MASK_OFF(mask);"), place.index("guard_seen("))
        self.assertLess(place.index("if (off) {"), place.index("budget_rearm("))
        self.assertLess(place.index("set_place_on(p, 1);"), place.index("budget_rearm("))
        self.assertLess(place.index("budget_rearm("), place.index("MASK_ON(mask);"))
        self.assertLess(place.index("MASK_ON(mask);"), place.index("say_back("))
        down = body(self.effects, "static EFFECTS_APART void put_down_at(")
        self.assertLess(down.index("MASK_OFF(mask);"), down.index("place_on(p)"))
        self.assertLess(down.index("set_place_on(p, 0);"), down.index("MASK_ON(mask);"))
        # the review: the base's mark on the switch forgotten when the ride ends or yields, and at a start or a load
        for sig in ("static void end_ride(", "static EFFECTS_APART void plain_ride_yields(", "static void read_member("):
            self.assertIn("put_down[place] = 0;", body(self.effects, sig), sig)
        rack = body(self.effects, "static EFFECTS_APART u32 rack_back(")
        self.assertLess(rack.index("if (!"), rack.index("budget_rearm("))
        self.assertLess(rack.index("k->fresh = 1;"), rack.index("budget_rearm("))
        self.assertIn("rack_live(i)", rack)
        back = body(self.effects, 'extern "C" unsigned op1f_effects_back(unsigned slot) {')
        self.assertIn("place_back(p, e, 1u, BACK_PERFS)", back)
        self.assertIn("rack_back(i, BACK_PERFS)", back)
        self.assertIn('#include "build_b85_back.h"', read("module", "build_r6d_effects.cpp"))

    def test_base_85_the_on_byte_alone_from_the_frame(self):
        down = body(self.effects, "static EFFECTS_APART void put_down_at(")
        self.assertIn("set_place_on(p, 0);", down)
        self.assertNotIn("STOCK_SET_ACTIVE", down)
        self.assertLess(down.index("put_down[p] = 1;"), down.index("set_place_on(p, 0);"))
        frame = body(self.effects, "static void frame_work() {")
        key = frame.index("if (on && b->off && b->off_said) place_back(p, e, 0u, BACK_KEY);")
        off = frame.index("if (say_off(e, place_words_for_log(p, words), UNTIL_PLACE, &places[p].budget, 0xffu)) put_down_at(p);")
        self.assertLess(frame.index("u32 on = place_on(p) ? 1u : 0u;"), key)
        self.assertLess(key, off)                                         # the line said this frame is not undone in it
        rearm = body(self.effects, "static EFFECTS_APART void place_rearm(u32 place) {")
        self.assertIn("put_down[place] = 0;", rearm)
        self.assertIn('"effect: \'%s\' at %s is back: %s"', self.effects)

    def test_docs_name_it(self):
        level8 = read("docs", "level-8.md")
        self.assertIn("`op1f_rack_places`", level8)
        base = read("docs", "base.md")
        self.assertIn("`op1f_rack_places`", base)
        row = re.search(r"\n\| 81 \| \[[^\]]*\]\(#([^)]+)\)[^\n]*`op1f_rack_places`[^\n]*\|\n", base)
        self.assertIsNotNone(row)
        anchors = set()
        for h in re.findall(r"^#+ (.+)$", base, re.M):
            a = re.sub(r"[^a-z0-9 \-]", "", h.strip().lower()).replace(" ", "-")
            anchors.add(a)
        self.assertIn(row.group(1), anchors)


if __name__ == "__main__":
    unittest.main()
