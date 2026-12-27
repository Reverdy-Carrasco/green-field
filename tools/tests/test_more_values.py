"""tools/pack_build.py and base 65: more values, as a recipe asks for them (an engine, an effect, a drum engine that
sounds), as the card's source writes the table's tail and the mark, and as a linked table is held to the recipe.

  python -I -m unittest discover -s tools/tests -p "test_more_values.py"

Needs nothing but the tree.
"""

import os
import re
import struct
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import pack_build  # noqa: E402


def values(count, name="m", low=0, high=100, start=50):
    return [{"name": "%s%d" % (name, n), "low": low, "high": high, "start": start} for n in range(count)]


def engine(more=None, knobs=1, **changed):
    ask = {"kind": "engine", "name": "bloom", "render": "bloom_render", "reset": None, "shown": None, "cycles": 9000,
           "params": values(knobs, "k", 0, 100, 5)}
    if more is not None:
        ask["more"] = more
    ask.update(changed)
    return ask


def effect(more=None, **changed):
    ask = {"kind": "effect", "name": "smear", "rides": "delay", "process": "smear_process", "cycles": 2000,
           "params": values(2, "k", 0, 10, 1), "wagons": True}
    if more is not None:
        ask["more"] = more
    ask.update(changed)
    return ask


def drum(more=None, **changed):
    ask = {"kind": "drum engine", "name": "thump", "shown": None, "render": "thump_render", "cycles": 9000}
    if more is not None:
        ask["more"] = more
    ask.update(changed)
    return ask


ENV = [{"name": "env amount", "low": 0, "high": 100, "start": 50}, {"name": "shape", "low": -64, "high": 63, "start": 0}]


def recipe(*asks):
    return {"name": "bloom", "version": 1, "card": {"level": 10, "frame": "bloom_frame", "asks": list(asks)}}


def held(ask):
    return pack_build.asks_of_card_6([ask], 10)[0]


