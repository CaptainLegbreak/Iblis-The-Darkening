# Diablo II's cut graphics

**The owner, 2026-12-28:** "For your invented skill graphics try to use existing cut graphics from all versions of d2". So a skill of the design's looks here first; the pack draws one of its own only where nothing here fits.

The effects' pictures (overlays and missiles) in 1.14d's archives that no row of overlay.txt or missiles.txt names: 234 of 776, found by `tools/cut_graphics.py`. A few may still be named by the game's code. D2R's own list
(patch 3.x, 2026-12) names 23 more, which by their names look like the Warlock's (only the names were compared; whether D2R uses each was not checked). No alpha or beta of the game was at hand; their files would go through the same tool. A pack names a cut picture in its rows and copies nothing.

## In use here

| Picture | Skill |
|---|---|
| overlays `Extra\AuraDefiance` | Weird Blessing |
| overlays `Extra\AuraReflection` | Gloomy Blessing |
| overlays `Extra\AuraInspiration` | Quiet Blessing |
| overlays `Extra\LightningCastRunesBack` | Hidden Paths |
| overlays `Extra\AuraResistLightning`, `Extra\AuraResistLightningCast`; missiles `Extra\FamiliarFade` | Holy Blessing |
| overlays `Extra\AuraResistCold`; missiles `NovaBlue` | Cryptic Blessing |
| overlays `Extra\AuraAbsorb`, `Extra\CurseEffectGreen` | Spooky Blessing |
| overlays `Extra\EvilAura`, `Extra\AMRedSpellSections` | Murphy's Curse |
| overlays `Extra\RaiseDead` | King's Guard |
| overlays `Extra\NecroMindCast` | Fallen Knight |
| overlays `Extra\GreaterMummyCast` | The Mad King |
| overlays `Extra\BattleCryCurse` | Rout |
| missiles `Extra\DeathMissile` (copied among the overlays by the pack) | Headsman's Blow |
| overlays `Extra\AuraFanaticCast` | Rallying Yell |
| missiles `Extra\CurseEffectRed` (copied likewise) | Warlord's Due |
| missiles `Extra\SpikefiendMamaMissle`, `Extra\BoneShieldExplode` (made smaller by the pack) | Bone Arrow |
| overlay `Expansion\JumpCloud` (made smaller by the pack) | Fall Back |
| missile `Extra\CurseHit` (made smaller by the pack) | Quick Cut |
| overlays `Extra\AMGreenSpellSections`, `Extra\GooHit`; missile `Extra\PoisonGas` (the last two made smaller by the pack) | Venom Edge |
| overlay `Extra\FireSmoke` (made bigger by the pack) | Fade |
| missile `DustCloud01` (made smaller by the pack) | Bat Dance |
| overlay `Extra\HolyWind` (made smaller by the pack) | Thousand Cuts |

## Thought of for the skills to come (Claude's)

none written down yet.

## The list

From the first game and before (`Extra`):

