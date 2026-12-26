Public packaging note (Beta 29 onward): the personal custom skin is not included in public beta packages. Earlier references to optional Custom-UI files below are historical, not public installation instructions.

# Zeal 1.5.2 — Cumulative Beta Feature Notes (unofficial)

Historical notes from earlier betas are retained below. For current installation
steps and release-specific changes, use the latest START-HERE guide and
CHANGELOG.md.

Based on CoastalRedwood/Zeal main commit e0063d260c177dcc0ed9f37092588de2d8b92097.
Beta 1 compiled and worked in the user’s live client. Beta 2 adds a configurable color. Beta 3 adds worn spell focus preview.
Beta 4 adds opt-in wizard familiar dismissal on zone entry. This consolidated Beta 5 is a direct upgrade from Beta 4: it adds the labeled Total | Gear | AA | Buff stat table, uncapped gear/cap values, effective totals without parentheses, and the matching custom Actions window. Beta 6 changes only the layout and stat display formatting: Camp, Sit/Stand and Walk/Run share a row; the original 156 × 274 window size is restored. Positive bonus values no longer have a leading plus sign, Haste AA displays 0, and true negative effects keep their minus sign. The build script is now Build-Beta.ps1. Beta 7 extends auto-familiar to initial login when enabled for the wizard. Beta 8 extends spell focus estimates to trained AA ranks, specialization and active buff focus, and widens the custom Regen label. Beta 9 adds a class-aware discipline timer table. Beta 10 adds class-aware critical chance estimates, restores discipline window visibility and position across zones, and corrects Innate Regeneration and Mental Clarity AA lookup. Beta 11 adds raw bonus ATK, damage shield and Mod2 labels plus a fixed-height personal Actions window with switchable stat pages. Beta 12 adds critical damage ranges and corrects total haste coloring. Beta 13 fixes verified focus level cutoffs, names unverified focus effects, and adds periodic totals. Beta 14 restores normal duration estimates for targeted illusion buffs such as Night's Dark Terror. Beta 15 implements the self-only illusion minimum and corrects formula-derived duration for Boon of the Garou. Beta 16 extends verified self-only illusion duration to item click tooltips. Beta 17 hides redundant yellow level-duration values for fixed-duration spells and items. Beta 18 adds the opt-in raid Warrior Defensive tracker and synchronization channel. No intermediate beta installation is needed.
This package contains the complete source and build scripts, **not a compiled
Zeal.asi**. The standalone stat-cap, color, spell-focus, familiar-dismissal and bonus-stat calculation tests passed on Linux. The full MSVC
build and live EverQuest UI have not been tested.

## Build on Windows

1. Extract the ZIP to a folder outside the game directory.
2. Install or use Visual Studio 2022 / Build Tools with Desktop development
   with C++, MSVC v143 x86/x64 and Windows 10/11 SDK.
3. In PowerShell from the extracted directory:
   `powershell -NoProfile -ExecutionPolicy Bypass -File .\Build-Beta.ps1`
   (The execution policy applies only to that invocation. Alternatively open
   Zeal.sln and build Release | x86 in Visual Studio.)
4. The script builds the upstream solution and produces Beta-output/Standard/Zeal.asi,
   symbols and the matching uifiles.

Alternatively, use your own GitHub repository: push the unpacked source
to a branch called critdamage-beta12 and run the included Build Stat Caps Beta
workflow (or dispatch it manually). Download the workflow artifact after a
successful Windows build. It does not publish a GitHub release.

## Install/test

- First verify custom/beta Zeal builds are allowed by Project Quarm.
- Fully close the EQ client; back up your original Zeal.asi and uifiles/zeal.
- Replace Zeal.asi with the freshly built binary. When upgrading from an
  older Zeal release, also use the matching uifiles/zeal folder. Do not
  overwrite your NillipussUI_1440p custom XML.
- Start EQ and run /zeal version; the build marker should include critdamage-beta12.
- /labels statcaps prints detected level, Planar Power and Innate
  Enlightenment ranks and calculated caps. **Compare these against your
  actual AA purchases before enabling.**
- /labels showstatcaps toggles the feature. It is OFF by default, saved under
  [Labels] ShowStatCaps in zeal.ini. It applies to normal native stat labels
  EQTypes 5–11 (including NillipussUI inventory and actions windows).
- /labels statcapcolor displays the current color; /labels statcapcolor 255 215 0 sets gold; /labels statcapcolor FFD700 accepts six hex digits; /labels statcapcolor reset restores light blue. RGB channels are 0–255. The setting is stored globally as [Labels] StatCapColor in zeal.ini.
- The default feature color is ARGB 0xff54baff; otherwise it retains the
  native text and color. It does not alter game stats or mechanics.
- Test Wizard/Enchanter with different AA ranks, then Warrior/Necromancer.
  For example at 65: no AA = 280; PP5 = 305; PP5+IE5 = 355 INT/WIS.
- Test changing gear/buffs below and at cap and relogging into another toon.
- If the rank report is incorrect or any non-capped stats turn blue, toggle
  the feature off and report the output of /labels statcaps. The beta uses
  the historical Mac-client AA IDs 142 and 144; these are not the server
  EQEmu IDs 418 and 426. They are not yet verified in a live Quarm client.
- To roll back, fully close EQ and restore your original Zeal.asi and
  uifiles/zeal backup if changed.

## Spell focus preview (expanded in Beta 8)

- /spellfocus on enables spellbook/gem estimates; /spellfocus off disables them.
  Existing Enhanced Spell Info must be enabled. Reopen spell info after changes.
  /spellfocus color displays the current color; RGB arguments, hex and reset
  are supported as before. Existing buff tooltips, item clicks and procs unchanged.
- Supported components: worn and active-buff focus for ordinary mana, cast time,
  range, duration, direct damage and healing, and normal DoT ticks. Independently
  choose the strongest eligible worn and strongest eligible active buff focus.
  Random damage/healing/mana rolls have a 1-to-max range per positive source.
- Reads the character's trained specialization skill and AA ranks. Uses Spell
  Casting Mastery, Deftness, Quick Buff, Quick Damage, Quick Evacuation, Quick
  Summoning, Reinforcement/Mastery and Healing Adept/Advanced Healing Adept
  rules. Hybrid innate detrimental haste is included. Displays AA-only spell
  critical chance separately; base and focused damage do not include crits.
- Mana calculation: specialization contributes 1 + skill/20 percent if the
  skill is nonzero; SCM ranks add 2.5/5/10 percentage points. Truncate the
  resulting cost to an integer. Then apply worn/buff focus to that reduced
  cost (integer saved mana, minimum 1 if a positive focus roll occurs).
  Example: Strike of Solusek base 640, specialize Evocation 200, SCM 3,
  worn mana focus 25%, no active mana focus: specialized cost 505; estimated
  final cost 379-500. With separate eligible 10% buff focus: 329-495.
- Haste: calculate AA modifiers sequentially, add reductions from worn and
  buff pools based on base cast time, enforce half-base cast time minimum.
  Recognize Epoch Conviction's special rounding and post-focus hybrid haste.
- Duration: beneficial duration receives Reinforcement 5/15/30%; Mastery
  adds 20 percentage points if Reinforcement is trained. Then apply the
  combined worn/buff duration percentage. Ordinary duration estimate only;
  exact tick count can differ due to server tick and special-spell rules.
- AA client IDs from altadv_vars.eqmacid and rank-effect values from aa_effects
  of user's October 25 2026 database dump (NOT a current live DB). Current public
  main source inspected for formulas on Dec 18 2026; the workspace could not
  clone it due to TLS access failure. Public source may not match deployed
  server, and recent DB/quest/script changes were not verified.