class EachKind(unittest.TestCase):
    def test_an_engine_s_table_is_292_bytes_with_its_tail(self):
        ask = held(engine(ENV))
        self.assertEqual(ask[4]["more"], [("env amount", 0, 100, 50), ("shape", -64, 63, 0)])
        self.assertEqual(pack_build.table_bytes_of(ask), 292)
        words = pack_build.ask_table_words((ask[0], ask[1], ask[2], ask[3], dict(ask[4], more_symbol="the_more")))
        self.assertEqual(words[-2:], [2, "the_more"])
        self.assertEqual(words[-4:-2], [0, "0"])            # the sounds' count and list, as before, then the tail
        self.assertEqual(pack_build.table_addresses(ask)[-1], ("more", 288))
        self.assertTrue(pack_build.has_more([ask]))
        self.assertTrue(pack_build.ask_words(*ask).endswith(", 2 more value(s): env amount 0..100 from 50; shape -64..63 from 0"))

    def test_an_effect_s_table_is_196_bytes_with_its_tail(self):
        ask = held(effect(ENV))
        self.assertEqual(pack_build.table_bytes_of(ask), 196)
        words = pack_build.ask_table_words((ask[0], ask[1], ask[2], ask[3], dict(ask[4], more_symbol="the_more")))
        self.assertEqual(words[-5:], [bytes(2 * pack_build.PARAM.size), "0", 1, 2, "the_more"])     # base 44's two words (no picture, wagons), the tail at +188
        addresses = pack_build.table_addresses(ask)
        self.assertIn(("wagon", 180), addresses)
        self.assertEqual(addresses[-1], ("more", 192))

    def test_an_effect_with_wagons_and_more_values(self):
        for changed, picture, word in (({"wagon": "smear_wagon", "wagons": False}, "smear_wagon", 0), ({"wagons": False}, "0", 0),
                                       ({"wagon": "smear_wagon"}, "smear_wagon", 1), ({"wagons": True}, "0", 1),
                                       ({"wagon": "smear_wagon", "wagons": True}, "smear_wagon", 1)):
            with self.subTest(changed=changed):
                ask = held(effect(ENV, **changed))
                self.assertEqual(pack_build.table_bytes_of(ask), 196)
                words = pack_build.ask_table_words((ask[0], ask[1], ask[2], ask[3], dict(ask[4], more_symbol="the_more")))
                self.assertEqual(words[-4:], [picture, word, 2, "the_more"])

    def test_a_drum_engine_s_table_is_56_bytes_with_its_tail(self):
        ask = held(drum(ENV))
        self.assertEqual(pack_build.table_bytes_of(ask), 56)
        words = pack_build.ask_table_words((ask[0], ask[1], ask[2], ask[3], dict(ask[4], more_symbol="the_more")))
        self.assertEqual(words, [9000, 0, 4, "thump_render", "0", 2, "the_more"])
        self.assertEqual(pack_build.table_addresses(ask)[-1], ("more", 52))
        self.assertTrue(pack_build.has_drum_voices([ask]) and pack_build.has_more([ask]))

    def test_no_more_values_is_the_table_as_before(self):
        for ask, size in ((engine(), 284), (engine([]), 284), (effect(), 188), (effect([]), 188), (drum(), 48), (drum([]), 48),
                          (effect(wagons=False), 180), (effect([], wagon="smear_wagon", wagons=False), 184), (effect(wagons=True), 188)):
            with self.subTest(ask=ask):
                taken = held(ask)
                self.assertNotIn("more", taken[4])
                self.assertEqual(pack_build.table_bytes_of(taken), size)
                self.assertFalse(pack_build.has_more([taken]))
                self.assertNotIn("more value", pack_build.ask_words(*taken))
        page = held({"kind": "drum engine", "name": "chop", "shown": None, "more": []})
        self.assertEqual(page, (12, "chop", 0, {"shown": None}, {}))

    def test_eight_knob_values_and_sixty_four_more(self):
        ask = held(engine(values(64), knobs=8))
        self.assertEqual((len(ask[4]["params"]), len(ask[4]["more"])), (8, 64))
        self.assertEqual(pack_build.table_bytes_of(ask), 292)
        text = pack_build.render_card(recipe(engine(values(64), knobs=8)), "bloom.json")
        array = text[text.index("op1f_card_bloom_ask_0_more:"):]
        self.assertEqual(array.count("    .ascii \"m"), 64)
        self.assertIn("    .long 64\n    .long op1f_card_bloom_ask_0_more\n.size op1f_card_bloom_ask_0,", text)


