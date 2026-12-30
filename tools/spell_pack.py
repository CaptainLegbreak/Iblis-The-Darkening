#!/usr/bin/env python3
"""Diablo I's spells as Diablo II skills that cast (Iblis-Engine docs/DARKENING.md, step D7; called by engine_pack.py).

The Darkening's skills.txt rows (mod/excel/skills.txt, from tools/translate_spells.py and the design's trees) hold
Diablo's numbers: mana, damage per level, required level, the tree. skills.darkening.txt names, for most damage
spells, the Diablo II skill each is modelled on (d2Model). Here a spell with a model becomes castable:

- its skills.txt row is the model's row (start, do and progress functions, missiles, animation, range, targeting,
  flags) with the Darkening's own values over it and the damage columns only the Darkening's (Diablo's formulas);
  the casting animation follows Diablo's: fire spells the fire-casting figure (S1), lightning the lightning one
  (S2), the rest the plain cast (SC);
- the model's missiles, and every missile they spawn, are copied as d1s_<spell>_<missile>, each naming the spell
  (so its damage and levels are the spell's), with Diablo's art where Diablo draws that part (Firebolt's and
  Fireball's ball, the Fire Wall's flames, Holy Bolt, Inferno, Nova's sparks...: tools/missile_pack.py's ART),
  Diablo's speed where Diablo's differs (Firebolt and Fireball 16 + 2 a spell level, capped at 63 and 50; Holy Bolt
  16 + 2 a level, capped at 63; Charged Bolt 8, its sparks zigzagging as Diablo's do through the native missile.move
  behaviour in native/src/darkening_spells.cpp), and the Darkening's sounds (mod/excel/missiles.txt);
- its skilldesc row ships with it.

Healing, Heal Other, Teleport and Phasing run as the Darkening's native skill.cast behaviours (NATIVE below,
native/src/darkening_spells.cpp): their rows take a Diablo II row's targeting and casting figure, its effects cleared.

Held back (deferred.txt) until the native behaviours of D7 (the engine running Diablo's own Add/MI code by name):
spells without a model, and these whose model is not their behaviour: the Runes (traps that wait for a monster),
Guardian and Sentinel (Diablo's Guardian is not a summoned Hydra), Apocalypse (explosions on everything in sight,
not a Meteor), Blood Star (its art), and Mind Mace (no damage in the row; Darkening 2 designs it).

Checked with Iblis Engine's -testuse (each spell cast for real at a dummy, -modlog listing each hit).
"""
import csv
import io
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")

HOLD = {
    "Sentinel": "Diablo's Guardian, not a summoned Hydra (D7 native behaviour)",
    "Mind Mace": "no damage in the Darkening's row yet (a restored spell, still to balance)",
}

# per spell: the model's missile -> Diablo's art (tools/missile_pack.py ART key), by default for every spell
# using that model missile; SPELL_ART overrides for one spell
MODEL_ART = {
    "firebolt": "fireba", "fireball": "fireba", "fireexplode": "magblos", "fireexplosion2": "bigexp",
    "explodingarrowexp": "bigexp", "chargedbolt": "miniltng", "lightninghit": "lghning",
    "chainlightning": "lghning", "nova": "lghning", "firewall": "firewal2", "firewallmaker": None,
    "firemedium": "firewal2", "firesmall": "firewal2", "infernoflame1": "inferno", "infernoflame2": "inferno",
    "holybolt": "holy", "teethexplode": "holyexpl", "blessedhammer": "mindmace", "bonespirit": "sklball",
    "bonespiritexplode": "sklball9",
}
SPELL_ART = {
    ("Flash", "nova"): "bluexfr",
    ("Elemental", "fireball"): "firerun",
    ("Lightning Wall", "firewall"): "lghning", ("Lightning Wall", "firemedium"): "lghning",
    ("Lightning Wall", "firesmall"): "lghning",
    ("Blood Star", "bonespear"): "flare", ("Blood Star", "bonespearexplode"): "flareexp",
    ("Trap Arrow", "firebolt"): "arrows", ("Trap Fire Arrow", "firebolt"): "farrow",
}
# Diablo's speeds (v in its screen pixels a tick, as in tools/missile_pack.py): base, per spell level, cap
SPEED = {"firebolt": (16, 2, 63), "fireball": (16, 2, 50), "holybolt": (16, 2, 63), "chargedbolt": (8, 0, 8),
         "lightningbolt": (32, 0, 32), "bonespirit": (16, 0, 16), "bonespear": (16, 0, 16)}
# Hellfire's runes (missiles_*_rune, MI_Rune): cast as a native skill.cast behaviour that lays the rune (a still
# missile with Diablo's rglows1 art, sent to the clients) at the point; the first player or monster on its square sets
# off the model's missile there, on each side (native/src/darkening_spells.cpp). Spell -> the model missile it sets off
RUNES = {"Rune of Fire": "fireball", "Rune of Light": "lightningbolt", "Rune of Nova": "nova",
         "Rune of Immolation": "fireball", "Rune of Stone": "fireball", "Guardian": "firebolt",
         "Apocalypse": "meteorcenter"}
