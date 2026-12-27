"""Base 89: tools/pack_build.py and the base's own members in an engine's sounds (op1f_effect, op1f_lfo, op1f_more): what
the base would refuse is refused here in its words, and a sound that names an effect, an engine or more values of the same
card is held to that ask. The base's own check of the same texts is in tools/tests/host/engines_input_test.cpp."""
import json
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import pack_build  # noqa: E402

VALUE = "one of its members does not hold what the unit's sounds hold there"
MORE = [{"name": "env", "low": 0, "high": 100, "start": 50}, {"name": "drift", "low": -10, "high": 10, "start": 0}]


def sound(**changed):
    held = {"type": "dsynth", "knobs": [16384] * 8, "fx_type": "delay", "fx_active": False}
    held.update(changed)
    return json.dumps(held)


def card(text, *others, more=MORE):
    engine = {"kind": "engine", "name": "bloom", "render": "r", "cycles": 9000, "more": more,
              "params": [{"name": "k", "low": 0, "high": 100, "start": 5}], "sounds": [{"name": "pad", "file": "pad.json", "text": text}]}
    return pack_build.asks_of_card_6([engine] + list(others), 10)


def effect(**changed):
    return dict({"kind": "effect", "name": "smear", "rides": "delay", "process": "p", "cycles": 2000, "wagons": False,
                 "more": [{"name": "size", "low": 0, "high": 20, "start": 10}], "params": [{"name": "k", "low": 0, "high": 10, "start": 1}]}, **changed)


LAYER = {"kind": "effect", "name": "veil", "layer": True}
ON = {"name": "smear", "on": 1}


class TheShape(unittest.TestCase):
    def test_what_the_base_takes(self):
        for members in ({"op1f_effect": ON}, {"op1f_effect": {"on": False, "name": "smear"}}, {"op1f_effect": {"name": "veil"}},
                        {"op1f_lfo": {"name": "wob"}},
                        {"op1f_more": {"engine": {"name": "bloom", "values": [50, -3], "lfo": 1}, "effect": {"name": "smear", "values": []}}}):
            with self.subTest(members=members):
                self.assertIsNone(pack_build.sound_fault(sound(**members), "bloom"))

    def test_what_the_base_refuses(self):
        for members in ({"op1f_effect": {"on": 1}}, {"op1f_effect": {"name": "", "on": 1}}, {"op1f_effect": {"name": "sixteen letters-"}},
                        {"op1f_effect": {"name": "smear", "on": 2}}, {"op1f_effect": {"name": "smear", "mix": 1}}, {"op1f_effect": {}},
                        {"op1f_effect": "smear"}, {"op1f_effect": [["name", "smear"]]}, {"op1f_lfo": {"name": "wob", "on": 1}}, {"op1f_more": {}},
                        {"op1f_more": {"drum": {"name": "a", "values": []}}}, {"op1f_more": {"engine": {"name": "bloom"}}},
                        {"op1f_more": {"engine": {"name": "bloom", "values": [1.5]}}}, {"op1f_more": {"engine": {"name": "bloom", "values": [0] * 65}}},
                        {"op1f_more": {"engine": {"name": "bloom", "values": [1], "lfo": 64}}},
                        {"op1f_more": {"engine": {"name": "bloom", "values": [1], "lfo": 0}, "effect": {"name": "a", "values": [1], "lfo": 0}}}):
            with self.subTest(members=members):
                self.assertEqual(pack_build.sound_fault(sound(**members), "bloom"), VALUE)
        self.assertEqual(pack_build.sound_fault(sound(op1f_more={"engine": {"name": "other", "values": []}}), "bloom"), "it names another engine")
        twice = sound(op1f_effect=ON)[:-1] + ', "op1f_effect": {"name": "smear"}}'
        self.assertEqual(pack_build.sound_fault(twice, "bloom"), "it holds a member twice")
        self.assertEqual(pack_build.sound_fault(sound(op1f_other=1), "bloom"), "it holds a member the unit's sounds do not hold")


class TheCard(unittest.TestCase):
    def refused(self, words, text, *others, **changed):
        with self.assertRaisesRegex(ValueError, words):
            card(text, *others, **changed)

    def test_an_effect_of_the_card(self):
        card(sound(op1f_effect=ON), effect())
        card(sound(op1f_effect={"name": "veil"}, fx_type="grid", fx_active=True), LAYER)
        self.refused("stands on punch, over the fx_type delay", sound(op1f_effect=ON), effect(rides="punch"))
        self.refused("without \"on\"", sound(op1f_effect={"name": "smear"}), effect())
        self.refused("a layer has no switch", sound(op1f_effect={"name": "veil", "on": 1}), LAYER)
        self.refused("which is an effect of the card", sound(op1f_lfo={"name": "smear"}), effect())

    def test_another_pack_s_effect_is_not_looked_up(self):
        card(sound(op1f_effect=ON, fx_type="punch"))
        card(sound(op1f_effect={"name": "veil"}, fx_active=True))

    def test_the_unit_s_own_effect_is_off_under_a_pack_s(self):
        self.refused("fx_active false", sound(op1f_effect=ON, fx_active=True), effect())
        self.refused("fx_active false", sound(op1f_effect=ON, fx_active=1))

    def test_more_values_held_to_their_table(self):
        def more(**parts):
            return sound(op1f_effect=ON, op1f_more=parts)
        card(more(engine={"name": "bloom", "values": [100, -10], "lfo": 1}, effect={"name": "smear", "values": [20]}), effect())
        card(more(engine={"name": "bloom", "values": [100]}))
        self.refused("'drift' of 'bloom' at 11", more(engine={"name": "bloom", "values": [0, 11]}))
        self.refused("past the 2 of 'bloom'", more(engine={"name": "bloom", "values": [0, 0, 0]}))
        self.refused("past the 2 of 'bloom'", more(engine={"name": "bloom", "values": [0], "lfo": 2}))
        self.refused("past the 0 of 'bloom'", more(engine={"name": "bloom", "values": [], "lfo": 0}), more=[])
        self.refused("'size' of 'smear' at 21", more(effect={"name": "smear", "values": [21]}), effect())
        self.refused("not the effect it names", more(effect={"name": "other", "values": [1]}), effect())

    def test_no_mark_is_asked_for(self):
        plain, rides = card(sound()), card(sound(op1f_effect=ON))
        self.assertEqual([ask[:4] for ask in plain], [ask[:4] for ask in rides])


if __name__ == "__main__":
    unittest.main()
