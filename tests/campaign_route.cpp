#include "../Source/Eidolon/World/EidolonCampaignEntry.h"
#include <cassert>
#include <iostream>

namespace Route = EidolonCampaignEntry;
using Route::Status;

int main()
{
    Route::Checkpoint save{3, 7, 0, true, false, false, {0, false}};
    assert(Route::CanFinishSecondDay(save));
    assert(Route::Plan(save).Result == Status::Invalid);
    save.Cursor = 6;
    assert(!Route::CanFinishSecondDay(save));
    save.Cursor = 7;
    save.RivenSpoken = false;
    assert(!Route::CanFinishSecondDay(save));
    save.RivenSpoken = true;
    save.HasEnding = true;
    assert(!Route::CanFinishSecondDay(save));
    save.HasEnding = false;

    // The caller publishes the candidate only after the storage layer succeeds.
    auto proposed = save;
    proposed.Chapter = 4;
    proposed.SecondDayResolved = true;
    assert(Route::CanFinishSecondDay(save)); // failed write leaves the original eligible
    save = proposed;
    assert(!Route::CanFinishSecondDay(save));
    const auto first = Route::Plan(save);
    assert(first.Result == Status::Ready && first.TargetFloor == 2 && first.ExpectedRevision == 1);
    assert(save.Abyss.CompletedFloor == 0);
    for (int i = 0; i < 8; ++i)
    {
        auto invalid = save;
        switch (i)
        {
            case 0: invalid.Cursor = 6; break;
            case 1: invalid.RivenSpoken = false; break;
            case 2: invalid.SecondDayResolved = false; break;
            case 3: invalid.HasEnding = true; break;
            case 4: invalid.ObjectiveCount = 1; break;
            case 5: invalid.Abyss.CompletedFloor = -1; break;
            case 6: invalid.Abyss.RicordaHeard = true; break;
            case 7: invalid.Chapter = 5; break;
        }
        assert(Route::Plan(invalid).Result == Status::Invalid);
    }

    for (int completed = 1; completed < Route::LastAuthoredFloor; ++completed)
    {
        save.Abyss.CompletedFloor = completed;
        const auto next = Route::Plan(save);
        assert(next.Result == Status::Ready && next.TargetFloor == completed + 1);
        assert(next.ExpectedRevision == completed);
        int probes = 0;
        auto missing = [&](int floor) { ++probes; assert(floor == completed + 1); return false; };
        assert(Route::Resolve(save, completed + 2, completed, missing).Result == Status::Invalid);
        assert(Route::Resolve(save, completed + 1, completed - 1, missing).Result == Status::Invalid);
        assert(probes == 0);
        const auto refused = Route::Resolve(save, completed + 1, completed, missing);
        assert(refused.Result == Status::MissingMap && probes == 1 && refused.TargetFloor == completed + 1);
        assert(save.Abyss.CompletedFloor == completed);
        const auto retried = Route::Resolve(save, completed + 1, completed, [](int) { return true; });
        assert(retried.Result == Status::Ready && retried.TargetFloor == completed + 1);
        assert(Route::PlanExit(save, completed + 1).Result == Status::Invalid);
        if (completed >= 2) assert(Route::PlanExit(save, completed).Result == Status::Ready);
    }

    save.Abyss.CompletedFloor = Route::LastAuthoredFloor;
    assert(Route::Plan(save).Result == Status::PreviewEnd);
    assert(Route::PlanExit(save, Route::LastAuthoredFloor).Result == Status::PreviewEnd);
    assert(Route::PlanExit(save, Route::LastAuthoredFloor - 1).Result == Status::Invalid);
    assert(Route::Resolve(save, 22, 21, [](int) { assert(false); return true; }).Result == Status::Invalid);
    ++save.Abyss.CompletedFloor;
    assert(Route::Plan(save).Result == Status::Invalid);
    std::cout << "PASS: Valdris, floor 2 through " << Route::LastAuthoredFloor
              << ", stale requests, unavailable packages and preview boundary\n";
}
