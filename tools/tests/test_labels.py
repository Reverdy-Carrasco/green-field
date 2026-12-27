"""tools/pack_build.py and base 82: a label in the unit's lists, as a recipe asks for it (a sequencer, an effect, an
engine, an LFO layer, a drum engine), as the card's source writes it behind each kind's latest form, as a linked table
is held to the recipe and read back; and the base's side: the header's places, the five units' rows known by their
number.

  python -I -m unittest discover -s tools/tests -p "test_labels.py"

Needs nothing but the tree. The base's drum unit is run on the PC by tools/tests/host/drum_rides_test.cpp.
"""

import os
import re
import struct
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import pack_build  # noqa: E402

LFO, DRUM = pack_build.LFO, pack_build.DRUM_PAGE
ENV = [{"name": "env amount", "low": 0, "high": 100, "start": 50}]


def sequencer(**changed):
    return dict({"kind": "sequencer", "name": "echo", "tick": "echo_tick"}, **changed)


def effect(**changed):
    return dict({"kind": "effect", "name": "veffeq", "rides": "delay", "process": "eq_process", "cycles": 2000, "wagons": False,
                 "params": [{"name": "k", "low": 0, "high": 10, "start": 1}]}, **changed)


def layer(**changed):
    return dict({"kind": "effect", "name": "veffveil", "layer": True}, **changed)


def engine(**changed):
    return dict({"kind": "engine", "name": "veffop-4", "render": "op_render", "cycles": 9000,
                 "params": [{"name": "k", "low": 0, "high": 100, "start": 5}]}, **changed)


def lfo(**changed):
    return dict({"kind": "lfo", "name": "veffwob", "shown": None}, **changed)


def drum(**changed):
    return dict({"kind": "drum engine", "name": "veffchop", "shown": None}, **changed)


def held(*asks):
    return pack_build.asks_of_card_6(list(asks), 10)