class WagonsDeclared(unittest.TestCase):
    """An effect that is not a layer says "wagons": true (base 44's word OP1F_HOSTED_WAGONS at +184) or false; the tool
    refuses an ask that says neither. A layer leaves it out or says false."""

    def test_an_effect_without_the_key_is_refused(self):
        ask = effect()
        del ask["wagons"]
        with self.assertRaises(ValueError) as refused:
            held(ask)
        said = str(refused.exception)
        for words in ('an effect \'smear\', says neither "wagons": true nor "wagons": false', "places 32 to 95 (OP1F_PLACE_HOSTED + n)",
                      'a new effect is written that way and says true. "wagons": false keeps an effect that runs without wagons '
                      "today as it is"):
            self.assertIn(words, said)
        with self.assertRaisesRegex(ValueError, "says neither"):
            pack_build.render_card(recipe(ask), "bloom.json")

    def test_true_is_188_bytes_with_the_word(self):
        ask = held(effect(wagons=True))
        self.assertIs(ask[4].get("wagons"), True)
        self.assertEqual(pack_build.table_bytes_of(ask), pack_build.EFFECT_HOSTED_BYTES)
        self.assertEqual(pack_build.EFFECT_HOSTED_BYTES, 188)
        self.assertEqual(pack_build.ask_table_words(ask)[-2:], ["0", pack_build.HOSTED_WAGONS])     # no picture, then the word
        self.assertTrue(pack_build.ask_words(*ask).endswith(", wagons"))
        self.assertIn("    .long 7, 188, op1f_card_bloom_ask_0\n", pack_build.render_card(recipe(effect()), "bloom.json"))

    def test_false_leaves_the_table_at_180_bytes(self):
        ask = held(effect(wagons=False))
        self.assertNotIn("wagons", ask[4])
        self.assertEqual(pack_build.table_bytes_of(ask), 180)
        self.assertNotIn("wagons", pack_build.ask_words(*ask))
        self.assertIn("    .long 7, 180, op1f_card_bloom_ask_0\n", pack_build.render_card(recipe(effect(wagons=False)), "bloom.json"))

    def test_a_layer_is_180_bytes_and_refuses_true(self):
        layer = {"kind": "effect", "name": "train", "layer": True, "process": None}
        for changed in ({}, {"wagons": False}):
            with self.subTest(changed=changed):
                ask = held(dict(layer, **changed))
                self.assertNotIn("wagons", ask[4])
                self.assertEqual(pack_build.table_bytes_of(ask), 180)
                self.assertIn("    .long 7, 180, op1f_card_bloom_ask_0\n", pack_build.render_card(recipe(dict(layer, **changed)), "bloom.json"))
        with self.assertRaisesRegex(ValueError, "a layer runs on no wagon"):
            held(dict(layer, wagons=True))

    def test_wagons_is_true_or_false(self):
        for value in (1, 0, "true", None):
            with self.subTest(value=value):
                with self.assertRaisesRegex(ValueError, "its wagons is true or false"):
                    held(effect(wagons=value))


class TheCard(unittest.TestCase):
    def test_the_mark_only_with_more_values(self):
        for ask in (engine(ENV), effect(ENV), drum(ENV)):
            with self.subTest(kind=ask["kind"]):
                text = pack_build.render_card(recipe(ask), "bloom.json")
                self.assertEqual(text.count("    .long op1f_more_1\n"), 1)
                self.assertIn("op1f_card_bloom_more:", text)
                self.assertIn("op1f_card_bloom_ask_0_more:", text)
        for ask in (engine(), engine([]), effect([]), drum(), drum([])):
            with self.subTest(kind=ask["kind"], more=ask.get("more")):
                text = pack_build.render_card(recipe(ask), "bloom.json")
                self.assertNotIn("op1f_more_1", text)
                self.assertNotIn("_more", text)

    def test_one_mark_for_several_tables(self):
        text = pack_build.render_card(recipe(engine(ENV), effect(ENV), effect(name="plain")), "bloom.json")
        self.assertEqual(text.count("    .long op1f_more_1\n"), 1)
        self.assertIn("    .long 8, 292, op1f_card_bloom_ask_0\n    .long 7, 196, op1f_card_bloom_ask_1\n    .long 7, 188, op1f_card_bloom_ask_2\n", text)
        self.assertNotIn("op1f_card_bloom_ask_2_more", text)

    def test_the_array_follows_its_table(self):
        text = pack_build.render_card(recipe(effect(ENV)), "bloom.json")
        self.assertIn("    .long 0\n    .long 1\n    .long 2\n    .long op1f_card_bloom_ask_0_more\n.size op1f_card_bloom_ask_0, .-op1f_card_bloom_ask_0\n"
                      ".global op1f_card_bloom_ask_0_more\n.type op1f_card_bloom_ask_0_more, STT_OBJECT\nop1f_card_bloom_ask_0_more:\n"
                      "    .ascii \"env amount\"\n    .fill 6, 1, 0\n    .long 0\n    .long 100\n    .long 50\n"
                      "    .ascii \"shape\"\n    .fill 11, 1, 0\n    .long -64\n    .long 63\n    .long 0\n"
                      ".size op1f_card_bloom_ask_0_more,", text)

    def test_the_mark_comes_behind_the_other_marks(self):
        sway = {"kind": "lfo", "name": "sway", "drum": True, "shown": None, "wave": "sway_wave", "cycles": 3000}
        text = pack_build.render_card(recipe(sway, drum(ENV)), "bloom.json")
        at = [text.index("    .long %s\n" % mark) for mark in ("op1f_level_10", "op1f_drum_engine_1", "op1f_drum_voices_1", "op1f_layer_1",
                                                                     "op1f_wave_1", "op1f_more_1")]
        self.assertEqual(at, sorted(at))
        text = pack_build.render_card(recipe(engine(ENV)), "bloom.json")
        self.assertLess(text.index("    .long op1f_level_10\n"), text.index("    .long op1f_more_1\n"))
        self.assertLess(text.index("    .long op1f_more_1\n"), text.index("op1f_card_bloom:\n"))


