#include "../Source/Eidolon/Quest/EidolonFloorKeyRules.h"
#include <iostream>
using namespace EidolonFloorKey;
static int Fail(const char* M) { std::cerr << M << '\n'; return 1; }
int main()
{
    if (IsValidCarrierSpawn(2999.0) || !IsValidCarrierSpawn(3000.0)) return Fail("carrier distance");
    FFloor F;
    F.SecondsWithoutKey = 359.0; if (ShowFootprints(F)) return Fail("no footprints before 6 min");
    F.SecondsWithoutKey = 360.0; if (!ShowFootprints(F)) return Fail("footprints after 6 min");
    for (int I = 0; I < MercyKills - 1; ++I) F = OnKill(F, false);
    if (F.Key != EKeyState::Carried || ExitOpens(F)) return Fail("no mercy before 25 kills");
    F = OnKill(F, false);
    if (F.Key != EKeyState::OnGround || ShowFootprints(F)) return Fail("mercy drop at 25 kills");
    if (ExitOpens(F)) return Fail("key on the ground does not open the exit");
    F = OnPickUp(F); if (!ExitOpens(F)) return Fail("held key opens the exit");
    F = OnKill(F, true); if (F.Key != EKeyState::Held) return Fail("later kills keep the held key");
    FFloor C; C = OnKill(C, true);
    if (C.Key != EKeyState::OnGround || C.bCarrierAlive) return Fail("carrier drops the key");
    FFloor L; L.Key = EKeyState::Lost; for (int I = 0; I < MercyKills; ++I) L = OnKill(L, false);
    if (L.Key != EKeyState::OnGround) return Fail("lost key resolved by mercy");
    std::cout << "Floor key rules passed.\n";
}
