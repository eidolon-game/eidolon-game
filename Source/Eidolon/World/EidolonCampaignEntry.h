#pragma once

#include "../Dungeons/EidolonAbyssProgression.h"
#include "../Quest/EidolonFirstDescentRules.h"

namespace EidolonCampaignEntry
{
    // Raise only with the map generator, floor data, cook and gameplay adapter.
    inline constexpr int LastAuthoredFloor = 21;
    inline constexpr int FinalCursor = static_cast<int>(EidolonFirstDescent::Steps.size());
    static_assert(LastAuthoredFloor >= EidolonAbyss::QuarryThresholdFloor &&
                  LastAuthoredFloor <= EidolonAbyss::GuardianFloor);

    // Read-only input from the committed campaign. No Arena counters or RealityRevision.
    struct Checkpoint
    {
        int Chapter;
        int Cursor;
        int ObjectiveCount;
        bool RivenSpoken;
        bool SecondDayResolved;
        bool HasEnding;
        EidolonAbyss::Progress Abyss;
    };

    enum class Status { Invalid, Ready, MissingMap, PreviewEnd };
    struct Route
    {
        Status Result;
        int TargetFloor;
        int ExpectedRevision;
    };

    inline bool CanFinishSecondDay(const Checkpoint& Save)
    {
        return Save.Chapter == 3 && Save.Cursor == FinalCursor && Save.RivenSpoken
            && !Save.SecondDayResolved && !Save.HasEnding && Save.ObjectiveCount == 0
            && Save.Abyss.CompletedFloor == 0 && !Save.Abyss.RicordaHeard;
    }

    // Chapter four's first floor can be implicit in a schema-1 checkpoint.
    inline EidolonAbyss::Progress EffectiveProgress(int Chapter, int Cursor, EidolonAbyss::Progress Stored)
    {
        if (Stored.CompletedFloor == 0 && Chapter >= EidolonAbyss::Chapter && Cursor == FinalCursor)
            Stored.CompletedFloor = 1;
        return Stored;
    }

    inline Route Plan(const Checkpoint& Save)
    {
        const auto Progress = EffectiveProgress(Save.Chapter, Save.Cursor, Save.Abyss);
        if (Save.Chapter != EidolonAbyss::Chapter || Save.Cursor != FinalCursor ||
            !Save.RivenSpoken || !Save.SecondDayResolved || Save.HasEnding || Save.ObjectiveCount != 0 ||
            !EidolonAbyss::IsValid(Progress) || Progress.CompletedFloor < 1 ||
            Progress.CompletedFloor > LastAuthoredFloor)
            return {Status::Invalid, 0, 0};

        const int Revision = EidolonAbyss::Revision(Progress);
        if (Progress.CompletedFloor == LastAuthoredFloor)
            return {Status::PreviewEnd, 0, Revision};
        return {Status::Ready, Progress.CompletedFloor + 1, Revision};
    }

    inline Route PlanExit(const Checkpoint& Save, int AuthenticatedFloor)
    {
        const Route Next = Plan(Save);
        if (AuthenticatedFloor < 2 || AuthenticatedFloor > LastAuthoredFloor ||
            (Next.Result == Status::Ready && Next.TargetFloor != AuthenticatedFloor + 1) ||
            (Next.Result == Status::PreviewEnd && AuthenticatedFloor != LastAuthoredFloor))
            return {Status::Invalid, 0, 0};
        return Next;
    }

    // Authenticate a proposed target again on interaction, never from a cached HUD prompt.
    template<class PackageExists>
    inline Route Resolve(const Checkpoint& Current, int TargetFloor, int ExpectedRevision, PackageExists Exists)
    {
        const Route Next = Plan(Current);
        if (Next.Result != Status::Ready || Next.TargetFloor != TargetFloor ||
            Next.ExpectedRevision != ExpectedRevision)
            return {Status::Invalid, 0, 0};
        if (!Exists(Next.TargetFloor))
            return {Status::MissingMap, Next.TargetFloor, Next.ExpectedRevision};
        return Next;
    }
}