class Refused(unittest.TestCase):
    def test_every_rule(self):
        bad = {"name": "x", "low": 0, "high": 10, "start": 0}
        cases = (("not a list", "a list of none to 64"),
                 (values(65), "a list of none to 64"),
                 ([["x", 0, 10, 0]], "more value 1 is"),
                 ([dict(bad, step=1)], "more value 1 is"),
                 ([{"name": "x", "low": 0, "high": 10}], "more value 1 is"),
                 ([dict(bad, name="")], "name '' is not in order"),
                 ([dict(bad, name="a" * 16)], "is not in order"),
                 ([dict(bad, name="Env")], "is not in order"),
                 ([dict(bad, name="env.amt")], "is not in order"),
                 ([dict(bad, name=7)], "is not in order"),
                 ([dict(bad, name="k0")], "is its knob value 1's"),
                 ([bad, dict(bad, low=-5)], "more value 2's name 'x' is its more value 1's"),
                 ([dict(bad, low="0")], "whole numbers of 32 bits"),
                 ([dict(bad, high=True)], "whole numbers of 32 bits"),
                 ([dict(bad, start=1.5)], "whole numbers of 32 bits"),
                 ([dict(bad, high=1 << 31)], "whole numbers of 32 bits"),
                 ([dict(bad, low=10, high=10, start=10)], "goes from 10 to 10"),
                 ([dict(bad, low=10, high=0)], "goes from 10 to 0"),
                 ([dict(bad, low=0, high=65536)], "goes from 0 to 65536"),
                 ([dict(bad, start=11)], "starts at 11, outside 0 to 10"),
                 ([dict(bad, start=-1)], "starts at -1, outside 0 to 10"))
        for make in (engine, effect, drum):
            for more, said in cases:
                if make is drum and "knob value" in said:
                    continue
                with self.subTest(kind=make.__name__, said=said):
                    with self.assertRaisesRegex(ValueError, said):
                        held(make(more))

    def test_the_widest_range_is_taken(self):
        ask = held(engine([{"name": "wide", "low": -32768, "high": 32767, "start": -32768}]))
        self.assertEqual(ask[4]["more"], [("wide", -32768, 32767, -32768)])

    def test_a_drum_engine_s_page_only(self):
        with self.assertRaisesRegex(ValueError, "only a drum engine that sounds has"):
            held({"kind": "drum engine", "name": "chop", "shown": None, "more": ENV})

    def test_a_layer(self):
        layer = {"kind": "effect", "name": "train", "layer": True, "process": None, "more": ENV}
        with self.assertRaisesRegex(ValueError, "a layer has no values of its own"):
            held(layer)

    def test_a_kind_without_more_values(self):
        with self.assertRaisesRegex(ValueError, "'more'"):
            held({"kind": "lfo", "name": "sway", "drum": False, "shown": None, "more": ENV})


ORIGIN = 0x40000000