- overlays: `amgreenspellsections`, `amredspellsections`, `anothericereceive`, `auraabsorb`, `auraabsorbcast`, `auraabsorbhit`, `aurablue`, `auradefiance`, `auradefiancecast`, `aurafanaticcast`, `auragreen`, `aurainspiration`, `aurainspirationcast`, `auramightbackcast`, `auramightfrontcast`, `auramightovrlyback`, `auramightovrlybackcast`, `auramightovrlyfront`, `auramightovrlyfrontcast`, `aurared`, `aurareflection`, `aurareflectioncast`, `auraresistcold`, `auraresistfire`, `auraresistfirecast`, `auraresistlightning`, `auraresistlightningcast`, `aurast_bl`, `aurast_gr`, `aurast_rd`, `aurast_wh`, `aurathorns`, `aurathornscast`, `aurawhite`, `battlecrycurse`, `bonecast`, `boneshield`, `chillblood`, `chillbloodinitialpoof`, `clanflagsquare`, `clanflagtri`, `clanflagwedge`, `curseeffectblue`, `curseeffectgreen`, `curseironmaidenhit`, `cursetainteffect`, `evilaura`, `familiar`, `firesmoke`, `fistofares_back`, `fistofares_fadein`, `fistofares_front`, `frogsplash`, `generic_splash`, `golemcast`, `goohit`, `greatermummycast`, `holywind`, `icecast`, `lifedrain`, `lightningcastrunesback`, `manashield8dir`, `meteortail`, `meteortargetindicator`, `necromindcast`, `necromindrecieve`, `overlayf`, `overlayl`, `raisedead`, `receive_cold_spell`, `revivelarge`, `salvationaura_front`, `setcompletionglow1x1`, `setcompletionglow2x1`, `setcompletionglow2x2`, `setcompletionglow2x3`, `shiverscast`, `shiversoverlay`, `shockhit`, `tauntcurse`, `tauntcurseslow`, `teethexplode`, `thunderboltshocksmall`, `vampire_spelloverlay`, `vengeance`, `viledogappearglow`, `whiteflash`, `whiteflash2`
- missiles: `arrowbreaking`, `bayellshockwave02`, `beachball`, `beachballexplode`, `bighead`, `boltbreaking`, `boltinground`, `boneshield`, `boneshieldexplode`, `chillblood02`, `coldsmokepuff`, `curseeffectred`, `cursehit`, `cursemissle`, `deathmissile`, `elecnova`, `explodingarrowdebris01`, `explodingarrowdebris02`, `explodingarrowdebris03`, `familiarfade`, `firearrowexplode`, `firearrowexplode3`, `fireexplodeejecta`, `footsteps`, `frogdempoisonexplode`, `frogpoisonsplat`, `frostnova`, `frostnova2`, `glaivebreaking`, `glaiveinground`, `hardenarmor`, `horadricstaffnoglow`, `icehitbig`, `icestorm`, `icestormimpactvar03`, `javelinbreaking`, `javelininground`, `lightninggenerator`, `lowblood1`, `missileaxe`, `missilebroadsword`, `missileclub`, `missilefalchion`, `missileflail`, `missileflamesword`, `missileglaive`, `missilejavelin`, `missilelongsword`, `missilemace`, `missilescimitar`, `missileshortsword`, `missilewand`, `missilewarhammer`, `pilumbreaking`, `piluminground`, `poisongas`, `poisoninferno`, `sanctuarymissiles`, `sandmaggotgoosplat`, `shamanfireballfinal`, `shamanhealmissile01`, `spider_goo_neutral`, `spikefiendmamamissle`, `throwingaxebreaking`, `throwingaxeinground`, `throwingknifebreaking`, `throwingknifeinground`

The rest, most of them Lord of Destruction's (`Expansion`):

- overlays: `assassin dragon flight`, `bladeshield back`, `bladeshield front`, `bladeshieldbackfade`, `bladeshieldfrontfade`, `cyclonearmorafadein`, `cyclonearmorbfadein`, `cyclonearmorcfadein`, `feral_rage_a`, `feral_rage_b`, `feral_rage_c`, `feral_rage_d`, `feral_rage_e`, `firesentry_explode`, `icecavequest_icecagemelt_melt`, `icecavequest_icecagemelt_neutral`, `jumpcloud`, `lure`, `maul_a`, `maul_b`, `maul_c`, `maul_d`, `maul_e`, `oak_sage_overlay`, `progressive blue 1`, `progressive blue 2`, `progressive blue 3`, `progressive red 1`, `progressive red 2`, `progressive red 3`, `progressive white 1`, `progressive white 2`, `progressive white 3`, `projoverlay`, `skill_fastrotate`, `skill_slowrotate`, `steamthick_a`, `steamthick_b`, `izual death`, `izual spell`, `redemptionghost big`, `redemptionghost medium`, `redemptionghost small`
- missiles: `dustcloud01`, `elecnovaa`, `elecnovab`, `baaldeathmushroom`, `baalnova`, `baalspirit`, `baalspiritappear`, `bladefury_a`, `bladefury_a_big`, `bladefury_b_big`, `bladefury_c_big`, `deathsentrymissile`, `eruption2_crack`, `eruption2_smoke`, `eruption_crack`, `eruption_smoke`, `fowcenter`, `fowmissile`, `lightningpieceslope`, `lightningpiecevert`, `lureprojectile`, `moltenboulderexplode04`, `nihlathak death`, `nilathak c`, `pdteleportmissile`, `projectionmissile`, `rock_lava_small`, `siegrock`, `steamthick_a`, `steamthick_b`, `twister_death`, `volcano rock medium`, `wsspirit`, `novablue`, `soulforgenova`, `zombie hole`
