# Spell focus preview

This optional enhancement adds caster-side estimates to existing enhanced
spell information from the spellbook and normal spell gems. It does not
modify actual spell mechanics or send any cast commands. It leaves already
active buff descriptions alone, since their caster may be another character.
Self-only illusion click effects have a limited pre-focus duration preview.
Other click and proc adjustments are not predicted.

## Usage

- /spellfocus on (off by default, global setting)
- /spellfocus off (restore normal enhanced spell information)
- /spellfocus color (show current color)
- /spellfocus color 84 186 255
- /spellfocus color 54BAFF
- /spellfocus color reset

Enhanced Spell Info must be enabled. Reopen a spell information window after
changing settings.

## Calculation coverage

The preview evaluates spell restrictions (including specific spell ID,
resist type, target type, spell level, spell duration and cast time) for
supported worn focus and active focus buffs. The strongest applicable worn
and buff contributions are selected separately. Ordinary mana, cast time,
range, duration, direct damage/healing and normal DoT tick estimates are
supported. Random focus ranges assume rolls of 1 through the applicable
positive maximum per source.

Trained specialization and AA ranks are used where supported. Casting
mastery, deftness, quick buff/damage/evacuation/summoning, reinforcement,
reinforcement mastery and healing adept/advanced healing adept contribute
using their corresponding rules. Innate hybrid detrimental cast haste is
also accounted for.

For example, a base mana cost of 640 with specialization 200, Spell Casting
Mastery 3 and an eligible 25% worn mana focus gives a specialized cost of
505 and an estimated focused cost of 379–500. Without buffs or specialized
focus, unchanged values are not annotated.

Direct spell critical chances use trained applicable AA ranks; Wizards
level 12 or higher have an additional independent conditional roll after
the ordinary roll fails. The latter uses displayed INT and DEX, capped at
255 each in the calculation. With 16% ordinary AA chance and 2.87% innate
chance, the combined probability is 16% + (84% × 2.87%) = 18.4108%.
Normal DoT critical chance and direct healing critical chance are distinct
from direct damage. Single-effect normal direct damage spells also show
separate AA and innate Wizard critical damage ranges where supported.
The critical bonus applies to base damage; focus is added separately,
not multiplied by the critical bonus. The innate Wizard critical damage
bonus varies from 1 to 50 percent. Resists and target-specific effects
remain excluded. Lifetaps and Shadowknight-specific critical damage
rules are excluded from direct damage critical range estimates.

Normal DoTs and HoTs also show nominal per-target total damage or healing
over the displayed duration, before criticals and overhealing. Mixed
instant and periodic spells show the periodic component only. Ordinary
HoT ticks (SPA 100) are not increased by direct-heal focus or AA. Variable
tick formulas and unsupported special effects are excluded. Application
ticks, zone rules and premature expiration can change actual totals.

Duration estimates include beneficial reinforcement and eligible duration
focus. Targeted illusions use ordinary duration, while qualifying self-only
illusions apply the server's one-hour minimum after reinforcement and before
duration focus. The minimum requires raw duration of at least 100 ticks,
and excludes Minor Illusion, Illusion: Tree and bard songs. Permanent Illusion
AA is modeled for a qualifying self cast. Formula-derived duration is used
even when the raw duration field is zero.

For self-only illusion item clicks, the tooltip displays the verified
duration before focus (including the applicable AAs and minimum). Item cast
focus has separate server eligibility rules, so it is not assumed to work
like spellbook focus. The existing effect casting level is used. Projected
illusions, target-dependent persistence, other item clicks, procs and worn
effects are outside this estimate. The yellow level-adjusted duration is
omitted only when it repeats an identical fixed base duration; level ranges
and actual differences retain their annotation.

## Limitations and reference data

This is an estimate for the supported Project Quarm mechanics, not an exact
server prediction. Potentially applicable unsupported focus categories are marked unverified
instead of reporting arbitrary values. The client lacks server-side base2
level falloff and some other effect information. The October 25, 2026 database
snapshot contained 175 maximum-level slots for supported focus types, all
with zero base2 (hard cutoff). The table covers the 78 cutoffs below level 65,
matched by focus ID, slot, cap and primary effect/value. Unknown or visibly
changed entries remain unverified above their cap. Server-only base2 changes
cannot be detected without updated data. Positive decay is synthetic-tested:
above the required spell-level cap, the multiplier loses base2 percent per
level, and the resulting focus roll is truncated. Unknown focus effects are
identified by name or spell ID, and independently known specialization/AA
mana reductions are shown as partial estimates.

Special spells, including Manaburn, Lifeburn, Improved Harm Touch,
percent/complete heals, certain lifetap healing and splurt effects are not
fully modeled. Bard songs, item procs and target-dependent effects are outside
scope.

Client AA IDs (eqmacid) and rank values were checked using an October 25,
2026 Quarm database snapshot. Critical chance SPAs 273, 274 and 294 were
not present in that snapshot's spell records. These IDs cannot be reliably
represented in the original client's one-byte spell effect field. The
preview therefore does not dynamically read gear/buff critical chance
bonuses, assumes zero for these snapshot-specific contributions, and
documents this limitation here rather than repeating it in each tooltip.
Different or later server data may change the results. If live INT/DEX labels cannot be read,
the tooltip reports the known critical chance rather than assuming stats.

Implementation references (server-side logic, not a guarantee of live
deployment):

- [zone/effects.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/effects.cpp)
  (spell cost, cast time, damage, DoT, healing, range)
- [zone/spells.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/spells.cpp)
  (specialization, cast completion, duration)
- [zone/spell_effects.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/spell_effects.cpp)
  (focus selection and limits)
- [common/spdat.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/common/spdat.cpp)
  (illusion and buff classification)
- [zone/aa.h](https://github.com/SecretsOTheP/EQMacEmu/blob/f574ce09a70f2024332c8fe9eafbf405fc3e6838/zone/aa.h)

## Tests

From the repository root, for the portable calculation and color tests:

    g++ -std=c++20 -Wall -Wextra -Werror -pedantic tests/spell_focus_preview_test.cpp -o /tmp/spell_focus_preview_test
    /tmp/spell_focus_preview_test

Suggested in-game checks: compare toggled-on versus toggled-off spell
information, known spell-specific and generic focus effects, gear and buff
changes, specialization and AA ranks, and the Wizard critical chance example.
Check direct heal and DoT tooltips separately. Existing buff descriptions
should remain unchanged. Test different colors and invalid inputs.

Additional test cases:
- Strike of Solusek: compare direct crit damage ranges with and without
  Rizlona's focus, without changing critical chance.
- Divine Light above Mana Preservation II's level cutoff: no unsupported
  focus warning or MP II benefit; known specialization still applies.
- Normal DoT and HoT: compare per-tick and full-duration estimates.
- Night's Dark Terror with Reinforcement III, Reinforcement Mastery and
  Zephyr of Brell: 120 -> 216 ticks (21m36s).
- Boon of the Garou at 65 with those modifiers: 65 -> 116 ticks (11m36s).
- Guise of the Deceiver on a warrior: 360 -> 600 ticks (1h, before focus).
- Fixed duration annotations are not duplicated; variable ranges retain
  the caster-level tick count.