class Linked(unittest.TestCase):
    """A linked table held to its recipe by linked_ask_6: the tail, the array on a word, the array's address a place."""

    def linked(self, ask, more_bytes=None, more_place=True):
        table, more = "op1f_card_bloom_ask_0", "op1f_card_bloom_ask_0_more"
        values = {table: ORIGIN + 0x100, more: ORIGIN + 0x800, "bloom_render": ORIGIN + 0x10, "smear_process": ORIGIN + 0x20,
                  "thump_render": ORIGIN + 0x30, "smear_wagon": ORIGIN + 0x40}
        size = pack_build.table_bytes_of(ask)
        words = pack_build.ask_table_words((ask[0], ask[1], ask[2], ask[3], dict(ask[4], more_symbol=more)), lambda s: values[s])
        raw = pack_build.KIND_HEAD.pack(size, ask[1].encode("ascii"), ask[2], 0) + b"".join(
            w if isinstance(w, bytes) else struct.pack("<i" if w < 0 else "<I", w) for w in words)
        array = b"".join(pack_build.PARAM.pack(n.encode("ascii"), lo, hi, st) for n, lo, hi, st in ask[4].get("more", []))
        body = bytearray(0x1000)
        body[0x100:0x100 + len(raw)] = raw
        body[0x800:0x800 + len(array)] = more_bytes if more_bytes is not None else array
        body[0x80:0x8c] = pack_build.ASK.pack(ask[0], size, values[table])
        places = [(0x88, pack_build.KIND_WORD, None, values[table])]
        for key, offset in pack_build.table_addresses(ask):
            if offset + 4 > len(raw):                       # a word the table is too short for (an effect's wagon at 180 in 180 bytes)
                continue
            address = struct.unpack_from("<I", raw, offset)[0]
            if address and (key != "more" or more_place):
                places.append((0x100 + offset, pack_build.KIND_WORD, None, address))
        pack_build.linked_ask_6(0, ask, "op1f_card_bloom", lambda name: name in values, values, bytes(body), ORIGIN, ORIGIN + 0x80,
                                places, ORIGIN + 0x80)
        self.body, self.places = bytes(body), places
        return len(raw)

    def read(self, ask):
        """The table `linked` laid out, read back as `check` reads it (base 65)."""
        size = self.linked(ask)
        fields = {"load_address": ORIGIN, "body_bytes": len(self.body), "bss_bytes": 0,
                  "lists": {"imports": [(pack_build.MORE_MARK, True)], "exports": [], "places": self.places}}
        reader = {7: lambda: pack_build.effect_table(fields, self.body, size, ORIGIN + 0x100, [], False),
                  8: lambda: pack_build.engine_table(fields, self.body, size, ORIGIN + 0x100, []),
                  pack_build.DRUM_PAGE: lambda: pack_build.drum_page_table(fields, self.body, size, ORIGIN + 0x100, [])}[ask[0]]
        return reader(), fields

    def test_each_kind_as_linked(self):
        for ask, size in ((engine(ENV), 292), (effect(ENV), 196), (effect(ENV, wagon="smear_wagon", wagons=True), 196), (drum(ENV), 56)):
            with self.subTest(kind=ask["kind"], wagons=ask.get("wagons")):
                self.assertEqual(self.linked(held(ask)), size)

    def test_each_kind_read_back(self):
        for ask in (engine(ENV), effect(ENV), effect(ENV, wagon="smear_wagon", wagons=True), drum(ENV)):
            with self.subTest(kind=ask["kind"], wagons=ask.get("wagons")):
                (_kind, _size, _what, read, wrong), _fields = self.read(held(ask))
                self.assertIsNone(wrong)
                self.assertEqual(read[4]["more"], [("env amount", 0, 100, 50), ("shape", -64, 63, 0)])
                self.assertEqual(read[4]["more_address"], ORIGIN + 0x800)
                self.assertNotIn("more_fault", read[4])
                said = pack_build.ask_words(*read)
                self.assertTrue(said.endswith(", 2 more value(s): env amount 0..100 from 50; shape -64..63 from 0"), said)
                if ask["kind"] == "effect":                 # base 44's two words read as before
                    self.assertEqual(read[4].get("wagon"), ORIGIN + 0x40 if ask.get("wagon") else 0)
                    self.assertEqual(read[4].get("wagons", False), ask["wagons"])
                    self.assertEqual("a wagon's picture" in said, bool(ask.get("wagon")))

    def test_tables_without_a_tail_read_as_before(self):
        for ask in (effect(), effect(wagons=False), effect(wagons=True), effect(wagon="smear_wagon"), effect(wagon="smear_wagon", wagons=False),
                    engine(), drum()):
            with self.subTest(ask=ask):
                (_kind, _size, _what, read, wrong), _fields = self.read(held(ask))
                self.assertIsNone(wrong)
                self.assertNotIn("more", read[4])
                self.assertNotIn("more value", pack_build.ask_words(*read))

    def test_a_tail_not_in_order(self):
        self.linked(held(effect(ENV)))
        fields = {"load_address": ORIGIN, "body_bytes": len(self.body), "bss_bytes": 0, "lists": {"imports": [], "exports": [], "places": []}}
        body = bytearray(self.body)
        for change, said in ((lambda b: b.__setitem__(slice(0x800, 0x804), b"Env "), "its more value 1 is not in order"),
                             (lambda b: struct.pack_into("<I", b, 0x100 + 188, 65), "its count of more values is not between 0 and 64"),
                             (lambda b: struct.pack_into("<I", b, 0x100 + 192, ORIGIN + 0x802), "do not lie in its pack on a word")):
            with self.subTest(said=said):
                changed = bytearray(body)
                change(changed)
                _tail, why = pack_build.more_in(fields, changed, ORIGIN + 0x100, 196, 7, ["k0", "k1"])
                self.assertIn(said, why)

    def test_an_array_not_the_recipe_s(self):
        with self.assertRaisesRegex(ValueError, "write it again with `card`"):
            self.linked(held(engine(ENV)), more_bytes=bytes(56))

    def test_the_array_s_address_moves_with_the_pack(self):
        with self.assertRaisesRegex(ValueError, "list of more values is no address of the pack's own"):
            self.linked(held(effect(ENV)), more_place=False)