class EachKind(unittest.TestCase):
    def test_each_kind_s_table_with_a_label(self):
        for ask, size in ((effect(label="v-eq"), 212), (effect(label="v-eq", more=ENV, wagons=True), 212), (layer(label="v-veil"), 212),
                          (engine(label="v-op4"), 308), (engine(label="v-op4", more=ENV), 308), (lfo(label="v-wob"), 52),
                          (lfo(label="v-wob", wave="wob_wave", cycles=100), 52), (drum(label="v-chop"), 72),
                          (drum(label="v-chop", render="chop_render", cycles=9000, more=ENV), 72)):
            with self.subTest(ask=ask):
                got = held(ask)[0]
                self.assertEqual(got[4]["label"], ask["label"])
                self.assertEqual(pack_build.table_bytes_of(got), size)
                self.assertEqual(size, pack_build.LABELLED_BYTES[got[0]])
                words = pack_build.ask_table_words((got[0], got[1], got[2], got[3], dict(got[4], more_symbol="the_more", sounds_symbol="the_sounds")))
                self.assertEqual(words[-1], ask["label"].encode("ascii").ljust(16, b"\0"))
                length = pack_build.KIND_HEAD.size + sum(len(w) if isinstance(w, bytes) else 4 for w in words)
                self.assertEqual(length, size)
                self.assertTrue(pack_build.ask_words(*got).endswith(", label '%s'" % ask["label"]))

    def test_the_latest_form_s_fields_are_zero_where_not_asked(self):
        got = held(effect(label="v-eq"))[0]
        words = pack_build.ask_table_words(got)
        self.assertEqual(words[-2], bytes(196 - 180))      # no wagon's picture, no wagons, no more values: zeros to +196
        got = held(drum(label="v-chop"))[0]
        self.assertEqual(pack_build.ask_table_words(got), [bytes(56 - 28), b"v-chop".ljust(16, b"\0")])
        self.assertFalse(pack_build.has_drum_voices([got]))
        self.assertNotIn("sounds", pack_build.ask_words(*got))
        got = held(lfo(label="v-wob"))[0]
        self.assertEqual(pack_build.ask_table_words(got), [bytes(8), b"v-wob".ljust(16, b"\0")])     # a wave of 0: a plain layer
        self.assertFalse(pack_build.has_wave([got]))

    def test_no_label_is_the_table_as_before(self):
        for ask, size in ((effect(), 180), (engine(), 284), (lfo(), 28), (drum(), 28), (layer(), 180)):
            with self.subTest(ask=ask):
                got = held(ask)[0]
                self.assertNotIn("label", got[4])
                self.assertEqual(pack_build.table_bytes_of(got), size)
                self.assertNotIn("label '", pack_build.ask_words(*got))

    def test_a_sequencer_s_label(self):
        for level in (5, 10):
            with self.subTest(level=level):
                got = pack_build.asks_of_card([sequencer(label="v-echo")], level)[0]
                self.assertEqual(got[4], {"label": "v-echo"})
                self.assertEqual(pack_build.table_bytes_of(got), 64)
                source = pack_build.ask_table_source("op1f_card_echo", 0, got)
                self.assertIn("    .long 64\n", source)
                self.assertTrue(source.rstrip().endswith('.ascii "v-echo"\n    .fill 10, 1, 0\n.size op1f_card_echo_ask_0, .-op1f_card_echo_ask_0'.rstrip()), source)
                self.assertTrue(pack_build.ask_words(*got).endswith(", label 'v-echo'"))
        plain = pack_build.asks_of_card([sequencer()], 5)[0]
        self.assertEqual(len(plain), 4)                      # no label: the ask as before
        self.assertIn("    .long 48\n", pack_build.ask_table_source("op1f_card_echo", 0, plain))

    def test_the_card_s_source(self):
        recipe = {"name": "veffeq", "version": 1, "card": {"level": 10, "frame": "eq_frame", "asks": [effect(label="v-eq"), lfo(label="v-wob")]}}
        text = pack_build.render_card(recipe, "veffeq.json")
        self.assertIn("    .long 212\n" + pack_build.padded_text("veffeq", 16), text)
        self.assertIn('    .ascii "v-eq"\n    .fill 12, 1, 0\n', text)
        self.assertIn("    .long 52\n" + pack_build.padded_text("veffwob", 16), text)
        self.assertNotIn("op1f_label", text)                 # no mark: a base before 82 shows the name

    def test_every_rule(self):
        for asks, said in (([effect(label="V-eq")], "is not one the lists of effects can show"),
                           ([effect(label="v-equaliser-long")], "is not one the lists of effects can show"),
                           ([effect(label="")], "is not one the lists of effects can show"),
                           ([effect(label=7)], "is not one the lists of effects can show"),
                           ([sequencer(label="v echo")], "is not one the list of sequencers can show"),
                           ([effect(label="delay")], "one of the unit's own rows of the lists of effects"),
                           ([engine(label="fm")], "one of the unit's own rows of the engine list"),
                           ([lfo(label="tremolo")], "one of the unit's own rows of the lists of LFOs"),
                           ([drum(label="dbox")], "one of the unit's own rows of the drum's engine list"),
                           ([sequencer(label="endless")], "one of the unit's own rows of the list of sequencers"),
                           ([effect(), effect(name="v-eq", rides="grid")], None),
                           ([effect(name="v-eq", rides="grid"), effect(label="v-eq")], "is the name or label of ask 1 of the card"),
                           ([effect(label="v-eq"), effect(name="veffurator", label="v-eq")], "is the name or label of ask 1 of the card"),
                           ([effect(label="v-eq"), layer(label="v-eq")], "is the name or label of ask 1 of the card"),
                           ([engine(label="v-op4"), engine(name="veffop-5", label="v-op4")], "is the name or label of ask 1 of the card")):
            with self.subTest(asks=asks):
                if said is None:
                    held(*asks)
                    continue
                with self.assertRaisesRegex(ValueError, re.escape(said)):
                    held(*asks) if asks[0]["kind"] != "sequencer" else pack_build.asks_of_card(asks, 5)

    def test_what_a_label_may_be(self):
        held(effect(label="veffeq"))                          # its own name: taken, it changes nothing
        held(effect(label="v eq"))                            # a space, as an effect's name may have
        held(effect(label="v-wob"), lfo(label="v-wob"))       # the lists of effects and of LFOs are separate
        held(engine(label="v-eq"), effect(label="v-eq"))      # so are the engine list and the lists of effects
        with self.assertRaisesRegex(ValueError, "has 'label', which such an ask has not"):
            pack_build.asks_of_card([{"kind": "notes", "name": "ear", "note": "ear_note", "label": "v-ear"}], 5)


ORIGIN = 0x40000000


