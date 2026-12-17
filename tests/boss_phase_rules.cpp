#include "../Source/Eidolon/AI/EidolonBossPhaseRules.h"
#include <iostream>
using namespace EidolonBossPhase;
static int Fail(const char* M) { std::cerr << M << '\n'; return 1; }
int main()
{
    FBoss B{1, 100, 100, false, true, true};
    B.Hp = 0; if (AfterDamage(B) != EEvent::Evolve || B.Bar != 2 || B.Hp != 100) return Fail("bar 1 ends in evolution");
    B.Hp = 60; if (AfterDamage(B) != EEvent::None) return Fail("nothing above half");
    B.Hp = 50; if (AfterDamage(B) != EEvent::PhaseThree) return Fail("phase three at half of bar 2");
    B.Hp = 40; if (AfterDamage(B) != EEvent::None) return Fail("phase three once");
    B.Hp = 0; if (AfterDamage(B) != EEvent::Defeated) return Fail("defeat at end of bar 2");
    FBoss Plain{1, 0, 100, false, false, false};
    if (AfterDamage(Plain) != EEvent::Fury) return Fail("fury without evolution");
    Plain.Hp = 10; if (AfterDamage(Plain) != EEvent::None || !Plain.bHalfDone) return Fail("no phase three when not authored");
    if (ValidRoamingSpawn(2999, 5000) || ValidRoamingSpawn(5000, 100) || !ValidRoamingSpawn(3000, 3000)) return Fail("roaming spawn distance");
    std::cout << "Boss phase rules passed.\n";
}
