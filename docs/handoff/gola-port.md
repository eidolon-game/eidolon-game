# Gola donor port — rules tranche 1 (D011)

Base: `studio/cloud-foundation` @ 863c0e1. Branch `feature/gola-port-rules`. Header-only C++17 rules, **not wired into runtime**: adopting them is the owners' decision.

| Rules | File | From La Gola | Owner to adopt | Test |
|---|---|---|---|---|
| 8 elements, x2 / x1 / x0.25, aligned creatures, Pact/Betrayal | `Source/Eidolon/Combat/EidolonElementAffinity.h` | `GolaGear.cpp` `DeboleA`, damage rule | 02 Combat (map onto `EidolonCombat::EDamage` of PR #8) | `tests/element_affinity.cpp` |
| Floor key carrier, footprints after 6 min, mercy after 25 kills, carrier ≥ 30 m from arrival | `Source/Eidolon/Quest/EidolonFloorKeyRules.h` | `GolaGameMode.cpp` key carrier | 08 Quest / 17 Levels (procedural floors 22–100) | `tests/floor_key_rules.cpp` |
| Leaderless hesitation, captain turns, king waves, one reinforcement call, minions never hurt bosses, flee, boss +12% speed | `Source/Eidolon/AI/EidolonPackRules.h` | `GolaFoe.cpp` pack logic | 04 AI | `tests/pack_rules.cpp` |
| Weapon ABS levels (excess lost), WHP wear and loss (starter kept), evolution branch progress, attribute tiers 4/9/15/20 | `Source/Eidolon/RPG/EidolonWeaponGrowthRules.h` | `GolaGear.cpp` `DaiABS`, `Usura`, `ProgressoRamo` | 03 RPG (complements PR #10) | `tests/weapon_growth_rules.cpp` |
| Floor bosses: two bars, evolution or fury at end of bar 1, phase three at half of bar 2, roaming evolved boss spawn | `Source/Eidolon/AI/EidolonBossPhaseRules.h` | `GolaFoe.cpp` boss bars | 04 AI / 11 Creatures | `tests/boss_phase_rules.cpp` |

Executed (cloud): the five new suites pass with `-std=c++17 -Wall -Wextra -Werror -pedantic`; CI discovers them automatically after `build/win64-campaign-preview` is merged. Not executed: UE compile (headers use only the standard library).
Design note: the 8-element set is La Gola design, not EIDOLON canon; 00/09 confirm before any runtime adoption.