class Linked(unittest.TestCase):
    """A linked table held to its recipe (linked_ask_6, linked_asks) and read back as `check` reads it."""

    VALUES = {"op1f_card_t_ask_0": ORIGIN + 0x100, "op1f_card_t_ask_0_more": ORIGIN + 0x800, "op_render": ORIGIN + 0x10, "eq_process": ORIGIN + 0x20,
              "chop_render": ORIGIN + 0x30, "wob_wave": ORIGIN + 0x40, "echo_tick": ORIGIN + 0x50, "op1f_card_t_asks": ORIGIN + 0x80}

    def layout(self, ask, label_bytes=None):
        values = self.VALUES
        size = pack_build.table_bytes_of(ask)
        extra = dict(ask[4], more_symbol="op1f_card_t_ask_0_more") if len(ask) > 4 else {}
        if ask[0] <= 2:
            words = [values[ask[3][k]] if ask[3].get(k) else 0 for k in ("shown",) + pack_build.ASK_FUNCTIONS[ask[0]]]
            raw = pack_build.KIND_HEAD.pack(size, ask[1].encode("ascii"), ask[2], words[0]) + struct.pack("<%dI" % (len(words) - 1), *words[1:])
            raw += ask[4]["label"].encode("ascii").ljust(16, b"\0") if len(ask) > 4 else b""
        else:
            words = pack_build.ask_table_words((ask[0], ask[1], ask[2], ask[3], extra), lambda s: values[s])
            raw = pack_build.KIND_HEAD.pack(size, ask[1].encode("ascii"), ask[2], 0) + b"".join(
                w if isinstance(w, bytes) else struct.pack("<i" if w < 0 else "<I", w) for w in words)
        array = b"".join(pack_build.PARAM.pack(n.encode("ascii"), lo, hi, st) for n, lo, hi, st in extra.get("more", []))
        body = bytearray(0x1000)
        body[0x100:0x100 + len(raw)] = raw
        if label_bytes is not None:
            body[0x100 + pack_build.LABEL_AT[ask[0]]:0x100 + pack_build.LABEL_AT[ask[0]] + 16] = label_bytes
        body[0x800:0x800 + len(array)] = array
        body[0x80:0x8c] = pack_build.ASK.pack(ask[0], size, values["op1f_card_t_ask_0"])
        places = [(0x88, pack_build.KIND_WORD, None, values["op1f_card_t_ask_0"])]
        offsets = [("shown", 24)] + [(k, 28 + 4 * n) for n, k in enumerate(pack_build.ASK_FUNCTIONS[ask[0]])] if ask[0] <= 2 else pack_build.table_addresses(ask)
        for _key, offset in offsets:
            if offset + 4 <= len(raw):
                address = struct.unpack_from("<I", raw, offset)[0]
                if address:
                    places.append((0x100 + offset, pack_build.KIND_WORD, None, address))
        return bytes(body), places, size, len(raw)

    def linked(self, ask):
        body, places, _size, length = self.layout(ask)
        has = lambda name: name in self.VALUES                                       # noqa: E731
        if ask[0] <= 2:
            pack_build.linked_asks([ask], "op1f_card_t", has, self.VALUES, body, ORIGIN, ORIGIN + 0x80, places)
        else:
            pack_build.linked_ask_6(0, ask, "op1f_card_t", has, self.VALUES, body, ORIGIN, ORIGIN + 0x80, places, ORIGIN + 0x80)
        return length

    def read(self, ask, label_bytes=None):
        body, places, size, _length = self.layout(ask, label_bytes)
        imports = [(pack_build.MORE_MARK, True), (pack_build.WAVE_MARK, True), (pack_build.LAYER_MARK, True)]
        fields = {"load_address": ORIGIN, "body_bytes": len(body), "bss_bytes": 0, "lists": {"imports": imports, "exports": [], "places": places}}
        what = ORIGIN + 0x100
        item = {1: lambda: pack_build.ask_table_5(fields, body, 1, size, what),
                7: lambda: pack_build.effect_table(fields, body, size, what, [], True),
                8: lambda: pack_build.engine_table(fields, body, size, what, []),
                LFO: lambda: pack_build.lfo_table(fields, body, size, what, [], True),
                DRUM: lambda: pack_build.drum_page_table(fields, body, size, what, [])}[ask[0]]()
        return pack_build.read_label(fields, body, item)

    ASKS = (lambda: pack_build.asks_of_card([sequencer(label="v-echo")], 5)[0], lambda: held(effect(label="v-eq"))[0],
            lambda: held(effect(label="v-eq", more=ENV, wagons=True))[0], lambda: held(layer(label="v-veil"))[0],
            lambda: held(engine(label="v-op4", more=ENV))[0], lambda: held(lfo(label="v-wob", wave="wob_wave", cycles=100))[0],
            lambda: held(drum(label="v-chop"))[0], lambda: held(drum(label="v-chop", render="chop_render", cycles=9000))[0])

    def test_each_kind_as_linked(self):
        for make in self.ASKS:
            ask = make()
            with self.subTest(ask=ask[:2]):
                self.assertEqual(self.linked(ask), pack_build.LABELLED_BYTES[ask[0]])

    def test_each_kind_read_back(self):
        for make in self.ASKS:
            ask = make()
            with self.subTest(ask=ask[:2]):
                _kind, _size, _what, read, wrong = self.read(ask)
                self.assertIsNone(wrong)
                self.assertEqual(read[4]["label"], ask[4]["label"])
                self.assertEqual(pack_build.ask_words(*read), pack_build.ask_words(*ask) if ask[0] <= 2 else pack_build.ask_words(*read))
                self.assertTrue(pack_build.ask_words(*read).endswith(", label '%s'" % ask[4]["label"]))

    def test_a_label_not_in_order_read_back(self):
        for raw in (b"V-eq".ljust(16, b"\0"), b"v-eq\0x".ljust(16, b"\0"), b"a" * 16):
            with self.subTest(raw=raw):
                _kind, _size, _what, read, wrong = self.read(held(effect(label="v-eq"))[0], raw)
                self.assertIsNone(wrong)                     # the base leaves the label aside, not the effect
                self.assertNotIn("label", read[4])
                self.assertTrue(pack_build.ask_words(*read).endswith(", its label not in order"))
        _kind, _size, _what, read, _wrong = self.read(held(effect(label="v-eq"))[0], bytes(16))
        self.assertNotIn("label", read[4])                   # a first byte of 0: none
        self.assertNotIn("label_fault", read[4])

    def test_a_label_not_the_recipe_s(self):
        ask = held(effect(label="v-eq"))[0]
        body, places, _size, _length = self.layout(ask, b"v-eh".ljust(16, b"\0"))
        with self.assertRaisesRegex(ValueError, "write it again with `card`"):
            pack_build.linked_ask_6(0, ask, "op1f_card_t", lambda n: n in self.VALUES, self.VALUES, body, ORIGIN, ORIGIN + 0x80, places, ORIGIN + 0x80)