- Unresolved categories are withheld with yellow warning rather than guessed.
  Client lacks server base2 falloff, some restrictions and negative effects.
  Beta 13 resolves known hard cutoffs from the verified Quarm database; see below.
  Special spells, Soul Abrasion, percent/complete heals, HoT, HP-once, splurt,
  target-specific healing/crit/resist, MGB, hidden/server-side effects and
  non-AA crit chances are not predicted. Preview is an estimate, not a cast result.
- Test by toggling gear/buffs, checking known AAs, and comparing actual mana
  consumption on a non-regen tick. Standalone math assertions pass; full MSVC
  and in-game tests pending.
- No tooltip XML changes. Beta 8 also includes a widened Regen label in the
  optional custom Actions window; copy that XML only if desired.

Source references (public main):
- https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/effects.cpp
  (GetActSpellCost, GetAACastingTimeModifier, GetActSpellCasttime,
  GetActSpellDamage, GetActSpellHealing, GetActSpellRange)
- https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/spells.cpp
  (GetSpecializeSkillValue, CastedSpellFinished, CalcBuffDuration)
- https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/spell_effects.cpp
  (GetFocusEffect, CalcFocusEffect, CalcAAFocus, ApplyDurationFocus)
- https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/aa.h
- https://github.com/SecretsOTheP/quests (recent quest/script-specific
  changes not reviewed here)

## Wizard familiar auto-dismiss (new in Beta 4)

- **Default OFF**, saved per character. Verify this automation is allowed on
  your server before enabling it.
- On your wizard, cast your familiar, then enter `/autofamiliar on`.
  You may manually dismiss it before zoning as usual.
