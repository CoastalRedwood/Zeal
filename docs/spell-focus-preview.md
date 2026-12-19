# Spell focus preview

This optional enhancement adds caster-side estimates to existing enhanced
spell information from the spellbook and normal spell gems. It does not
modify actual spell mechanics or send any cast commands. It leaves already
active buff descriptions alone, since their caster may be another character.
Item click and proc details are not predicted by this feature.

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
from direct damage. Spell power estimates exclude critical multipliers,
resists and target-specific effects.

## Limitations and reference data

This is an estimate for the supported Project Quarm mechanics, not an exact
server prediction. Unsupported focus categories are marked unverified
instead of reporting arbitrary values. The client lacks server-side base2
level falloff and some other effect information. Special spells, including
Manaburn, Lifeburn, Improved Harm Touch, percent/complete heals, heals over
time, certain lifetap healing and splurt effects are not fully modeled.
Bard songs, item procs and target-dependent effects are outside scope.

Client AA IDs (eqmacid) and rank values were checked using an October 25,
2026 Quarm database snapshot. Critical chance SPAs 273, 274 and 294 were
not present in that snapshot's spell records. These IDs cannot be reliably
represented in the original client's one-byte spell effect field. The
preview therefore does not dynamically read gear/buff critical chance
bonuses, assumes zero for these snapshot-specific contributions, and
explicitly labels this limitation in the tooltip. Different or later
server data may change the results. If live INT/DEX labels cannot be read,
the tooltip reports the known critical chance rather than assuming stats.

Implementation references (server-side logic, not a guarantee of live
deployment):

- [zone/effects.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/effects.cpp)
  (spell cost, cast time, damage, DoT, healing, range)
- [zone/spells.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/spells.cpp)
  (specialization, cast completion, duration)
- [zone/spell_effects.cpp](https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/spell_effects.cpp)
  (focus selection and limits)
- [zone/aa.h](https://github.com/SecretsOTheP/EQMacEmu/blob/main/zone/aa.h)

## Tests

From the repository root, for the portable calculation and color tests:

    g++ -std=c++20 -Wall -Wextra -Werror -pedantic tests/spell_focus_preview_test.cpp -o /tmp/spell_focus_preview_test
    /tmp/spell_focus_preview_test

Suggested in-game checks: compare toggled-on versus toggled-off spell
information, known spell-specific and generic focus effects, gear and buff
changes, specialization and AA ranks, and the Wizard critical chance example.
Check direct heal and DoT tooltips separately. Existing buff descriptions
should remain unchanged. Test different colors and invalid inputs.