class TheBase(unittest.TestCase):
    def read(self, *parts):
        with open(os.path.join(ROOT, *parts), encoding="utf-8") as f:
            return f.read()

    def test_the_header_and_the_tool_agree(self):
        header = self.read("module", "build_r6e_card.h")
        found = re.search(r"enum \{ OP1F_SEQUENCER_LABEL_AT = (\d+), OP1F_EFFECT_LABEL_AT = (\d+), OP1F_ENGINE_LABEL_AT = (\d+), "
                          r"OP1F_LFO_LABEL_AT = (\d+), OP1F_DRUM_ENGINE_LABEL_AT = (\d+) \};", header)
        self.assertIsNotNone(found)
        self.assertEqual(tuple(int(n) for n in found.groups()), tuple(pack_build.LABEL_AT[k] for k in (1, 7, 8, LFO, DRUM)))
        found = re.search(r"OP1F_SEQUENCER_LABEL_BYTES = (\d+), OP1F_EFFECT_LABEL_BYTES = (\d+), OP1F_ENGINE_LABEL_BYTES = (\d+), "
                          r"OP1F_LFO_LABEL_BYTES = (\d+),\s+OP1F_DRUM_ENGINE_LABEL_BYTES = (\d+) \};", header)
        self.assertIsNotNone(found)
        self.assertEqual(tuple(int(n) for n in found.groups()), tuple(pack_build.LABELLED_BYTES[k] for k in (1, 7, 8, LFO, DRUM)))
        self.assertIn("enum { OP1F_LABEL_BYTES = %d };" % pack_build.LABEL_BYTES, header)
        units = self.read("module", "build_b82_label.h")
        for word, kind in (("SEQUENCER", 1), ("EFFECT", 7), ("ENGINE", 8), ("LFO", LFO), ("DRUM_ENGINE", DRUM)):
            self.assertRegex(units, r"OP1F_B82_AT_%s = %d\b" % (word, pack_build.LABEL_AT[kind]))

    def test_each_unit_knows_its_rows_by_their_number(self):
        for unit, row_is in (("build_r6d_effects.cpp", "op1f_effects_row_is"), ("build_r6d_engines.cpp", "op1f_engines_row_is"),
                             ("build_r11_lfos.cpp", "op1f_lfos_row_is"), ("build_r21_drum.cpp", "op1f_drum_row_is")):
            with self.subTest(unit=unit):
                text = self.read("module", unit)
                self.assertIn('#include "build_b82_label.h"', text)
                body = text[text.index('extern "C" int %s(const void* row) {' % row_is):]
                body = body[:body.index("\n}\n")]
                self.assertIn("row_number(row)", body)
                self.assertNotIn("KEY_TYPE", body)            # never by the row's text
                self.assertIn("labels[", text[text.index("static void add_row("):][:800])
        seq = self.read("module", "build_r6_seq.cpp")
        self.assertIn('#include "build_b82_label.h"', seq)
        self.assertIn("row_ours(row, -1)", seq)                # the catalog's write leaves the rows out by their number
        self.assertIn("has_row(list, -1)", seq)


if __name__ == "__main__":
    unittest.main()