# Diablo's Guardian (AddGuardian, MI_Guardian, Sentfire) is laid the same way and fires Fire Bolt's missile at the
# nearest monster every 16 ticks: on Fire Bolt's row, with its own art (guard2, the standing guardian) and range,
# (spell level + character level / 2) x 16 ticks, at most 480, at least 30, which the native behaviour ends it at
# (Iblis-Engine 0322 gives a missile its owner's level); the row's range is the longest
# Apocalypse (AddApoca, MI_Apoca, MI_Boom): an unseen missile laid at the caster that bursts (Diablo's Newexp) on the
# monsters within 8 squares one a frame, each hit with its cast's damage (the native behaviour), and is gone
RUNE_MODEL = {"Guardian": "Fire Bolt"}
RUNE_ART = {"Guardian": "guard2", "Apocalypse": None}
RUNE_EDITS = {"Guardian": {"Range": str(30 * 16 * 25 // 20), "LevRange": "", "Light": "1"}}   # its own end comes first
RUNE_ROW = {"pCltDoFunc": "1", "pSrvDoFunc": "1", "pCltHitFunc": "", "pSrvHitFunc": "", "pSrvDmgFunc": "",
            "CltParam1": "", "*client param1 desc": "", "Vel": "0", "MaxVel": "0", "VelLev": "", "Accel": "",
            "Range": "30000", "LevRange": "", "Light": "8", "Flicker": "", "Red": "255", "Green": "255", "Blue": "255",
            "CollideType": "0", "CollideKill": "", "LastCollide": "", "ClientCol": "", "ClientSend": "1",
            "TravelSound": "", "HitSound": "", "ProgOverlay": "", "ReturnFire": "", "GetHit": "", "CanSlow": "",
            "Pierce": ""}
# per spell and model missile: columns changed from the model's row
def vel(v):
    # a Diablo square is two sub-tiles; Diablo II flies every missile at 75 % of its Vel (tools/missile_pack.py vel)
    return 16 * 20 * 2 * v / (25 * 32 * math.sqrt(2) * 0.75)


ROW_EDITS = {
    # Diablo's lightning (AddLightctrl, MI_Lightctrl): an unseen bolt that flies until a wall, 256 ticks at most,
    # leaving a segment on each square it crosses (native/src/darkening_spells.cpp); not Diablo II's drawn bolt
    ("Lightning", "lightningbolt"): {"pCltDoFunc": "1", "CltParam1": "", "*client param1 desc": "",
                                     "CltSubMissile1": "", "Range": str(256 * 25 // 20)},
    # Diablo's Bone Spirit (AddBoneSpirit, MI_Bonespirit): flies straight (not Diablo II's seeking, which circles its
    # target and differs between the sides) and hits nothing itself: the native behaviour turns it at the point cast
    # at and takes a third of the life of the first monster it reaches (native/src/darkening_spells.cpp)
    # Diablo's Blood Star (AddFlare, MI_Firebolt): a plain bolt that ends on its first hit (Diablo II's Bone Spear
    # pierces), 256 ticks, light 8; the 5 life it costs is the native behaviour's
    ("Blood Star", "bonespear"): {"pCltDoFunc": "1", "CollideKill": "1", "Pierce": "", "CltHitSubMissile1": "",
                                  "Range": str(256 * 25 // 20), "Light": "8"},
    # the Guardian's bolts go at monsters only (Sentfire, TARGET_MONSTERS): through players, the caster too, who would
    # otherwise stop a bolt fired past him
    ("Guardian", "firebolt"): {"CollideType": "2"},
    # the traps' arrows (kind "trap", cast by Iblis-Engine 0330's trap monster, native/src/darkening_native.cpp
    # FireTrap): Diablo's arrow, 32 a tick for 256 ticks (AddArrow), no light; the plain one ends where it hits, the
    # fire one bursts (MIS_FARROW's explosion, Diablo II's fire bolt's here)
    ("Trap Arrow", "firebolt"): {"Vel": str(round(vel(32))), "VelLev": "", "MaxVel": str(round(vel(32))),
                                 "Range": str(256 * 25 // 20), "Light": "0", "LoopAnim": "0", "ExplosionMissile": "",
                                 "TravelSound": "", "HitSound": ""},
    ("Trap Fire Arrow", "firebolt"): {"Vel": str(round(vel(32))), "VelLev": "", "MaxVel": str(round(vel(32))),
                                      "Range": str(256 * 25 // 20), "TravelSound": ""},
    ("Bone Spirit", "bonespirit"): {"pCltDoFunc": "1", "pSrvDoFunc": "1", "Param1": "", "Param2": "",
                                    "CollideType": "0", "CollideKill": "", "pSrvHitFunc": "",
                                    "Range": str(256 * 25 // 20)},
}


# per spell: missiles of its own beside the model's, as (name after the spell's tag, the model missile it copies,
# columns changed, Diablo's art)
EXTRA_MISSILES = {
    # a segment of Diablo's lightning (AddLightning: (spell level / 2 + 6) ticks, light 4), drawn where the bolt
    # passed; only the client makes them (the bolt does the hits)
    # Apocalypse's burst on each monster (MI_Boom, Diablo's Newexp): drawn only; the hit is the native behaviour's
    "Apocalypse": [("boom", "meteorcenter", {"pCltDoFunc": "1", "pSrvDoFunc": "1", "Vel": "0", "MaxVel": "0",
                   "Range": str(round(15 * 2 * 25 / 20)), "LevRange": "", "CollideType": "0", "CollideKill": "",
                   "ClientSend": "", "TravelSound": "", "HitSound": "", "Light": "4", "pSrvHitFunc": "",
                   "pCltHitFunc": "", "HitSubMissile1": "", "CltSubMissile1": "", "CltParam1": "",
                   "*client param1 desc": ""}, "newexp")],
    # Diablo's Flame Wave (AddWave, MI_Wave, AddFiremove, MI_Firemove): a line of flames across the cast direction,
    # the middle one and (spell level / 2 + 2) each side, all rolling forward at 16 a tick for 255 ticks or until a
    # wall, burning every monster on their square every tick (the native missile.move behaviour, every frame); laid
    # by the native skill.cast behaviour (native/src/darkening_spells.cpp)
    "Flame Wave": [("flame", "firewall", {"Vel": str(round(vel(16))), "MaxVel": str(round(vel(16))),
                    "Range": str(255 * 25 // 20), "LevRange": "", "Light": "8", "pSrvDoFunc": "1", "pCltDoFunc": "1",
                    # it stops at walls only; its burning is the native missile.move behaviour's, every frame
                    "CollideType": "6", "CollideKill": "1", "LastCollide": "", "Collision": "", "pSrvDmgFunc": ""},
                    "firewal2")],
    # Diablo's Inferno (AddFlamec, MI_Flamec, AddFlame, MI_Flame): three still flames on the three squares ahead of the
    # caster, the k-th (from 0) burning for 5 k + 20 ticks; laid by the native skill.cast behaviour
    "Inferno": [("flame%d" % k, "firewall", {"Vel": "0", "MaxVel": "0", "Range": str((5 * k + 20) * 25 // 20),
                 "LevRange": "", "Light": "8"}, "inferno") for k in range(3)],
    "Lightning": [("segment", "lightningbolt", {"pCltDoFunc": "1", "CltParam1": "", "*client param1 desc": "",
                   "Vel": "0", "MaxVel": "0", "Range": "7", "LevRange": "1", "CollideType": "0",
                   "LastCollide": "", "ClientCol": "", "TravelSound": "", "CltSubMissile1": "", "ReturnFire": "",
                   "GetHit": "", "CanSlow": ""}, "lghning")],
}
# spells that run as the Darkening's native skill.cast behaviours (native/src/darkening_spells.cpp), each on a Diablo
# II row that gives the targeting and the casting figure; the row's own effects are cleared
NATIVE = {"Healing": "Frozen Armor", "Heal Other": "Teleport", "Teleport": "Teleport", "Phasing": "Teleport",
          "Stone Curse": "Teleport", "Blood Boil": "Frozen Armor", "Rage": "Frozen Armor",
          # the Warrior's and the Sorcerer's own skills: cast on themselves, then on the item clicked (Iblis-Engine's
          # SkillTargetItem), in town too as Diablo's
          "Item Repair": "Frozen Armor", "Staff Recharge": "Frozen Armor",
          # the Rogue's own: cast at a chest or a door, as Telekinesis is (its TargetItem flag)
          "Trap Disarm": "Telekinesis",
          # the Monk's own (and a book's, Hellfire's level 1): a timed state on the caster
          "Search": "Frozen Armor", "Search Spell": "Frozen Armor",
          # Hellfire's staff spells on the caster: mana back (the Sorcerer's starting staff), all of it
          "Mana": "Frozen Armor", "the Magi": "Frozen Armor",
          # Town Portal: the scroll's portal, opened by the caster (Iblis-Engine 0327)
          "Town Portal": "Frozen Armor",
          # Warp: the caster moved to the nearest stairs (Teleport's move)
          "Warp": "Frozen Armor",
          # Diablo's jet and rolling wave of fire (not Diablo II's channelled Inferno or standing Fire Wall): cast at a
          # point as Fire Bolt is, laying their flames (EXTRA_MISSILES)
          "Inferno": "Fire Bolt", "Flame Wave": "Fire Bolt",
          # Hellfire's Berserk, cast at a monster as Stone Curse is (AddBerserk): it turns on whatever is near for good
          "Berserk": "Teleport",
          # Hellfire's Reflect, on the caster: charges against monsters' blows (AddReflection; Iblis-Engine 0379)
          "Reflect": "Frozen Armor",
          # Infravision (AddInfra, MI_Infra): a timed state on the caster (Iblis-Engine 0380 draws by it)
          "Infravision": "Frozen Armor"}
# skills added after characters were played, kept last in this order (below)
LATE = ["darkening:Mana", "darkening:the Magi", "darkening:Town Portal", "darkening:Warp", "darkening:Trap Arrow",
        "darkening:Trap Fire Arrow"]
# native spells Diablo lets the player cast in town (d1TownSpell)
NATIVE_IN_TOWN = {"Item Repair", "Staff Recharge"}
# the Darkening's own states (states.txt rows after 1.14d's 185): Blood Boil's strength and its fatigue, drawn with
# nothing over the figure (Diablo shows neither)
STATES = [("darkening_bloodboil", "185"), ("darkening_fatigue", "186"),
          # Search: while it lasts the items on the ground show on the automap (Iblis-Engine's states.txt showitems)
          ("darkening_search", "187", {"showitems": "1"}),
          # Infravision: while it lasts, dark monsters are drawn red at full light (Iblis-Engine 0380 looks for a state
          # of this name)
          ("infravision", "188")]
# spells whose model the design didn't name but whose Diablo II skill is their behaviour, with the columns that make it
# Diablo's: Mana Shield takes all damage from mana, one mana a point of life (Energy Shield's calc2 is 16ths), for
# 48 ticks a character level (AddManashield: 60 frames)
MODEL_EXTRA = {"Mana Shield": ("Energy Shield", {"calc1": "100", "calc2": "16", "auralencalc": "ulvl*60"}),
               # Telekinesis (AddTelekinesis): Diablo II's own, cast at an object (opened or used from afar), an item
               # (pulled to the player) or a monster (pushed back, as Hellfire's); no damage, as Diablo's has none
               "Telekinesis": ("Telekinesis", {}),
               # Golem (AddGolem, SpawnGolem): Diablo II's clay golem's summoning, one at a time, of Diablo's golem
               # (tools/engine_pack.py's darkening_golem_pet), its numbers from the spell (Iblis-Engine 0379)
               "Golem": ("Clay Golem", {"summon": "darkening_golem_pet", "petmax": "1", "sumskill1": "",
                                        "sumsk1calc": "", "sumskill2": "", "sumsk2calc": "", "sumskill3": "",
                                        "sumsk3calc": "", "passivestate": "", "passivestat1": "",
                                        "passivecalc1": ""}),
               "Bone Spirit": ("Bone Spirit", {}),
               # sets off no missile (it stones the monster on it): Fire Ball's casting and its rune row only
               "Rune of Stone": ("Fire Ball", {})}
# the design's own skills of the classes as Diablo II classes (docs/CLASS_TREES.md; only with TREES), one by one as they are
# built: the Diablo II skill each is made from, its columns changed, its description's columns
# what a trap point adds to the shot that spends it, in percent: Trap Disarm's ranks make it stronger
POINT_STRENGTH = "15 + skill('darkening:Trap Disarm'.lvl) * 5"
PIN_DAMAGE = "ln56 + min(1, stat('darkening_trappoints'.accr)) * (%s)" % POINT_STRENGTH
DEADEYE_DAMAGE = "ln56 + stat('darkening_trappoints'.accr) * (%s)" % POINT_STRENGTH
QUICKDRAW_SHOTS = "min(4 + lvl / 5, 8)"
FRENZY_DAMAGE = "((lvl < 5) ? 0 : ((lvl-4) * par4) )"
TRIP_ARROWS = "max(1, stat('darkening_trappoints'.accr))"
SENTINEL_BALLS = "par1 + lvl / par2"
SERPENTS = "par1 + lvl / par2"
GUARDS = "min(1 + lvl / 4, 5)"
VENOM = "10 + (lvl - 1) * (lvl + 9) * 10 / 19"   # points of poison over four seconds: 10 to 300
ROUT_TIME = "50 + (lvl - 1) * 75 / 19"   # two seconds to five
COURT = "min(2 + lvl / 7, 4)"   # how many guards the Mad King has at once
# what Oath of Service gives his dead, in percent, 0 without it: 15 at the first rank, 130 at the twentieth. It multiplies what they have
OATH = "min(1, skill('darkening:Oath of Service'.lvl)) * (15 + (skill('darkening:Oath of Service'.lvl) - 1) * 115 / 19)"
DESIGNED = {
    # Critical Strike's numbers, only while she has stood still for a second (Iblis-Engine 0293's passive_still_critical)
    "Steady Aim": ("Critical Strike", {"passivestate": "darkening_steadyaim", "passivestat1": "passive_still_critical"},
                   {"descline1": "7", "desctexta1": "StrSkill24", "desccalca1": "dm12"}),
    # her missiles' physical damage up by 17 % at the first rank, towards 60, on what is within five squares, less up to ten
    # (Iblis-Engine 0293's passive_close_damage)
    "Point Blank": ("Critical Strike", {"passivestate": "darkening_pointblank", "passivestat1": "passive_close_damage",
                                        "Param1": "10", "Param2": "60"},
                    {"descline1": "2", "desctexta1": "StrSkill4", "desctextb1": "StrSkill23", "desccalca1": "dm12"}),
    # Multiple Shot kept at the three arrows of Hellfire's Gnat Sting, its ranks making each hit harder (8 % a rank; calc5,
    # Iblis-Engine 0189) in place of more arrows; they set off her runes (native/src/darkening_spells.cpp)
    "Goat Volley": ("Multiple Shot", {"calc1": "3", "calc5": "ln56", "Param1": "", "Param2": "", "Param5": "0", "Param6": "8"},
                    {"descdam": "5", "ddam calc1": "ln56", "descatt": "1", "descline2": "2", "desctexta2": "StrSkill4",
                     "desctextb2": "StrSkill23", "desccalca2": "ln56", "dsc2line1": "73", "dsc2texta1": "WeapDamsk",
                     "dsc2calca1": "3", "dsc2calcb1": "4"}),
    # one arrow (Multiple Shot's making of it, for its calc5: 10 % a rank, and with a trap point held 20 % and 5 % a rank of
    # Trap Disarm more); where it lands it spends a point and holds what it hit for 2 seconds (the missile.hit behaviour,
    # native/src/darkening_spells.cpp, Iblis-Engine 0296)
    "Pinning Shot": ("Multiple Shot", {"calc1": "1", "calc3": "1", "calc5": PIN_DAMAGE, "Param1": "", "Param2": "",
                                       "Param5": "10", "Param6": "10", "SrcDam": "128"},
                     {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                      "desccalca2": "ln56", "descline3": "2", "desctexta3": "DarkeningPinPoint", "desctextb3": "StrSkill23",
                      "desccalca3": POINT_STRENGTH}),
    # one arrow of bone at the weapon's damage and 10 % more, 5 a rank; it passes over a tenth of what it hits' defense, 2 in a hundred more a
    # rank (Iblis-Engine 0636's DefenseIgnored), and breaks up in it (native/src/darkening_spells.cpp)
    "Bone Arrow": ("Multiple Shot", {"calc1": "1", "calc3": "1", "calc5": "ln56", "Param1": "", "Param2": "", "Param5": "10", "Param6": "5", "SrcDam": "128",
                                     "DefenseIgnored": "10", "LevDefenseIgnored": "2"},
                   {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23", "desccalca2": "ln56",
                    "descline3": "3", "desctexta3": "DarkeningIgnores", "desctextb3": "StrSkill23", "desccalca3": "10 + (lvl - 1) * 2"}),
    # one arrow at the weapon's damage, 5 % more a rank after the first, and she springs back four squares from the spot she shoots at (Iblis-Engine
    # 0637: server do 186 with no aurarangecalc; calc2 in sub-tiles), a puff of dust where she leaves the ground (srvmissilec); two seconds' rest
    "Fall Back": ("Multiple Shot", {"srvstfunc": "4", "srvdofunc": "186", "cltdofunc": "120", "calc1": "ln56", "calc2": "8", "calc3": "", "calc5": "", "Param1": "", "Param2": "", "Param3": "", "Param5": "0",
                                    "Param6": "5", "SrcDam": "128", "aurarangecalc": "", "srvmissilec": "d1s_fall_cloud", "localdelay": "50"},
                  {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23", "desccalca2": "ln56",
                   "descline3": "3", "desctexta3": "DarkeningFallBack", "desctextb3": "DarkeningFallSquares", "desccalca3": "4"}),
    # Strafe kept on one target (Iblis-Engine 0297's OneTarget; the next near one once it is dead): 4 shots, one more every 5
    # ranks, 8 at most, each at 3/4 of the weapon's damage and 5 % a rank; a quarter less mana for each trap point held (ManaCut),
    # which stays held
    "Quickdraw": ("Strafe", {"calc1": QUICKDRAW_SHOTS, "calc3": QUICKDRAW_SHOTS, "Param6": "60", "OneTarget": "1", "ManaCut": "25",
                             "ManaCutStat": "darkening_trappoints", "ManaCutMost": "75", "stsound": "", "dosound a": "", "dosound b": "", "dosound": ""},
                  {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                   "desccalca2": "ln12", "descline3": "7", "desctexta3": "DarkeningShots", "desccalca3": QUICKDRAW_SHOTS,
                   "descline4": "2", "desctexta4": "DarkeningManaPoint", "desctextb4": "StrSkill23",
                   "desccalca4": "0 - 25", "dsc2line1": "73", "dsc2texta1": "WeapDamsk", "dsc2calca1": "3", "dsc2calcb1": "4"}),
    # an arrow for each trap point held (one without), laid four sub-tiles apart (Iblis-Engine 0298's MissileSpread), each at 3/4
    # of the weapon's damage, 8 % a rank and its point's strength; the points go, and each arrow leaves a snare where it hits or comes
    # down (native/src/darkening_spells.cpp), which holds the first enemy on it for 2 seconds and 2 frames a rank
    "Tripwire Shot": ("Multiple Shot", {"calc1": TRIP_ARROWS, "calc3": TRIP_ARROWS, "MissileSpread": "4", "calc5": PIN_DAMAGE,
                                        "Param1": "", "Param2": "", "Param5": "0", "Param6": "8"},
                      {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                       "desccalca2": "ln56", "descline3": "2", "desctexta3": "DarkeningPinPoint", "desctextb3": "StrSkill23",
                       "desccalca3": POINT_STRENGTH, "descline4": "12", "desctexta4": "DarkeningHolds", "desccalca4": "48 + lvl * 2",
                       "dsc2line1": "73", "dsc2texta1": "WeapDamsk", "dsc2calca1": "3", "dsc2calcb1": "4"}),
    # one arrow that takes every trap point held, each point's strength added; with any it can't miss, is a critical and goes through
    # all it hits (Iblis-Engine 0299's SureStat). The points go with it (native/src/darkening_spells.cpp)
    "Deadeye": ("Multiple Shot", {"calc1": "1", "calc3": "1", "calc5": DEADEYE_DAMAGE, "SureStat": "darkening_trappoints",
                                  "Param1": "", "Param2": "", "Param5": "20", "Param6": "10", "SrcDam": "128"},
                {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                 "desccalca2": "ln56", "descline3": "2", "desctexta3": "DarkeningPointStrength", "desctextb3": "StrSkill23",
                 "desccalca3": POINT_STRENGTH}),
    # the design's Burning Oil (the row keeps its first name): a state on herself for 30 seconds and 3 a rank (native,
    # native/src/darkening_spells.cpp); while it lasts her shots are drawn as Diablo's fire arrows and burst where they land, for this fire
    # damage (about half of Diablo II's Exploding Arrow, as every arrow of every skill does it; Iblis-Engine 0600)
    "Oil Coating": ("Frozen Armor", {"EType": "fire", "HitShift": "8", "EMin": "3", "EMinLev1": "2", "EMinLev2": "3", "EMinLev3": "5",
                                     "EMinLev4": "8", "EMinLev5": "12", "EMax": "8", "EMaxLev1": "3", "EMaxLev2": "4", "EMaxLev3": "7",
                                     "EMaxLev4": "11", "EMaxLev5": "16", "stsound": "sorceress_cast_fire", "dosound": "sorceress_enchant",
                                     "castoverlay": "fire_cast_1", "anim": "S1", "seqtrans": "S1"},   # S1: Diablo's fire casting (tools/player_sprites.py)
                    {"descline1": "1", "descline2": "10", "descline3": "12", "desctexta3": "StrSkill20", "desccalca3": "675 + lvl * 75"}),
    # the design's Invisibility, Diablo's cut spell's name, sound and icon, on the Hidden's ways (the row keeps its first name, Unseen):
    # no monster finds her until she attacks or one comes within five squares, four from the 7th rank, three from the 13th, two from
    # the 19th (MAI_Sneak: 5 less the Hidden's _mint, 0 to 3; Iblis-Engine 0601)
    "Unseen": ("Frozen Armor", {"stsound": "darkening:invisibl", "dosound": "", "castoverlay": ""},
               {"str name": "Invisibility", "str short": "Invisibility", "descline1": "1", "descline2": "3",
                "desctexta2": "DarkeningSeenFrom", "desctextb2": "DarkeningSquares", "desccalca2": "max(2, 5 - (lvl - 1) / 6)"}),
    # one slow, heavy blow that stuns, at 60 % of his attack's speed with the Overlord's own grunt: Stun's hit and length on the blow that
    # Cleave strikes (Diablo II: Resurrected's, its start 68 and do 164: calc3 and cltcalc1 the swing's speed, calc5 of calc6 parts of the
    # circle its arc): the one he aims at, and while he rages (native/src/darkening_spells.cpp BloodBoil) all in
    # the half circle before him
    "Overlord's Blow": ("Stun", {"srvstfunc": "68", "srvdofunc": "164", "cltstfunc": "27", "calc1": "ln12", "calc3": "-40", "cltcalc1": "-40",
                                 "calc5": "3 + stat('darkening_raging'.accr) * 29", "calc6": "64",
                                 "aurafilter": "42883", "Param1": "100", "Param2": "15", "Param6": "", "Param7": "", "Param8": "",
                                 "ToHitCalc": "10 + lvl * 5", "stsoundclass": "", "stsound": "darkening:fata1", "HitShift": "8", "SrcDam": "128",
                                 "EType": "stun", "ELen": "30", "ELevLen1": "5", "ELevLen2": "5", "ELevLen3": "2"},
                        {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                         "desccalca2": "ln12", "descline3": "12", "desctexta3": "StrSkill20", "desccalca3": '"min(250,edln)"'}),
    # The Butcher's flurry: Diablo II's Zeal (two blows at the first rank, one more a rank up to five; 6 % harder a rank from the fifth),
    # without Sacrifice's share, with his grunt, each chop after the first from two fifths of his swing (Param2) and not its start; while he rages each blow that lands gives him 1 % of his life, 2 % from
    # the tenth rank and 3 % at the twentieth (Iblis-Engine 0605's hitheals)
    "Cleaver Frenzy": ("Zeal", {"calc2": FRENZY_DAMAGE, "Param2": "60", "Param8": "", "hitheals": "1",
                                "calc6": "stat('darkening_raging'.accr) * (1 + lvl / 10)",
                                "stsoundclass": "", "stsound": "darkening:fatca1", "HitShift": "8", "SrcDam": "128"},
                       {"descatt": "2", "descdam": "7", "ddam calc1": FRENZY_DAMAGE, "descline1": "1", "descline2": "7", "desctexta2": "StrSkill11",
                        "desccalca2": "min((par5 + lvl -1), par6)", "descline3": "2", "desctexta3": "StrSkill4", "desctextb3": "StrSkill23",
                        "desccalca3": FRENZY_DAMAGE, "descline4": "2", "desctexta4": "DarkeningRageHeal", "desctextb4": "StrSkill23",
                        "desccalca4": "1 + lvl / 10", "descline5": "2", "desctexta5": "StrSkill30", "desctextb5": "StrSkill23",
                        "desccalca5": "toht"}),
    # two cuts at one enemy: Zeal's, always two, the second from two fifths of her swing (Param2); each does 75 % of what a plain blow of hers does and 5
    # more a rank, all told, where a percent of Diablo II's own would only add to her strength's; and a glint where it lands (native/src/
    # darkening_warrior.cpp QuickCut, which its passive state's stat, the rank, calls)
    "Quick Cut": ("Zeal", {"calc1": "2", "calc2": "", "Param2": "60", "Param3": "", "Param4": "", "Param5": "", "Param6": "", "Param8": "", "ToHit": "", "LevToHit": "",
                           "ToHitCalc": "10 + lvl * 5", "passivestate": "darkening_quickcut", "passivestat1": "darkening_quickcut", "passivecalc1": "lvl", "stsoundclass": "", "stsound": "",
                           "HitShift": "8", "SrcDam": "128"},
                  {"descatt": "2", "descdam": "7", "ddam calc1": "lvl * 5 - 30", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill30", "desctextb2": "StrSkill23", "desccalca2": "toht",
                   "descline3": "3", "desctexta3": "DarkeningEachCut", "desctextb3": "DarkeningOfWeapon", "desccalca3": "70 + lvl * 5",
                   "descline4": "", "desctexta4": "", "desctextb4": "", "desccalca4": "", "descline5": "", "desctexta5": "", "desctextb5": "", "desccalca5": ""}),
    # one blow (Bash's, that throws no one back), and as a Winged Fiend she is off again: three squares back from whom she struck (Iblis-Engine 0644's SpringBack),
    # with a cloud of dust where she leaves the ground
    "Bat Dance": ("Bash", {"calc1": "ln12", "calc2": "", "Param1": "60", "Param2": "10", "Param3": "", "Param4": "", "Param7": "", "Param8": "", "ToHitCalc": "10 + lvl * 5", "ResultFlags": "", "HitClass": "",
                           "ItemEffect": "", "stsoundclass": "", "stsound": "", "HitShift": "8", "SrcDam": "128", "SpringBack": "6", "srvmissilec": "d1s_bat_dust"},
                  {"descatt": "1", "descline1": "1", "descline2": "3", "desctexta2": "DarkeningSpringBack", "desctextb2": "DarkeningFallSquares", "desccalca2": "3",
                   "descline3": "2", "desctexta3": "StrSkill30", "desctextb3": "StrSkill23", "desccalca3": "toht",
                   "descline4": "2", "desctexta4": "StrSkill4", "desctextb4": "StrSkill23", "desccalca4": "ln12", "descline5": "", "desctexta5": "", "desctextb5": "", "desccalca5": ""}),
    # one hard blow at each of several enemies: she dashes to the one she aims at and on to the next, once more for each trap point she held, which are spent as the
    # first falls (Iblis-Engine 0645's DashOn and DashCharges), with a gust of wind where she was and a glint on each wound (native/src/darkening_warrior.cpp
    # ThousandCuts, for which its passive state is)
    "Thousand Cuts": ("Bash", {"calc1": "ln12", "calc2": "", "Param1": "20", "Param2": "10", "Param3": "", "Param4": "", "Param7": "", "Param8": "", "ToHitCalc": "10 + lvl * 5", "ResultFlags": "", "HitClass": "",
                               "ItemEffect": "", "stsoundclass": "", "stsound": "", "HitShift": "8", "SrcDam": "128", "DashOn": "12", "DashCharges": "darkening_trappoints", "interrupt": "", "srvmissilec": "d1s_cuts_gust",
                               "passivestate": "darkening_cuts", "passivestat1": "darkening_cuts", "passivecalc1": "lvl"},
                      {"descatt": "1", "descline1": "1", "descline2": "3", "desctexta2": "DarkeningFadeReach", "desctextb2": "DarkeningSquares", "desccalca2": "6",
                       "descline3": "2", "desctexta3": "StrSkill30", "desctextb3": "StrSkill23", "desccalca3": "toht",
                       "descline4": "2", "desctexta4": "StrSkill4", "desctextb4": "StrSkill23", "desccalca4": "ln12",
                       "descline5": "18", "desctexta5": "DarkeningCutsPoint", "desctextb5": "", "desccalca5": ""}),
    # her melee blows give her some of what they take, as the Succubi's bolts might (native/src/darkening_warrior.cpp SuccubusKiss, which has these numbers too, with
    # Iblis-Engine 0643's WornLeech): the stat is the rank
    "Succubus' Kiss": ("Critical Strike", {"passivestate": "darkening_kiss", "passivestat1": "darkening_kiss", "passivecalc1": "lvl", "Param1": "", "Param2": ""},
                       {"descline1": "3", "desctexta1": "DarkeningKiss", "desctextb1": "DarkeningKissOf", "desccalca1": "4 + (lvl - 1) * 10 / 19",
                        "descline2": "", "desctexta2": "", "desctextb2": "", "desccalca2": "", "descline3": "", "desctexta3": "", "desctextb3": "", "desccalca3": ""}),
    # gone in a puff of smoke, as a Counselor fades, and back up to 6 squares off, 12 at the 20th rank, nowhere she can't see (native/src/darkening_warrior.cpp
    # FadeCast, which has these numbers too, with Iblis-Engine 0642's SkillSight)
    "Fade": ("Teleport", {"stsound": "darkening:invisibl", "dosound": "", "castoverlay": "", "InTown": "", "localdelay": "", "globaldelay": "", "delay": "", "warp": "1", "ItemEffect": "",
                          "anim": "S4", "seqtrans": "S4"},
             {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningFadeReach", "desctextb2": "DarkeningSquares", "desccalca2": "6 + (lvl - 1) * 6 / 19",
              "descline3": "", "desctexta3": "", "desctextb3": "", "desccalca3": ""}),
    # a melee blow from behind, or her first within three seconds of being unseen, is half again as hard and 10 % more a rank; a kill with one earns a trap
    # point (native/src/darkening_warrior.cpp Backstab, with Iblis-Engine 0640): the stat is the rank
    "Backstab": ("Critical Strike", {"passivestate": "darkening_backstab", "passivestat1": "darkening_backstab", "passivecalc1": "lvl", "Param1": "40", "Param2": "10"},
                 {"descline1": "18", "desctexta1": "DarkeningBackstabPoint", "desctextb1": "", "desccalca1": "", "descline2": "18", "desctexta2": "DarkeningBackstabUnseen", "desctextb2": "", "desccalca2": "",
                  "descline3": "2", "desctexta3": "StrSkill4", "desctextb3": "StrSkill23", "desccalca3": "par1 + lvl * par2"}),
    # venom on her blade for half a minute: Venom's way of casting, but her melee blows alone carry it, each 10 points over four seconds and at the 20th rank
    # 300 (native/src/darkening_warrior.cpp VenomEdge, with Iblis-Engine 0639's WornPoison; the state's stat is the rank)
    "Venom Edge": ("Venom", dict({k: "" for k in ("EType", "EMin", "EMax", "ELen", "HitShift", "aurastat2", "aurastatcalc2", "aurastat3", "aurastatcalc3", "Param1", "Param2", "ItemEffect")},
                                 **{k: "" for m in ("EMinLev", "EMaxLev") for k in (m + n for n in "12345")},
                                 **{"itypea1": "mele", "aurastate": "darkening_venomedge", "auralencalc": "750", "aurastat1": "darkening_venomedge", "aurastatcalc1": "lvl", "anim": "S3", "seqtrans": "S3"}),
                   {"descline1": "1", "descline2": "12", "desctexta2": "StrSkill20", "desccalca2": "750", "descline3": "3", "desctexta3": "DarkeningVenom", "desctextb3": "DarkeningVenomTime",
                    "desccalca3": VENOM}),
    # a blow on the armour (Bash's half more damage and 5 % a rank, with Stun's way of striking): what it lands on loses defence as Battle
    # Cry takes it, half and 2 % a rank for 12 seconds and 2.4 a rank, with Diablo's own sound of armour breaking. No curse: one laid on it leaves it
    "Sunder": ("Stun", {"calc1": "ln12", "auratargetstate": "darkening_sundered", "auralencalc": "ln56", "aurastat1": "skill_armor_percent",
                        "aurastatcalc1": "ln34", "Param1": "50", "Param2": "5", "Param3": "-50", "Param4": "-2", "Param5": "300", "Param6": "60",
                        "Param7": "", "Param8": "", "ToHitCalc": "15 + lvl * 5", "HitClass": "", "ItemEffect": "", "stsoundclass": "", "HitShift": "8", "SrcDam": "128"},
               {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23", "desccalca2": "ln12",
                "descline3": "3", "desctexta3": "StrSkill21", "desctextb3": "StrSkill23", "desccalca3": "ln34",
                "descline4": "12", "desctexta4": "StrSkill20", "desccalca4": "ln56"}),
    # one blow (Bash's, that doesn't throw back); twice as hard on whom it finds below a quarter of its life (native/src/darkening_warrior.cpp Headsman, which its
    # passive state's stat calls: only while he strikes with this)
    "Headsman's Blow": ("Bash", {"calc1": "ln12", "calc2": "", "Param1": "60", "Param2": "12", "Param3": "", "Param4": "", "Param7": "", "Param8": "", "ToHitCalc": "20 + lvl * 8", "ResultFlags": "", "HitClass": "",
                                 "passivestate": "darkening_headsman", "passivestat1": "darkening_headsman", "passivecalc1": "lvl", "ItemEffect": "", "stsoundclass": "", "HitShift": "8", "SrcDam": "128"},
                        {"descatt": "1", "descline1": "1", "descline2": "18", "desctexta2": "DarkeningHeadsmanGreat", "desctextb2": "", "desccalca2": "", "descline3": "18", "desctexta3": "DarkeningHeadsmanLow", "desctextb3": "", "desccalca3": "",
                         "descline4": "2", "desctexta4": "StrSkill30", "desctextb4": "StrSkill23", "desccalca4": "toht",
                         "descline5": "2", "desctexta5": "StrSkill4", "desctextb5": "StrSkill23", "desccalca5": "ln12"}),
    # the first blow after changing weapons, twice as hard at the first rank and 5 % more a rank (native/src/darkening_warrior.cpp, Iblis-Engine
    # 0606's IBLIS_WORN_SWITCH): the stat holds the percent added
    "Arsenal": ("Critical Strike", {"passivestate": "darkening_arsenal", "passivestat1": "darkening_arsenal", "passivecalc1": "ln12",
                                    "Param1": "100", "Param2": "5"},
                {"descline1": "18", "desctexta1": "DarkeningArsenalAgain", "descline2": "2", "desctexta2": "DarkeningArsenalBlow", "desctextb2": "StrSkill23", "desccalca2": "ln12"}),
    # each kill in his Rage puts its end off: the stat holds the frames
    "Butcher's Reckoning": ("Critical Strike", {"passivestate": "darkening_reckoning", "passivestat1": "darkening_reckoning", "passivecalc1": "ln12",
                                                "Param1": "25", "Param2": "3"},
                            {"descline1": "12", "desctexta1": "DarkeningKillsLengthen", "desccalca1": "ln12"}),
    # who sees one of theirs die may run from him, as the Fallen do (native/src/darkening_warrior.cpp Rout; the fear is Rout's Fear, below)
    "Rout": ("Critical Strike", {"passivestate": "darkening_rout", "passivestat1": "darkening_rout", "passivecalc1": "lvl", "Param1": "18", "Param2": "2"},
             {"descline1": "18", "desctexta1": "DarkeningRoutReach", "desctextb1": "", "desccalca1": "", "descline2": "12", "desctexta2": "StrSkill20", "desccalca2": ROUT_TIME,
              "descline3": "3", "desctexta3": "DarkeningRoutChance", "desctextb3": "StrSkill23", "desccalca3": "par1 + lvl * par2"}),
    # Hellfire's Barbarian's hide: Diablo II's Iron Skin, and as much against the elements
    "Iron Skin": ("Iron Skin", dict({"Param1": "30", "Param2": "10"}, **{k: v for i, r in enumerate(("fireresist", "lightresist", "coldresist", "poisonresist")) for k, v in (("passivestat%d" % (i + 2), r), ("passivecalc%d" % (i + 2), "4 + lvl"))}),
                  {"descline1": "2", "desctexta1": "DarkeningAllResist", "desctextb1": "StrSkill23", "desccalca1": "4 + lvl", "descline2": "2", "desctexta2": "StrSkill31", "desctextb2": "StrSkill23", "desccalca2": "ln12"}),
    # while Shield Wall is up each block takes 5 percent more off the damage he takes, as Fade takes some, to at most the stat's percent
    # (native/src/darkening_warrior.cpp)
    "Bastion": ("Critical Strike", {"passivestate": "darkening_bastion", "passivestat1": "darkening_bastion", "passivecalc1": "ln12",
                                    "Param1": "15", "Param2": "1"},
                {"descline1": "18", "desctexta1": "DarkeningBastionBlock", "descline2": "3", "desctexta2": "DarkeningBastionMost", "desctextb2": "StrSkill23", "desccalca2": "ln12"}),
    # the spell Diablo has a name and an icon for and no code: a tenth of his life for mana (native/src/darkening_spells.cpp BloodRitualCast)
    "Blood Ritual": ("Frozen Armor", {"stsound": "darkening:cast2", "dosound": "", "castoverlay": "", "InTown": ""},
                     {"descline3": "2", "desctexta3": "DarkeningRitualGives", "desctextb3": "StrSkill23", "desccalca3": "50 + lvl * 10",
                      "descline2": "18", "desctexta2": "DarkeningRitualCost", "str mana": ""}),
    # a flash off his shield: Dim Vision's blindness, its time and its rules, on the enemies in the quarter circle before him that he
    # sees (native/src/darkening_spells.cpp ShieldGlareCast, Iblis-Engine 0608's SkillBlindFront); Diablo's own Flash's sound
    "Shield Glare": ("Frozen Armor", {"stsound": "darkening:flash", "dosound": "", "castoverlay": "", "InTown": "", "itypea1": "shld"},
                     {"descline1": "1", "descline2": "19", "desctexta2": "StrSkill18", "desccalca2": "10 + lvl / 2",
                      "descline3": "31", "desctexta3": "StrSkill20", "desccalca3": "175 + (lvl - 1) * 50"}),
    # the Gargoyles' stone (monster.cpp M_StartHeal, M_DoHeal, CheckMonsterHit): he can't move and heals at their rate, 1/128 of his life a
    # Diablo tick to 1/64 at the 17th rank, until he is whole; a blow does nothing but wake him, from the 4th rank on only after some.
    # It takes a share of the weakness after Rage away (native/src/darkening_spells.cpp StoneSkinCast, darkening_warrior.cpp Stone)
    "Stone Skin": ("Frozen Armor", {"stsound": "darkening:scurse", "dosound": "", "castoverlay": "", "InTown": "", "delay": "375"},
                   {"descline1": "1", "descline2": "12", "desctexta2": "DarkeningCastDelay", "desccalca2": "375",
                    "descline3": "3", "desctexta3": "DarkeningStoneCrash", "desctextb3": "StrSkill23", "desccalca3": "min(75, 25 + lvl * 5 / 2)",
                    "descline4": "3", "desctexta4": "DarkeningStoneTakes", "desctextb4": "DarkeningStoneBlows", "desccalca4": "1 + lvl / 4",
                    "descline5": "3", "desctexta5": "DarkeningStoneHeals", "desctextb5": "StrSkill23", "desccalca5": "2000 / max(64, 132 - lvl * 4)"}),
    # the spell Diablo finished and never gave a book (missiles.cpp AddEtherealize, MI_Etherealize): for its length no blow and no arrow
    # touches him and spells do, with its own sound and its ring over his head. Its length is Diablo's for a character of level 12, whose
    # skill it is, with Diablo's eighth more a rank, added and not compounded (native/src/darkening_spells.cpp EtherealizeCast)
    "Etherealize": ("Frozen Armor", {"stsound": "darkening:ethereal", "dosound": "", "castoverlay": "", "InTown": "", "delay": "750"},
                    {"descline1": "1", "descline2": "12", "desctexta2": "DarkeningCastDelay", "desccalca2": "750",
                     "descline3": "12", "desctexta3": "StrSkill20", "desccalca3": "120 + lvl * 15"}),
    # Taunt on every enemy round him (Iblis-Engine 0612's SkillTauntAround), under Battle Cry's ring, with one of the Warrior's own lines,
    # "Time to die": what Taunt takes from a monster's blows, half of its growth with the ranks,
    # and for a time, where Taunt lasts for good
    "Challenge": ("Taunt", {"aurafilter": "34179", "auratargetstate": "taunt", "aurastat1": "item_tohit_percent", "aurastatcalc1": "ln12",
                            "aurastat2": "damagepercent", "aurastatcalc2": "ln34", "stsoundclass": "", "stsound": "darkening:warior60",
                            "cltdofunc": "25", "cltmissilea": "battlecry", "Param1": "-5", "Param2": "-1", "Param3": "-5", "Param4": "-1",
                            "auralencalc": "ln56", "Param5": "250", "Param6": "25", "InTown": ""},
                  {"descline1": "1", "descline5": "12", "desctexta5": "StrSkill20", "desccalca5": "ln56",
                   "descline2": "3", "desctexta2": "StrSkill57", "desctextb2": "StrSkill23", "desccalca2": "ln12",
                   "descline3": "3", "desctexta3": "StrSkill38", "desctextb3": "StrSkill23", "desccalca3": "ln34",
                   "descline4": "19", "desctexta4": "StrSkill18", "desccalca4": "12 + lvl / 2"}),
    # his shield thrown: it goes from enemy to enemy as Chain Lightning does (its next target, its 20 sub-tiles), strikes each as Smite does
    # and with Smite's growth, and comes back; he can't throw it again before (native/src/darkening_spells.cpp RicochetCast, Iblis-Engine 0613)
    "Ricochet Shield": ("Frozen Armor", {"stsound": "darkening:flipshld", "dosound": "", "castoverlay": "", "InTown": "", "itypea1": "shld",
                                         "anim": "S3", "seqtrans": "S3", "monanim": "xx"},
                        {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningStrikes", "desctextb2": "DarkeningEnemies", "desccalca2": "3 + lvl / 4",
                         "descline3": "2", "desctexta3": "StrSkill4", "desctextb3": "StrSkill23", "desccalca3": "lvl * 15"}),
    # Holy Shield's share of blocked blows (14 % more at the first rank, towards 40) and its faster block, for a short time, with a shield
    # only; no defence and no smite. Diablo II's sign of its Armor Shrine stands over him meanwhile
    "Shield Wall": ("Holy Shield", {"aurastate": "darkening_shieldwall", "auralencalc": "ln12", "aurastatcalc1": "dm56",
                                    "aurastat2": "item_fasterblockrate", "aurastatcalc2": "50", "calc1": "", "Param1": "250", "Param2": "25",
                                    "Param3": "", "Param4": "", "Param8": "", "InTown": ""},
                    {"descline1": "1", "descline2": "2", "desctexta2": "StrSkill110", "desctextb2": "StrSkill23", "desccalca2": "dm56",
                     "descline3": "12", "desctexta3": "StrSkill20", "desccalca3": "ln12"}),
    # the Barbarian's masteries in one: their attack and damage with every melee weapon, the critical blow with swords; axes open
    # wounds and blunt weapons stun for a second instead (Iblis-Engine 0605: a weapon for each stat, event functions 60 and 61)
    "Weapon Master": ("Sword Mastery", {"passivestate": "darkening_weaponmaster", "passiveitype": "mele", "PassiveItype3": "swor",
                                        "passivestat4": "passive_axe_wounds", "passivecalc4": "dm78", "PassiveItype4": "axe",
                                        "passivestat5": "passive_blunt_stun", "passivecalc5": "dm56", "PassiveItype5": "blun",
                                        "Param7": "0", "Param8": "60"},
                      {"descline1": "2", "desctexta1": "DarkeningBluntStun", "desctextb1": "StrSkill23", "desccalca1": "dm56",
                       "descline2": "2", "desctexta2": "DarkeningAxeWounds", "desctextb2": "StrSkill23", "desccalca2": "dm78",
                       "descline3": "2", "desctexta3": "DarkeningSwordCrit", "desctextb3": "StrSkill23", "desccalca3": "dm56",
                       "descline4": "2", "desctexta4": "StrSkill22", "desctextb4": "StrSkill23", "desccalca4": "ln12",
                       "descline5": "2", "desctexta5": "StrSkill4", "desctextb5": "StrSkill23", "desccalca5": "ln34"}),
    # Diablo II's Charge, as Diablo's Horned Demons do (MAI_Rhino, MissToMonst): he runs at his target in a line, strikes it and throws it
    # back, which Charge does with its first enemy too. Its damage and its hit are Charge's, without Vigor's and Might's share
    "Horned Charge": ("Charge", {"calc1": "ln34", "Param8": "", "ThroughStat": "item_d1chargethrough", "stsound": "darkening:rhinos1", "HitShift": "8", "SrcDam": "128"},
                      {"descatt": "1", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                       "desccalca2": "ln34"}),
    # the Gloom bats' rush at one far off (devilution's MAI_Bat, MIS_RHINO, which throws nobody back) and a palm at its end: Charge, its blow his bare
    # hands' with his gloves' damage whatever he holds (Iblis-Engine 0621). It has the square and the row of Flurry, which became Storm Palm
    "Flurry": ("Charge", {"calc1": "ln34", "Param3": "50", "Param4": "15", "Param8": "", "PalmHit": "1", "itypea1": "", "ToHit": "20", "LevToHit": "10", "stsound": "darkening:bata1",
                          "HitShift": "8", "SrcDam": "128"},
               {"str name": "Gloom Rush", "str short": "Gloom Rush", "descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23", "desccalca2": "ln34",
                "descline3": "2", "desctexta3": "DarkeningPalmHits", "desctextb3": "StrSkill23", "desccalca3": "10+lvl*10", "descline4": "18", "desctexta4": "DarkeningPalmDamage"}),
}
# two thirds of the Sorcerer's Nova at the same rank (1 to 20, and 6, 7, 8 and 8, 9, 10 a rank), in quarters of a point
CRYPTIC = {"HitShift": "6", "EType": "ltng", "EMin": "3", "EMinLev1": "16", "EMinLev2": "19", "EMinLev3": "21", "EMinLev4": "21", "EMinLev5": "21",
           "EMax": "53", "EMaxLev1": "21", "EMaxLev2": "24", "EMaxLev3": "27", "EMaxLev4": "27", "EMaxLev5": "27"}
DESIGNED.update({
    # Hellfire's spell on the item he picks, and with each rank on one more he carries (native/src/darkening_spells.cpp IdentifyCast)
    "Identify": ("Frozen Armor", {"stsound": "darkening:cast2", "dosound": "", "castoverlay": ""},
                 {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningIdentifies", "desctextb2": "DarkeningAtMost", "desccalca2": "lvl"}),
    # while he holds a staff his fire, lightning and magic hit 10 % harder and 4 more a rank, as Fire Mastery has it, and his spells take less
    # mana (native/src/darkening_spells.cpp StaffLore, which has these numbers too; the stat is the rank)
    "Staff Lore": ("Fire Mastery", {"passivestate": "darkening_stafflore", "passivestat1": "darkening_stafflore", "passivecalc1": "lvl", "EType": "", "Param1": "10", "Param2": "4", "Param3": "5", "Param4": "40"},
                   {"descline1": "2", "desctexta1": "DarkeningLoreDamage", "desctextb1": "StrSkill23", "desccalca1": "ln12",
                    "descline2": "3", "desctexta2": "DarkeningLoreMana", "desctextb2": "StrSkill23", "desccalca2": "dm34"}),
    # hurt, his staff's spell may cast itself, for one charge (native/src/darkening_spells.cpp Enchantment, which has these numbers too; the stat is the rank)
    "Enchantment": ("Fire Mastery", {"passivestate": "darkening_enchantment", "passivestat1": "darkening_enchantment", "passivecalc1": "lvl", "EType": "", "Param1": "10", "Param2": "2"},
                    {"descline1": "3", "desctexta1": "DarkeningEnchantChance", "desctextb1": "StrSkill23", "desccalca1": "ln12",
                     "descline2": "3", "desctexta2": "DarkeningEnchantLevel", "desctextb2": "DarkeningOrBetter", "desccalca2": "lvl",
                     "descline3": "18", "desctexta3": "DarkeningEnchantRest"}),
    # Hellfire's Jester, on his staff's charges (JesterCast, which has these numbers too)
    "Jester's Gambit": ("Frozen Armor", {"stsound": "darkening:cast8", "dosound": "", "castoverlay": "", "InTown": "", "Param1": "3"},
                        {"descline1": "1", "descline3": "3", "desctexta3": "DarkeningJesterCost", "desctextb3": "DarkeningCharges", "desccalca3": "par1",
                         "descline2": "3", "desctexta2": "DarkeningJesterRanks", "desctextb2": "DarkeningAboveHis", "desccalca2": "2+lvl/2"}),
    # he is arcane power for a time (native/src/darkening_spells.cpp ArcaneForm, which has these numbers too): the damage is a bolt's
    "Arcane Form": ("Frozen Armor", {"stsound": "darkening:cast12", "dosound": "", "castoverlay": "", "InTown": "", "localdelay": "1500", "enhanceable": "1",
                                     "HitShift": "8", "EType": "mag", "EMin": "20", "EMinLev1": "5", "EMinLev2": "6", "EMinLev3": "8", "EMinLev4": "9", "EMinLev5": "10",
                                     "EMax": "32", "EMaxLev1": "6", "EMaxLev2": "8", "EMaxLev3": "10", "EMaxLev4": "11", "EMaxLev5": "12"},
                    {"descline1": "1", "descline2": "10", "descline3": "3", "desctexta3": "DarkeningArcaneBolts", "desctextb3": "DarkeningArcaneEach", "desccalca3": "1+lvl/5",
                     "descline4": "3", "desctexta4": "DarkeningArcaneTakes", "desctextb4": "StrSkill23", "desccalca4": "19+lvl",
                     "descline5": "2", "desctexta5": "DarkeningLoreDamage", "desctextb5": "StrSkill23", "desccalca5": "18+lvl*2",
                     "descline6": "12", "desctexta6": "StrSkill20", "desccalca6": "(30+lvl)*25/2"}),
    # Hellfire's Monk, further (native/src/darkening_monk.cpp OpenHand, which has these numbers too; the stat is the rank)
    "Open Hand": ("Fire Mastery", {"passivestate": "darkening_openhand", "passivestat1": "darkening_openhand", "passivecalc1": "lvl", "EType": "", "Param1": "20", "Param2": "6", "Param3": "10", "Param4": "40"},
                  {"descline1": "2", "desctexta1": "StrSkill4", "desctextb1": "StrSkill23", "desccalca1": "ln12",
                   "descline2": "2", "desctexta2": "DarkeningStrikesFaster", "desctextb2": "StrSkill23", "desccalca2": "dm34",
                   "descline3": "2", "desctexta3": "DarkeningBareDefence", "desctextb3": "DarkeningBareArmour", "desccalca3": "lvl*ulvl/2"}),
    # his open hand across all that is before him (darkening_monk.cpp SweepingPalm, which has these numbers too)
    "Sweeping Palm": ("Frozen Armor", {"stsound": "darkening:swing", "dosound": "", "castoverlay": "", "InTown": "", "anim": "A1", "seqtrans": "A1", "monanim": "xx", "leftskill": "1", "UseAttackRate": "1", "Param3": "20", "Param4": "50"},
                      {"descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23", "desccalca2": "(lvl-1)*12",
                       "descline3": "2", "desctexta3": "DarkeningPalmHits", "desctextb3": "StrSkill23", "desccalca3": "5+lvl*5",
                       "descline4": "3", "desctexta4": "DarkeningPalmSlows", "desctextb4": "StrSkill23", "desccalca4": "dm34", "descline5": "18", "desctexta5": "DarkeningPalmDamage"}),
    # the Storm Demons' two blows (darkening_monk.cpp StormPalm, which has these numbers too); the second's lightning is the row's
    "Storm Palm": ("Stun", {"itypea1": "", "stsoundclass": "", "stsound": "darkening:swing", "stsounddelay": "", "calc1": "", "ToHitCalc": "", "SrcDam": "", "HitClass": "", "ItemEffect": "", "ELenSymPerCalc": "",
                            "Param1": "", "Param2": "", "Param6": "", "Param7": "", "Param8": "", "HitShift": "8", "EType": "ltng", "ELen": "", "ELevLen1": "", "ELevLen2": "", "ELevLen3": "",
                            "EMin": "1", "EMinLev1": "", "EMinLev2": "", "EMinLev3": "", "EMinLev4": "", "EMinLev5": "",
                            "EMax": "18", "EMaxLev1": "7", "EMaxLev2": "10", "EMaxLev3": "14", "EMaxLev4": "17", "EMaxLev5": "20"},
                   {"descline1": "1", "descline2": "10", "descline3": "2", "desctexta3": "DarkeningStormSecond", "desctextb3": "StrSkill23", "desccalca3": "85+lvl*15",
                    "descline4": "2", "desctexta4": "DarkeningStormFirst", "desctextb4": "StrSkill23", "desccalca4": "(lvl-1)*10",
                    "descline5": "2", "desctexta5": "DarkeningPalmHits", "desctextb5": "StrSkill23", "desccalca5": "15+lvl*5", "descline6": "18", "desctexta6": "DarkeningPalmDamage"}),
    # the Acid Beasts' acid (darkening_monk.cpp AcidTouch, which has these numbers too): his palm poisons for four seconds, the row's poison, and eats its armour meanwhile, and one that dies of it
    # or with it on it bursts into a pool, as they do (Iblis-Engine 0622, the state's DeathMissile), which poisons who stands in it
    "Acid Touch": ("Stun", {"itypea1": "", "stsoundclass": "", "stsound": "darkening:swing", "stsounddelay": "", "calc1": "", "ToHitCalc": "", "SrcDam": "", "HitClass": "", "ItemEffect": "", "ELenSymPerCalc": "",
                            "Param1": "", "Param2": "", "Param3": "-20", "Param4": "-1", "Param6": "", "Param7": "", "Param8": "", "HitShift": "3", "EType": "pois", "ELen": "100", "ELevLen1": "", "ELevLen2": "", "ELevLen3": "",
                            "EMin": "8", "EMinLev1": "4", "EMinLev2": "14", "EMinLev3": "20", "EMinLev4": "26", "EMinLev5": "32",
                            "EMax": "12", "EMaxLev1": "5", "EMaxLev2": "15", "EMaxLev3": "21", "EMaxLev4": "27", "EMaxLev5": "33"},
                   {"descline1": "1", "descline2": "14", "descline3": "2", "desctexta3": "StrSkill4", "desctextb3": "StrSkill23", "desccalca3": "(lvl-1)*10",
                    "descline4": "2", "desctexta4": "DarkeningPalmHits", "desctextb4": "StrSkill23", "desccalca4": "15+lvl*5", "descline5": "3", "desctexta5": "StrSkill21", "desctextb5": "StrSkill23", "desccalca5": "ln34", "descline6": "18", "desctexta6": "DarkeningPalmDamage"}),
    # a monk of the order fights beside him for a while (tools/engine_pack.py's darkening_spirit_pet: his own sprites, drawn as light by its state): Valkyrie's
    # summoning with an end to it (the engine's do 173, 0190), its life and damage growing with the rank
    "Spirit of the Order": ("Valkyrie", dict({"srvdofunc": "173", "summon": "darkening_spirit_pet", "pettype": "darkening_spirit", "petmax": "1", "summode": "NU", "stsound": "darkening:holybolt",
                                         "aurastate": "darkening_spirit", "auralencalc": "500 + lvl * 50", "calc1": "(lvl-1)*40", "calc2": "", "ToHitCalc": "", "ItemEffect": "",
                                         "Param1": "15", "Param2": "75", "Param3": "20", "Param4": "", "Param5": "", "Param6": "", "Param7": "", "Param8": "",
                                         "passivestat1": "item_armor_percent", "passivecalc1": "(lvl-1)*par3", "passivestat2": "tohit", "passivecalc2": "(lvl-1)*30", "passivestat3": "damagepercent", "passivecalc3": "(lvl-1)*50"},
                                        **{k: v for i, r in enumerate(("fireresist", "lightresist", "coldresist", "poisonresist", "", "")) for k, v in (("aurastat%d" % (i + 1), r), ("aurastatcalc%d" % (i + 1), "dm12" if r else ""))},
                                        **{k: "" for i in "1234" for k in ("sumskill" + i, "sumsk%scalc" % i)}),
                            {"descline1": "1", "descline2": "2", "desctexta2": "StrSkill31", "desctextb2": "StrSkill23", "desccalca2": "(lvl-1)*par3", "descline3": "4", "desctexta3": "StrSkill22", "desccalca3": "(lvl-1)*30",
                             "descline4": "12", "desctexta4": "StrSkill20", "desccalca4": "500 + lvl * 50", "descline5": "39", "descline6": "13", "desccalca6": "(lvl-1)*40"}),
    # Diablo III's Exploding Palm (darkening_monk.cpp BurstingPalm, which has these numbers too): his palm leaves it bleeding, and it bursts as it dies (its state's
    # DeathMissile, Iblis-Engine 0622) for a share of its life
    "Bursting Palm": ("Stun", {"itypea1": "", "stsoundclass": "", "stsound": "darkening:swing", "stsounddelay": "", "calc1": "", "ToHitCalc": "", "SrcDam": "", "HitClass": "", "ItemEffect": "", "ELenSymPerCalc": "",
                               "Param1": "", "Param2": "", "Param6": "", "Param7": "", "Param8": "", "EType": "", "ELen": "", "ELevLen1": "", "ELevLen2": "", "ELevLen3": ""},
                      {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningBurstOf", "desctextb2": "DarkeningBurstLife", "desccalca2": "38+lvl*2",
                       "descline3": "3", "desctexta3": "DarkeningBurstBleed", "desctextb3": "DarkeningBurstOver", "desccalca3": "lvl*40",
                       "descline4": "2", "desctexta4": "StrSkill4", "desctextb4": "StrSkill23", "desccalca4": "10+lvl*10",
                       "descline5": "2", "desctexta5": "DarkeningPalmHits", "desctextb5": "StrSkill23", "desccalca5": "15+lvl*5", "descline6": "18", "desctexta6": "DarkeningPalmDamage"}),
    # Void Rift's pull (its missile's, faster) about himself, and his palm on all it has drawn in (darkening_monk.cpp CyclonePalm, which has these numbers too)
    "Cyclone Palm": ("Frozen Armor", {"stsound": "darkening:swing", "dosound": "", "castoverlay": "", "InTown": "", "anim": "A1", "seqtrans": "A1", "monanim": "xx", "leftskill": "1", "UseAttackRate": "1",
                                      "auratargetstate": "darkening_cyclone", "aurarangecalc": "8 + lvl / 4", "calc1": "60"},
                     {"descline1": "1", "descline2": "19", "desctexta2": "StrSkill18", "desccalca2": "8 + lvl / 4",
                      "descline3": "2", "desctexta3": "StrSkill4", "desctextb3": "StrSkill23", "desccalca3": "18+lvl*12",
                      "descline4": "2", "desctexta4": "DarkeningPalmHits", "desctextb4": "StrSkill23", "desccalca4": "15+lvl*5", "descline5": "18", "desctexta5": "DarkeningPalmDamage"}),
    # the Magma Demons' ball (MIS_MAGMABALL) thrown in an arc at the place he points to, over whoever is between: it bursts there on all within
    # three sub-tiles and leaves a pool that burns for three seconds, as the Acid Beasts' spit leaves its puddle
    # (native/src/darkening_spells.cpp MagmaLob, Iblis-Engine 0614). The burst about four fifths of a Fire Bolt's damage
    "Magma Spit": ("Frozen Armor", {"stsound": "darkening:magmas1", "dosound": "", "castoverlay": "", "InTown": "", "anim": "S1", "seqtrans": "S1",
                                    "HitShift": "7", "EType": "fire", "EMin": "5", "EMinLev1": "2", "EMinLev2": "3", "EMinLev3": "6", "EMinLev4": "6", "EMinLev5": "6",
                                    "EMax": "10", "EMaxLev1": "3", "EMaxLev2": "5", "EMaxLev3": "8", "EMaxLev4": "8", "EMaxLev5": "8", "enhanceable": "1"},
                   {"descmissile1": "d1s_magma_pool", "descline1": "1", "descline2": "22", "descline3": "10"}),
    # Blessed Hammer's flight with the cut spell's mace, at a level 1 spell's strength (a Firebolt's, but on all it passes) and without the
    # paladin's parts: more against the undead and demons (the missile's pSrvDmgFunc), Concentration, the synergies
    "Mind Mace": ("Blessed Hammer", {"stsound": "darkening:cast4", "ItemCastSound": "", "castoverlay": "", "Param1": "", "Param8": "", "EDmgSymPerCalc": "", "leftskill": "1", "EType": "mag",
                                     "HitShift": "8", "EMin": "3", "EMinLev1": "2", "EMinLev2": "3", "EMinLev3": "3", "EMinLev4": "4", "EMinLev5": "5",
                                     "EMax": "6", "EMaxLev1": "2", "EMaxLev2": "3", "EMaxLev3": "4", "EMaxLev4": "5", "EMaxLev5": "6"},
                  {"descline1": "1", "descline2": "10"}),
    # Raven with Hellfire's Firebats for the birds (tools/engine_pack.py's darkening_firebat_pet): each keeps near him and spits firebolts from
    # afar (Iblis-Engine 0617) until its count of them is spent; the numbers are the bolt's (the spit's level is this skill's)
    "Firebat Swarm": ("Raven", {"summon": "darkening_firebat_pet", "pettype": "darkening_firebat", "summode": "NU", "stsound": "darkening:helbata1", "anim": "S1", "seqtrans": "S1",
                                "sumskill1": "darkening:Firebat Spit", "sumsk1calc": "lvl",
                                "passivestat1": "passive_fire_mastery", "passivecalc1": "stat('passive_fire_mastery'.accr)",
                                "passivestat2": "passive_fire_pierce", "passivecalc2": "stat('passive_fire_pierce'.accr)",
                                "HitShift": "8", "EType": "fire", "EMin": "5", "EMinLev1": "1", "EMinLev2": "2", "EMinLev3": "3", "EMinLev4": "4", "EMinLev5": "5",
                                "EMax": "10", "EMaxLev1": "2", "EMaxLev2": "3", "EMaxLev3": "4", "EMaxLev4": "5", "EMaxLev5": "6"},
                      {"descline1": "1", "descline2": "10", "descline3": "3", "desctexta3": "DarkeningBats", "desctextb3": "DarkeningAtMost", "desccalca3": "min(lvl,par2)",
                       "descline4": "3", "desctexta4": "DarkeningBatBolts", "desctextb4": "DarkeningEach", "desccalca4": "ln56"}),
    # the Assassin's sentry with Diablo's unused eye for the trap (tools/engine_pack.py's darkening_sentinel_pet), hurling Fireballs of about half
    # a Fireball's strength until its count of them is spent; one at a time
    "Sentinel": ("Wake of Fire Sentry", dict({"summon": "darkening_sentinel_pet", "pettype": "darkening_sentinel", "petmax": "1", "stsound": "darkening:sentinel", "anim": "S1", "seqtrans": "S1",
                                              "monanim": "xx", "range": "none", "sumskill1": "darkening:Sentinel Fireball", "sumsk1calc": "lvl", "sumumod": "", "aitype": "", "EDmgSymPerCalc": "",
                                              "passivestat1": "passive_fire_mastery", "passivecalc1": "stat('passive_fire_mastery'.accr)",
                                              "passivestat2": "passive_fire_pierce", "passivecalc2": "stat('passive_fire_pierce'.accr)", "Param1": "6", "Param2": "2", "Param8": "",
                                              "HitShift": "7", "EType": "fire", "EMin": "8", "EMinLev1": "6", "EMinLev2": "11", "EMinLev3": "14", "EMinLev4": "14", "EMinLev5": "14",
                                              "EMax": "18", "EMaxLev1": "8", "EMaxLev2": "13", "EMaxLev3": "16", "EMaxLev4": "16", "EMaxLev5": "16"},
                                             **{c: "" for n in "2345" for c in ("sumskill" + n, "sumsk%scalc" % n)}),
                 {"descline1": "1", "descline2": "10", "descline3": "3", "desctexta3": "DarkeningEyeBalls", "desccalca3": SENTINEL_BALLS, "desctextb3": "DarkeningEyeOne"}),
    # a hole torn in the floor where he points (native/src/darkening_spells.cpp VoidRift): for three seconds it draws in what stands within ten
    # sub-tiles (Iblis-Engine's missile server do 51 with Param2, 0472), crushing it once a second, and then falls in on itself
    "Void Rift": ("Frozen Armor", {"stsound": "darkening:portal", "dosound": "", "castoverlay": "", "InTown": "", "anim": "SC", "seqtrans": "SC", "delay": "125",
                                   "auratargetstate": "darkening_voidrift", "aurarangecalc": "10", "calc1": "60", "HitShift": "8", "EType": "mag", "enhanceable": "1",
                                   "EMin": "24", "EMinLev1": "10", "EMinLev2": "14", "EMinLev3": "18", "EMinLev4": "22", "EMinLev5": "26",
                                   "EMax": "36", "EMaxLev1": "12", "EMaxLev2": "16", "EMaxLev3": "20", "EMaxLev4": "24", "EMaxLev5": "28"},
                  {"descline1": "1", "descline2": "10", "descline3": "3", "desctexta3": "DarkeningRiftTicks", "desctextb3": "DarkeningRiftEach", "desccalca3": "25"}),
    # Raven again, but one that stays (no Param5 or 6: Iblis-Engine 0474), Diablo II's unused familiar (tools/engine_pack.py's darkening_familiar_pet): it
    # flies at an enemy as Diablo's Familiars do, lightning strikes the enemy, and it draws back
    "Familiar": ("Raven", {"summon": "darkening_familiar_pet", "pettype": "darkening_familiar", "petmax": "1", "summode": "NU", "stsound": "darkening:elementl",
                           "anim": "S2", "seqtrans": "S2", "sumskill1": "darkening:Familiar Strike", "sumsk1calc": "lvl", "Param2": "", "Param5": "", "Param6": "",
                           "passivestat1": "passive_ltng_mastery", "passivecalc1": "stat('passive_ltng_mastery'.accr)",
                           "passivestat2": "passive_ltng_pierce", "passivecalc2": "stat('passive_ltng_pierce'.accr)",
                           "HitShift": "8", "EType": "ltng", "EMin": "1", "EMinLev1": "", "EMinLev2": "", "EMinLev3": "", "EMinLev4": "", "EMinLev5": "",
                           "EMax": "48", "EMaxLev1": "12", "EMaxLev2": "16", "EMaxLev3": "20", "EMaxLev4": "24", "EMaxLev5": "28"},
                 {"descline1": "1", "descline2": "10"}),
    # serpents of lightning, each hunting on its own (native/src/darkening_spells.cpp SerpentHunt): three and one more every ten ranks, two bites each
    "Doom Serpents": ("Frozen Armor", {"stsound": "darkening:dserp", "dosound": "", "castoverlay": "", "InTown": "", "anim": "S2", "seqtrans": "S2", "calc1": SERPENTS, "Param1": "3", "Param2": "10",
                                       "HitShift": "8", "EType": "ltng", "enhanceable": "1", "EMin": "5", "EMinLev1": "1", "EMinLev2": "1", "EMinLev3": "2", "EMinLev4": "2", "EMinLev5": "3",
                                       "EMax": "35", "EMaxLev1": "4", "EMaxLev2": "5", "EMaxLev3": "6", "EMaxLev4": "7", "EMaxLev5": "8"},
                      {"descline1": "1", "descline2": "10", "descline3": "3", "desctexta3": "DarkeningSerpents", "desctextb3": "DarkeningSerpentBites", "desccalca3": SERPENTS}),
    # Hellfire's Monk with a staff (native/src/darkening_monk.cpp StaffSweep, which has these numbers too; the stat is the rank)
    "Staff Sweep": ("Fire Mastery", {"passivestate": "darkening_staffsweep", "passivestat1": "darkening_staffsweep", "passivecalc1": "lvl", "EType": "", "Param1": "40", "Param2": "3", "Param3": "", "Param4": ""},
                    {"descline1": "3", "desctexta1": "DarkeningSideBlows", "desctextb1": "StrSkill23", "desccalca1": "min(ln12,100)",
                     "descline2": "18", "desctexta2": "DarkeningStaffHeld", "desctextb2": "", "desccalca2": "", "descline3": "", "desctexta3": "", "desctextb3": "", "desccalca3": ""}),
    # Diablo III's Epiphany (darkening_monk.cpp EpiphanyCast and Epiphany, which have these numbers too): its state's DashStrikes sets him beside whom he strikes
    "Epiphany": ("Frozen Armor", {"stsound": "darkening:cast12", "dosound": "", "castoverlay": "", "InTown": "", "localdelay": "1500"},
                 {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningEpiphanyMana", "desctextb2": "DarkeningEpiphanyEnd", "desccalca2": "4+lvl/2",
                  "descline3": "3", "desctexta3": "DarkeningEpiphanyReach", "desctextb3": "DarkeningSquares", "desccalca3": "10",
                  "descline4": "12", "desctexta4": "StrSkill20", "desccalca4": "(30+lvl)*25/2"}),
    # the Shrines' blessings: auras as the Paladin's, on Diablo II's own server code (Might's, Defiance's), each with a sign of its own (BLESSINGS)
    "Weird Blessing": ("Might", {"aurastate": "darkening_weird", "auratargetstate": "darkening_weird", "Param3": "20", "Param4": "5"}, {"descline1": "1", "descline2": "2", "desctexta2": "StrSkill4", "desctextb2": "StrSkill23",
                       "desccalca2": "ln34", "descline3": "19", "desctexta3": "StrSkill18", "desccalca3": "ln12"}),
    "Gloomy Blessing": ("Defiance", {"aurastate": "darkening_gloomy", "auratargetstate": "darkening_gloomy", "Param3": "35", "Param4": "5"}, {"descline1": "1", "descline2": "2", "desctexta2": "StrSkill31",
                        "desctextb2": "StrSkill23", "desccalca2": "ln34", "descline3": "19", "desctexta3": "StrSkill18", "desccalca3": "ln12"}),
    "Quiet Blessing": ("Defiance", {"aurastate": "darkening_quiet", "auratargetstate": "darkening_quiet", "aurastat1": "item_maxhp_percent", "Param3": "8", "Param4": "1"},
                       {"descline1": "1", "descline2": "3", "desctexta2": "StrSkill100", "desctextb2": "StrSkill23", "desccalca2": "ln34", "descline3": "19", "desctexta3": "StrSkill18", "desccalca3": "ln12"}),
    # Diablo III's Wave of Light: a bell comes down where he points (darkening_monk.cpp BellOfLight, BellFall)
    "Bell of Light": ("Frozen Armor", {"stsound": "darkening:cast10", "dosound": "", "castoverlay": "", "InTown": "", "anim": "SC", "seqtrans": "SC", "delay": "25", "ResultFlags": "9",
                                       "HitShift": "8", "EType": "mag", "enhanceable": "1", "aurarangecalc": "6",
                                       "EMin": "90", "EMinLev1": "22", "EMinLev2": "30", "EMinLev3": "40", "EMinLev4": "48", "EMinLev5": "56",
                                       "EMax": "120", "EMaxLev1": "26", "EMaxLev2": "34", "EMaxLev3": "44", "EMaxLev4": "52", "EMaxLev5": "60"},
                      {"descline1": "1", "descline2": "10", "descline3": "19", "desctexta3": "StrSkill18", "desccalca3": "6"}),
    # Diablo's Resurrect (darkening_monk.cpp ResurrectCast, which has these numbers too)
    "Resurrect": ("Teleport", {"stsound": "darkening:resur", "dosound": "", "castoverlay": "", "InTown": "", "localdelay": "", "globaldelay": "", "delay": ""},
                  {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningRaisedWith", "desctextb2": "DarkeningRaisedOf", "desccalca2": "min(22+3*lvl,100)",
                   "descline3": "3", "desctexta3": "DarkeningRaiseReach", "desctextb3": "DarkeningSquares", "desccalca3": "10"}),
    # an aura on his enemies (darkening_monk.cpp MurphysCurse and MurphysLuckCast, which have these numbers too): they are cursed by the cast
    # the Skeleton King's own guard from a corpse, one and up to five (engine_pack.py's darkening_guard_pet): Raise Skeleton's numbers, on fewer and stouter men
    "King's Guard": ("Raise Skeleton", {"summon": "darkening_guard_pet", "pettype": "darkening_guard", "petmax": GUARDS, "sumoverlay": "darkening_raisedead", "stsound": "darkening:golum",
                                        "calc1": "(100 + (lvl-1)*par2) * (100 + %s) / 100 - 100" % OATH, "Param1": "", "Param2": "40",
                                        "aurastat1": "damagepercent", "aurastatcalc1": "(100 + (lvl-1)*par3) * (100 + %s) / 100 - 100" % OATH, "aurastatcalc2": "lvl*par4", "aurastatcalc3": "lvl*par5",
                                        "passivestat1": "", "passivecalc1": "", "passivestat2": "item_normaldamage", "passivecalc2": "edmn",
                                        "HitShift": "8", "EMin": "0", "EMinLev1": "2", "EMinLev2": "3", "EMinLev3": "5", "EMinLev4": "7", "EMinLev5": "9"},
                     {"descline1": "1", "descline2": "47", "desctexta2": "DarkeningGuardDamage", "desccalca2": "(3+edmn)*((100+(lvl-1)*par3)*(100+%s)/100)/100" % OATH, "desccalcb2": "(6+edmn)*((100+(lvl-1)*par3)*(100+%s)/100)/100" % OATH,
                      "descline3": "5", "desctexta3": "StrSkill22", "desccalca3": "5+lvl*par4", "descline4": "5", "desctexta4": "StrSkill21", "desccalca4": "5+lvl*par5",
                      "descline5": "13", "desccalca5": "(100 + (lvl-1)*par2) * (100 + %s) / 100 - 100" % OATH, "descline6": "5", "desctexta6": "DarkeningGuards", "desccalca6": GUARDS}),
    # one of Lachdanan's knights (engine_pack.py's darkening_knight_pet), raised as a guard is, one at a time and worth about four of them
    "Fallen Knight": ("Raise Skeleton", {"summon": "darkening_knight_pet", "pettype": "darkening_knight", "petmax": "1", "sumoverlay": "darkening_knightrise", "stsound": "darkening:golum",
                                         "calc1": "(100 + (lvl-1)*par2) * (100 + %s) / 100 - 100" % OATH, "Param1": "", "Param2": "20", "Param3": "5",
                                         "aurastat1": "damagepercent", "aurastatcalc1": "(100 + (lvl-1)*par3) * (100 + %s) / 100 - 100" % OATH, "aurastatcalc2": "100+lvl*par4", "aurastatcalc3": "100+lvl*par5",
                                         "passivestat1": "", "passivecalc1": "", "passivestat2": "item_normaldamage", "passivecalc2": "edmn",
                                         "HitShift": "8", "EMin": "0", "EMinLev1": "7", "EMinLev2": "8", "EMinLev3": "10", "EMinLev4": "12", "EMinLev5": "14"},
                      {"descline1": "1", "descline2": "47", "desctexta2": "DarkeningKnightDamage",
                       "desccalca2": "(40+edmn)*((100+(lvl-1)*par3)*(100+%s)/100)/100" % OATH, "desccalcb2": "(60+edmn)*((100+(lvl-1)*par3)*(100+%s)/100)/100" % OATH,
                       "descline3": "5", "desctexta3": "StrSkill22", "desccalca3": "105+lvl*par4", "descline4": "5", "desctexta4": "StrSkill21", "desccalca4": "105+lvl*par5",
                       "descline5": "13", "desccalca5": "(100 + (lvl-1)*par2) * (100 + %s) / 100 - 100" % OATH, "descline6": "18", "desctexta6": "DarkeningOneKnight"}),
    # Leoric fights for him a while (engine_pack.py's darkening_king_pet) and raises guards of his own, King's Court below (Iblis-Engine 0635's petraises)
    "The Mad King": ("Valkyrie", dict({"srvdofunc": "173", "summon": "darkening_king_pet", "pettype": "darkening_king", "petmax": "1", "summode": "S1", "sumoverlay": "darkening_kingrise", "stsound": "darkening:skings1",
                                       "auralencalc": "475 + lvl * 25", "localdelay": "2250", "petraises": "darkening:King's Court", "calc1": "(100 + (lvl-1)*par2) * (100 + %s) / 100 - 100" % OATH, "calc2": "", "ToHitCalc": "", "ItemEffect": "",
                                       "Param1": "", "Param2": "20", "Param3": "5", "Param4": "15", "Param5": "", "Param6": "", "Param7": "", "Param8": "",
                                       "passivestat1": "item_normaldamage", "passivecalc1": "edmn", "passivestat2": "", "passivecalc2": "", "passivestat3": "", "passivecalc3": "",
                                       "aurastat1": "damagepercent", "aurastatcalc1": "(100 + (lvl-1)*par3) * (100 + %s) / 100 - 100" % OATH, "aurastat2": "tohit", "aurastatcalc2": "200+lvl*par4", "aurastat3": "armorclass", "aurastatcalc3": "200+lvl*par4",
                                       "HitShift": "8", "EMin": "0", "EMinLev1": "12", "EMinLev2": "14", "EMinLev3": "18", "EMinLev4": "22", "EMinLev5": "26"},
                                      **dict({k + i: "" for i in "456" for k in ("aurastat", "aurastatcalc")}, **{k: "" for i in "12345" for k in ("sumskill" + i, "sumsk%scalc" % i)})),
                     {"descline1": "1", "descline2": "47", "desctexta2": "DarkeningKingDamage",
                      "desccalca2": "(80+edmn)*((100+(lvl-1)*par3)*(100+%s)/100)/100" % OATH, "desccalcb2": "(120+edmn)*((100+(lvl-1)*par3)*(100+%s)/100)/100" % OATH,
                      "descline3": "13", "desccalca3": "(100 + (lvl-1)*par2) * (100 + %s) / 100 - 100" % OATH, "descline4": "5", "desctexta4": "DarkeningKingRaises", "desccalca4": COURT,
                      "descline5": "18", "desctexta5": "DarkeningKingRest", "desctextb5": "", "desccalca5": "", "descline6": "12", "desctexta6": "StrSkill20", "desccalca6": "475 + lvl * 25"}),
    # his dead are stouter and hit harder: OATH, read by each skill that raises one as he raises it, as Skeleton Mastery is
    "Oath of Service": ("Skeleton Mastery", {"Param1": "", "Param2": "", "Param3": "", "Param4": ""},
                        {"descline1": "1", "descline2": "2", "desctexta2": "DarkeningOathDamage", "desctextb2": "StrSkill23", "desccalca2": "15 + (lvl-1) * 115 / 19",
                         "descline3": "2", "desctexta3": "DarkeningOathLife", "desctextb3": "StrSkill23", "desccalca3": "15 + (lvl-1) * 115 / 19"}),
    "Murphy's Curse": ("Defiance", {"aurastate": "darkening_murphy", "auratargetstate": "", "aurastat1": "darkening_murphy", "aurastatcalc1": "lvl", "Param1": "12", "Param2": "1", "Param3": "5", "Param4": "1",
                                    "Param5": "25", "Param6": "5"},
                       {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningMurphyGold", "desctextb2": "StrSkill23", "desccalca2": "ln56",
                        "descline3": "3", "desctexta3": "DarkeningMurphyStumble", "desctextb3": "DarkeningMurphySecond", "desccalca3": "5+lvl/2",
                        "descline4": "3", "desctexta4": "DarkeningMurphyMiss", "desctextb4": "StrSkill23", "desccalca4": "ln34",
                        "descline5": "19", "desctexta5": "StrSkill18", "desctextb5": "", "desccalca5": "ln12"}),
    # an aura for all but him (darkening_monk.cpp SpookyBlessing and SpookyMendCast, which have these numbers too): without a target state, since it heals by the cast
    "Spooky Blessing": ("Defiance", {"aurastate": "darkening_spooky", "auratargetstate": "", "aurastat1": "darkening_spooky", "aurastatcalc1": "lvl", "Param3": "", "Param4": ""},
                        {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningSpookyHeals", "desctextb2": "DarkeningSpookyOf", "desccalca2": "10+(lvl-1)*25/19",
                         "descline3": "18", "desctexta3": "DarkeningSpookyNotHim", "desctextb3": "", "desccalca3": "",
                         "descline4": "19", "desctexta4": "StrSkill18", "desctextb4": "", "desccalca4": "ln12"}),
    # an aura of his alone too (darkening_monk.cpp CrypticBlessing): its row has the ring's damage only to tell it
    "Cryptic Blessing": ("Defiance", dict({"aurastate": "darkening_cryptic", "auratargetstate": "", "aurastat1": "darkening_cryptic", "aurastatcalc1": "lvl", "Param3": "", "Param4": ""}, **CRYPTIC),
                         {"descline1": "1", "descline2": "10", "desctexta2": "", "desctextb2": "", "desccalca2": "",
                          "descline3": "18", "desctexta3": "DarkeningCrypticEvery", "desctextb3": "", "desccalca3": ""}),
    # an aura of his alone, so without a target state (darkening_monk.cpp HolyBlessing and HolyFade, which have these numbers too; the stat is the rank)
    "Holy Blessing": ("Defiance", {"aurastate": "darkening_holy", "auratargetstate": "", "aurastat1": "darkening_holy", "aurastatcalc1": "lvl", "Param3": "20", "Param4": "2"},
                      {"descline1": "1", "descline2": "18", "desctexta2": "DarkeningHolyRest", "desctextb2": "", "desccalca2": "",
                       "descline3": "18", "desctexta3": "DarkeningHolyBelow", "desctextb3": "", "desccalca3": "",
                       "descline4": "3", "desctexta4": "DarkeningHolyChance", "desctextb4": "StrSkill23", "desccalca4": "ln34"}),
    # the Fallen's cry: life and quicker blows for him and his (native/src/darkening_warrior.cpp RallyingYell, which has these numbers too)
    "Rallying Yell": ("Frozen Armor", {"stsound": "darkening:falls1", "dosound": "", "castoverlay": "", "InTown": "", "localdelay": "125", "aurafilter": "73731"},
                      {"descline1": "1", "descline2": "19", "desctexta2": "StrSkill18", "desccalca2": "12 + lvl / 2", "descline3": "12", "desctexta3": "StrSkill20", "desccalca3": "300",
                       "descline4": "3", "desctexta4": "DarkeningYellSpeed", "desctextb4": "StrSkill23", "desccalca4": "10 + (lvl - 1) * 20 / 19",
                       "descline5": "3", "desctexta5": "DarkeningYellHeals", "desctextb5": "DarkeningYellOfLife", "desccalca5": "3 + (lvl - 1) * 9 / 19"}),
    # the Warlord of Blood's: his own blood for harder blows, his and his dead's (RallyingYell's neighbour WarlordsDue, which has these numbers too)
    "Warlord's Due": ("Frozen Armor", {"stsound": "darkening:scurse", "dosound": "", "castoverlay": "", "InTown": "", "aurafilter": "73730"},
                      {"descline1": "1", "descline2": "12", "desctexta2": "StrSkill20", "desccalca2": "250", "descline3": "18", "desctexta3": "DarkeningDuePays", "desctextb3": "", "desccalca3": "",
                       "descline4": "2", "desctexta4": "DarkeningDueDamage", "desctextb4": "StrSkill23", "desccalca4": "35 + lvl * 5"}),
    # the plate of Diablo's own arrow traps, laid where she points (native/src/darkening_spells.cpp ArrowTrap, which has these numbers too)
    "Arrow Trap": ("Frozen Armor", {"stsound": "darkening:trap", "dosound": "", "castoverlay": "", "InTown": "", "anim": "SC", "seqtrans": "SC", "localdelay": "50", "ResultFlags": "4", "HitShift": "8", "enhanceable": "1",
                                    "MinDam": "3", "MaxDam": "6", **{"MinLevDam%d" % i: "2" for i in range(1, 6)}, **{"MaxLevDam%d" % i: "3" for i in range(1, 6)}},
                   {"descline1": "1", "descline2": "47", "desctexta2": "DarkeningArrowDamage", "desccalca2": "3 + (lvl - 1) * 2", "desccalcb2": "6 + (lvl - 1) * 3",
                    "descline3": "5", "desctexta3": "DarkeningArrows", "desccalca3": "5 + (lvl - 1) * 10 / 19", "descline4": "18", "desctexta4": "DarkeningArrowPoint", "desctextb4": "", "desccalca4": "",
                    "descline5": "12", "desctexta5": "DarkeningArrowStands", "desccalca5": "750"}),
    # the map around him (darkening_monk.cpp PathsCast and PathsLight, which have these numbers too)
    "Hidden Paths": ("Frozen Armor", {"stsound": "darkening:invisibl", "dosound": "", "castoverlay": "darkening_paths", "InTown": ""},
                     {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningPathsReach", "desctextb2": "DarkeningPathsAround", "desccalca2": "18+2*lvl",
                      "descline3": "", "desctexta3": "", "desctextb3": "", "desccalca3": ""}),
    # Diablo III's Serenity (darkening_monk.cpp SerenityCast, which has these numbers too)
    "Serenity": ("Frozen Armor", {"stsound": "darkening:healing", "dosound": "", "castoverlay": "", "InTown": "", "localdelay": "750"},
                 {"descline1": "1", "descline2": "3", "desctexta2": "DarkeningSerenityHeals", "desctextb2": "DarkeningSerenityOf", "desccalca2": "9+lvl",
                  "descline3": "12", "desctexta3": "StrSkill20", "desccalca3": "(95+5*lvl)/2"}),
})
# skills only a summon has, no one's to learn: the Diablo II skill each is made from, and its columns (packed with the skill named first)
# what a guard of the King's Guard has by the rank, for King's Court too
GUARD_ROW = {k: v for k, v in DESIGNED["King's Guard"][1].items()}
SUMMON_SKILLS = {"Rout": [("darkening:Rout's Fear", "Terror", {"aurarangecalc": "8", "auralencalc": ROUT_TIME, "Param1": "", "Param2": "", "Param3": "", "Param4": "", "cltmissilea": "", "cltmissilec": "", "ItemEffect": "1",
                                                              "ItemCltEffect": "", "ItemCastSound": "", "ItemCastOverlay": ""})],
                 "The Mad King": [("darkening:King's Court", "Raise Skeleton", dict(GUARD_ROW, pettype="darkening_court", petmax=COURT, monanim="S2", calc3="100", stsound="", cltmissilea="", TargetCorpse=""))],
                 "Murphy's Curse": [("darkening:Murphy's Luck", "HydraMissile", {"srvmissile": "", "cltmissile": "", "ItemEffect": "1", "ItemCltEffect": "", "ItemCastSound": "", "ItemCastOverlay": "", "aurafilter": "42371"})],
                 "Spooky Blessing": [("darkening:Spooky Mend", "HydraMissile", {"srvmissile": "", "cltmissile": "", "ItemEffect": "1", "ItemCltEffect": "", "ItemCastSound": "", "ItemCastOverlay": "", "aurafilter": "73731"})],
                 "Cryptic Blessing": [("darkening:Cryptic Seek", "HydraMissile", {"srvmissile": "", "cltmissile": "", "ItemEffect": "1", "ItemCltEffect": "", "ItemCastSound": "", "ItemCastOverlay": ""}),
                                      ("darkening:Cryptic Nova", "Nova", dict({"charclass": "", "skilldesc": "", "reqskill1": "", "reqlevel": "1", "srvmissilea": "d1s_cryptic_nova", "srvmissileb": "d1s_cryptic_nova",
                                       "srvmissilec": "d1s_cryptic_nova", "cltmissilea": "d1s_cryptic_nova", "castoverlay": "", "stsound": "", "ItemEffect": "1", "ItemCltEffect": "", "ItemCastSound": "", "minmana": "0",
                                       "mana": "0", "lvlmana": "0"}, **CRYPTIC))],
                 "Holy Blessing": [("darkening:Holy Step", "HydraMissile", {"warp": "1", "srvmissile": "", "cltmissile": "", "ItemEffect": "1", "ItemCltEffect": "", "ItemCastSound": "", "ItemCastOverlay": ""})],
                 "Arcane Form": [("darkening:Arcane Bolts", "HydraMissile", {"srvmissile": "", "cltmissile": "", "ItemEffect": "1", "ItemCltEffect": "", "ItemCastSound": "", "ItemCastOverlay": ""})],
                 "Firebat Swarm": [("darkening:Firebat Spit", "HydraMissile", {"srvmissile": "d1s_firebat_spit", "cltmissile": "d1s_firebat_spit"})],
                 "Familiar": [("darkening:Familiar Strike", "HydraMissile", {"srvmissile": "d1s_familiar_bolt", "cltmissile": "d1s_familiar_bolt"})],
                 "Sentinel": [("darkening:Sentinel Fireball", "HydraMissile", {"srvmissile": "d1s_sentinel_ball", "cltmissile": "d1s_sentinel_ball",
                                                                              "calc4": SENTINEL_BALLS, "Param1": "6", "Param2": "2"})]}
# what a rank adds to one of Diablo's own class skills: the Warrior's gear wears less often (Iblis-Engine 0607)
TREE_EXTRA = {"Item Repair": {"passivestate": "darkening_itemcare", "passivestat1": "skill_slowerwear_percent", "passivecalc1": "dm12",
                              "Param1": "5", "Param2": "60"},
              # sooner than they were (the trees of 2026-12-25), so weaker at the first ranks and the same at the 20th
              "Blood Star": {"EMin": "8", "EMinLev1": "8", "EMinLev2": "10", "EMax": "16", "EMaxLev1": "8", "EMaxLev2": "10"},
              "Holy Bolt": {"EMin": "5", "EMinLev1": "5", "EMinLev2": "13", "EMax": "10", "EMaxLev1": "10", "EMaxLev2": "10"}}
DESIGNED_NATIVE = {"Oil Coating", "Unseen", "Blood Ritual", "Shield Glare", "Stone Skin", "Etherealize", "Challenge", "Ricochet Shield", "Identify", "Magma Spit", "Void Rift", "Doom Serpents", "Jester's Gambit", "Arcane Form", "Sweeping Palm", "Storm Palm", "Acid Touch", "Cyclone Palm", "Bursting Palm", "Epiphany", "Arrow Trap", "Rallying Yell", "Warlord's Due", "Serenity", "Resurrect", "Bell of Light", "Hidden Paths", "Fade"}   # their do function is a skill.cast behaviour, as NATIVE's
# built, but the preview is with the owner: packed only with tools/engine_pack.py --preview-skills
WAITING = {"Thousand Cuts"}
WAITING_STATES = {"darkening_cuts"}
# Diablo's and the design's own spells that a staff may cast by itself (Enchantment) or Jester's Gambit may (skills.txt's ItemEffect: an item's cast); those
# made from a Diablo II skill that has it have it already. Nova's and Flash's is the Assassin's there, a ring round the enemy: here round himself
ITEM_CASTS = {"Nova", "Flash", "Stone Curse", "Flame Wave", "Inferno", "Guardian", "Apocalypse", "Healing", "Mana", "the Magi", "Mana Shield", "Reflect", "Magma Spit", "Void Rift", "Doom Serpents"}
KEEPS_UNSEEN = {"Infravision", "Fade", "Venom Edge", "Trap Disarm", "Telekinesis", "Oil Coating", "Unseen"}   # hurting no one, they don't show her
PREVIEW = False   # --preview-skills
NEW_ROWS = []     # those main made a row for: in no table of 1.0's
# their missiles' names, short: Diablo II keeps 31 letters of one
TAGS = {"Thousand Cuts": "d1s_cuts", "Bat Dance": "d1s_bat", "Fade": "d1s_fade", "Fall Back": "d1s_fall", "Arrow Trap": "d1s_atrap", "Bone Arrow": "d1s_bone", "Goat Volley": "d1s_goat", "Pinning Shot": "d1s_pin", "Quickdraw": "d1s_quick", "Tripwire Shot": "d1s_trip", "Deadeye": "d1s_dead", "Oil Coating": "d1s_oil", "Blood Ritual": "d1s_ritual", "Shield Glare": "d1s_glare", "Stone Skin": "d1s_stone", "Etherealize": "d1s_ethereal", "Challenge": "d1s_challenge", "Ricochet Shield": "d1s_ricochet", "Identify": "d1s_identify", "Magma Spit": "d1s_magma", "Mind Mace": "d1s_mindmace", "Firebat Swarm": "d1s_firebat", "Sentinel": "d1s_sentinel", "Void Rift": "d1s_void", "Familiar": "d1s_familiar", "Doom Serpents": "d1s_serpent", "Jester's Gambit": "d1s_jester", "Arcane Form": "d1s_arcane", "Open Hand": "d1s_openhand", "Sweeping Palm": "d1s_sweep", "Storm Palm": "d1s_storm", "Flurry": "d1s_gloomrush", "Acid Touch": "d1s_acid", "Cyclone Palm": "d1s_cyclone", "Bursting Palm": "d1s_burst", "Staff Sweep": "d1s_staffsweep", "Epiphany": "d1s_epiphany", "Resurrect": "d1s_resurrect", "Bell of Light": "d1s_bell", "Serenity": "d1s_serenity", "Hidden Paths": "d1s_paths", "Holy Blessing": "d1s_holy", "Cryptic Blessing": "d1s_cryptic", "Spooky Blessing": "d1s_spooky", "Murphy's Curse": "d1s_murphy"}
LATE += ["darkening:" + n for n in DESIGNED]
LATE += [own for rows in SUMMON_SKILLS.values() for own, _, _ in rows]   # last of all: no save holds them
# overlays of the design's, drawn from Diablo's missile art as Diablo II's are from its own: overlay.txt rows, and the art
DESIGNED_OVERLAYS = [("darkening_etherealize", "ethrshld", {"Frames": "1", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "AnimRate": "8",
                                                            "Trans": "5", "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
# Bastion's: Diablo II's Armor Shrine again, to the left of Shield Wall's and then to the right of it
DESIGNED_OVERLAYS += [(n, None, {"Filename": "ShrineArmor", "Frames": "15", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "Xoffset": x, "Yoffset": "6",
                                 "Height1": "14", "Height3": "-14", "Height4": "-60", "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255",
                                 "NumDirections": "1"}) for n, x in (("darkening_bastionhalf", "-32"), ("darkening_bastionfull", "32"))]
# Epiphany's: Diablo II's sign of a mana shrine, as far above his head as Diablo's shorter figures ask
DESIGNED_OVERLAYS += [("darkening_epiphany", None, {"Filename": "ShrineManaRegen", "Frames": "15", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "Yoffset": "46",
                                                    "Height1": "14", "Height3": "-14", "Height4": "-60", "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255",
                                                    "NumDirections": "1"})]
# the Shrines' signs: the auras Blizzard first drew for the Paladin, which no table of Diablo II's uses (d2data.mpq, overlays\\Extra), each standing behind who has it
BLESSINGS = {"weird": ("AuraDefiance", "20"), "gloomy": ("AuraReflection", "20"), "quiet": ("AuraInspiration", "20"), "murphy": ("EvilAura", "21"), "murphied": ("AMRedSpellSections", "16"), "spooky": ("AuraAbsorb", "20"), "spookmend": ("CurseEffectGreen", "20"),
             "cryptic": ("AuraResistCold", "20"), "holy": ("AuraResistLightning", "20"),
             "holystep": ("AuraResistLightningCast", "11")}   # as he lands
DESIGNED_OVERLAYS += [("darkening_" + n, None, {"Filename": "Extra\\" + art, "Frames": frames, "Character": "all", "PreDraw": "1", "1ofN": "1", "Open": "1", "Beta": "1", "AnimRate": "8", "Trans": "3",
                                                "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1",
                                                "Yoffset": "40" if n == "spookmend" else "0"}) for n, (art, frames) in BLESSINGS.items()]
# Hidden Paths: the runes Blizzard drew rising behind the Sorceress as she cast lightning, and cut
DESIGNED_OVERLAYS += [("darkening_paths", None, {"Filename": "Extra\\LightningCastRunesBack", "Frames": "10", "Character": "all", "PreDraw": "1", "1ofN": "1", "Open": "1", "Beta": "1",
                                                 "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
# King's Guard: what Blizzard drew where the dead are raised, and cut
DESIGNED_OVERLAYS += [("darkening_raisedead", None, {"Filename": "Extra\\RaiseDead", "Frames": "19", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1",
                                                     "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
# Fallen Knight: the star over a ring of blue fire that Blizzard drew for a necromancer's spell, and cut
DESIGNED_OVERLAYS += [("darkening_knightrise", None, {"Filename": "Extra\\NecroMindCast", "Frames": "16", "Character": "all", "PreDraw": "1", "1ofN": "1", "Open": "1", "Beta": "1",
                                                      "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
# The Mad King: the fire Blizzard drew for a greater mummy's spell, and cut
DESIGNED_OVERLAYS += [("darkening_kingrise", None, {"Filename": "Extra\\GreaterMummyCast", "Frames": "16", "Character": "all", "PreDraw": "1", "1ofN": "1", "Open": "1", "Beta": "1",
                                                    "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255", "Yoffset": "70", "NumDirections": "1"})]
# Rout: the rays Blizzard drew for a warcry's curse, and cut, over whoever's death it was
DESIGNED_OVERLAYS += [("darkening_rout", None, {"Filename": "Extra\\BattleCryCurse", "Frames": "15", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1",
                                                "AnimRate": "8", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
MISSILES_ART = ("Extra\\DeathMissile", "Extra\\CurseEffectRed")
# Headsman's Blow: a red streak Blizzard drew for something's death, and cut, down on whom the doubled blow finds
DESIGNED_OVERLAYS += [("darkening_headsman", None, {"Filename": "Extra\\DeathMissile", "Frames": "10", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "Yoffset": "-118",
                                                    "AnimRate": "10", "Trans": "3", "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
# Rallying Yell: the ring Blizzard drew closing on whom Fanaticism took, and cut. Warlord's Due: a curse's wisps in red, cut too
DESIGNED_OVERLAYS += [(n, None, {"Filename": "Extra\\" + art, "Frames": frames, "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "AnimRate": "8", "Trans": "3",
                                 "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})
                      for n, art, frames in (("darkening_yell", "AuraFanaticCast", "11"), ("darkening_due", "CurseEffectRed", "20"))]
# Quick Cut: a curse's glint, cut, at less than half its size
DESIGNED_OVERLAYS += [("darkening_quickcut", "cutglint", {"Frames": "10", "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "AnimRate": "16", "Trans": "3",
                                                          "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"})]
# Venom Edge: a ring of green light closing on her as she casts, a thin haze of poison on the floor about her while it lasts (the picture's last frames, there and back), and drops flying from what she cuts, all three cut
DESIGNED_OVERLAYS += [(n, art, dict({"Frames": frames, "Character": "all", "1ofN": "1", "Open": "1", "Beta": "1", "AnimRate": "8", "Trans": "3",
                                     "Red": "255", "Green": "255", "Blue": "255", "NumDirections": "1"}, **cols))
                      for n, art, frames, cols in (("darkening_venomcast", None, "16", {"Filename": "Extra\\AMGreenSpellSections", "PreDraw": "1"}),
                                                   ("darkening_venomedge", "venombreath", "12", {"PreDraw": "1"}), ("darkening_venomhit", "venomdrops", "15", {"AnimRate": "16"}))]
POINTS_GLOW = "progressive_fire_1"   # Diablo II's overlay.txt: Fists of Fire's, and the two after it for two and three points
DESIGNED_STATES = [("darkening_steadyaim", "189"), ("darkening_pointblank", "190"),
                   # the Rogue's trap points, counted and drawn as the Assassin's charges are (Iblis-Engine 0294)
                   ("darkening_trappoints", "191", {"pgsv": "1", "pgsvoverlay": POINTS_GLOW, "stat": "darkening_trappoints",
                                                    "setfunc": "1", "remfunc": "1"}),
                   ("darkening_pinned", "192"),
                   ("darkening_burningoil", "193", {"ArrowMissile": "d1s_oil_arrow"}),
                   ("darkening_weaponmaster", "195"),
                   ("darkening_sundered", "196", {"overlay1": "battlecry", "stat": "skill_armor_percent", "onsound": "darkening:armrfkd"}),
                   ("darkening_arsenal", "197"), ("darkening_reckoning", "198"), ("darkening_rout", "235"), ("darkening_headsman", "236"), ("darkening_yell", "237", {"castoverlay": "darkening_yell"}), ("darkening_due", "238", {"overlay1": "darkening_due"}), ("darkening_quickcut", "239"), ("darkening_venomedge", "240", {"overlay1": "darkening_venomedge", "castoverlay": "darkening_venomcast", "stat": "darkening_venomedge"}), ("darkening_backstab", "241"), ("darkening_kiss", "242"), ("darkening_cuts", "243"),
                   # the weapon he changed to, until its first blow lands; a sword drawn is heard
                   ("darkening_arsenalready", "199", {"onsound": "darkening:invsword"}),
                   ("darkening_itemcare", "201"),
                   ("darkening_shieldthrown", "204", {"ShieldAway": "1", "offsound": "darkening:invshiel"}),   # his shield is in the air, not on his arm; caught
                   # no blow touches him (Iblis-Engine 0611's state_untouched), under Diablo's own ring for it
                   ("darkening_etherealize", "203", {"overlay1": "darkening_etherealize", "stat": "state_untouched"}),
                   # a statue (Iblis-Engine 0610's Statue) in the palette's own grey
                   ("darkening_stoneskin", "202", {"Statue": "1", "colorpri": "110", "colorshift": "73", "light-r": "200", "light-g": "200",
                                                   "light-b": "200", "stat": "darkening_stone", "onsound": "darkening:scurimp"}),
                   ("darkening_shieldwall", "200", {"overlay1": "shrine_armor", "stat": "toblock"}),
                   # Bastion: the passive, what the blocks have built up, and the sign of half of it and of all of it
                   ("darkening_bastion", "205"), ("darkening_bastionup", "206", {"stat": "damageresist"}),
                   ("darkening_bastionhalf", "207", {"overlay1": "darkening_bastionhalf"}), ("darkening_bastionfull", "208", {"overlay1": "darkening_bastionfull"}),
                   ("darkening_stafflore", "209"), ("darkening_stafflored", "210", {"stat": "passive_fire_mastery"}),   # the passive, and the staff in his hands
                   ("darkening_enchantment", "212"),
                   # made of light: Iblis-Engine 0619's ramp, from his picture's darkest colour to its brightest, in the hues of Diablo's blue stars
                   ("darkening_arcaneform", "213", {"LightRamp": "4,12,76;50,60,200;120,130,250;195,210,255;255,255,255", "light-r": "150", "light-g": "160", "light-b": "255",
                                                    "stat": "darkening_arcane"}),
                   ("darkening_openhand", "214"), ("darkening_openhanded", "215", {"stat": "attackrate"}),   # the passive, and what it gives him as he is
                   ("darkening_staffsweep", "221"),
                   # beside whom he strikes at once, with a trail of light along his way (Iblis-Engine 0625); Diablo II's sign of a mana shrine over him
                   ("darkening_epiphany", "222", {"overlay1": "darkening_epiphany", "DashStrikes": "20", "DashMissile": "d1s_epiphany_trail", "light-r": "255", "light-g": "220", "light-b": "130", "stat": "darkening_epiphany"}),
                   # nothing harms him (Iblis-Engine 0626), and he is drawn as light, a warm white
                   ("darkening_serenity", "223", {"LightRamp": "70,44,10;170,120,40;235,195,110;255,240,195;255,255,255", "light-r": "255", "light-g": "235", "light-b": "180", "stat": "state_unharmed"}),
                   ("darkening_raised", "224", {"stat": "state_unharmed"}),   # who Resurrect raised, for his first two seconds
                   # the Spirit of the Order, drawn as light in the pale green of old ghosts (Iblis-Engine 0619)
                   ("darkening_spirit", "220", {"LightRamp": "2,26,24;24,104,96;84,190,170;176,240,220;255,255,255", "monstaydeath": "1"}),
                   ("darkening_bursting", "219", {"curse": "1", "DeathMissile": "d1s_burst_blast"}),   # Bursting Palm's mark
                   ("darkening_cyclone", "218", {"curse": "1", "stat": "velocitypercent"}),   # what Cyclone Palm draws in is slowed
                   ("darkening_acid", "217", {"curse": "1", "DeathMissile": "d1s_acid_pool"}),   # Acid Touch's, for as long as it poisons
                   ("darkening_swept", "216", {"curse": "1", "stat": "velocitypercent"}),
                   ("darkening_voidrift", "211", {"curse": "1", "stat": "velocitypercent"}),   # what the rift holds is slowed
                   # the Shrines' blessings, as the Paladin's auras' states; heard as Diablo's shrines are
                   ("darkening_weird", "225", {"aura": "1", "immed": "1", "damblue": "1", "overlay1": "darkening_weird", "stat": "damagepercent", "onsound": "darkening:magic"}),
                   ("darkening_gloomy", "226", {"aura": "1", "immed": "1", "armblue": "1", "overlay1": "darkening_gloomy", "stat": "skill_armor_percent", "onsound": "darkening:magic"}),
                   ("darkening_quiet", "227", {"aura": "1", "immed": "1", "overlay1": "darkening_quiet", "stat": "item_maxhp_percent", "onsound": "darkening:magic"}),
                   ("darkening_holy", "228", {"aura": "1", "immed": "1", "overlay1": "darkening_holy", "onsound": "darkening:magic"}),
                   ("darkening_murphy", "233", {"aura": "1", "immed": "1", "overlay1": "darkening_murphy", "onsound": "darkening:magic"}),
                   ("darkening_murphied", "234", {"overlay1": "darkening_murphied"}),   # whom it has cursed
                   ("darkening_spooky", "231", {"aura": "1", "immed": "1", "overlay1": "darkening_spooky", "onsound": "darkening:magic"}),
                   ("darkening_spookmend", "232", {"overlay1": "darkening_spookmend"}),   # who it is healing
                   ("darkening_cryptic", "230", {"aura": "1", "immed": "1", "overlay1": "darkening_cryptic", "onsound": "darkening:magic"}),
                   ("darkening_holystep", "229", {"overlay1": "darkening_holystep"}),
                   ("darkening_unseen", "194", {"Unseen": "1"})]   # held by Pinning Shot (native, with Iblis-Engine 0296's state_rooted)
_PASSIVE = {"Signed": "1", "Send Bits": "9", "Divide": "1024", "1.09-Save Bits": "8", "1.09-Save Add": "0", "Save Bits": "8",
            "Save Add": "0", "*eol": "0"}   # as passive_critical_strike's row
_WEAPON = dict(_PASSIVE, **{"Send Param Bits": "8", "fCallback": "1", "itemevent1": "domeleedamage"})   # bound to a kind of weapon, as a mastery's
DESIGNED_STATS = [dict(_PASSIVE, Stat="passive_still_critical", ID="382"), dict(_PASSIVE, Stat="passive_close_damage", ID="383"),
                  {"Stat": "darkening_trappoints", "ID": "384", "Signed": "1", "Send Bits": "4", "Divide": "1024", "*eol": "0"},
                  {"Stat": "state_rooted", "ID": "385", "Signed": "1", "Send Bits": "2", "Divide": "1024", "*eol": "0"},
                  {"Stat": "state_unseen", "ID": "386", "Signed": "1", "Send Bits": "6", "Divide": "1024", "*eol": "0"},
                  dict(_PASSIVE, Stat="skill_slowerwear_percent", ID="394"), dict(_PASSIVE, Stat="darkening_arsenal", ID="392"), dict(_PASSIVE, Stat="darkening_reckoning", ID="393"), dict(_PASSIVE, Stat="darkening_rout", ID="411"), dict(_PASSIVE, Stat="darkening_headsman", ID="412"), dict(_PASSIVE, Stat="darkening_quickcut", ID="413"), dict(_PASSIVE, Stat="darkening_venomedge", ID="414"), dict(_PASSIVE, Stat="darkening_backstab", ID="415"), dict(_PASSIVE, Stat="darkening_kiss", ID="416"), dict(_PASSIVE, Stat="darkening_cuts", ID="417"),
                  dict(_PASSIVE, Stat="darkening_bastion", ID="397"), dict(_PASSIVE, Stat="darkening_stafflore", ID="398"), dict(_PASSIVE, Stat="darkening_enchantment", ID="399"), dict(_PASSIVE, Stat="darkening_arcane", ID="400"), dict(_PASSIVE, Stat="darkening_openhand", ID="401"), dict(_PASSIVE, Stat="darkening_staffsweep", ID="402"), dict(_PASSIVE, Stat="darkening_epiphany", ID="403"), dict(_PASSIVE, Stat="darkening_holy", ID="405"), dict(_PASSIVE, Stat="darkening_cryptic", ID="406"), dict(_PASSIVE, Stat="darkening_spooky", ID="407"), dict(_PASSIVE, Stat="state_misses_percent", ID="408"), dict(_PASSIVE, Stat="state_gold_percent", ID="409"), dict(_PASSIVE, Stat="darkening_murphy", ID="410"),
                  dict(_WEAPON, Stat="passive_axe_wounds", ID="390", itemeventfunc1="60"), dict(_WEAPON, Stat="passive_blunt_stun", ID="391", itemeventfunc1="61"),
                  {"Stat": "state_unharmed", "ID": "404", "Signed": "1", "Send Bits": "2", "Divide": "1024", "*eol": "0"},
                  {"Stat": "state_untouched", "ID": "396", "Signed": "1", "Send Bits": "2", "Divide": "1024", "*eol": "0"},
                  {"Stat": "darkening_stone", "ID": "395", "Signed": "1", "Send Bits": "4", "Divide": "1024", "*eol": "0"},   # the blows the stone takes
                  {"Stat": "darkening_raging", "ID": "389", "Signed": "1", "Send Bits": "2", "Divide": "1024", "*eol": "0"}]   # while Rage lasts
_STILL = {"Skill": "", "Vel": "0", "MaxVel": "0", "LevRange": "", "CollideType": "0", "CollideKill": "", "LastCollide": "",
         "ClientCol": "", "ClientSend": "1", "NextHit": "", "NextDelay": "", "TravelSound": "", "HitSound": "", "ReturnFire": "",
         "GetHit": "", "CanSlow": "", "Pierce": "", "ToHit": "", "SrcDamage": "", "InitSteps": ""}
EXTRA_MISSILES["Pinning Shot"] = [(name, "multipleshotarrow", dict(_STILL, Range=frames), "pinarrow") for name, frames in
                                  (("foot", "50"), ("footshort", "25"))]
# the snare (the arrow stuck in the floor, a rune's light at its point) for 15 seconds; the arrow in the foot while it holds; and the
# unseen sign that a snare has gone off, by which a client takes it away
EXTRA_MISSILES["Tripwire Shot"] = [
    ("snare", "multipleshotarrow", dict(_STILL, Range="375", LoopAnim="1", Light="3", Red="255", Green="70", Blue="40"), "snare"),
    ("foot", "multipleshotarrow", dict(_STILL, Range="48", LevRange="2"), "pinarrow"),
    ("footshort", "multipleshotarrow", dict(_STILL, Range="24", LevRange="1"), "pinarrow"),
    ("gone", "multipleshotarrow", dict(_STILL, Range="10"), None)]
# Burning Oil's fire arrow (only its picture is used, for whatever she shoots) and its burst, Diablo's (MIS_FARROW, MFILE_MAGBLOS)
EXTRA_MISSILES["Oil Coating"] = [
    ("arrow", "multipleshotarrow", dict(_STILL, Range="10", LoopAnim="1"), "farrow"),
    ("burst", "multipleshotarrow", dict(_STILL, Range="12", Light="8", Red="255", Green="140", Blue="60", TravelSound="darkening:firimp2"), "magblos")]
# the flash: Diablo's burst of a Holy Bolt at under half its pace, so the flash is seen, before his shield, drawn as
# Diablo II draws its own flashes (added light, never shaded), and a white light round it
EXTRA_MISSILES["Shield Glare"] = [("flash", "multipleshotarrow", dict(_STILL, Range="20", AnimSpeed="6", Trans="1", yoffset="14", Light="18", Red="255", Green="255", Blue="255"), "holyexpl")]
# his shield, tumbling as Diablo's does when it drops (items\\Shield.CEL), twice its size: out at an enemy, and back over everything to him
MISSILE_COLS = ["iblisfloor"]   # Iblis-Engine 0274: drawn with the floor, under everyone
_SHIELD = dict(_STILL, Vel="16", MaxVel="16", LoopAnim="1", Range="45")
EXTRA_MISSILES["Ricochet Shield"] = [
    ("out", "multipleshotarrow", dict(_SHIELD, CollideType="3", CollideKill="1", LastCollide="1", ClientCol="1", NextHit="1", NextDelay="8", Size="2"), "flyshield"),
    ("hop", "multipleshotarrow", _SHIELD, "flyshield"),
    ("back", "multipleshotarrow", dict(_SHIELD, Range="150", Vel="20", MaxVel="20"), "flyshield")]
# the ball in flight (only walls stop it: it strikes where it lands), its burst, the pool as it is seen, and the five unseen fires that burn in it as Meteor's do
EXTRA_MISSILES["Magma Spit"] = [
    ("ball", "multipleshotarrow", dict(_STILL, Vel="16", MaxVel="16", CollideType="6", CollideKill="1", LastCollide="1", ClientCol="1", LoopAnim="1", Range="100", Light="7", Red="255", Green="178", Blue="64"), "bigmagma"),
    ("burst", "multipleshotarrow", dict(_STILL, Range="20", Light="13", Red="255", Green="178", Blue="64", TravelSound="darkening:firimp2"), "bigburst"),
    ("pool", "multipleshotarrow", dict(_STILL, Range="75", AnimSpeed="8", Light="5", Red="255", Green="178", Blue="64", TravelSound="object_fire_loop_magic", iblisfloor="1",
     # its damage is only read by the skill's text, which counts a body in three flames at once, as in a Fire Wall: a third of a fire's
     EType="fire", ApplyMastery="1", HitShift="2", EMin="2", MinELev1="1", MinELev2="1", MinELev3="1", MinELev4="2", MinELev5="2",
     Emax="3", MaxELev1="1", MaxELev2="1", MaxELev3="1", MaxELev4="2", MaxELev5="2"), "magmapool"),
    ("ember", "meteorfire", {"Skill": "", "Range": "70", "LevRange": "", "Size": "1", "SrcTown": "", "CltSrcTown": "", "pCltDoFunc": "1", "TravelSound": "", "Flicker": "",
                             "HitShift": "2", "EDmgSymPerCalc": "", "EMin": "6", "MinELev1": "3", "MinELev2": "3", "MinELev3": "3", "MinELev4": "6", "MinELev5": "6",
                             "Emax": "9", "MaxELev1": "3", "MaxELev2": "3", "MaxELev3": "3", "MaxELev4": "6", "MaxELev5": "6"}, None)]
# a serpent: the one that hunts, unseen and the server's alone; each stretch of its way as a still picture, its head running down it and its body lying along
# it until the tail has gone by; and its bite
SERPENT_WAYS = [(3, 0), (3, 1), (2, 2), (1, 3), (0, 3), (-1, 3), (-2, 2), (-3, 1), (-3, 0), (-3, -1), (-2, -2), (-1, -3), (0, -3), (1, -3), (2, -2), (3, -1)]   # in sub-tiles; the native code's too
SERPENT_STEP, SERPENT_LONG = 4, 24   # frames a stretch takes it, and frames its body takes to pass
EXTRA_MISSILES["Doom Serpents"] = [
    ("hunt", "multipleshotarrow", dict(_STILL, Vel="16", MaxVel="16", CollideType="6", CollideKill="1", LastCollide="1", ClientSend="", Range="125"), None),
    ("bite", "multipleshotarrow", dict(_STILL, Range="8", yoffset="-28", Light="10", Red="150", Green="170", Blue="255", TravelSound="darkening:elecimp1"), "lghning")] + [
    ("way%d" % k, "multipleshotarrow", dict(_STILL, Range=str(SERPENT_STEP + SERPENT_LONG), Trans="1", Light="5", Red="120", Green="150", Blue="255"), "serpent%d" % k)
    for k in range(len(SERPENT_WAYS))]
# Diablo's lightning, from the familiar to who it strikes, and on him (MAI_Bat's MIS_LIGHTNING)
EXTRA_MISSILES["Familiar"] = [
    ("bolt", "hydra", {"Vel": "24", "MaxVel": "24", "Range": "16", "Light": "8", "Red": "150", "Green": "170", "Blue": "255", "Trans": "", "TravelSound": "darkening:lning1",
                       "HitSound": "darkening:elecimp1", "ExplosionMissile": "d1s_familiar_strike", "HitShift": ""}, "lghning"),
    ("strike", "fireexplode", {"Skill": "", "Range": "10", "Light": "12", "Red": "150", "Green": "170", "Blue": "255", "TravelSound": "", "HitSound": ""}, "lghning")]
# the power that leaps from Arcane Form: what looks for the enemies, unseen and the server's alone, and Hellfire's blue star with its own burst
EXTRA_MISSILES["Arcane Form"] = [
    ("seek", "multipleshotarrow", dict(_STILL, Range="3", ClientSend=""), None),
    ("bolt", "hydra", {"Vel": "22", "MaxVel": "22", "Range": "40", "Light": "7", "Red": "150", "Green": "160", "Blue": "255", "Trans": "", "ClientSend": "1", "TravelSound": "",
                       "HitSound": "", "ExplosionMissile": "d1s_arcane_burst", "HitShift": ""}, "scubmisb"),
    ("burst", "fireexplode", {"Skill": "", "Range": "8", "Light": "8", "Red": "150", "Green": "160", "Blue": "255", "TravelSound": "", "HitSound": ""}, "scbsexpb")]
# the sweep of Sweeping Palm, on the floor round him, to each of sixteen sides (sweep_arc)
EXTRA_MISSILES["Sweeping Palm"] = [("arc%d" % k, "multipleshotarrow", dict(_STILL, Range="9", Trans="1", iblisfloor="1"), "sweep%d" % k) for k in range(16)]
# Storm Palm's second blow, unseen, and the Storm Demons' lightning where it lands
EXTRA_MISSILES["Storm Palm"] = [
    ("second", "multipleshotarrow", dict(_STILL, Range="8", ClientSend=""), None),
    ("strike", "multipleshotarrow", dict(_STILL, Range="8", yoffset="-14", Light="10", Red="150", Green="170", Blue="255", TravelSound="darkening:elecimp1"), "thinlght")]
# Acid Touch's pool, and what flies up as the dead one bursts
EXTRA_MISSILES["Acid Touch"] = [
    ("pool", "multipleshotarrow", dict(_STILL, Range="100", AnimSpeed="8", Light="4", Red="190", Green="220", Blue="60", TravelSound="darkening:puddle", iblisfloor="1"), "acidpool"),
    ("splash", "multipleshotarrow", dict(_STILL, Range="8", yoffset="-14", Light="6", Red="190", Green="220", Blue="60", TravelSound="darkening:acid/acids1"), "acidspla")]
# Bursting Palm: the dead one's blood (Diablo's own burst of it, twice its size, drawn under everyone so that it covers no one), and the ring of the blast on the floor
EXTRA_MISSILES["Bursting Palm"] = [
    ("blast", "multipleshotarrow", dict(_STILL, Range="16", AnimSpeed="8", Light="6", Red="255", Green="60", Blue="50", TravelSound="necromancer_corpseexp_1", iblisfloor="1"), "bigblood"),
    ("ring", "multipleshotarrow", dict(_STILL, Range="8", Trans="1", iblisfloor="1"), "bloodring")]
# Cyclone Palm: the wind that draws them in (a sub-tile a frame), flat on the floor under everyone, and its right half
EXTRA_MISSILES["Cyclone Palm"] = [
    ("pull", "multipleshotarrow", dict(_STILL, Range="22", pSrvDoFunc="51", Param2="1", Trans="1", iblisfloor="1", TravelSound="druid_tornado"), "cyclone"),
    ("half", "multipleshotarrow", dict(_STILL, Range="22", Trans="1", iblisfloor="1"), "cyclone2")]
# Bell of Light: the bell as it comes down and stands (upright among them: drawn on the floor a wall behind it would cut it), and the ring its toll sends out
# over the floor, in two halves, under everyone
EXTRA_MISSILES["Bell of Light"] = [
    ("seed", "multipleshotarrow", dict(_STILL, Vel="30", MaxVel="30", CollideType="6", CollideKill="1", LastCollide="1", ClientCol="1", Range="30"), None),
    ("fall", "multipleshotarrow", dict(_STILL, Range="34", pSrvDoFunc="51", Param2="1", Trans="1", Light="10", Red="255", Green="225", Blue="150"), "lightbell"),
    ("ring", "multipleshotarrow", dict(_STILL, Range="16", Trans="1", iblisfloor="1", TravelSound="darkening:toll"), "bellring"),
    ("half", "multipleshotarrow", dict(_STILL, Range="16", Trans="1", iblisfloor="1"), "bellring2")]
# Cryptic Blessing: the ring's lightning, which Blizzard drew for a nova and cut, flying as the Sorceress's does
EXTRA_MISSILES["Cryptic Blessing"] = [
    ("nova", "nova", {"CelFile": "NovaBlue", "NumDirections": "32", "AnimLen": "12", "TravelSound": "darkening:nova"}, "Diablo II's")]
# Holy Blessing: the light left where he stood, Blizzard's for a creature that fades, cut
EXTRA_MISSILES["Holy Blessing"] = [("fade", "multipleshotarrow", dict(_STILL, Range="13", CelFile="Extra\\FamiliarFade", NumDirections="1", AnimLen="13", animrate="1024", AnimSpeed="16", LoopAnim="0",
                                                                      Trans="1", Light="12", Red="200", Green="210", Blue="255", TravelSound="sorceress_teleport"), "Diablo II's")]
# Hidden Paths: an unseen missile where he cast it, from which his map opens
EXTRA_MISSILES["Hidden Paths"] = [("light", "multipleshotarrow", dict(_STILL, Range="21"), None)]
# Resurrect: the column of light behind who stands up, after Diablo's own (raise_beam): laid a sub-tile behind him, so he is drawn over it and no wall over it
EXTRA_MISSILES["Resurrect"] = [("beam", "multipleshotarrow", dict(_STILL, Range="30", Trans="1", Light="8", Red="255", Green="225", Blue="150"), "raisebeam")]
# Epiphany: the light left on each sub-tile of the way he dashed (dash_glow), on the floor under everyone
GOLDS_D2 = (36, 43, 4, 60, 71, 78, 83, 88, 94, 100)
EXTRA_MISSILES["Epiphany"] = [("trail", "multipleshotarrow", dict(_STILL, Range="14", Trans="1", Light="3", Red="255", Green="215", Blue="110", iblisfloor="1"), "dashglow")]
# the rift, flat on the floor under everyone, and its end
EXTRA_MISSILES["Void Rift"] = [
    ("seed", "multipleshotarrow", dict(_STILL, Vel="30", MaxVel="30", CollideType="6", CollideKill="1", LastCollide="1", ClientCol="1", Range="60"), None),
    ("rift", "multipleshotarrow", dict(_STILL, Range="80", pSrvDoFunc="51", Param2="3", Light="6", Red="90", Green="110", Blue="255", iblisfloor="1"), "voidrift"),
    ("half", "multipleshotarrow", dict(_STILL, Range="80", iblisfloor="1"), "voidrift2"),   # Diablo II draws no picture wider than 256: its right half
    ("crush", "multipleshotarrow", dict(_STILL, Range="12", Light="12", Red="150", Green="160", Blue="255", TravelSound="darkening:flash", Trans="1"), "voidcrush")]
# a Firebat's bolt as the monster spits it, and its burst
EXTRA_MISSILES["Firebat Swarm"] = [
    ("spit", "hydra", {"Vel": "20", "MaxVel": "20", "Range": "50", "Light": "8", "Red": "255", "Green": "178", "Blue": "64", "Trans": "", "TravelSound": "darkening:fbolt1",
                       "HitSound": "darkening:firimp2", "ExplosionMissile": "d1s_firebat_burst"}, "fireba"),
    ("burst", "fireexplode", {"Skill": "", "Range": "12", "Light": "13", "Red": "255", "Green": "178", "Blue": "64", "TravelSound": "", "HitSound": ""}, "magblos")]
# the eye's ball: Fireball's, with Fireball's own bursts, at one speed
EXTRA_MISSILES["Sentinel"] = [("ball", "fireball", {"Vel": "20", "MaxVel": "20", "VelLev": "", "Light": "7", "Red": "255", "Green": "178", "Blue": "64", "TravelSound": "darkening:fbolt1",
                                                    "HitSound": "darkening:firimp2", "ExplosionMissile": "d1s_fireball_explodingarrowexp", "CltHitSubMissile1": "d1s_fireball_fireexplosion2"}, "fireba")]
# Arrow Trap: what flies to the spot, unseen, and lays the plate at the first wall; the plate, the same pressed down as it fires, its arrow, and the unseen sign that it is spent
EXTRA_MISSILES["Arrow Trap"] = [
    ("seed", "multipleshotarrow", dict(_STILL, Vel="30", MaxVel="30", CollideType="6", CollideKill="1", LastCollide="1", ClientCol="1", Range="60"), None),
    ("plate", "multipleshotarrow", dict(_STILL, Range="750", iblisfloor="1", Light="5", Red="255", Green="190", Blue="120"), "arrowplate"),
    ("press", "multipleshotarrow", dict(_STILL, Range="6"), "arrowpress"),
    ("arrow", "firebolt", {"ClientSend": "1", "Vel": "24", "MaxVel": "24", "VelLev": "", "Range": "40", "LevRange": "", "Light": "0", "LoopAnim": "0", "CollideType": "3", "TravelSound": "darkening:bfire", "HitSound": "darkening:bhit",
                           "ExplosionMissile": "", "CltHitSubMissile1": "", "HitSubMissile1": "", "EType": "", "HitShift": ""}, "palearrow"),
    ("gone", "multipleshotarrow", dict(_STILL, Range="10"), None)]
# the blood he gives: Diablo's own burst of it (MFILE_BLODBURS, which no spell of Diablo's uses)
EXTRA_MISSILES["Blood Ritual"] = [("burst", "multipleshotarrow", dict(_STILL, Range="40", yoffset="16"), "blodburs")]
# Bone Arrow: a spike of bone Blizzard drew for a great Spike Fiend, and cut, for the arrow; a bone shield's end, cut too, where it breaks
EXTRA_MISSILES["Bone Arrow"] = [("burst", "multipleshotarrow", dict(_STILL, Range="11", Trans="1", AnimSpeed="16"), "boneburst")]
SPELL_ART.update({("Bone Arrow", m): "bonearrow" for m in ("multipleshotarrow", "multipleshotbolt")})
ROW_EDITS.update({("Bone Arrow", m): {"SrcDamage": "128"} for m in ("multipleshotarrow", "multipleshotbolt")})
# Bat Dance: the dust Blizzard drew for something's landing, and cut
EXTRA_MISSILES["Bat Dance"] = [("dust", "multipleshotarrow", dict(_STILL, Range="16", Trans="1", AnimSpeed="8"), "batdust")]
# Thousand Cuts: a gust of wind Blizzard drew for a holy aura, and cut
EXTRA_MISSILES["Thousand Cuts"] = [("gust", "multipleshotarrow", dict(_STILL, Range="14", Trans="1", AnimSpeed="16"), "cutgust")]
# Fade: a puff of smoke Blizzard drew for a fire, and cut, where she was and behind her where she is
EXTRA_MISSILES["Fade"] = [("smoke", "multipleshotarrow", dict(_STILL, Range="20", Trans="1", AnimSpeed="16"), "fadesmoke")]
# Fall Back: the cloud Blizzard drew for a jump, and cut
EXTRA_MISSILES["Fall Back"] = [("cloud", "multipleshotarrow", dict(_STILL, Range="12", Trans="1", AnimSpeed="16"), "jumpcloud")]
SPELL_ART.update({("Fall Back", m): "palearrow" for m in ("multipleshotarrow", "multipleshotbolt")})
ROW_EDITS.update({("Fall Back", m): {"SrcDamage": "128"} for m in ("multipleshotarrow", "multipleshotbolt")})
# the art above, from Diablo II's own files: the archive and the picture, how much of its size, how far up; frames with nothing in them at the start left out
D2_ART = {"bonearrow": ("d2data", "missiles\\Extra\\SpikefiendMamaMissle", 0.7, 0), "boneburst": ("d2data", "missiles\\Extra\\BoneShieldExplode", 0.6, 30),
          "venombreath": ("d2data", "missiles\\Extra\\PoisonGas", 0.5, -24, tuple(range(29, 35)) + tuple(range(35, 29, -1))), "venomdrops": ("d2data", "overlays\\Extra\\GooHit", 0.5, 25),
          "cutgust": ("d2data", "overlays\\Extra\\HolyWind", 0.5, -20),
          "batdust": ("d2data", "missiles\\DustCloud01", 0.7, 0),
          "fadesmoke": ("d2data", "overlays\\Extra\\FireSmoke", 1.3, -50, tuple(range(6, 26))),
          "cutglint": ("d2data", "missiles\\Extra\\CurseHit", 0.45, 20),
          "jumpcloud": ("d2exp", "overlays\\expansion\\jumpcloud", 0.7, 0)}
D2_DATA = None   # where Diablo II's archives are (engine_pack.py)
ROW_EDITS.update({("Deadeye", m): {"SrcDamage": "128"} for m in ("multipleshotarrow", "multipleshotbolt")})
SPELL_ART.update({("Deadeye", m): "bigarrow" for m in ("multipleshotarrow", "multipleshotbolt")})
ROW_EDITS.update({("Pinning Shot", m): {"SrcDamage": "128"} for m in ("multipleshotarrow", "multipleshotbolt")})
SPELL_ART.update({("Pinning Shot", "multipleshotarrow"): "arrows", ("Pinning Shot", "multipleshotbolt"): "arrows"})
SPELL_ART.update({("Tripwire Shot", m): "arrows" for m in ("multipleshotarrow", "multipleshotbolt")})
SPELL_ART.update({("Quickdraw", m): "arrows" for m in ("strafearrow", "strafebolt", "multipleshotarrow", "multipleshotbolt")})
# translucent as the hammer is, and as wide as the mace is drawn
ROW_EDITS[("Mind Mace", "blessedhammer")] = {"Trans": "1", "Size": "2", "pSrvDmgFunc": "", "dParam1": "", "dParam2": "", "LoopAnim": "1"}
SPELL_ART.update({("Goat Volley", "multipleshotarrow"): "arrows", ("Goat Volley", "multipleshotbolt"): "arrows"})
NATIVE_CLEAR = ["srvstfunc", "srvdofunc", "srvprgfunc1", "srvprgfunc2", "srvprgfunc3", "prgcalc1", "prgcalc2",
                "prgcalc3", "prgdam", "srvoverlay", "aurafilter", "aurastate", "auratargetstate", "auralencalc",
                "aurarangecalc", "auraevent1", "auraeventfunc1", "auraevent2", "auraeventfunc2", "auraevent3",
                "auraeventfunc3", "passivestate", "passiveitype", "passivestat1", "passivecalc1", "summon",
                "pettype", "petmax", "summode", "sumskill1", "sumsk1calc", "cltstfunc", "cltdofunc", "cltprgfunc1",
                "cltprgfunc2", "cltprgfunc3", "cltoverlaya", "cltoverlayb", "cltcalc1", "cltcalc2", "cltcalc3",
                "ItemEffect", "ItemCltEffect", "ItemTgtDo", "ItemTarget", "ItemCheckStart", "ItemCltCheckStart",
                "ItemCastSound", "ItemCastOverlay", "calc1", "calc2", "calc3", "calc4", "reqskill1", "reqskill2",
                "reqskill3"] + ["aurastat%d" % i for i in range(1, 7)] + ["aurastatcalc%d" % i for i in range(1, 7)] + \
               ["Param%d" % i for i in range(1, 9)]
SUBS = ("ExplosionMissile", "SubMissile1", "SubMissile2", "SubMissile3", "HitSubMissile1", "HitSubMissile2",
        "HitSubMissile3", "HitSubMissile4", "CltSubMissile1", "CltSubMissile2", "CltSubMissile3",
        "CltHitSubMissile1", "CltHitSubMissile2", "CltHitSubMissile3", "CltHitSubMissile4")
SKILL_MISSILES = ("srvmissile", "srvmissilea", "srvmissileb", "srvmissilec", "cltmissile", "cltmissilea",
                  "cltmissileb", "cltmissilec", "cltmissiled")
DAMAGE = ["MinDam", "MaxDam", "DmgSymPerCalc", "EType", "EMin", "EMax", "EDmgSymPerCalc", "ELen", "ELevLen1",
          "ELevLen2", "ELevLen3", "ELenSymPerCalc"] + ["MinLevDam%d" % i for i in range(1, 6)] + \
    ["MaxLevDam%d" % i for i in range(1, 6)] + ["EMinLev%d" % i for i in range(1, 6)] + \
    ["EMaxLev%d" % i for i in range(1, 6)]
# the model's own tree, class and prerequisites are not the Darkening's
# the engine's own skills columns, which Diablo II's table lacks (Iblis-Engine 0312: Diablo's mana, tools/d1_spell_mana.py)
ENGINE_COLS = ["ManaWhole", "ManaCharLevel"]
DESIGNED_COLS = ["calc5", "calc6", "calc7", "OneTarget", "ManaCut", "ManaCutStat", "ManaCutMost", "ThroughStat", "PalmHit", "MissileSpread", "SureStat", "DefenseIgnored", "LevDefenseIgnored", "SpringBack", "DashOn", "DashCharges", "KeepsUnseen", "hitheals", "localdelay", "petraises",
                "PassiveItype3", "PassiveItype4", "PassiveItype5"]   # Diablo II: Resurrected's, and Iblis-Engine 0297's to 0645's
NOT_MODEL = ["skill", "Id", "charclass", "skilldesc", "reqlevel", "reqskill1", "reqskill2", "reqskill3",
             "reqstr", "reqdex", "reqint", "reqvit", "manashift", "mana", "lvlmana", "minmana", "HitShift"] + ENGINE_COLS


def read(text):
    rows = list(csv.reader(io.StringIO(text), delimiter="\t"))
    return rows[0], [dict(zip(rows[0], r + [""] * (len(rows[0]) - len(r)))) for r in rows[1:] if r and r[0]]


# skills left out of the pack being built (tools/engine_pack.py sets it for the 1.0 base)
EXCLUDE = set()
# True for tools/engine_pack.py --classes diablo2: the spells keep the trees' prerequisites (the native ones' too), and the
# mana of mod/excel/skills.d2.txt, the design's on Diablo II's scale, in place of 1.0's (Diablo's own)
TREES = False

def twice(rows):
    """a picture at twice its size, its edges kept (Scale2x: no colour that wasn't there)"""
    h, w = len(rows), len(rows[0])

    def at(y, x):
        return rows[y][x] if 0 <= y < h and 0 <= x < w else None
    big = [[None] * (2 * w) for _ in range(2 * h)]
    for y in range(h):
        for x in range(w):
            p, a, b, c, d = at(y, x), at(y - 1, x), at(y, x + 1), at(y, x - 1), at(y + 1, x)
            big[2 * y][2 * x] = a if c == a and c != d and a != b else p
            big[2 * y][2 * x + 1] = b if a == b and a != c and b != d else p
            big[2 * y + 1][2 * x] = c if d == c and d != b and c != a else p
            big[2 * y + 1][2 * x + 1] = d if b == d and b != a and d != c else p
    return big


def magma_pool(art, frames=38, acid=()):
    """the pool of Magma Spit (and Acid Touch's, in the six colours acid): the shape of the Acid Beasts' puddle (acidpud1) at twice its size in the colours of the Magma Demons' ball, spreading
    in four frames, seething, and in the last ten crusting over and going. -> [(w, h, rows of Diablo's colours)]"""
    import dc6
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()
    got = sorted((v for d in range(1, 9) for f in dc6.read(open(os.path.join(art, "missiles", "magball%d.dc6" % d), "rb").read())[0] for r in f[2] for v in r
                  if v is not None and v >= 128), key=lambda v: (3 * pal[3 * v] + 4 * pal[3 * v + 1] + pal[3 * v + 2], v))
    ramp = [got[(len(got) - 1) * k // 15] for k in range(16)]
    w, h, rows = dc6.read(open(os.path.join(art, "missiles", "acidpud1.dc6"), "rb").read())[0][0][:3]
    mask = twice(twice([[None if v is None else 1 for v in r] for r in rows]))
    size = 1.6 if acid else 1.0   # the acid's reaches three sub-tiles, and the dead one lies in it
    W, H = int(2 * w * size), int(2 * h * size)

    def on(x, y):   # in units of the picture, the mask four times the puddle's
        x, y = int(2 * x / size + 0.5), int(2 * y / size + 0.5)
        return 0 <= y < 4 * h and 0 <= x < 4 * w and mask[y][x] is not None
    out = []
    for t in range(frames):
        g, cool = min(1.0, (t + 1.5) / 4.5), max(0.0, (t - (frames - 11)) / 10.0)
        pic = [[None] * W for _ in range(H)]
        for y in range(H):
            for x in range(W):
                u, v = W / 2 + (x + 0.5 - W / 2) / g, H / 2 + (y + 0.5 - H / 2) / g
                if not on(u, v):
                    continue
                edge = 0
                while edge < 5 and all(on(u + dx * (edge + 1), v + dy * (edge + 1) / 2) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    edge += 1
                s = (math.sin(u * 0.31 + t * 0.21 + 2.1 * math.sin(v * 0.33 - t * 0.09)) + math.sin(v * 0.62 - t * 0.17 + 1.7 * math.sin(u * 0.19 + t * 0.13))) / 4 + 0.5
                heat = (0.25 + 0.15 * edge) * (0.35 + 0.65 * s) - 0.75 * cool
                k = (x * 374761393 + y * 668265263) & 0xFFFFFFFF
                k = ((k ^ (k >> 13)) * 1274126177) & 0xFFFFFFFF
                grain = ((k ^ (k >> 16)) & 1023) / 1024.0
                if cool > 0.4 and grain < (cool - 0.4) / 0.6:
                    continue
                pic[y][x] = acid[max(0, min(5, int(heat * 4.1 + grain)))] if acid else ramp[max(0, min(15, int(heat * 15 + grain * 0.8)))]
        out.append((W, H, pic))
    return out


def serpent_way(art, way):
    """one stretch of a Doom Serpent's way, from a point to the point way (in sub-tiles) from it, in the colours of Diablo's lightning: its head runs down it in the
    first SERPENT_STEP frames, and the body lies where the head has been, thick or thin by how long ago that was, so that one stretch goes on into the next. Drawn
    to be blended: its dark is clear. -> [(w, h, rows of Diablo's colours, x, y of its corner from the first point)]"""
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    want = [(min(255, k * 26), min(250, max(0, k * 24 - 70)), min(245, max(0, k * 26 - 110))) for k in range(1, 11)]
    ramp = [min(range(256), key=lambda v: sum((pal[3 * v + c] - w[c]) ** 2 for c in range(3))) for w in want]
    ex, ey = (way[0] - way[1]) * 16.0, (way[0] + way[1]) * 8.0   # its end on the screen
    far = math.hypot(ex, ey)
    fx, fy = ex / far, ey / far
    squash = max(0.5, far / (math.hypot(*way) * 16 * math.sqrt(2)))   # foreshortened, as the floor is
    X0, Y0, X1, Y1 = int(min(0, ex)) - 34, int(min(0, ey)) - 30, int(max(0, ex)) + 34, int(max(0, ey)) + 30
    out = []
    for t in range(SERPENT_STEP + SERPENT_LONG):
        pic = [[None] * (X1 - X0) for _ in range(Y1 - Y0)]
        at = far * (t + 1) / SERPENT_STEP   # its head
        for y in range(Y0, Y1):
            for x in range(X0, X1):
                along, side = (x + 0.5) * fx + (y + 0.5) * fy, abs((x + 0.5) * -fy + (y + 0.5) * fx)
                light = 0
                if t < SERPENT_STEP:   # the head: broad at the jaws, narrow at the snout, with two eyes and a forked tongue
                    u = (along - at) / squash
                    half = 9.0 * math.sin(math.pi * min(1.0, max(0.0, (u + 15) / 30.0)) ** 0.8) + 1.5 if -15 < u < 15 else 0
                    light = max(0, 1.4 - side / half) if half else 0
                    if math.hypot(u - 3, side - 4.2) < 2.1:
                        light = 0
                    elif 14 <= u < 23 and abs(side - max(0.0, (u - 18) * 0.7)) < 0.9:
                        light = 0.8
                    if -9 < u < 15:
                        if light > 0.05:
                            pic[y - Y0][x - X0] = ramp[max(0, min(9, int(light * 9.5)))]
                        continue
                if 0 <= along < far:
                    ago = (at - min(far, max(0.0, along))) / far * SERPENT_STEP   # frames since the head was here
                    if ago > 0:
                        left = 1 - ago / (SERPENT_LONG + 1)
                        thick = min(5.5 + ago * 1.3, 11.5 * max(0.0, left) ** 0.8 + 0.6)
                        d = side / thick
                        body = max(0, 1.2 - d) * (0.85 if int(ago * 2) % 2 else 0.6) if left > 0 else 0   # its scales, light and dark by turns
                        light = max(light, body)
                if light > 0.05:
                    pic[y - Y0][x - X0] = ramp[max(0, min(9, int(light * 9.5)))]
        out.append((X1 - X0, Y1 - Y0, pic, X0, Y0))
    return out


def sweep_arc(art, side, frames=9):
    """Sweeping Palm's sweep, flat on the floor round him: the air his hand drives before it, from his right to his left across the half circle about the
    side-th of sixteen sides, between two and five sub-tiles out, thickest where the hand is and thinning behind it. Greys, to be added to what is under
    them. -> [(w, h, rows of Diablo's colours, x, y of its corner from him)]"""
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    ramp = [min(range(128, 255), key=lambda v: sum((pal[3 * v + c] - g) ** 2 for c, g in enumerate((k * 21, k * 21, k * 20)))) for k in range(1, 11)]   # of the colours every place shares
    W, H, out = 118, 60, []
    for t in range(frames):
        hand, pic = -100 + 200 * min(1.0, (t + 1) / 5.0), [[None] * (2 * W) for _ in range(2 * H)]
        fade = 1.0 if t < 5 else 1 - (t - 4) / 5.0
        for y in range(-H, H):
            for x in range(-W, W):
                dx, dy = ((x + 0.5) / 16 + (y + 0.5) / 8) / 2, ((y + 0.5) / 8 - (x + 0.5) / 16) / 2
                far = math.hypot(dx, dy)
                if not 2.0 < far < 5.0:
                    continue
                at = (math.degrees(math.atan2(dy, dx)) - side * 22.5 + 180) % 360 - 180
                behind = hand - at
                if behind < 0 or abs(at) > 92:
                    continue
                trail = max(0.0, 1 - behind / 130.0)
                middle, half = 4.1 - 0.3 * (1 - trail), 0.15 + 0.85 * trail
                light = max(0.0, 1 - abs(far - middle) / half) * trail * fade * (0.75 + 0.25 * math.sin(far * 9 + at * 0.02)) * min(1.0, (92 - abs(at)) / 12.0)
                k = int(light * 10)
                if k > 0:
                    pic[y + H][x + W] = ramp[min(9, k)]
        out.append((2 * W, 2 * H, pic, -W, -H))
    return out


def blood_ring(art, ramp=(), frames=8):
    """the blast of Bursting Palm, flat on the floor: a ring of blood going out to five sub-tiles, ragged at its edge. Reds (ramp, or Diablo's own), to be added to what is under them.
    -> [(w, h, rows of Diablo's colours, x, y of its corner)]"""
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    ramp = ramp or [min(range(128, 255), key=lambda v: sum((pal[3 * v + c] - g) ** 2 for c, g in enumerate((k * 3, k * 3, 30 + k * 20)))) for k in range(1, 11)]
    W, H, out = 126, 64, []
    for t in range(frames):
        ring, left, pic = 5.0 * (1 - (1 - (t + 1) / frames) ** 1.8), 1 - t / frames, [[None] * (2 * W) for _ in range(2 * H)]
        for y in range(-H, H):
            for x in range(-W, W):
                dx, dy = ((x + 0.5) / 16 + (y + 0.5) / 8) / 2, ((y + 0.5) / 8 - (x + 0.5) / 16) / 2
                far, at = math.hypot(dx, dy), math.atan2(dy, dx)
                far -= 0.16 * math.sin(at * 9 + 1.3) + 0.12 * math.sin(at * 23)
                k = int(10 * left * max(0.0, 1 - (ring - far) / 1.7 if far <= ring else 1 - (far - ring) / 0.3))
                if k > 0:
                    pic[y + H][x + W] = ramp[min(9, k)]
        out.append((2 * W, 2 * H, pic, -W, H))
    return out


def cyclone(art, frames=22, blow=12):
    """Cyclone Palm's wind, flat on the floor round him: five arms of it winding in from ten sub-tiles out and closing on him, and from the frame blow on a ring
    going out from his palm over those it has drawn in. Greys, to be added to what is under them. -> [(w, h, rows of Diablo's colours)]"""
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    ramp = [min(range(128, 255), key=lambda v: sum((pal[3 * v + c] - g) ** 2 for c, g in enumerate((k * 21, k * 21, k * 20)))) for k in range(1, 11)]   # of the colours every place shares
    W, H, out = 226, 114, []
    for t in range(frames):
        pic, outer, inner = [[None] * (2 * W) for _ in range(2 * H)], 10.0 - 6.5 * min(1.0, t / blow) ** 1.5, max(0.8, 8.0 - 1.6 * t)
        fade = 1.0 if t < blow else max(0.0, 1 - (t - blow) / 5.0)
        ring = 1.0 + (t - blow) * 0.65
        for y in range(-H, H):
            for x in range(-W, W):
                dx, dy = ((x + 0.5) / 16 + (y + 0.5) / 8) / 2, ((y + 0.5) / 8 - (x + 0.5) / 16) / 2
                far, light = math.hypot(dx, dy), 0.0
                if fade and inner < far < outer:
                    turn = 5 * math.atan2(dy, dx) + 7.5 * math.log(far) + t * 0.75   # the arms wind in as they turn
                    arm = max(0.0, math.cos(turn)) ** 4 * (0.7 + 0.3 * math.cos(3 * turn + far * 4))
                    light = arm * fade * min(1.0, (outer - far) / 1.6) * min(1.0, (far - inner) / 0.8 + 0.2) * 0.8
                if t >= blow and abs(far - ring) < 0.9:
                    light = max(light, (1 - abs(far - ring) / 0.9) * (1 - (t - blow) / (frames - blow)))
                k = int(light * 10)
                if k > 0:
                    pic[y + H][x + W] = ramp[min(9, k)]
        out.append((2 * W, 2 * H, pic))
    return out


def dash_glow(art, golds=(), frames=14):
    """what Epiphany leaves on the floor where he passed: a soft patch of golden light, faint enough that the four or so that lie over each other on his way make a
    thread of it, not a band. It thins and goes out. To be added to what is under it. golds: its ten colours from dark to bright where Diablo's own aren't
    those of the place. -> [(w, h, rows of colours, x, y of its corner)]"""
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    golds = golds or [min(range(128, 255), key=lambda v: sum((pal[3 * v + c] - g) ** 2 for c, g in enumerate((k * 6, k * 17, k * 21)))) for k in range(1, 11)]
    W, H, out = 34, 17, []
    for t in range(frames):
        left, pic = (1 - t / frames) ** 0.9, [[None] * (2 * W) for _ in range(2 * H)]
        for y in range(-H, H):
            for x in range(-W, W):
                far = math.hypot((x + 0.5) / W, (y + 0.5) / H)
                light = 7.5 * left * math.exp(-far * far * 4.5) + (0.5 if (x * 3 + y * 5) % 4 < 2 else 0.0) * (far < 0.8)   # its edge broken up, so that no rim shows
                if light >= 1:
                    pic[y + H][x + W] = golds[min(9, int(light) - 1)]
        out.append((2 * W, 2 * H, pic, -W, H - 5))   # under his feet as he is drawn
    return out


def _golds(art):
    """ten golds from dark to bright, of the colours every place of Diablo's shares"""
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    return [min(range(128, 255), key=lambda v: sum((pal[3 * v + c] - g) ** 2 for c, g in enumerate((k * 6, k * 17, k * 21)))) for k in range(1, 11)]


def light_bell(art, golds=(), frames=34, lands=11):
    """Bell of Light's bell: a great bell made of golden light, brightest at its edges, its bands and one gleam down its side. It falls from above, stands as it tolls and
    thins out. To be added to what is under it. golds: as dash_glow's. -> [(w, h, rows of colours, x, y of its corner)]"""
    import math
    golds = golds or _golds(art)
    grid = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))
    R, TALL, DROP, POOL = 54, 104, 102, 32
    shape = ((0, 1.0), (0.05, 0.97), (0.14, 0.84), (0.3, 0.73), (0.5, 0.66), (0.7, 0.60), (0.82, 0.50), (0.9, 0.36), (0.95, 0.18), (0.97, 0.10), (1.0, 0.09))

    def wide(h):
        for (h0, r0), (h1, r1) in zip(shape, shape[1:]):
            if h <= h1:
                return r0 + (r1 - r0) * (h - h0) / (h1 - h0)
        return 0.0
    bell = {}   # (x, up from its lip's middle) -> light
    for i in range(420):
        h = i / 419
        r = R * wide(h)
        band = max(math.exp(-((h - b) / 0.012) ** 2) for b in (0.045, 0.17, 0.205, 0.72))
        for k in range(361):
            a = math.pi * k / 360   # the side towards us
            x, up = round(r * math.cos(a)), round(h * TALL - r * math.sin(a) * 0.42)
            edge = abs(math.cos(a)) ** 5
            light = 1.7 + 4.6 * edge + 3.2 * band + 3.4 * math.exp(-((a - 2.05) / 0.16) ** 2) * (h < 0.9) + 1.5 * h
            if light > bell.get((x, up), 0):
                bell[x, up] = light
    for k in range(200):   # the loop it hangs by
        a = 2 * math.pi * k / 200
        for d in (6, 7, 8):
            bell[round(d * math.cos(a)), round(TALL + 7 + d * math.sin(a))] = 5.5
    W, H, out = 72, TALL + 16 + DROP, []
    for t in range(frames):
        fall = max(0.0, 1 - (t / lands) ** 2)
        up0 = round(DROP * fall)
        gain = (0.35 + 0.65 * min(1.0, t / 6)) if t < lands else 1.25 - 0.05 * (t - lands) if t < lands + 6 else max(0.0, 0.95 * (1 - (t - lands - 6) / (frames - lands - 6)))
        sway = 0 if t < lands else round(2.2 * math.sin((t - lands) * 1.9) * math.exp(-(t - lands) / 5))
        pic = [[None] * (2 * W) for _ in range(H + POOL)]
        for y in range(H + POOL):
            up = H - y
            for x in range(-W, W):
                light = bell.get((x - round(sway * max(0, up) / TALL), up - up0), 0.0) * gain
                far = math.hypot((x + 0.5) / W, up / POOL)
                if far < 1:   # its light on the floor, stronger as it nears
                    light += (1 - fall) * gain * 3.4 * (1 - far) ** 1.2
                light += grid[y & 3][(x + W) & 3] / 16 - 0.1
                if light >= 1:
                    pic[y][x + W] = golds[min(9, int(light) - 1)]
        out.append((2 * W, H + POOL, pic, -W, POOL))
    return out


def bell_ring(art, golds=(), frames=16, reach=6.5):
    """Bell of Light's toll: two rings of golden light going out over the floor, one after the other, as far as it strikes. To be added to what is under them.
    -> [(w, h, rows of colours)]"""
    import math
    golds = golds or _golds(art)
    grid = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))
    W, H, out = 160, 80, []
    for t in range(frames):
        pic = [[None] * (2 * W) for _ in range(2 * H)]
        rings = [(1.5 + (reach - 1.5) * (1 - (1 - s) ** 1.8), (1 - s) ** 0.8 * much) for s, much in ((t / 11, 9.0), ((t - 4) / 11, 5.5)) if 0 <= s < 1]
        for y in range(-H, H):
            for x in range(-W, W):
                dx, dy = ((x + 0.5) / 16 + (y + 0.5) / 8) / 2, ((y + 0.5) / 8 - (x + 0.5) / 16) / 2
                far, light = math.hypot(dx, dy), 0.0
                for ring, much in rings:
                    d = ring - far
                    if d > -0.35:
                        light += much * (max(0.0, 1 + d / 0.35) if d < 0 else math.exp(-d / 0.75))   # sharp in front, a wake behind
                light += grid[y & 3][x & 3] / 16 - 0.1
                if light >= 1:
                    pic[y + H][x + W] = golds[min(9, int(light) - 1)]
        out.append((2 * W, 2 * H, pic))
    return out


def raise_beam(art, golds=(), frames=30):
    """Resurrect's light: Diablo's column (ressur1), which comes down on who rises, soft and golden instead of a hard white stripe, with the pool it makes on the floor;
    it stands behind him and never covers him. To be added to what is under it. golds: as dash_glow's. -> [(w, h, rows of colours, x, y of its corner)]"""
    import math
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    golds = golds or [min(range(128, 255), key=lambda v: sum((pal[3 * v + c] - g) ** 2 for c, g in enumerate((k * 6, k * 17, k * 21)))) for k in range(1, 11)]
    grid = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))
    W, H, POOL, out = 46, 168, 23, []
    for t in range(frames):
        come, left = min(1.0, (t + 1) / 6), min(1.0, (frames - t) / 16) ** 1.3
        wide = 5 + 12 * come
        pic = [[None] * (2 * W) for _ in range(H + POOL)]
        for y in range(H + POOL):
            up = H - y   # above the floor's point
            for x in range(2 * W):
                dx = x - W + 0.5
                far = math.hypot(dx / W, up / POOL)
                shaft = math.exp(-(dx / wide) ** 2 * 1.6) * min(1.0, (H - up) / 70) * (1.0 if up > 0 else math.exp(-(up / 7) ** 2)) * (up > H * (1 - come) or t > 5)
                streak = 0.86 + 0.14 * math.sin(dx * 0.9 + t * 0.35)
                light = left * (7.6 * shaft * streak + 5.0 * come * math.exp(-far * far * 4.0)) + grid[y & 3][x & 3] / 16 - 0.1
                if light >= 1:
                    pic[y][x] = golds[min(9, int(light) - 1)]
        out.append((2 * W, H + POOL, pic, -W, POOL - 3 + 16))   # it lies a sub-tile behind him: 16 up the screen
    return out


def void_rift(art, crush, frames=80, width=452):
    """Void Rift: Diablo's own Town Portal (portal2) laid flat on the floor and turning, with streams in the
    colours of his Flash's ring (bluexbk and bluexfr) winding in to it from as far as it pulls; in the last frames it closes. crush: Flash's burst at
    nearly twice its size, from its ring inward. -> [(w, h, rows of Diablo's colours)]"""
    import dc6
    import math
    load = lambda n: dc6.read(open(os.path.join(art, "missiles", n + ".dc6"), "rb").read())[0]
    back, front = load("bluexbk"), load("bluexfr")

    def flash(k):   # one frame of Flash whole, as {(x, y from its middle): colour}
        got = {}
        for w, h, rows, ox, oy in (back[k][:5], front[k][:5]):
            for y, row in enumerate(rows):
                for x, v in enumerate(row):
                    if v is not None:
                        got[ox + x, oy - h + y + 42] = v   # its middle is 42 above the floor's point
        return got
    if crush:
        out = []
        for k in (6, 5, 4, 3, 9, 10, 11, 12, 13, 14, 15, 16):   # the ring back in, and the burst
            got = flash(k)
            pic = [[got.get((int((X - 127.5) / 1.8 + 200.5) - 200, int((Y - 74.5) / 1.8 + 200.5) - 200)) for X in range(256)] for Y in range(150)]
            out.append((256, 150, pic))
        return out
    pal = open(os.path.join(art, "pal", "levels_l1data_l1_1.dat"), "rb").read()   # blue, green, red
    blues = sorted({v for v in flash(7).values() if pal[3 * v] > pal[3 * v + 2] + 20}, key=lambda v: pal[3 * v] + pal[3 * v + 1] + pal[3 * v + 2])   # its ring's, from dark to light
    stands = load("portal2")
    height, holes = width // 2, 84.0
    cx, cy = width / 2, height / 2
    polar = [[(math.hypot(x + 0.5 - cx, 2 * (y + 0.5 - cy)), math.atan2(2 * (y + 0.5 - cy), x + 0.5 - cx)) for x in range(width)] for y in range(height)]
    out = []
    for t in range(frames):
        size = min(1.0, (t + 1) / 9.0, (frames - t) / 7.0) * holes
        w, h, rows = (stands[t % 16])[:3]
        pull = min(1.0, (t - 3) / 8.0, (frames - 6 - t) / 5.0)   # the streams come and go with it
        pic = [[None] * width for _ in range(height)]
        for y in range(height):
            for x in range(width):
                d, a = polar[y][x]
                if d < size:   # the portal's own oval, 27 by 47 about (41, 47), turned a little each frame; its foot is cut off, so its upper half twice
                    b = a + t * 0.16
                    px, py = math.cos(b) * d / size, math.sin(b) * d / size
                    if py > 0:
                        px, py = -px, -py
                    v = rows[max(0, min(h - 1, int(47 + py * 46)))][max(14, min(w - 1, int(40.5 + px * 27)))]
                    pic[y][x] = 0 if v is None else v
                    continue
                far = (d - size) / (width / 2 - 2 - size)
                if pull <= 0 or far >= 1:
                    continue
                turn = (a + t * 0.16 + 1.9 * math.log(d / holes)) * 7 / (2 * math.pi)   # seven streams winding in, as the hole turns
                arm, wide = turn % 1.0, 0.42 - 0.26 * far
                if arm > wide:
                    continue
                # a grain of each shows far off and more of it nearer, in clots that ride in with it
                clot = math.sin(6.0 * math.log(d / holes) * 3.1 + t * 0.55 + 2.4 * int(turn % 7))
                k = (x * 374761393 + y * 668265263 + t * 97) & 0xFFFFFFFF
                k = (((k ^ (k >> 13)) * 1274126177) >> 7) & 255
                show = pull * (1.0 - far) ** 0.8 * (0.62 + 0.38 * clot)
                if k < 256 * show:
                    light = (1 - abs(arm / wide - 0.5) * 2) * (1.1 - far)
                    pic[y][x] = blues[max(0, min(len(blues) - 1, int(light * len(blues))))]
        out.append((width, height, pic))
    return out


def d2_frames(key):
    """D2_ART's picture out of Diablo II's own files, as dc6.write takes it"""
    import dcc
    import struct
    from mpq import MPQ
    archive, name, size, up = D2_ART[key][:4]
    data = MPQ(os.path.join(D2_DATA, archive + ".mpq")).read("data\\global\\%s.dcc" % name)
    nd, nf = data[2], struct.unpack_from("<I", data, 3)[0]
    files = []
    for d in range(nd):
        g = dcc.decode_dir(data, struct.unpack_from("<%dI" % nd, data, 15)[d], nf)
        files.append([])
        for f, rows in zip(g["fr"], g["frames"]):
            w, h = max(1, round(f["w"] * size)), max(1, round(f["h"] * size))
            files[-1].append((w, h, [[rows[min(f["h"] - 1, int((y + .5) / size))][min(f["w"] - 1, int((x + .5) / size))] or None for x in range(w)] for y in range(h)],
                              round(f["L"] * size), round((f["T"] + f["h"] - 1) * size) - up))
    while len(files[0]) > 1 and not any(any(r) for d in files for r in d[0][2]):
        files = [d[1:] for d in files]
    if len(D2_ART[key]) > 4:   # these of its frames, in this order
        files = [[d[k] for k in D2_ART[key][4]] for d in files]
    return files


def main(ps, missile_pack, art, out, d2_skills, d2_missiles, table, report, d2_states=None):
    """-> (skills (head, rows), skilldesc (head, rows), missiles rows (in d2_missiles' columns), deferred lines,
    states (head, rows))."""
    st_head = read(d2_states)[0] if d2_states else None
    sh, d2s = read(d2_skills)
    d2s = {r["skill"]: r for r in d2s}
    mh, d2m = read(d2_missiles)
    d2m = {r["Missile"]: r for r in d2m}
    ex = os.path.join(ROOT, "mod", "excel")
    dk_head, dk_rows = read(open(os.path.join(ex, "skills.txt"), encoding="latin-1").read())
    _, info = read(open(os.path.join(ex, "skills.darkening.txt"), encoding="latin-1").read())
    info = {r["skill"]: r for r in info}
    if TREES:
        _, d2rows = read(open(os.path.join(ex, "skills.d2.txt"), encoding="latin-1").read())
        d2mana = {r["skill"]: r for r in d2rows}
        for r in dk_rows:
            if r["skill"] in d2mana:
                r.update(d2mana[r["skill"]])
                r.update({c: "" for c in ENGINE_COLS})
        # the spells of 1.0's books as class skills (owner, 2026-12-22), with their row's level as every tree skill's
        _, given = read(open(os.path.join(ex, "skilldesc.d2.txt"), encoding="latin-1").read())
        given = {r["skilldesc"]: r for r in given if r["charclass"]}
        # a skill new in the trees of 2026-12-25 has no row in 1.0's tables: made here, for this version alone
        have = {r["skill"] for r in dk_rows}
        for own in ("darkening:" + n for n in DESIGNED):
            if own not in have and own in given:
                dk_rows.append(dict({c: "" for c in dk_head}, **dict({"skill": own, "Id": own, "skilldesc": own}, **d2mana.get(own, {}))))
                NEW_ROWS.append(own)
        for r in dk_rows:
            g = given.get(r["skill"])
            if g:
                r.update({"charclass": g["charclass"], "reqskill1": g["reqskill1"], "reqskill2": g["reqskill2"],
                          "reqskill3": "", "reqlevel": str((1, 6, 12, 18, 24, 30)[int(g["SkillRow"]) - 1])})
    sd_head, sd_rows = read(open(os.path.join(ex, "skilldesc.txt"), encoding="latin-1").read())
    sd = {r["skilldesc"]: r for r in sd_rows}
    for own in NEW_ROWS:
        name = own[len("darkening:"):]
        sd[own] = dict({c: "" for c in sd_head}, **{"skilldesc": own, "str name": name, "str short": name})
    _, dk_mis = read(open(os.path.join(ex, "missiles.txt"), encoding="latin-1").read())
    sounds = {r["Missile"][len("darkening:"):].lower(): r for r in dk_mis if r["Missile"].startswith("darkening:")}

    made_art = {}
    if TREES:
        missile_pack.ART["blodburs"] = ("blodburs", 1, 8, 1)
        missile_pack.ART["bonearrow"] = missile_pack.ART["boneburst"] = missile_pack.ART["jumpcloud"] = missile_pack.ART["fadesmoke"] = missile_pack.ART["batdust"] = missile_pack.ART["cutgust"] = ("", 1, 1, 0)
        missile_pack.ART["pinarrow"] = ("pinarrow", 1, 1, 0)
        missile_pack.ART["bigarrow"] = missile_pack.ART["palearrow"] = ("bigarrow", 16, 1, 0)
        missile_pack.ART["flyshield"] = ("flyshield", 1, 8, 0)
        missile_pack.ART["snare"] = ("snare", 1, 10, 0)
        missile_pack.ART["arrowplate"] = missile_pack.ART["arrowpress"] = ("prsrplt1", 1, 1, 0)
        missile_pack.ART["magmapool"] = ("magmapool", 1, 38, 0)
        missile_pack.ART["acidpool"] = ("acidpool", 1, 50, 0)
        for k in range(len(SERPENT_WAYS)):
            missile_pack.ART["serpent%d" % k] = ("serpent%d" % k, 1, SERPENT_STEP + SERPENT_LONG, 0)
        for k in range(16):
            missile_pack.ART["sweep%d" % k] = ("sweep%d" % k, 1, 9, 0)
        missile_pack.ART["bigblood"] = ("bigblood", 1, 8, 0)
        missile_pack.ART["bloodring"] = ("bloodring", 1, 8, 0)
        missile_pack.ART["cyclone"] = ("cyclone", 1, 22, 0)
        missile_pack.ART["dashglow"] = ("dashglow", 1, 14, 0)
        missile_pack.ART["lightbell"] = ("lightbell", 1, 34, 0)
        missile_pack.ART["bellring"] = ("bellring", 1, 16, 0)
        missile_pack.ART["bellring2"] = ("bellring2", 1, 16, 0)
        missile_pack.ART["raisebeam"] = ("raisebeam", 1, 30, 0)
        missile_pack.ART["cyclone2"] = ("cyclone2", 1, 22, 0)
        missile_pack.ART["voidrift"] = ("voidrift", 1, 80, 0)
        missile_pack.ART["voidrift2"] = ("voidrift2", 1, 80, 0)
        missile_pack.ART["voidcrush"] = ("voidcrush", 1, 12, 0)
        missile_pack.ART["bigmagma"] = ("magball", 8, 16, 1)
        missile_pack.ART["bigburst"] = ("magblos", 1, 10, 1)

    def art_file(key):
        if key not in made_art:
            if key not in missile_pack.ART:
                return None
            if key in D2_ART:
                import dc6
                files = d2_frames(key)
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write(files))
                made_art[key] = (len(files), len(files[0]))
                return made_art[key]
            if key in ("bigarrow", "palearrow"):   # Diablo's arrow in flight, its shaft lighter: twice its size for Deadeye, its own size for Arrow Trap
                z = 2 if key == "bigarrow" else 1
                import dc6
                pale = {250: 243, 251: 245, 187: 247}
                files = [None] * 16
                for d, (w, h, rows, ox, oy) in enumerate(f[:5] for f in dc6.read(open(os.path.join(art, "missiles", "arrows.dc6"), "rb").read())[0]):
                    big = [[None if v is None else table[pale.get(v, v)] if table else pale.get(v, v) for v in row for _ in range(z)]
                           for row in rows for _ in range(z)]
                    files[missile_pack.D2_ORDER[16][d]] = [(z * w, z * h, big, ox - (z - 1) * w // 2, oy + 16 + (z - 1) * h // 2)]   # about its middle
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write(files))
                made_art[key] = (16, 1)
                return made_art[key]
            if key in ("arrowplate", "arrowpress"):   # the plate Diablo's arrow traps have on the floor (objects\\PrsrPlt1.CEL's second kind), up and pressed
                import dc6
                w, h, rows, ox, oy = dc6.read(open(os.path.join(art, "objects", "prsrplt1.dc6"), "rb").read())[0][1 if key == "arrowplate" else 2][:5]
                worn = {b + i: b + max(0, i - 3) for b in range(128, 256, 16) for i in range(16)}   # three shades lighter, to show on a dungeon floor (Diablo's ramps run from light to dark)
                rows = [[None if v is None else table[worn.get(v, v)] if table else worn.get(v, v) for v in row] for row in rows]
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([[(w, h, rows, ox, oy + 16)]]))
                made_art[key] = (1, 1)
                return made_art[key]
            if key == "snare":   # the same arrow in the floor where it came down, the light of Hellfire's runes at its point
                import dc6
                w, h, rows = dc6.read(open(os.path.join(art, "missiles", "arrows.dc6"), "rb").read())[0][1][:3]
                pale = {250: 243, 251: 245, 187: 247}
                arrow = [[pale.get(v, v) for v in row for _ in (0, 1)] for row in rows for _ in (0, 1)]
                frames = []
                for gw, gh, glow in [f[:3] for f in dc6.read(open(os.path.join(art, "missiles", "rglows1.dc6"), "rb").read())[0]]:
                    left, below = 8, 8   # of the arrow's point, which is on the spot
                    big = [[None] * (left + 2 * w + 2) for _ in range(2 * h + below)]
                    for y, row in enumerate(arrow):
                        for x, v in enumerate(row):
                            if v is not None:
                                big[y][left + x] = v
                    for y, row in enumerate(glow):
                        for x, v in enumerate(row):
                            if v is not None:
                                big[2 * h - 1 - gh // 2 + y][left + 1 - gw // 2 + x] = v
                    big = [[None if v is None else table[v] if table else v for v in row] for row in big]
                    frames.append((len(big[0]), len(big), big, -left, below))
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([frames]))
                made_art[key] = (1, len(frames))
                return made_art[key]
            if key == "pinarrow":   # Diablo's arrow flying down and left, twice its size, its point on the ground: one stuck
                import dc6           # in a foot
                w, h, rows = dc6.read(open(os.path.join(art, "missiles", "arrows.dc6"), "rb").read())[0][1][:3]
                pale = {250: 243, 251: 245, 187: 247}   # the shaft's greys, lighter, to show on a dungeon floor
                rows = [[pale.get(v, v) for v in row] for row in rows]
                big = [[None if v is None else table[v] if table else v for v in row for _ in (0, 1)] for row in rows for _ in (0, 1)]
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([[(2 * w, 2 * h, big)]], offset=lambda w_, h_: (2, -32)))   # laid two steps nearer, to draw before the monster
                made_art[key] = (1, 1)
                return made_art[key]
            if key in ("bigmagma", "bigburst"):   # the Magma Demons' ball and its burst at twice their size, for Magma Spit
                import dc6
                stem, nd, nf = missile_pack.ART[key][:3]
                files = [None] * nd
                for d in range(nd):
                    frames = dc6.read(open(os.path.join(art, "missiles", stem + (str(d + 1) if nd > 1 else "") + ".dc6"), "rb").read())[0][:nf]
                    files[missile_pack.D2_ORDER[nd][d]] = [
                        (2 * w, 2 * h, [[None if v is None else table[v] if table else v for v in r] for r in twice(rows)], ox - w // 2, oy + 16 + h // 2)
                        for w, h, rows, ox, oy in (f[:5] for f in frames)]   # about its middle
                nf = min(len(f) for f in files)
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([f[:nf] for f in files]))
                made_art[key] = (nd, nf)
                return made_art[key]
            if key.startswith("serpent") or key.startswith("sweep"):
                import dc6
                way, up = (sweep_arc(art, int(key[5:])), 0) if key.startswith("sweep") else (serpent_way(art, SERPENT_WAYS[int(key[7:])]), 20)   # on the floor; at his chest
                cel = [(w, h, [[None if v is None else table[v] or 172 if table else v for v in r] for r in rows], x, y + h - up)
                       for w, h, rows, x, y in way]
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([cel]))
                made_art[key] = (1, len(cel))
                return made_art[key]
            if key in ("bigblood", "bloodring"):
                import dc6
                if key == "bigblood":
                    cel = [(2 * w, 2 * h, [[None if v is None else table[v] if table else v for v in r] for r in twice(rows)], 2 * ox + 14, 2 * oy + 22)
                           for w, h, rows, ox, oy in (f[:5] for f in dc6.read(open(os.path.join(art, "missiles", "blodbur0.dc6"), "rb").read())[0])]
                else:   # Diablo II's own reds where the pack draws in its colours: the nearest to Diablo's are pink there
                    cel = blood_ring(art, (44, 49, 54, 5, 5, 8, 8, 10, 10, 10) if table else ())
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([cel]))
                made_art[key] = (1, len(cel))
                return made_art[key]
            if key in ("bellring", "bellring2"):   # its left half and its right
                import dc6
                frames = bell_ring(art, GOLDS_D2 if table else ())
                for k, cel in (("bellring", [(w // 2, h, [r[:w // 2] for r in rows], -(w // 2), h // 2) for w, h, rows in frames]),
                               ("bellring2", [(w // 2, h, [r[w // 2:] for r in rows], 0, h // 2) for w, h, rows in frames])):
                    path = os.path.join(out, "data", "global", "missiles", "darkening", k + ".dc6")
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, "wb") as fh:
                        fh.write(dc6.write([cel]))
                    made_art[k] = (1, len(cel))
                return made_art[key]
            if key in ("dashglow", "raisebeam", "lightbell"):
                import dc6
                cel = {"dashglow": dash_glow, "raisebeam": raise_beam, "lightbell": light_bell}[key](art, GOLDS_D2 if table else ())   # Diablo II's own golds where the pack draws in its colours: the nearest to Diablo's burn orange there
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([cel]))
                made_art[key] = (1, len(cel))
                return made_art[key]
            if key in ("cyclone", "cyclone2"):   # its left half and its right
                import dc6
                frames = [(w, h, [[None if v is None else table[v] or 172 if table else v for v in r] for r in rows]) for w, h, rows in cyclone(art)]
                for k, cel in (("cyclone", [(w // 2, h, [r[:w // 2] for r in rows], -(w // 2), h // 2) for w, h, rows in frames]),
                               ("cyclone2", [(w // 2, h, [r[w // 2:] for r in rows], 0, h // 2) for w, h, rows in frames])):
                    path = os.path.join(out, "data", "global", "missiles", "darkening", k + ".dc6")
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, "wb") as fh:
                        fh.write(dc6.write([cel]))
                    made_art[k] = (1, len(cel))
                return made_art[key]
            if key in ("voidrift", "voidrift2", "voidcrush"):
                import dc6
                crush, made = key == "voidcrush", {}
                frames = [(w, h, [[None if v is None else table[v] or 172 if table else v for v in r] for r in rows]) for w, h, rows in void_rift(art, crush)]
                if crush:   # flat about the spot
                    made["voidcrush"] = [(w, h, rows, -(w // 2), h // 2) for w, h, rows in frames]
                else:       # its left half and its right
                    made["voidrift"] = [(w // 2, h, [r[:w // 2] for r in rows], -(w // 2), h // 2) for w, h, rows in frames]
                    made["voidrift2"] = [(w // 2, h, [r[w // 2:] for r in rows], 0, h // 2) for w, h, rows in frames]
                for k, cel in made.items():
                    path = os.path.join(out, "data", "global", "missiles", "darkening", k + ".dc6")
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, "wb") as fh:
                        fh.write(dc6.write([cel]))
                    made_art[k] = (1, len(cel))
                return made_art[key]
            if key in ("magmapool", "acidpool"):
                import dc6
                # the puddle's own greens, or Diablo II's where the pack draws in those: the nearest to the puddle's are orange and brown there
                greens = (228, 120, 124, 126, 130, 134) if table else (151, 150, 150, 149, 149, 148)
                frames = magma_pool(art, 50, greens) if key == "acidpool" else [
                    (w, h, [[None if v is None else table[v] if table else v for v in r] for r in rows]) for w, h, rows in magma_pool(art)]
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([frames], offset=lambda w_, h_: (-(w_ // 2), h_ // 2)))   # flat about the spot
                made_art[key] = (1, len(frames))
                return made_art[key]
            if key == "flyshield":
                import dc6
                frames = []
                for w, h, rows in [f[:3] for f in dc6.read(open(os.path.join(art, "items", "shield.dc6"), "rb").read())[0][5:]]:
                    frames.append((2 * w, 2 * h, [[None if v is None else table[v] if table else v for v in r] for r in twice(rows)]))
                path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([frames], offset=lambda w_, h_: (-(w_ // 2), h_ // 2 - 34)))   # turning about a point at his chest
                made_art[key] = (1, len(frames))
                return made_art[key]
            nd, files = missile_pack.frames_of(ps, os.path.join(art, "missiles"), key, table)
            path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
            os.makedirs(os.path.dirname(path), exist_ok=True)
            ps.write_dc6(path, nd, files)
            made_art[key] = (nd, len(files[0]))
        return made_art[key]

    skills, descs, missiles, deferred, summoned = [], [], [], [], []
    for dk in dk_rows:
        name = dk["skill"][len("darkening:"):] if dk["skill"].startswith("darkening:") else dk["skill"]
        if name in EXCLUDE:   # not in this layer (tools/engine_pack.py --layer)
            continue
        i = info.get(name, {})
        model = i.get("d2Model", "")
        model = RUNE_MODEL.get(name, model)
        native = NATIVE.get(name)
        if native:
            model = native
        extra = None
        if not model and name in MODEL_EXTRA:
            model, extra = MODEL_EXTRA[name]
        if TREES and name in DESIGNED:
            model, extra = DESIGNED[name][:2]
            if name in DESIGNED_NATIVE:
                native = model
        if (name in HOLD and not (TREES and name in DESIGNED)) or not model or model not in d2s:
            deferred.append("skills\t%s\t%s" % (dk["skill"], HOLD.get(name) or "no Diablo II model: D7 native behaviour"))
            continue
        m = dict(d2s[model])
        for c in DAMAGE:
            m[c] = ""
        for c in NOT_MODEL:
            m[c] = ""
        for c, v in dk.items():
            if v != "" and c in m:
                m[c] = v
        for c in NOT_MODEL:
            if c in dk:
                m[c] = dk[c]
        if native:
            for c in NATIVE_CLEAR + list(SKILL_MISSILES):
                if c in m:
                    m[c] = ""
            if TREES:
                for c in ("reqskill1", "reqskill2", "reqskill3"):
                    m[c] = dk.get(c, "")
            m["warp"] = "1" if name in ("Teleport", "Phasing") else ""
            if name in NATIVE_IN_TOWN:
                m["InTown"] = "1"
        if extra:
            m.update(extra)
        if TREES:
            m.update(TREE_EXTRA.get(name, {}))
        # cast in town only where Diablo lets a spell be (spelldata's sTownSpell, d1TownSpell), not wherever Diablo II's
        # model can be (its buffs' InTown); the Warrior's and Sorcerer's own item skills too (NATIVE_IN_TOWN)
        if "d1TownSpell" in i:
            m["InTown"] = "1" if i.get("d1TownSpell") == "true" or name in NATIVE_IN_TOWN else ""
        rune = RUNES.get(name)
        if rune:
            m_missiles = {c: m.get(c, "") for c in SKILL_MISSILES}   # the closure still comes from the model
            for c in NATIVE_CLEAR:
                if c in m and not c.startswith("reqskill"):
                    m[c] = ""
        if TREES and name in ITEM_CASTS:
            m["ItemEffect"] = "1"
            m["ItemCltEffect"] = ""
        elem = dk.get("EType", "")
        if m.get("anim") == "SC":
            m["anim"] = m["seqtrans"] = {"fire": "S1", "ltng": "S2"}.get(elem, "SC")
        # the model's missiles and all they spawn, as the spell's own
        tag = TAGS.get(name) or "d1s_" + name.lower().replace(" ", "").replace("'", "")
        closure, todo = [], [(m_missiles if rune else m).get(c, "") for c in SKILL_MISSILES]
        while todo:
            x = todo.pop()
            if not x or x in closure or x not in d2m:
                continue
            closure.append(x)
            todo += [d2m[x].get(c, "") for c in SUBS]
        ren = {x: "%s_%s" % (tag, x.replace(" ", "")) for x in closure}
        for c in SKILL_MISSILES:
            if m.get(c) in ren:
                m[c] = ren[m[c]]
        if rune:
            for c in SKILL_MISSILES:
                m[c] = ""
            r = dict(d2m[rune])
            for c in SUBS:
                r[c] = ""
            r.update(RUNE_ROW)
            r.update({"Missile": tag + "_rune", "Id": "", "Skill": dk["skill"]})
            key = RUNE_ART.get(name, "rglows1")
            r.update(RUNE_EDITS.get(name, {}))
            if key is None:   # unseen
                r.update({"CelFile": "null", "NumDirections": "1", "AnimLen": "1", "LoopAnim": "1", "Light": ""})
            else:
                nd, nf = art_file(key)
                r.update({"CelFile": "darkening\\" + key, "NumDirections": str(nd), "AnimLen": str(nf),
                          "animrate": str(round(1024 * 20 / (25 * (missile_pack.ART[key][3] + 1)))),
                          "AnimSpeed": "16", "LoopAnim": "1", "Trans": "0", "RandStart": "", "SubStart": "",
                          "SubStop": "", "SubLoop": ""})
            missiles.append(r)
        snd = sounds.get(i.get("d1Missiles", "").split(",")[0].lower().replace(" ", ""), {})
        for x in closure:
            r = dict(d2m[x])
            r["Missile"] = ren[x]
            r["Id"] = ""
            if r.get("Skill"):
                r["Skill"] = dk["skill"]
            for c in SUBS:
                if r.get(c) in ren:
                    r[c] = ren[r[c]]
            key = SPELL_ART.get((name, x), MODEL_ART.get(x))
            a = art_file(key) if key else None
            if a:
                nd, nf = a
                r.update({"CelFile": "darkening\\" + key, "NumDirections": str(nd), "AnimLen": str(nf),
                          "animrate": str(round(1024 * 20 / (25 * (missile_pack.ART[key][3] + 1)))), "AnimSpeed": "16",
                          "Trans": "0", "RandStart": "", "SubStart": "", "SubStop": "", "SubLoop": ""})
                if key == "lghning":   # Diablo's lightning has no direction: its frames are the flicker
                    r["LoopAnim"] = "1"
            if x in SPEED:
                base, per, cap = SPEED[x]
                r["Vel"] = str(round(vel(base)))
                r["VelLev"] = str(round(vel(per) * 8)) if per else ""
                r["MaxVel"] = str(round(vel(cap)))
            r.update(ROW_EDITS.get((name, x), {}))
            if x == closure[0] and snd:
                for c in ("TravelSound", "HitSound"):
                    if snd.get(c):
                        r[c] = snd[c]
            missiles.append(r)
        for suffix, base, cols, key in EXTRA_MISSILES.get(name, []):
            r = dict(d2m[base])
            r.update({"Missile": "%s_%s" % (tag, suffix), "Id": "", "Skill": dk["skill"]})
            r.update(cols)
            if key is None:   # unseen
                r.update({"CelFile": "null", "NumDirections": "1", "AnimLen": "1", "LoopAnim": "1", "Light": ""})
                missiles.append(r)
                continue
            if key == "Diablo II's":   # its row names the picture
                missiles.append(r)
                continue
            nd, nf = art_file(key)
            r.update({"CelFile": "darkening\\" + key, "NumDirections": str(nd), "AnimLen": str(nf),
                      "animrate": str(round(1024 * 20 / (25 * (missile_pack.ART[key][3] + 1)))), "AnimSpeed": "16",
                      "Trans": "0", "RandStart": "", "SubStart": "", "SubStop": "", "SubLoop": "",
                      "LoopAnim": "1" if key == "lghning" else r.get("LoopAnim", "")})
            # its own pace (sixteenths of a frame each of Diablo II's 25 a second: what the client draws by) and its own blending
            r.update({c: cols[c] for c in ("AnimSpeed", "Trans") if c in cols})
            missiles.append(r)
        if TREES and name in KEEPS_UNSEEN:
            m["KeepsUnseen"] = "1"
        skills.append(m)
        if TREES:
            for own, base, cols in SUMMON_SKILLS.get(name, []):
                summoned.append(dict(d2s[base], **dict({"skill": own, "Id": own}, **cols)))
        if dk.get("skilldesc") in sd:
            if TREES:   # what Diablo II's sheet calls the skill beside its damage; without it, "an evil force"
                sd[dk["skilldesc"]]["str alt"] = sd[dk["skilldesc"]].get("str short", "")
            descs.append(sd[dk["skilldesc"]])
            if TREES and name in DESIGNED:
                descs[-1].update(DESIGNED[name][2])
        report.append("spells: %s on %s%s (%s)" % (name, model, " (native behaviour)" if native or rune else "", ", ".join(ren[x] for x in closure) or "no missiles"))
    long = [r["Missile"] for r in missiles if TREES and len(r["Missile"]) > 31 and r["Missile"].split("_")[1] in [t[4:] for t in TAGS.values()]]
    if long:
        raise SystemExit("missile names past the 31 letters Diablo II keeps: %s" % ", ".join(long))
    skills += summoned   # last, so that they move no one's number
    made = {m["skill"] for m in skills}
    if TREES:   # a prerequisite that isn't built yet: the nearest one above it that is (mod/excel/skilldesc.d2.txt has them all)
        for m in skills:
            todo, have = [m.get(c) for c in ("reqskill1", "reqskill2", "reqskill3")], []
            while todo:
                q = todo.pop(0)
                if q in made:
                    if q not in have:
                        have.append(q)
                elif q in given:
                    todo += [given[q]["reqskill1"], given[q]["reqskill2"]]
            m.update({"reqskill%d" % (n + 1): q for n, q in enumerate((have + ["", "", ""])[:3])})
    for m in skills:   # a prerequisite that isn't packed (left out of this layer, or held) goes
        for c in ("reqskill1", "reqskill2", "reqskill3"):
            if m.get(c) and m[c] not in made:
                m[c] = ""
    if st_head:
        st_head = list(st_head) + sorted({c for st in STATES + (DESIGNED_STATES if TREES else []) for c in (st[2] if len(st) > 2 else {}) if c not in st_head})   # and Iblis-Engine 0600's ArrowMissile
    states = [[dict({"state": st[0], "id": st[1]}, **(st[2] if len(st) > 2 else {})).get(c, "") for c in st_head]
              for st in STATES + ([d for d in DESIGNED_STATES if PREVIEW or d[0] not in WAITING_STATES] if TREES else [])] if st_head else []
    print("spells: %d castable, %d held, %d missiles, %d art files" % (len(skills), len(deferred), len(missiles), len(made_art)))
    sh = sh + [c for c in ENGINE_COLS + (DESIGNED_COLS if TREES else []) if c not in sh]
    return (sh, [[r.get(c, "") for c in sh] for r in skills]), \
        (sd_head, [[r.get(c, "") for c in sd_head] for r in descs]), \
        [[r.get(c, "") for c in mh + (MISSILE_COLS if TREES else [])] for r in missiles], deferred, (st_head, states)