- When zoning again, the feature looks for a familiar buff that was already
  active before the zone transition, and for your owned NPC named
  <your name>`s_familiar (as generated by the server).
- It waits for the client to be in-game for one second, polling at 250 ms,
  and sends the native pet GoAway command once if all checks match.
  It does not cancel or recast a buff, target a mob, or dismiss ordinary pets.
  It times out after 10 seconds of in-game readiness or 45 seconds after
  zone entry, whichever occurs first. It never runs continuously. Avoid
  manually summoning a familiar during the short pending window. Beta 7 also checks initial login once the wizard is loaded; the same one-shot grace and timeout apply. The login path requires a current familiar buff, a correctly named owned familiar, and a ready wizard. It never dismisses at the character select screen.
- `/autofamiliar status` (or simply `/autofamiliar`) reports enabled status,
  familiar buff ID, pet name, and owner/self spawn IDs for beta diagnostics.
- `/autofamiliar off` immediately disables any pending action.
- Test: enable, manually dismiss familiar, zone, verify the pet disappears
  while the familiar buff remains. Try another zone and log out/in with the setting enabled and a familiar buff present, then summon your familiar
  normally after the zone window has finished. Test without a familiar buff,
  and on another class. No XML changes needed.
- This beta intentionally does nothing if the server changes the naming or
  ownership convention, if the buff was not detected before normal zoning (or during login), or
  if the pet is not available during the detection window. It sends only
  one dismissal request, with no retries or confirmation of server success.
  Report the status output if your familiar is not dismissed.

Source reference: https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/pets.cpp
and https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/spell_effects.cpp

## Bonus stats / Actions window (new in Beta 5)

- Install the new Zeal.asi (same build process as Beta 4) and copy
  Custom-UI/NillipussUI_1440p/EQUI_ActionsWindow.xml into your existing
  NillipussUI_1440p folder, backing up the old XML. Do not replace other custom
  UI files. Beta 6 restores the original 156 x 274 Actions window size, with the three action buttons on a single row. The width is unchanged.
- The new table shows Total | Gear | AA | Buff. Regen and FT show the
  raw worn amount/cap, +AA, +buffs. The total uses only
  the capped gear contribution plus AA and buffs: FT 63 with 19/15
  gear, +3 AA and +45 buff (15+3+45), not 67.
  Haste shows effective total percent after the normal cap and overhaste,
  raw worn haste, no AA column contribution, and eligible buff haste in
  percentage points before the combined normal-haste cap.
  Slow can override normal haste. /labels bonuses still reports the
  normal cap and overhaste separately.
  Color at cap uses /labels statcapcolor; positive additions are green.
  Non-mana classes show -- for FT. This does not include natural/racial
  regen, standing/sitting/meditation, or the special Donal's effect.
- This is a client-side estimate based on available worn effects, normal active
  spell effects, historic Mac AA IDs 14/22/29/119, and public Quarm server
  formulas. If an item's worn effect is not transmitted by the old client,
  or server spell rules differ, the numbers may differ. The default
  level-60+ normal haste cap is 100%, FT 15, and HP regen 30 (35 at 65).
  Haste uses strongest worn and strongest spell haste, plus v2 and v3 rules.
  Quiver haste, GM haste, hidden effects, and server-specific overrides excluded.
- /labels bonuses prints the raw worn values, AA ranks and active buffs, including
  haste types. Compare with Quarmy on a matching gear and buff set. Test swapping
  an FT item, removing/adding clarity, equipping haste gear, and zoning.
- All standalone logic tests and XML structure checks passed; live client and
  Windows MSVC builds are untested. No new game offsets added.

## Source changes

Zeal/labels.cpp, Zeal/labels.h, Zeal/stat_caps.h, Zeal/Zeal.vcxproj;
tests/stat_caps_test.cpp, Build-Beta.ps1, .github/workflows/statcaps_beta.yml.
The cap formula matches the normal level-based Quarm server calculation;
server-specific stat-cap rule overrides are not available to this client
beta. The native label is parsed only as a decimal number, and unexpected
label values remain unchanged. No new game memory offsets were introduced.

Upstream: https://github.com/CoastalRedwood/Zeal
Reference server calculation:
https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/client_mods.cpp

Beta 3 adds Zeal/spell_focus_preview.h, changes Zeal/item_display.cpp and
Zeal/item_display.h, and includes tests/spell_focus_preview_test.cpp.

## Discipline window (Beta 9)

From Beta 8, replace the compiled Zeal.asi and merge these newly required files:
- Beta-output/uifiles/zeal/EQUI_ZealDisciplines.xml
- Beta-output/uifiles/zeal/big_xml/EQUI_ZealDisciplines.xml
- Beta-output/uifiles/default/zeal_disciplines.tga
- Beta-output/Custom-UI/NillipussUI_1440p/zeal_disciplines.tga -> your active NillipussUI_1440p folder (for other skins, copy the same TGA into the active skin folder if needed).

No changes to the existing customized Actions, target, or hotbutton XML are required from Beta 8.

Commands:
- /disctimers toggles the window; /disctimers on and /disctimers off explicitly show/hide it.
- /disctimers groups on or /disctimers groups off selects the timer rule. Off is the default: the user's October 25 Quarm rule table lists Combat:UseDiscTimerGroups=false. The current live value can differ. Changing modes invalidates estimates.
- Click a discipline name to issue one ordinary /disc command. No automatic activation.

Rows filter by character class and level. Supported classes: Warrior, Monk, Rogue,
Paladin, Ranger, Shadow Knight, Bard, Beastlord. Alternating row shades, blue active,
orange cooling down, green estimated ready, gray unknown or inactive. On initial
installation, unobserved groups display Unknown for up to 72 minutes, or until you
successfully use a discipline. A confirmed server OP_DisciplineChange (0x41F2,
four bytes) starts the local clock; rejected commands do not. Local deadlines
are saved by character in zeal.ini; they are estimates, not a server cooldown query.
Ready est. does not override the server or guarantee activation while another
discipline is active. Active durations are estimates, cleared on zone/death;
Next hit? means the instant-effect activation was seen but its consumption is not
confirmed by this beta, and it clears on next activation or zoning/death.
Server resets, another client/session, zone transitions, clock changes and
unobserved activations may invalidate estimates. No AA timers are included.

Timing reference: https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/effects.cpp
and common/spdat.h, zone/client.cpp, utils/patches/patch_Mac.conf.
Reuse decreases 54 seconds per level above unlock, capped at effective level 60
for base reuse under 1620 seconds; final range 234–4320 seconds.

Validation: standalone catalog/tracker tests and XML structural tests; Windows
MSVC build, texture loading, UI appearance, packet delivery and activation commands
need in-game testing. The actual active/timer data is not claimed to be server-synchronized.

## Beta 10 changes and upgrade from Beta 9

Only replace the newly compiled Zeal.asi when upgrading from a working Beta 9.
All Beta 9 XML files, textures and custom UI are retained unchanged.
The source archive is cumulative; earlier betas are not required to build it.

### Critical chance preview

The same spell-tooltip toggle and color settings as Beta 8 apply. Normal direct
damage spells show estimated total chance from trained AA ranks and, for
Wizards level 12 or above, innate chance using live displayed INT/DEX (each
capped at 255 in the formula). No innate INT/DEX roll is added to another class.
The second roll is conditional on the first roll failing, so 16% AA and
2.87% innate yield 18.4108% total, not 18.87%. If live stat labels cannot
be read, the tooltip shows only known chance rather than claiming a total.

Direct-damage AA client IDs: Spell Casting Fury 23 (2/4/7), Fury Mastery 114
(2/4/6), Fury of Magic 215 (2/4/6, not trainable by Wizards), Fury of Magic
Mastery 216 (1/2/3, Wizard-only). Class eligibility is derived from
altadv_vars; wizard max trained ordinary crit chance is 16%.
Direct healing uses Healing Gift 19 (3/6/10) and Advanced Healing Gift
147 (2/4/6). Normal DoT ticks use a separate chance pool, not DD AAs.
Special heals/HoTs, taps' healing component, special damage abilities,
procs, target-specific effects, and exceptional server logic are excluded.

Server calculation reference: SecretsOTheP/EQMacEmu zone/effects.cpp
(GetActSpellDamage, GetActDoTDamage, GetActSpellHealing) and server spell
bonus handling. Data reference: supplied October 25, 2026 Quarm SQL snapshot
(3934 spells_new rows, altadv_vars and aa_effects). No spell rows contain
critical chance SPAs 273, 274 or 294 in that snapshot. The Mac client's
spell attributes are one byte, so those IDs cannot be read reliably from
the live client. Beta 10 therefore does not pretend to dynamically query
equipment or buff crit effects; those contributions are assumed zero for
the verified snapshot and the UI is labeled as an estimate. The latest
live database might differ; verify again with a newer dump before claiming
exact live odds. Existing damage, mana, cast, range, and focus previews are
unchanged. Critical damage multiplier and resist-adjusted damage are not estimated.

### Discipline window
The window should reopen after zoning when enabled, retain its saved
per-character position (clamped to screen), and stay hidden after explicit
Hide or /disctimers off. Reuse deadlines remain unchanged. Active durations
are still cleared on zone entry as in Beta 9; they are local estimates.

### AA regeneration correction
Use current database Mac AA IDs 225 (Innate Regeneration) and 224
(Mental Clarity), with legacy IDs 14 and 22 as fallbacks. Use the larger
of the two reported ranks, never sum them. With 3/3 Innate Regeneration
and 7 worn regen, expect Regen Total 10, Gear 7/35, AA 3, Buff 0.

### Test checklist
- Wizard Strike of Solusek: with all applicable crit AAs and INT/DEX both
  at or above 255, expect 18.41% (AA 16%, innate second roll 2.87%).
- Magician/Enchanter/Necromancer: no Wizard innate component; only
  applicable trained AA direct crits. Compare direct damage and DoT tooltip.
- Cleric: verify direct heal chance with Healing Gift ranks.
- On warrior, enable the discipline window, move it, zone, verify position,
  visibility and reuse; hide it, zone again, confirm it stays hidden.
- Check Regen and FT AA values against the AA window.
- Linux portable calculation tests all pass; Windows MSVC build and live
  EverQuest validation still required.

## Beta 11 — additional combat stat labels

Upgrade from Beta 10: build and replace Zeal.asi; copy both
EQUI_ActionsWindow.xml and zeal_actions_tabs.tga from the optional
Beta-output/Custom-UI/NillipussUI_1440p directory into your active skin.
Back up the original XML first. The new texture preserves the original four
tab icons on distinct active and inactive blue backgrounds. The window
remains 156 x 274, Camp/Sit/Walk remain in their previous positions, and
the native main Actions page shows Bonuses, and Mod2 is the second top-level tab. Bonuses
shows FT/Regen/Haste/ATK for mana users and ATK/Regen/Haste/DS for
non-mana classes. The Mod2 page shows all eight raw gear stats (zeroes
included to preserve stable positions) and combined DS. No discipline files
changed from Beta 10. These are optional personal UI files, not upstream PRs.

The legacy client's rendering of the reordered top-level tabs and the compact text
spacing need in-game verification; the supplied XML and custom TGA are
statically validated only. If it fails to load, restore the backed-up XML;
the DLL can still be tested independently. Client-native tab selection is
used; persistence across zoning/login is not explicitly implemented.

| EQType | Value |
| --- | --- |
| 163 | Effective raw bonus ATK (worn capped + spell) |
| 164 | Raw worn ATK / 250 cap |
| 165 | Spell ATK contribution |
| 166 | Estimated effective combined damage shield |
| 167 | Raw equipped damage shield (worn spell + transmitted mod2) |
| 168 | Active spell damage shield contribution |
| 169 | Raw shielding / 35% |
| 170 | Raw spell shielding / 35% |
| 171 | Raw stun resist / 35% |
| 172 | Raw strikethrough / 35% |
| 173 | Raw accuracy / 150 |
| 174 | Raw avoidance / 100 |
| 175 | Raw combat effects / 100 |
| 176 | Raw item DS / 30 |
| 177–181 | Class-aware first row name, total, gear, AA, buff (FT or ATK) |
| 182–186 | Class-aware second row name, total, gear, AA, buff (ATK or DS) |

Mod2 labels reuse the existing Zeal get_mod2_totals() helper and display
raw values even over cap, with the configurable cap highlight color.
Caps are Quarm-era reference defaults, not server-transmitted caps;
compare against /say #mystats for authoritative effective results.


The ATK row is raw bonus offense, not the native Displayed ATK stat. It
uses original client total_item_spell_affects and total_spell_affects
(SPA 2), matching the existing Zeal get_offense calculation, including
the transfer of 100 ATK from spell to worn for the Primal Avatar proc
(spell 2434 / 0x982). The worn amount is shown before applying the 250 cap.
Example: 45 worn + 41 spell = 86 raw bonus ATK; on Swinginblade's server
#mystats sample with 45 worn and 0 spell, expect 45 total, 45/250, 0, 0.
Native Displayed ATK remains unchanged (1263 in that sample).

DS uses client negative SPA 59 totals converted to ordinary positive
damage shield points, plus the direct equipped DS mod2 field. The
reference server default item DS mod2 cap is 30; worn spell DS and active
spell DS are separate from that mod2 cap. Raw gear column includes both
item sources; effective total caps only the mod2 part. This is a local
estimate; DS stacking/sign handling and nonzero shields need in-game
comparison against #mystats. Reverse damage shield, damage shield
mitigation, special/hidden effects and unverified AA contributions are
excluded. The AA column for these new rows is static 0 (no separately
modeled direct passive ATK/DS AA effects in the reference era).

/labels bonuses now also reports raw ATK and the DS breakdown, including
the separate mod2 amount and cap. The user can manually run #mystats
to compare server values; Zeal does not send that command or parse its
chat reply. #mystats haste includes base 100 (e.g. 161 = 61% bonus haste),
and its HP regen value includes native/racial/posture amounts not shown
in the bonus-only UI table. No attempt is made to change those definitions.

References: original Zeal game_functions.cpp get_offense and
get_mod2_totals; legacy client field definitions; Quarm October 25 2026
database (ItemATKCap=250, Vengeance/Aura of Battle SPA 2, DS SPA 59);
https://github.com/SecretsOTheP/EQMacEmu/blob/main/common/ruletypes.h
(ItemATKCap=250 and default ItemDamageShieldCap=30). Full current server
bonus implementation could not be fetched here. Compare to live server
diagnostics rather than assuming exact current behavior.

Validation: all five portable C++ test suites passed and custom XML parsed
and checked. Full Windows build and live UI behavior still need verification.
PR #3 published earlier does not include these new additions.

## Beta 12 — direct critical damage ranges

Below the existing critical chance line, display AA critical damage and
innate wizard critical damage separately when applicable. The archived
EQMacEmu revision 82da144586d2761ec8a64ca47226cfd658739c8a
(zone/effects.cpp) uses ordinary critical base-damage bonuses of 33%, 66%
and 100% with SCF I–III, and 1–50% innate wizard bonus. Focus damage is
added separately, not multiplied. With 2740 base damage and 30% gear
focus, SCF III gives 5507–6302 AA and 2794–4932 innate critical damage.
These ranges exclude resists and target effects; they are not predicted
guaranteed hits. Unsupported/uncertain focus, multiple HP effects, lifetaps,
SK Soul Abrasion, special AA attacks, DoT and heal critical sizes are omitted.
The latest Quarm effects.cpp was not retrievable; validate the formula
against the live server before proposing a follow-up to PR2.

Total haste (EQType 160) now uses the configured highlight color if normal
haste reaches its level-dependent cap, even with overhaste. Overhaste alone
cannot trigger highlighting. Existing UI XML and textures are unchanged.

Upgrade from Beta 11: replace only Zeal.asi after building this package.
No UI changes required. All five standalone C++20 test executables passed;
Windows build and game rendering still need user verification.

## Beta 13 — focus level limits and warnings

Source verified on December 19, 2026, public Quarm HEAD
`f574ce09a70f2024332c8fe9eafbf405fc3e6838`:
- https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/spell_effects.cpp#L4080-L4425
  (Mob::CalcFocusEffect, SE_LimitMaxLevel, final scaled value)
- https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/spell_effects.cpp#L4430-L4600
  (Client::GetFocusEffect, item and buff focus selection)
- https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/effects.cpp#L297-L327
  (Client::GetActSpellCost, specialization and SCM)

For normal spells (not NPCs, clickies or recourses), the server compares the
spell's required level for the caster's class to the focus level limit.
At or below cap, no decay. Above cap: base2 <= 0 means no focus; positive base2
subtracts that percentage per level from a 100% multiplier. If below 1%,
reject. The final focus percentage is integer-truncated after multiplying
the selected roll by the multiplier. This matters because a degraded random
roll may be zero and the strongest focus is selected by its scaled maximum.
Item and buff focus are tracked separately as before.

The old Mac client exposes base and max, not the server's separate base2.
The user's October 25, 2026 database backup (spells_new, 3,934 rows) had
175 level-limit slots on spells with the supported focus attributes 124,
125, 127, 128, 129 or 132. All 175 had effect_limit_value (base2) = 0.
78 of those limits are below 65 and can be exceeded by a normal PoP spell.
Beta 13 includes those verified values, keyed by focus ID, slot, cap and
primary effect/value. A changed visible record or an unknown focus ID is
still unverified above its cap. An invisible server-only change to base2
cannot be detected without a new database export; current public source is
verified, current deployed Quarm database is not. Positive decay math is
covered by synthetic tests, not represented as current Quarm data.

Test on Mozis:
- Divine Light (1519), CLR 53, base mana 350, with Silver Dragon Tattoo
  (Mana Preservation II, 2343: 10%, cap 44, base2 0, excludes Complete
  Healing): no MP II reduction, no yellow warning. Specialization/SCM
  remains. Example with 200 Alteration specialization and SCM 0: 311 mana.
- Superior Healing (CLR 34) should receive the 1–10% mana focus.
- Complete Healing (CLR 39) must remain excluded from MP II.
- Remove/re-equip the tattoo: Divine Light mana preview should not change;
  the eligible lower-level spell should change unless another stronger
  eligible focus is equipped.
- Verify Improved Healing IV from Vambraces of Vengeful Fury is unchanged.
- On Anarky, verify Strike of Solusek with gloves/boots and with/without
  Rizlona. The existing mana, cast, damage and crit ranges should be unchanged.
- A genuinely unsupported focus now displays its actual client spell name,
  or its spell ID if the name is unavailable. Unknown mana focus retains
  known specialization/AA-only cost, explicitly labeled as partial.
- All five standalone C++20 test programs passed on Linux; full Windows
  release build and live in-game validation are pending.
- Only Zeal.asi changes from Beta 12; UI assets are byte-identical.


## Beta 13 revision — Total Damage and Total Healing

- Ordinary DoT/HoT totals are printed after spell effect lines and before crit
  information. Base values use the client-calculated magnitude at the caster's
  level times the displayed base duration. Adjusted values use the same
  displayed duration estimate and color as the existing spell focus preview.
- For detrimental CurrentHP ticks, the adjusted estimate uses the existing
  per-tick damage focus bounds (including zero minimum for a degraded roll).
  For HealOverTime (SPA 100, e.g. Celestial Healing), magnitude is not increased
  by Improved Healing or instant-heal AAs. Positive CurrentHP stat regeneration
  is not treated as a HoT.
- Mixed instant and periodic spells (e.g. Bane of Nife) are labeled DoT only
  or HoT only; SPA 79's upfront effect is excluded. Unsupported variable
  tick formulas, random formula 123, special taps and special duration cases
  are skipped. If relevant focus is unresolved the base total is shown but
  the adjusted total is withheld.
- These are nominal tooltip-duration, per-target estimates. The current
  server can add a tick during application or adjust durations in a zone;
  exact observed totals also depend on resists, crits, overhealing and early
  expiration. Do not interpret the estimate as guaranteed damage/healing.
- Source: same pinned Quarm revision as above, zone/spell_effects.cpp
  DoBuffTic (SPA 0 and 100), zone/effects.cpp GetActDoTDamage and
  GetActSpellHealing (hot parameter), and zone/spells.cpp CalcBuffDuration.

Examples:
- Celestial Healing at 180/tick for four ticks: Total Healing 720.
  With eligible 25% duration focus: Total Healing 720 (900).
- Example 200/tick DoT for 12 ticks: Total Damage 2400.
  With 25% duration and 20% damage focus: Total Damage 2400 (3030-3600).
- Unfocused amounts remain white; adjusted estimates use /spellfocus color.
- All five standalone C++ tests pass, including the new periodic calculations.
- Windows build and in-game validation remain pending. No UI files changed.

## Beta 14 — targeted illusion duration

Quarm public HEAD verified Dec 19, 2026, revision
f574ce09a70f2024332c8fe9eafbf405fc3e6838:
- common/spdat.cpp IsPlayerIllusionSpell: only ST_Self illusion spells
  qualify for the special player illusion classification.
- zone/spells.cpp CalcBuffDuration: ordinary beneficial reinforcement is
  applied first, followed by the special one-hour minimum for qualifying
  self-only illusions. Actual self-cast illusion persistence and server/zone
  overrides can differ from the nominal duration preview.
- Night's Dark Terror (3241) is ST_Target (5), duration 120 ticks. The
  October 25 database shows Zephyr of Brell (2305) grants 20% duration,
  caps level at 65, requires beneficial spells of at least 8 ticks and
  excludes Complete Heal and Divine Aura; NDT meets these restrictions.
- Expected: 120 ticks without modifiers, 144 ticks with the shawl alone,
  216 ticks (21m36s) with Reinforcement III, Reinforcement Mastery and
  the shawl. This is the nominal displayed duration, not a prediction of
  any server extra tick or target-specific persistence.
- Self-only illusion previews remain suppressed. Unknown focus restrictions
  remain unverified. The periodic total feature is unchanged.
- All five standalone tests passed. Windows compilation and in-game
  validation pending. Only Zeal.asi needs replacing from Beta 13.

## Beta 15 — self-only illusion minimum and formula duration

Verified against Quarm revision f574ce09a70f2024332c8fe9eafbf405fc3e6838:
- common/spdat.cpp IsPlayerIllusionSpell and IsBuffSpell.
- zone/spells.cpp CalcBuffDuration: apply reinforcement, then one-hour
  minimum when qualifying self-only illusion has raw DB duration >= 100
  ticks, except Minor Illusion (287), Illusion: Tree (601), or bard song.
  Minimum applies only if duration is positive and below 600 ticks;
  longer durations are retained. If Illusion Persistence applies, self
  duration is instead overridden to 10000 ticks.
- zone/spell_effects.cpp ApplyDurationFocus, CalcFocusEffect: apply focus
  after the above. LimitInstant and generic DoT focus restrictions still
  inspect raw buffduration.
- zone/effects.cpp GetAACastingTimeModifier: Quick Buff, Deftness and
  Quick Damage still inspect raw buffduration.
- zone/bonuses.cpp IllusionPersistence; October 25 database aa_effects
  confirms SPA 238 on Permanent Illusion (server AA 158, client eqmacid 55).
  Beta models the trained AA for self-only spell previews. It does not
  predict active Project Illusion on other targets, server-only modifiers,
  or future item/spell-based persistence effects. The targeted ordinary
  duration estimate is explicitly other-target when the AA is trained.
- IsBuffSpell uses nonzero duration formula, not nonzero raw duration.
  Boon of the Garou (1474) has formula 7 and raw duration 0 but calculates
  65 ticks at level 65. Separate raw and computed duration values so it
  can receive reinforcement and Zephyr of Brell. This also corrects
  duration-based classification of other level-scaled spells.

Expected results with Reinforcement III, Reinforcement Mastery and
Zephyr of Brell (+20%), assuming no Permanent Illusion AA:
- Air Elemental (597), Froglok (3063): 360 -> 540 -> 600 -> 720 ticks.
- Scaled Wolf (3586): 720 -> 1080 -> 1296 ticks (2h9m36s).
- Boon of the Garou (1474): 65 -> 97 -> 116 ticks (11m36s).
- Night's Dark Terror (3241): 120 -> 180 -> 216 ticks (21m36s).

These are nominal tooltip estimates. Actual server ticks may differ due
to the application tick or zone modifiers. The self-cast label distinguishes
ordinary self illusion from projected casts. The AA override is synthetic-
tested, not live-tested. All five standalone C++20 test suites passed.
Windows compilation and live testing remain pending.

## Beta 16 — illusion item click tooltip

Same public Quarm source revision f574ce09a70f2024332c8fe9eafbf405fc3e6838:
- zone/spells.cpp CalcBuffDuration applies reinforcement and the qualifying
  self-only illusion minimum to client item casts as well as memorized spells.
- zone/spell_effects.cpp ApplyDurationFocus and CalcFocusEffect use separate
  class spell level / Character:ItemCastsUseFocus rules. The rule defaults
  false in common/ruletypes.h; live overrides cannot be inferred from the
  tooltip. Mana and spell haste focus do not apply to item casts.
- Click-effect tooltips use the existing displayed effect casting level
  and the verified self-cast duration calculation, without any assumed
  equipment/buff focus. The adjusted value is explicitly marked
  "before focus". Permanent Illusion AA, if trained, is included.
- Scope: self-only illusion clicks, not procs, worn effects, spell scrolls,
  targetable buffs, ordinary click focus, or projected illusions.
- Guise of the Deceiver, Illusion: Dark Elf (590): 360 -> 600 ticks (1h)
  on a warrior. No class spellbook eligibility needed for the preview.
- All five standalone C++20 tests pass; actual Windows build and live
  testing remain pending. Only Zeal.asi changes from Beta 15.

## Beta 17 — duration display cleanup

- Hide the yellow level-specific tick count only when it equals the fixed duration
  already shown in the tooltip. Retain it for level ranges or actual differences.
- Blue adjusted spell and item illusion durations are unchanged, as are the
  duration calculations, all other spell effect lines, and personal UI assets.
- Standalone C++20 tests cover exact matches, differing ticks, range endpoints,
  unrecognized duration formats and instant effects. Windows build/live testing pending.
- PR branches remain untouched.

## Beta 18 — raid Warrior Defensive tracker

### Installation and commands

- Cumulative Beta 17. Build using Build-Beta.ps1. Replace Zeal.asi and merge
  both new XML files from Beta-output/uifiles/zeal: EQUI_ZealRaidDefensive.xml
  and big_xml/EQUI_ZealRaidDefensive.xml. The existing discipline row texture
  and XML remain required. No changes to personal Actions/target/hotbutton UI.
- /zeal version should contain raiddefensive-beta18.
- Each participant joins the SAME channel (default Zeal; /join Zeal), or
  chooses a raid-specific channel with /raiddef channel <name> and joins it.
  No automatic join and no raid/group/chat messages unless explicitly enabled.
- /raiddef on enables reporting and shows the window. /raiddef hide or the
  Hide button hides only the window; /raiddef show opens it. /raiddef off
  stops all tracker reporting and hides it. /raiddef toggles visibility.
  Enable on the observing character and on each warrior that will report.
- /raiddef sync or the Sync button requests currently known timers. This
  is optional and user-triggered; there is no polling/heartbeat chat traffic.
- Window displays all raid warriors by name, including out-of-zone players
  from the existing raid roster. 11 rows/page with Prev/Next (up to 72 members).
  Active is blue, cooling down orange, Ready green, Unknown gray. Warriors
  below 55 are N/A. Position, visibility, channel and enable state are
  per-character settings. Raid roster estimates are session-only.

### Timer and messaging behavior

- Reuse the existing server-confirmed OP_DisciplineChange observation
  (0x41f2, 4 bytes) and existing personal discipline tracker. No hotkey
  interception, automatic discipline activation, or server modification.
- Warrior Defensive ID 3: at L65 nominal 180-second active duration and
  630-second reuse (10:30). On the verified common lockout configuration,
  other confirmed disciplines also affect Defensive; announce their actual
  shared reuse rather than wrongly showing Ready. The existing
  /disctimers groups setting controls which disciplines share that timer.
  Quarm's October snapshot has groups off; current server rule is not
  queried by the client. Configurations must agree across participants.
- The opted-in warrior sends one versioned text message per observed
  relevant activation, e.g. ZEAL_RD1 Defensive 630 180 (reuse and active
  seconds remaining), or ZEAL_RD1 Lockout 468 0. Echo is ignored because
  local state comes directly from the personal timer. No unsolicited
  periodic messages. Sending is deferred to the main loop, only in raid
  and on a joined configured channel. Received activation messages remain
  visible in that channel.
- Sync broadcasts ZEAL_RD1 Sync. Participating warriors with known
  personal timers respond once with ZEAL_RD1 Status <reuse> <active>
  after a 1–5s stagger. Requests and replies are each limited to once per
  30s per client. Valid incoming Sync/Status messages from the same raid are
  hidden locally, but nonparticipants may see them.
- Receivers identify the sender from the server-provided chat prefix, not
  the payload, and check channel slot, own raid membership, sender roster
  membership/class, message version/type, and bounded integer values.
  These are ordinary channel messages, not authenticated server cooldowns;
  a participating warrior could manually send inaccurate data.
- Unknown is deliberate for members lacking an observed event or sync
  reply. Ready is an estimate, not a guarantee. A reported ready state
  went stale 15 minutes after the estimated reuse deadline in earlier betas;
  Beta 29 removes this expiration. Request Sync if the status needs verification. Remote timers use local monotonic time, so clock synchronization
  is not required. Leaving the raid removes the roster state; a detected
  channel disconnect clears remote timer estimates. Zoning retains data
  when raid identity and channel remain available. Local active durations
  are cleared by the existing tracker on zoning/death; remote estimates may
  remain active until expiry or sync. Packet loss, missing clients, manual
  resets and unobserved changes can invalidate estimates.

### Test checklist

- Join a raid on Swinginblade, /join Zeal, /raiddef on. Verify roster
  matches raid warriors; own status matches /disctimers. Start Defensive
  once: active about 3:00/reuse 10:30 at 65, one announcement visible.
  A rejected /disc must not broadcast. Check a shared lockout discipline
  when available. Do not use disciplines solely to test during a live fight.
- With a second opted-in character in the same raid and channel, verify
  remote state and countdown without needing to target the warrior or be
  in the same zone. Sync from observer when the warrior is on cooldown
  or Ready; verify one reply, no repeating messages. Nonparticipants
  remain Unknown. Sync again after 30s to verify current estimates.
- Verify new raid members, leaving, paging, Hide vs Off, zoning, and
  per-character position/enable settings. Other raid members' chat,
  ordinary Zeal messages, invalid protocol data and non-warrior reports
  must not affect timers.
- All six standalone C++20 tests passed in Linux; both XML variants
  parsed with unique item names and resolved pieces. Full Windows build,
  client XML parsing and multi-client chat delivery not yet tested.

## Beta 19 — raid tank rotation and Area Taunt

- Cumulative Beta 18. Build with Build-Beta.ps1. /zeal version should contain
  tankrotation-beta19. Merge updated EQUI_ZealRaidDefensive.xml in both normal
  and big_xml folders. Existing texture unchanged. Your personal Actions UI
  is unchanged. No PR branch changes.
- The window is now titled Raid Tanks. Click a numbered warrior name to
  select/highlight and target that player in the current zone. Selection for
  ordering still works if the player is out of zone; no target is changed in
  that case. Up/Down (or /raiddef up and /raiddef down) move the selected
  warrior one slot, across pages if necessary. /raiddef resetorder restores
  alphabetical order. The order is saved per character in zeal.ini, not
  broadcast. Joining warriors not previously ordered appear at the end;
  saved absent names are retained up to the 72-member raid limit.
- Defensive displays active / reuse in blue while Defensive is active,
  then reuse remaining in orange. AE Taunt is independent. Ready is green;
  Unknown and N/A are gray. The remote ready state expires as in Beta 18.
- Verified against EQMacEmu Quarm source (SecretsOTheP/EQMacEmu main):
  zone/aa.cpp Client::SendAATimer/SendAATimers and ResetSingleAATimer,
  common/patches/mac.cpp OP_AAAction encoding, Mac opcode configuration and
  UseAA_Struct, plus altadv_vars and aa_actions. Area Taunt (server AA 259,
  client AA 110) is level 59, 900 seconds base; Hastened Instigation
  (server 489, client 163) reduces it by 10% per rank: 15:00, 13:30,
  12:00, 10:30. No faster Defensive AA is assumed.
- Listen for the 12-byte incoming OP_AAAction timer (0x4214 client hook),
  validated ability, marker, sizes and timestamps. Server starts the timer
  with begin=end; zone/login sync includes original start and current time.
  Zero begin means ready. Read local AA rank; track countdown with monotonic
  time. It is an estimate based on the verified server formula, not a query
  of live server rules. If rank changes mid-cooldown, estimate can change.
  Local AA timer packets are observed even when raid tracking is disabled;
  no messages are sent unless enabled and in a raid with a joined channel.
- Area Taunt start: ZEAL_RD1 AETaunt <reuse> 0; sync/reset:
  ZEAL_RD1 TauntStatus <reuse> 0; untrained: ZEAL_RD1 TauntNA 0 0.
  No periodic broadcast. Missing AA timer or nonparticipating warrior
  remains Unknown; under-level or known untrained is N/A. Sync requests
  both cooldowns with the existing rate limit and staggered replies.
- Nearby fallback uses incoming server OP_FormattedMessage (0x4236 client
  hook), verified string ID 1050 and name argument for Defensive, plus
  applicable shared discipline lockouts (zone/effects.cpp CastDiscipline,
  zone/string_ids.h). Only raid warrior names and recognized IDs are used,
  not arbitrary /emote or text. The server broadcasts nearby (50 units in
  the checked source). No relaying of another player's emote to the channel.
  Correlate nearby and chat reports to avoid restarting the timer on
  duplicates. Clear remote channel estimates when disconnected; retain
  locally observed estimates. This fallback is not available for Area Taunt.
- Test before PR: on Swinginblade join raid and /join Zeal; /raiddef on.
  Click names and verify actual game target, move one up/down, reset,
  hide/show and zone, relog to verify persistence. For Area Taunt verify
  rank-specific cooldown starts only when accepted and is independent of
  Defensive. Check that zoning preserves both timers. On another opted-in
  observer test Sync and activation delivery, then observe a nonreporting
  nearby warrior's actual Defensive activation; ensure no duplicate restart
  if they are also reporting. Verify Unknown for unobserved out-of-zone
  players and no unintended traffic. Use a safe non-raid-combat test moment.
- Six portable C++20 test executables pass, both raid XML variants have
  unique controls and resolved Pieces and draw templates. Full Windows
  MSBuild, EQ XML loader and packet delivery not verified in this environment.

## Beta 20 — per-row arrows and raid rotation permissions

- Cumulative Beta 19. Build using Build-Beta.ps1. /zeal version contains
  raidpermissions-beta20. Merge both revised EQUI_ZealRaidDefensive.xml
  variants from Beta-output/uifiles/zeal and the new zeal_raid_arrows.tga
  from Beta-output/uifiles/default. The normal raid window remains
  316 x 341, big 416 x 483 (roughly discipline-window size). No changes to
  personal Actions, hotbuttons or the discipline window.
- Click the up/down arrows immediately before a warrior's name to swap
  their rotation position, without changing the current game target. The
  first up and last down buttons are disabled. Click the name itself to
  target, as before. Read-only clients do not display either arrow.
- The bottom Edit button cycles modes ONLY on the actual raid leader:
  Edit: All (Everyone, default), Edit: Tanks (Leaders + Warriors), and
  Edit: Leads (Leaders Only). Alternatively /raiddef permissions everyone,
  /raiddef permissions tanks, or /raiddef permissions leaders. The leader's
  preference is saved per character. Mayhem guild officers and guild leader
  count as leaders. In Leaders + Warriors, all raid warriors also qualify.
  In Leaders Only ordinary warriors do not qualify. Others may still
  target and view the panel. Resetorder and command-based moves obey
  the same permissions. Only the raid leader sets the policy.
- The shared order is authoritative on the current raid leader's enabled
  Beta 20 client. All participating characters use the same channel. On
  connection or leader handover observers request the order once, or
  manually use Sync. The leader publishes snapshots of active raid
  warriors and the mode, with bounded sections and atomic assembly.
  Officer/warrior/everyone edit requests contain a name and a direction,
  never a claimed identity or claimed rank. The leader revalidates the
  sender against the current raid roster and selected policy and applies
  the move before publishing the updated order. Rate-limit edit requests,
  coalesce updates, and send at most one order chunk per second. An
  observer does not modify its local order until the leader's snapshot.
  Leader edits are immediate locally. No automatic target changes.
- The actual raid leader's name comes from RaidInfo::LeaderName. Warrior
  class is checked from the raid roster (including out-of-zone warriors).
  A Mayhem officer/leader is identified via a current in-zone player
  entity's GuildId and GuildStatus (rank 1/2 per verified EQMacEmu Mac
  guild rank definition); no claim from remote chat is trusted. Officers
  who aren't already authorized as a warrior or everyone must be in the
  same zone as the raid leader, and have a valid visible entity, for
  editing; otherwise the client is read only. This is not server-side
  authorization: other clients can modify their own UI, but participating
  clients accept order snapshots only from the known raid leader. If the
  raid leader uses an older Zeal or does not enable this tracker, shared
  editing is unavailable; the timer tracker still works.
- Test the three permission modes in a raid: leader, a Mayhem officer,
  warrior, and ordinary non-warrior. Make sure only authorized roles see
  arrows, and click names while read only. Verify leader mode change,
  follower request and authoritative order synchronization with multiple
  beta clients; check the target doesn't change when moving rows; test
  unauthorized commands, new joiners, leader transfer, zoning, channel
  disconnect and rejoin. Verify manual Sync repairs a missed snapshot.
- All six portable C++20 test executables passed. Both XML variants have
  matching control references and non-overlapping arrow/name/stat columns.
  Full Windows build, actual guild status values, chat delivery and
  in-game XML loader remain to be tested. No PR changes.

## Beta 21 — guild-neutral permissions, tag channel and suppression (revised)

- Cumulative Beta 20. /zeal version contains raidlocal-beta21-r2. This revised
  package includes the tag-channel, row-click and tag-suppression fixes.
- No fixed guild name or ID. Leaders means the actual raid leader plus the
  guild leader/officers of the raid leader's current guild, checked by
  GuildId and rank 1 or 2. Fail closed when the necessary in-zone entities
  or guild IDs are unavailable. The raid leader needs no guild to edit.
- Reuse NameplateTagChannel and send only on its joined Zt channel while
  in a raid. No separate tracker channel, global Zeal channel, or automatic
  join/leave. Use /tag join or /tag channel for configuration; /raiddef
  channel reports the connection. Local timers and nearby observed emotes
  still work without a tag channel. Channel changes clear remote estimates
  and order assembly, then request the new leader's snapshot.
- Shared editing arrows appear only when connected and authorized.
  The raid leader needs an enabled participating beta client to publish
  the order. Separate raids sharing a guild Zt channel cannot modify each
  other's local state.
- Existing /tag suppress on hides validated raid tracker messages on the
  configured joined tag channel, including activation, sync/status, order
  and local echoes, even if /raiddef is disabled. /tag suppress off allows
  display. Processing and transmission are independent of suppression.
  Older clients may still display these messages; hide the joined channel
  from visible windows on those clients if needed.
- Disable the decorative row background button, defer name clicks and
  redraw until the main loop, and use get_self() for self targeting.
  These are proposed fixes for disappearing row text; live behavior
  remains to be verified.
- From Beta 20, rebuild and replace Zeal.asi only. Both XML files and
  the arrow TGA are unchanged. No additional INI settings required.
- Test guild permissions, tag channel connection and changes, click-to-
  target including self, both suppression settings, sync, activation,
  rotation, and disabled-tracker observers. Six portable C++ tests passed;
  Windows compilation and multi-client live behavior remain unverified.
  No PR changes.

- Local-only testing: /raiddef local on blocks every tracker transmission
  and ignores remote reports; /raiddef local off restores sharing. The
  setting is global, persists across zoning/restarts/characters, and starts
  ON by default for this test package. /raiddef local reports the mode.
  The roster, local timers, targeting and nearby observed discipline
  emotes continue working. Shared editing is disabled; Sync only refreshes
  the local roster. No unrelated nameplate tag messages are affected.
  Switching mode discards queued tracker traffic; existing local emote
  estimates are preserved. Test both modes on an actual raid.

- Local-only test editor: Anarky and the actual raid leader can use the
  arrows, reset the local rotation and change the local edit-mode button
  while in a raid. Private edits are in memory only; they never modify
  shared settings or publish to the channel. Switching modes discards
  the private edits. Normal shared permissions are unchanged. The
  character-name exception is temporary for this test, not upstream code.

## Beta 22 — earlier local tank availability checkpoint (superseded by consolidated Beta 22)

- Cumulative Beta 21 Local Test R2. /zeal version contains raidavailability-beta22.
- Reuse the same entity-manager check as Raid Bars for each displayed warrior.
  Grey names and timer values if no living player entity is available in the
  local zone, including a corpse or a player in another zone. Normal colors
  resume when that player entity is present again. Do not claim confirmed
  death simply because a player is missing.
- This is display-only. Tank rotation, cooldown estimates, selected row,
  edit permissions and local-only mode are unchanged. Authorized arrows
  remain usable for unavailable tanks. Missing players cannot be targeted.
  No new network messages and no full entity-list scan.
- In the earlier availability checkpoint, only Zeal.asi needed updating. The consolidated Beta 22 below also requires XML and texture updates. Portable tests pass; full Windows compilation and live
  entity visibility/zone transition behavior are unverified.


## Beta 22: natural HP regeneration and Base column

- EQType 187 displays base HP regeneration per six-second tick; EQType 158
  and /labels bonuses include it in the existing regen estimate. Uses
  EQMacEmu zone/client_mods.cpp, Client::LevelRegen and CalcHPRegen.
- A level 65 Iksar/Troll has 18 standing / 24 sitting; other races have
  7 / 10. Level 61 Iksar/Troll has 14 / 20. The worn cap applies only to
  gear. Base is recalculated with the existing 250ms snapshot cache.
- Reads race from character profile, stance from the player, stationary
  mount and attack state, hunger/thirst and Monk feign state. Test racial
  illusion behavior and real client stance/mount transitions in game.
- The existing buff estimate counts positive HP regen, not net HP changes
  from detrimental effects such as Lich or DoTs. ATK/DS/haste unchanged.
- Optional NillipussUI Actions XML is now 196 x 274 (previous 156 x 274).
  Base sits between Total and Gear; rows without a base component show a dash. Copy the
  matching Custom-UI/NillipussUI_1440p/EQUI_ActionsWindow.xml when testing;
  existing UI window placement/settings may need adjustment.


## Beta 22: base mana regeneration

- FT Total now means total estimated mana regenerated per six-second tick.
  EQType 188 shows the natural/meditating portion for mana users and a dash
  on the contextual ATK row for non-mana classes. EQType 159 adds Base to
  the existing capped gear, AA and buff contributions.
- Server CalcManaRegen: standing 1, sitting/stationary mount 2, meditation
  replaces sitting regen with 3 at skill 1 or 4 + effective skill / 15
  (integer division). Bards cannot meditate. Levels 62 and 64 each add one
  even while famished. No mana pool means zero total.
- Worn Meditate modifiers use Quarm Mac item packet SkillModType/Value;
  equipped skill modifies trained skill by percentage, capped at 252.
  Multiple positive modifiers do not stack. Unavailable skills remain zero.
  No additional focus bonus is applied after the cap on current server rules.
- /labels bonuses reports trained, worn modifier and effective Meditate.
  Client-side skill and mount state are estimates to validate in game;
  specially handled mana-regen
  effects (e.g. Donal's residual Complete Heal buff) remain unmodeled.
- References: EQMacEmu zone/client_mods.cpp (CalcManaRegen),
  zone/client.cpp (GetSkill, HasSkill), zone/bonuses.cpp (CalcItemBonuses,
  AddItemBonuses), common/patches/mac.cpp (Mac item serialization).


### Beta 23: New Game+ and hidden mounts

The Oct 25 Quarm skill_caps table for all classes is mirrored for Meditate.
Clamp retained trained skill to the current class/level cap before worn
skill modifiers (client does not expose a verified highest-level field).
Level 12 Necromancer: trained 252, effective 65, Base 8 meditating.
The server's highest-level logic is inferred from the retained above-cap
value; a custom server with different skill caps may differ.
Active summon-horse buff (SPA 113) is an estimate of mounted status when
the mount model/entity is absent. Use mount velocity if visible, otherwise
player velocity; only horizontal movement is checked (not vertical drift or
nominal run speed). The server evaluates eligibility at the regen tick, while
the UI samples its local state every 250ms. Moving or auto-attacking does not qualify as stationary
mounted regeneration. This fallback reflects the user's observed hidden
mount regen; buff alone is not authoritative server state. /labels bonuses
shows level cap, mount entity, buff and regen posture for diagnosis.

### Beta 23 UI changes

- Explicit FR/CR/MR/PR/DR labels on the first tab.
- M2 (second tab) displays only eight existing Mod2 values, with more spacing.
  Primary stats, AC, ATK, resists and separate Total DS are removed from M2;
  Item DS remains. The window and first-tab layout are unchanged by this edit.
- Raid Main Tanks: rounded native resize border and ALL/War toggle text;
  corrected legacy XML declaration quoting.

### Pending next beta: four permission modes

The four edit modes apply to drag-and-drop, arrow/command moves, reset and
yellow-tag controls. Viewing and targeting are independent of editing.

| Command argument | Button | Authorized editors |
|---|---|---|
| everyone | Edit: All | All raid members (default) |
| tanks | Edit: RL+O+W | Raid leader, verified officers of the leader's guild, warriors |
| leaders | Edit: RL+O | Raid leader, verified officers of the leader's guild |
| raidleader | Edit: RL | Raid leader only |

Use /raiddef permissions followed by the argument, or cycle the Edit button.
Only the actual raid leader changes the shared policy. Local-only mode no
longer privileges a named character. Any raid member may select a private
local test policy and reorder if that policy permits their role. Nothing is
broadcast or copied into the shared order when leaving local-only mode.
Existing numeric permission values 0–2 remain stable, and mode 3 is appended.
All participating clients need the updated tracker for the new fourth shared
mode, as older receivers reject mode 3 snapshots.


## Beta 24 additions
- /raiddef debug on|off: session-only local tracker diagnostics; default off.
- /raiddef local on remains the default and prevents sending; debug is independent.
- Raid tracker outgoing transport is now ZT: followed by the existing ZEAL_RD1
  or ZEAL_RTO1 payload. New clients consume both envelopes and legacy messages.
  All participating testers need Beta 24 for two-way synchronization.
- /tag suppress on uses existing tag suppression; older Zeal builds without the
  generic prefix patch may display the traffic. No global Zeal channel.
- /disctimers: normal and big XML now resize horizontally/vertically by edges or
  corner, with aligned columns and per-character size/position persistence.


## Beta 25 — alternate raid transport and verified window clipping fixes

- /raiddef rsay on|off: raid-chat transport (default on).
- /raiddef channel on|off: original Zt channel transport (default off).
- /raiddef local on: master no-transmit/no-remote-update switch, regardless of
  transports; /raiddef local off enables selected routes. Fresh default off;
  prior saved local-only preferences remain respected. Tracker itself defaults off.
- Both routes may be enabled for compatibility; cross-route duplicate reports
  are ignored. If both are off, tracker works locally.
- The raid-chat envelope uses the older ZEALTAG format with an intentionally
  missing target (name 0, id 0), not a selected entity. Legacy tag filtering
  should hide it with /tag filter on and /tag suppress on, without applying a
  tag. Confirm with stock clients before using in a live raid.

- Both timer windows use their real drawable client rectangle; the Beta 24 hotfix was verified in-game.
- This section supersedes earlier beta defaults and transport instructions.

## Beta 26 — Sync traffic reduction
- Default Sync2 requests carry the known order revision; one combined report per tank
  replaces up to three routine status messages. Unknown values are not confirmed.
- Local cooldown and observed raid-wide Sync cooldown both remain 30 seconds.
  Ready/activation and DI changes are still sent separately as needed.
- Leader snapshots use a stable revision for unchanged data; request missing or stale
  orders, and publish the complete rotation regardless of the War/ALL display.
- /raiddef sync legacy requests Beta 25-compatible individual responses; old incoming
  messages still work. Standard Sync will not solicit Beta 25 clients.
- Windows build and live multi-client tests pending.

## Beta 27
- Class colors for tank names: Warrior white, Paladin pink, Shadow Knight dark red.
  Unavailable grey and selection/drag highlights remain; timer colors are unchanged.
- Yellow tags are independent of rotation permissions and order synchronization.
  Local-only mode does not broadcast; available raid tanks only.
- Paladin and shadow knight Defensive/AE Taunt cells remain N/A; DI remains tracked.


## Beta 28 — automatic raid timer recovery
- Queue staggered Sync2 on shared transport connection (including raid join or tracker enable), reconnection, and zone entry. An accepted incoming Sync cancels the redundant queued request; a successful request schedules the local tank's combined report as before.
- Maintain a 30-second request/reply cooldown; defer one coalesced response when requests arrive during the reply cooldown. No polling broadcasts or new transport formats.
- No transmission while local-only, disabled, disconnected, or outside a raid. Unknown timer fields remain unknown. No XML or range-label changes.
- Validate with two or more Beta 28 clients in-game, including rapid joins, zoning, transport restoration, active cooldowns, and local mode.
- Raid-only transport revision: removed tracker Zt send/receive paths, channel and rsay commands, and cross-transport deduplication. Raid chat is the sole route for timer/order reports and tracker yellow tag broadcasts. Existing generic Zeal tag channel functionality is unchanged. The master local-only preference remains; previous explicit raid-chat OFF migrates to local-only once.

- Local tank display remains available outside raids, with no raid sharing or rotation editing.
- Native argument-free `/disc` status verifies the shared warrior cooldown on eligible raid entry, zone recovery and explicit Sync, limited to once per 30 seconds; manual local checks still work without a raid. The active duration is not inferred from a cooldown.

## Beta 29 — diagnostic logging, AssistBar percentage and readiness retention
- Remote Defensive and AE Taunt readiness no longer expires with time. Confirmed Ready stays confirmed; elapsed unconfirmed cooldowns stay estimated. Existing roster/transport resets, local emote fallback, auto Sync and manual Sync are unchanged. No periodic heartbeat or additional raid traffic.
- Show centered numeric HP inside the existing AssistBar in ToT and HitBy modes. Keep the existing health thresholds and font choices; fit the outlined text without shifting the bar origin. No new network traffic or XML changes.
- Preserve the local debug row signature across solo roster refreshes; report state transitions, not countdown ticks. Remove stale remote diagnostic rows when leaving raid.
