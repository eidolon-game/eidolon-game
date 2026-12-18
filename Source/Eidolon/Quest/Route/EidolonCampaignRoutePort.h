#pragma once

#include "EidolonCampaignRoute.h"
#include "../../Dungeons/EidolonAbyssProgression.h"
#include "../../EidolonCampaignSave.h"
#include "../../EidolonCampaignSubsystem.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

// Scoped access to the existing slot and inventory. No second quest store.
class FEidolonCampaignRoutePort
{
public:
    explicit FEidolonCampaignRoutePort(UEidolonCampaignSubsystem& InCampaign) : Campaign(InCampaign) {}

    EidolonRoute::View Read() const
    {
        const auto Chapter = Campaign.CurrentChapter();
        return {Chapter.Id, Campaign.GetObjectiveCount(), Chapter.Target,
            Campaign.GetAuthoredAbyssCompletedFloor(), Campaign.GetFloor(true),
            Campaign.State ? Campaign.State->GiantsDefeated : 0, Campaign.GetFirstDescentCursor(),
            Chapter.Dialogue.Num(), !Campaign.GetEnding().IsNone(), HasHistory(Chapter)};
    }

    // Read-only handoff for Valdris and the authored Abyss. Floor one may be
    // implicit in the final tutorial cursor, even with a zero saved floor.
    static bool AcceptsDescent(const UEidolonCampaignSubsystem& Source)
    {
        const auto* State = Source.State.Get();
        if (!Source.IsValidCheckpoint(State) || State->Chapter != EidolonAbyss::Chapter ||
            !State->Ending.IsNone() || State->StairFloor != 0 || Source.CurrentChapter().Target != 1 ||
            Source.GetFirstDescentCursor() != static_cast<int32>(EidolonFirstDescent::Steps.size()) ||
            !Source.HasFlag(TEXT("chapter_1_resolved")) || !Source.HasFlag(TEXT("chapter_2_resolved")) ||
            !Source.HasFlag(TEXT("chapter_3_riven_spoken")) || !Source.HasFlag(TEXT("chapter_3_resolved")) ||
            Source.HasFlag(TEXT("chapter_4_resolved")) || !Source.HasFlag(TEXT("noah_present")) ||
            Source.HasFlag(TEXT("noah_disappeared")) || !State->Memories.Contains(TEXT("family_before_noah")) ||
            State->bAuthoredAbyssRicordaHeard != State->Memories.Contains(TEXT("abyss_ricorda"))) return false;
        const bool Complete = Source.GetAuthoredAbyssCompletedFloor() == EidolonAbyss::GuardianFloor;
        return Source.HasFlag(TEXT("abyss_guardian_defeated")) == Complete &&
            State->AbyssFloor == (Complete ? EidolonAbyss::GuardianFloor : 0) &&
            State->ObjectiveCount == (Complete ? 1 : 0) &&
            (Complete || !Source.HasFlag(TEXT("route_guild_door")));
    }

    bool CanResume() const { return EidolonRoute::Eligible(*this, Read(), true); }

    bool Reload()
    {
        if (!IsInGameThread()) return false;
        TStrongObjectPtr<UEidolonCampaignSave> Original(Campaign.State.Get());
        if (Campaign.LoadCampaign() && CanResume()) return true;
        Campaign.State = Original.Get();
        return false;
    }

    bool Has(const std::string& Id) const { return Campaign.HasFlag(Name(Id)); }
    bool Owns(const std::string& Id) const
    {
        return Campaign.State && Campaign.State->Inventory.FindRef(Name(Id)) > 0;
    }
    bool CanEnter(EidolonWorld::Region Region) const
    {
        using R = EidolonWorld::Region;
        switch (Region)
        {
            case R::Valdris: return Campaign.CanEnterWorldRegion(TEXT("valdris"));
            case R::GiantTerritory: return Campaign.CanEnterWorldRegion(TEXT("giant_territory"));
            case R::Continent: return Campaign.CanEnterWorldRegion(TEXT("continent"));
            case R::Vareth: return Campaign.CanEnterWorldRegion(TEXT("vareth"));
            case R::Oblivion: return Campaign.CanEnterWorldRegion(TEXT("oblivion"));
            case R::Stair: return Campaign.CanEnterWorldRegion(TEXT("stair"));
            case R::Empyrea: return Campaign.CanEnterWorldRegion(TEXT("empyrea"));
        }
        return false;
    }
    bool CanChoose(const std::string& Id) const { return Campaign.CanChooseEnding(Name(Id)); }
    bool Choose(const std::string& Id)
    {
        if (!Campaign.ChooseEnding(Name(Id))) return false;
        // The restored original timeline alone excludes Noah. Preserve the memory either way.
        Campaign.ApplyDiscrepancy(TEXT("noah_found_in_oblivion"), TEXT("noah_present"), Id != "origin");
        return true;
    }
    void Remember(const std::string& Id) { Campaign.RecordMemory(Name(Id)); }
    void Flag(const std::string& Id) { Campaign.SetFlag(Name(Id)); }
    bool Grant(const std::string& Id) { return Campaign.GrantItem(Name(Id), 1); }
    bool Support(const std::string& Id) { return Campaign.ChangeRelationship(Name(Id), 1); }
    bool Credit() { return Campaign.RecordObjective(Campaign.CurrentChapter().Type); }
    bool Reach(int Floor) { return Campaign.ReachFloor(true, Floor); }
    void LoseNoah() { Campaign.ApplyDiscrepancy(TEXT("noah_forgotten"), TEXT("noah_present"), false); }