class TheBase(unittest.TestCase):
    def test_the_header_and_the_tool_agree(self):
        with open(os.path.join(ROOT, "module", "build_r6e_card.h")) as f:
            header = f.read()
        self.assertIn("enum { OP1F_MORE_MOST = %d };" % pack_build.MORE_MOST, header)
        found = re.search(r"OP1F_ENGINE_MORE_BYTES = (\d+), OP1F_EFFECT_MORE_BYTES = (\d+), OP1F_DRUM_VOICES_MORE_BYTES = (\d+)", header)
        self.assertIsNotNone(found)
        self.assertEqual(tuple(int(n) for n in found.groups()),
                         (pack_build.ENGINE_MORE_BYTES, pack_build.EFFECT_MORE_BYTES, pack_build.DRUM_VOICES_MORE_BYTES))
        self.assertIn('op1f_more_1 OP1F_NAMED("%s")' % pack_build.MORE_MARK, header)
        self.assertIn("OP1F_PLACE_IN(Op1fEngineMore, more) == 284", header)
        self.assertIn("OP1F_PLACE_IN(Op1fEffectMore, more) == 188", header)
        self.assertIn("OP1F_PLACE_IN(Op1fEffectMore, wagons) == OP1F_EFFECT_HOSTED_AT", header)
        self.assertIn("OP1F_PLACE_IN(Op1fDrumVoicesMore, more) == 48", header)
        self.assertEqual(pack_build.MORE_AT, {8: 284, 7: 188, pack_build.DRUM_PAGE: 48})


if __name__ == "__main__":
    unittest.main()
