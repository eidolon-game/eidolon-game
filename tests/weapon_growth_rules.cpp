#include "../Source/Eidolon/RPG/EidolonWeaponGrowthRules.h"
#include <iostream>
using namespace EidolonWeaponGrowth;
static int Fail(const char* M) { std::cerr << M << '\n'; return 1; }
int main()
{
    FWeapon W; const float Need = W.AbsPerLevel();
    if (GiveAbs(W, Need - 1) != 0 || W.Level != 1) return Fail("no level below threshold");
    if (GiveAbs(W, 1000) != 1 || W.Level != 2 || W.Abs != 0) return Fail("one level at a time, excess lost");
    if (W.WhpMax != 42 || W.Whp != 42 || W.Base.Attack != 1) return Fail("level grows and repairs");
    W.Abs = 10; W.Whp = .5f;
    if (!Wear(W, 1) || W.Abs != 5 || !IsLost(W)) return Fail("breaking halves ABS and loses the weapon");
    if (Wear(W, 1)) return Fail("breaks only once");
    W.bStarter = true; if (IsLost(W)) return Fail("starter weapon is never lost");
    Repair(W, .5f); if (W.Whp != 21) return Fail("repair");
    FWeapon Tough; Tough.Base.Defense = 50; Wear(Tough, 1); if (Tough.Whp != 39.5f) return Fail("defense slows wear");
    if (BranchProgress({10, 0, 0, 0}, {20, 0, 0, 10}) != .25f) return Fail("branch progress averages requirements");
    if (!BranchReady({20, 0, 0, 10}, {20, 0, 0, 10}) || !BranchReady({}, {})) return Fail("branch ready");
    if (TierCount(3) != 0 || TierCount(4) != 1 || TierCount(15) != 3 || TierCount(20) != 4) return Fail("attribute tiers 4/9/15/20");
    std::cout << "Weapon growth rules passed.\n";
}
