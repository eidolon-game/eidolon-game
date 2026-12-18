#include "../Source/Eidolon/Quest/Route/EidolonCampaignRouteInput.h"
#include "../Source/Eidolon/Quest/EidolonInteractionRange.h"
#include <cassert>
#include <limits>
#include <iostream>

using namespace EidolonRoute;

int main()
{
    const Step Talk{Input::Dialogue, 5, "route_dialogue_4_0", {}};
    const Step Diary{Input::Memory, 7, "lost_memories", {}};
    const Step Hunt{Input::Defeat, 0, "route_hunt", "giant", 99};
    const Step Choose{Input::Ending, 5, "freedom", {}, 4};
    int Target = 5;
    bool Visible = true;
    double Distance = 180.;
    const auto Reach = [&](int Station)
    {
        return Station == Target && Visible &&
            EidolonQuest::IsWithinInteractionRange(Distance * Distance, 180.);
    };
    assert(ResolvePress(Talk, false, 0, Reach) == Request::Submit);
    assert(ResolvePress(Talk, true, 0, Reach) == Request::Reject);
    assert(ResolvePress(Choose, false, 0, Reach) == Request::Reject);
    assert(ResolvePress(Choose, false, 4, Reach) == Request::Submit);
    Visible = false;
    assert(ResolvePress(Talk, false, 0, Reach) == Request::Reject);
    assert(ResolvePress(Choose, false, 4, Reach) == Request::Reject);
    Visible = true;
    Distance = 180.01;
    assert(ResolvePress(Talk, false, 0, Reach) == Request::Reject);
    Distance = 0;
    Target = 7;
    assert(ResolvePress(Talk, false, 0, Reach) == Request::Reject);
    assert(ResolvePress(Diary, false, 0, Reach) == Request::Reject);
    assert(ResolvePress(Diary, true, 0, Reach) == Request::Submit);
    Target = 0;
    assert(ResolvePress(Hunt, false, 0, Reach) == Request::Spawn);
    int Enemy = 1, Other = 2;
    const int* Missing = nullptr;
    assert(!ConfirmDefeat(Missing, Missing, true, true, 0));
    assert(!ConfirmDefeat(Missing, &Enemy, true, true, 0));
    assert(!ConfirmDefeat(&Enemy, &Other, true, true, 0));
    assert(!ConfirmDefeat(&Enemy, &Enemy, false, true, 0));
    assert(!ConfirmDefeat(&Enemy, &Enemy, true, false, 0));
    assert(!ConfirmDefeat(&Enemy, &Enemy, true, true, 1));
    assert(!ConfirmDefeat(&Enemy, &Enemy, true, true, std::numeric_limits<float>::quiet_NaN()));
    assert(ConfirmDefeat(&Enemy, &Enemy, true, true, 0));
    std::cout << "Route input: missing spawn never confirms defeat; remote, obstructed and wrong controls rejected\n";
}
