#include "../Source/Eidolon/AI/EidolonPackRules.h"
#include <iostream>
using namespace EidolonPack;
static int Fail(const char* M) { std::cerr << M << '\n'; return 1; }
int main()
{
    FMember Cap{ELeader::Captain, false, 0, false};
    if (MayAttack(Cap, 0, 0, .9, .016).bAttack) return Fail("captain pack: no token, no attack");
    Cap.bHasToken = true; if (!MayAttack(Cap, 0, 0, .9, .016).bAttack) return Fail("token holder attacks");
    FMember King{ELeader::King, true, 0, false};
    if (MayAttack(King, 1.0, 1.9, .9, .016).bAttack || !MayAttack(King, 1.9, 1.9, .9, .016).bAttack) return Fail("king waves wait for the signal");
    FMember Free{};
    Free.Hesitation = .5; auto D = MayAttack(Free, 0, 0, .9, .1);
    if (D.bAttack || D.Hesitation <= 0.0) return Fail("hesitation counts down");
    Free.Hesitation = .05; if (!MayAttack(Free, 0, 0, .9, .1).bAttack) return Fail("hesitation expires");
    Free.Hesitation = 0; Free.bAllyWindingUpNearby = true;
    D = MayAttack(Free, 0, 0, .1, .016); if (D.bAttack || D.Hesitation < .2 || D.Hesitation > .6) return Fail("wait when ally winds up");
    if (!MayAttack(Free, 0, 0, .7, .016).bAttack) return Fail("sometimes attack anyway");
    FFloorReinforcements R;
    if (CallReinforcements(R, 2) || !CallReinforcements(R, 1) || CallReinforcements(R, 1)) return Fail("reinforcements once, by the last one");
    if (MayDamage(false, true) || !MayDamage(true, false) || !MayDamage(false, false)) return Fail("minions never hurt bosses");
    if (!ShouldFleeFromBoss(false, 500) || ShouldFleeFromBoss(true, 0) || ShouldFleeFromBoss(false, 1500)) return Fail("flee from boss");
    if (BossSpeed(500, 400) < 560 - 1e-9 || BossSpeed(100, 400) != 400) return Fail("boss 12% faster");
    std::cout << "Pack rules passed.\n";
}
