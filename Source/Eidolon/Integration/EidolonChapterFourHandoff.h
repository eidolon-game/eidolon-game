#pragma once

#include "../EidolonCampaignSubsystem.h"
#include "../World/EidolonCampaignEntry.h"
#include <optional>

namespace EidolonChapterFourHandoff
{
    // 00's read model, independent of the save schema and of any 08 implementation.
    // Never serialize this view, award progress from it or retain it across travel.
    inline constexpr int Version = 1;
    static_assert(EidolonAbyss::Chapter == 4 && EidolonCampaignEntry::FinalCursor == 7,
                  "Review V1 if the prologue changes");

    struct FEntryV1
    {
        int ContractVersion;
        EidolonCampaignEntry::Checkpoint Committed;
        int ObjectiveTarget;
        int EffectiveFloor;
        int TargetFloor;
        int ExpectedRevision;
    };

    // Read on the game thread after successful FinishSecondDay or LoadCampaign.
    // This is only the initial checkpoint. Later floors still use CampaignEntry.
    inline std::optional<FEntryV1> Read(const UEidolonCampaignSubsystem& Campaign, int RequestedVersion)
    {
        if (RequestedVersion != Version) return std::nullopt;
        const auto Saved = Campaign.ReadRouteCheckpoint();
        const auto Next = EidolonCampaignEntry::Plan(Saved);
        if (Next.Result != EidolonCampaignEntry::Status::Ready || Next.TargetFloor != 2 ||
            Next.ExpectedRevision != 1) return std::nullopt;

        const auto Chapter = Campaign.CurrentChapter();
        const int Completed = Campaign.GetAuthoredAbyssCompletedFloor();
        if (Chapter.Id != Saved.Chapter || Chapter.Type != FName(TEXT("dungeon")) ||
            Chapter.Target != 1 || Campaign.GetObjectiveCount() != Saved.ObjectiveCount ||
            Completed != 1 || Campaign.GetAuthoredAbyssRevision() != Next.ExpectedRevision ||
            !Campaign.HasFlag(TEXT("chapter_1_resolved")) ||
            !Campaign.HasFlag(TEXT("chapter_2_resolved")) ||
            !Campaign.HasVeyrEvidence()) return std::nullopt;

        // These counters and story flags may invalidate the first entry. They
        // never determine the destination, which comes from authored progress.
        if (Campaign.GetFloor(false) != 0 || Campaign.GetFloor(true) != 0 ||
            Campaign.HasFlag(TEXT("chapter_4_resolved")) ||
            Campaign.HasFlag(TEXT("noah_disappeared")) ||
            Campaign.HasFlag(TEXT("abyss_guardian_defeated")) ||
            Campaign.HasFlag(TEXT("route_guild_door"))) return std::nullopt;

        return FEntryV1{Version, Saved, Chapter.Target, Completed, Next.TargetFloor, Next.ExpectedRevision};
    }
}
