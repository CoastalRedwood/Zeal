# Stat cap coloring and bonus stat labels

These enhancements extend the existing label system without changing the
client's game mechanics or requiring edits to existing UI XML.

## Stat cap coloring

/labels showstatcaps toggles coloring of the existing stat labels (EQTypes
5–11). The setting is off by default. The native client still supplies the
displayed stat and its normal color; only the color is overridden when the
displayed value reaches the calculated cap.

- /labels statcaps: report level, detected Planar Power/Innate Enlightenment
  ranks, and current calculated caps.
- /labels statcapcolor: report the current highlight color.
- /labels statcapcolor 255 215 0: set gold.
- /labels statcapcolor FFD700: equivalent hexadecimal RGB.
- /labels statcapcolor reset: restore the default light blue (#54BAFF).

The toggle and color are global settings under [Labels] in zeal.ini.
The highlight color is also used for the new worn/normal-haste cap labels,
independently of whether highlighting native stat labels is enabled.

For the supported Quarm-era levels, the base cap through level 60 is 255.
Above level 60 it increases by 5 per level plus 5 per Planar Power rank;
INT/WIS additionally gain 10 per Innate Enlightenment rank. Example at 65:
280 without AAs, 305 with Planar Power 5, 355 INT/WIS with both AAs maxed.
The client Mac AA IDs used are 142 and 144 respectively. Unrecognized or
non-numeric native label text retains the original color. Other eras or
server rules may differ.

## Optional additional EQTypes

These labels are available without enabling the native stat color toggle.
Custom UI authors can use the existing Label XML element and set its EQType
to the desired ID. No existing XML is changed by this contribution.

| EQType | Value | Example format |
|---|---|---|
| 150 | Raw worn HP regeneration / worn cap | 7/35 |
| 151 | HP regeneration from AAs | 3 |
| 152 | HP regeneration from buffs | 9 |
| 153 | Raw worn FT / worn cap | 19/15 |
| 154 | Mana regeneration from AAs | 3 |
| 155 | Mana regeneration from buffs | 45 |
| 156 | Effective normal haste / level cap | 100/100% |
| 157 | Effective overhaste | 25% |
| 158 | Effective HP regeneration total (including base) | 29 |
| 159 | Effective mana regeneration total (including base) | 85 |
| 160 | Effective total haste including overhaste | 125% |
| 161 | Raw worn haste | 41% |
| 162 | Eligible buff haste before combined cap, including eligible overhaste | 105% |
| 163 | Effective raw bonus ATK | 86 |
| 164 | Raw worn ATK / reference cap | 45/250 |
| 165 | Active spell ATK | 41 |
| 166 | Estimated combined damage shield | 37 |
| 167 | Raw equipped DS (worn spell + Mod2) | 13 |
| 168 | Active spell DS | 24 |
| 169 | Raw shielding / reference cap | 35/35% |
| 170 | Raw spell shielding / reference cap | 12/35% |
| 171 | Raw stun resist / reference cap | 12/35% |
| 172 | Raw strikethrough / reference cap | 12/35% |
| 173 | Raw accuracy / reference cap | 25/150 |
| 174 | Raw avoidance / reference cap | 20/100 |
| 175 | Raw combat effects / reference cap | 0/100 |
| 176 | Raw item DS / reference cap | 8/30 |
| 177–181 | Contextual first stat name, total, gear, AA, buff | FT (mana) or ATK |
| 182–186 | Contextual second stat name, total, gear, AA, buff | ATK (mana) or DS |
| 187 | Base HP regeneration per tick | 10 |
| 188 | Base mana regeneration per tick (non-mana classes: -) | 22 |

ATK uses the native worn and spell SPA 2 totals, including Zeal's existing
Primal Avatar allocation; it is not displayed ATK. Combined DS estimates
ordinary positive damage shield points from native SPA 59 totals and
transmitted item DS Mod2; only the item Mod2 part is capped at 30.
Actual DS stacking and nonzero effects require in-game checks. Raw Mod2
totals reuse the existing get_mod2_totals() helper and skip ammo. Reference
caps are Quarm-era rule defaults, not server-transmitted values. Values
remain raw even above the cap, and at/above cap use the configured color.
The contextual labels are optional for compact custom UIs: 177–181 choose
FT or ATK depending on class, 182–186 choose ATK or DS. The contextual totals follow the individual total labels. No UI, texture,
or layout is shipped in this contribution.

Regen and mana regeneration totals (158/159) now include base regeneration
as well as worn, AA and buff contributions. Worn-only labels (150/153)
retain their original meaning: raw worn amounts can exceed the worn cap,
but only the capped amount contributes to the total. At level 65 the
reference worn HP regen cap is 35 and worn FT cap is 15. For example, a
level 65 caster with base 22, FT 19/15, AA 3 and buff 45 has estimated
mana regeneration 85 per tick. Existing custom UIs using 158/159 will
display the new totals without XML changes; EQTypes 187/188 optionally
expose the base component for a separate column.

Base HP regen uses level, persistent race (Iksar/Troll bonus), posture,
food/water state and the high-level feigned Monk bonus. Base mana regen
uses level, mana availability, posture and effective Meditate. Sitting or
stationary, non-attacking mounted characters use the sitting calculation.
Mount detection uses either a mount entity or an active Summon Horse
spell effect, so hiding the mount model does not by itself remove the
estimated regen benefit. Movement is sampled from horizontal velocity.

Meditate uses the trained skill limited to the class/level cap, the
strongest positive worn skill modifier, and the 252 effective hard cap.
This provides a level-capped estimate for retained New Game+ skills;
the legacy client does not expose a verified highest-level record here.
Bards do not gain a meditation component. Non-mana users have no mana
regen total: their direct FT total/worn labels show --, mana AA/buff
labels are blank and the base label (188) shows -. Positive values are
not prefixed with a plus sign; negative values retain their minus sign.

Haste uses the strongest relevant gear and buff haste contributions and
the level-based normal and overhaste caps; slows can override normal haste.
The raw contributions need not sum to the effective total because of caps.
There is no separate AA haste contribution in this estimate.
The total haste label (EQType 160) highlights only when normal haste reaches
its level-based cap; overhaste contributes to the displayed total but not
to the cap-color test.

The bonus snapshot is read on demand when these EQTypes are queried and
reused for up to 250 ms for the same character. /labels bonuses reports an
immediate diagnostic snapshot with base, worn, buff and AA values,
Meditate skill/cap/modifier and effective regen posture/mount detection.

## Reference data and limitations

These are client-side estimates for the supported Quarm-era mechanics.
They read transmitted worn effects and active buffs, and use Mac client
AA IDs for known bonuses. Innate Regeneration (225, legacy 14) and Mental
Clarity (224, legacy 22) use the larger reported alias rank, never both
ranks added together. Natural Healing (29) and Body and Mind (119) are also
accounted for. Native stat labels are not changed numerically.

HP and mana regen are previews, not measurements of actual server ticks.
The server can sample posture or movement at a different time than the
client; hidden state, New Game+ rules and server-specific overrides may
produce differences. Haste excludes quiver/GM haste, hidden effects, and
server-specific overrides. The estimates may differ if an effect is not
transmitted to the legacy client or the server uses other rules.

Reference server code: https://github.com/SecretsOTheP/EQMacEmu (spell and
AA bonus calculations, stat and haste caps, Client::LevelRegen,
Client::CalcHPRegen, Client::CalcManaRegen and Client::GetSkill);
AA IDs and Meditate class/level caps checked against a Quarm database
snapshot from October 25, 2026. Server-specific data may
change. The feature does not query the server for hidden values.

## Tests

From the repository root:

    g++ -std=c++20 -Wall -Wextra -Werror -pedantic tests/stat_caps_test.cpp -o /tmp/stat_caps_test
    /tmp/stat_caps_test
    g++ -std=c++20 -Wall -Wextra -Werror -pedantic tests/bonus_stats_test.cpp -o /tmp/bonus_stats_test
    /tmp/bonus_stats_test

In-game checks: compare capped and uncapped stats; change color and toggle
native-label highlighting; compare /labels statcaps with trained ranks;
equip/unequip worn effects; add/remove buffs and slows; check non-mana
classes and zone/relog. Test with a custom UI using the additional labels.

For regeneration, compare standing versus sitting, mounted idle versus
moving (including a hidden horse), natural versus racial HP regen, and
mana versus non-mana classes. Check low-level retained Meditate skill
after New Game+ and worn Meditate modifiers. Compare the diagnostic
estimates with actual server ticks when confirming mechanics.