    bool Advance()
    {
        const auto Chapter = Campaign.CurrentChapter();
        Campaign.SetFlag(FName(*FString::Printf(TEXT("chapter_%d_resolved"), Chapter.Id)));
        if (!Campaign.AdvanceChapter()) return false;
        if (Chapter.Id == 9) Campaign.SetFlag(TEXT("vareth_present"));
        // The first Giant died in ch. 5. Carry that credited kill without paying XP twice.
        if (Chapter.Id == 6)
        {
            if (Campaign.State->GiantsDefeated != 1) return false;
            Campaign.State->ObjectiveCount = Campaign.State->GiantsDefeated;
        }
        return true;
    }

    template<class Mutation> bool Atomic(Mutation Apply)
    {
        if (!IsInGameThread() || !Campaign.IsValidCheckpoint(Campaign.State.Get())) return false;
        TStrongObjectPtr<UEidolonCampaignSave> Original(Campaign.State.Get());
        Campaign.State = DuplicateObject<UEidolonCampaignSave>(Original.Get(), &Campaign);
        if (Campaign.State && Apply() && CanResume() && Persist()) return true;
        Campaign.State = Original.Get();
        return false;
    }

#if WITH_DEV_AUTOMATION_TESTS
    static bool CheckSerialization(class FAutomationTestBase& Test);
#endif

private:
    // Only authored saves can supply this history. Never infer the prologue
    // from a chapter number, or recreate receipts in the player's slot.
    bool HasHistory(const FEidolonChapter& Current) const
    {
        const auto* State = Campaign.State.Get();
        if (!State || Current.Id < 4 || Current.Id > 26 || State->AbyssFloor != 100 ||
            !State->bAuthoredAbyssRicordaHeard || !State->Memories.Contains(TEXT("abyss_ricorda")) ||
            !State->Memories.Contains(TEXT("family_before_noah")) || !Has("chapter_3_riven_spoken"))
            return false;

        // The HUD queries this adapter every frame. Intern fixed names once.
        static const auto Chapters = []()
        {
            std::array<FName, 25> Names;
            for (int32 I = 1; I <= 25; ++I)
                Names[I - 1] = FName(*FString::Printf(TEXT("chapter_%d_resolved"), I));
            return Names;
        }();
        for (int32 I = 1; I <= 25; ++I)
            if (State->Flags.Contains(Chapters[I - 1]) != (I < Current.Id)) return false;

        if (Current.Id == 4 && !AcceptsDescent(Campaign)) return false;
        if (Current.Id > 4 && !Has("route_guild_door")) return false;
        if (Current.Id > 7 && State->GiantsDefeated != 100) return false;
        if (Current.Id > 9 && State->TitansDefeated != 1) return false;
        if (Current.Id > 10 && !State->Memories.Contains(TEXT("vareth_survivor"))) return false;
        if (Current.Id > 22 && (!Has("noah_disappeared") || !Has("route_noah_passage") ||
            !State->Memories.Contains(TEXT("noah_forgotten")))) return false;
        if (Current.Id > 24 && !Has("origin_truth")) return false;

        bool MissingLine = false;
        for (int32 I = 0; I < Current.Dialogue.Num(); ++I)
        {
            if (!Has(EidolonRoute::LineId(Current.Id, I))) MissingLine = true;
            else if (MissingLine || (Current.Id == 4 && !Has("route_guild_door"))) return false;
        }
        if (Current.Id == 26 && (Current.Target != 1 || (State->ObjectiveCount && MissingLine))) return false;
        if (State->Ending.IsNone()) return Has("noah_present") != Has("noah_disappeared");

        // A terminal checkpoint is displayable only after an earned choice.
        if (Current.Id != 26 || State->ObjectiveCount != 1 || Campaign.GetEpilogue().IsEmpty() ||
            !State->Memories.Contains(TEXT("noah_found_in_oblivion")) ||
            Has("noah_present") != (State->Ending != TEXT("origin"))) return false;
        if (State->Ending == TEXT("freedom")) return Has("lost_memories") && Has("eidolon_aid");
        return State->Ending == TEXT("origin") || State->Ending == TEXT("guild") || State->Ending == TEXT("custodian");
    }

#if WITH_DEV_AUTOMATION_TESTS
    TFunction<bool()> MemoryWriter;
#endif
    bool Persist()
    {
#if WITH_DEV_AUTOMATION_TESTS
        if (MemoryWriter) return MemoryWriter();
#endif
        return Campaign.SaveCampaign();
    }

    static FName Name(const std::string& Id) { return FName(UTF8_TO_TCHAR(Id.c_str())); }
    UEidolonCampaignSubsystem& Campaign;
};
