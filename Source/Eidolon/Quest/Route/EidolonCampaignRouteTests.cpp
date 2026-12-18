#include "EidolonCampaignRoutePort.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../../Dungeons/EidolonAbyssProgression.h"
#include "../../Dungeons/EidolonBranchLatchRules.h"
#include "../../Dungeons/EidolonCounterweightRules.h"
#include "../../Dungeons/EidolonMarrowLatchRules.h"
#include "../../Dungeons/EidolonMirrorRules.h"
#include "../../Dungeons/EidolonPincerWinchRules.h"
#include "../../Dungeons/EidolonSluiceRules.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEidolonRouteSerialization, "Eidolon.Campaign.RouteSerialization",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEidolonRouteSerialization::RunTest(const FString& Parameters)
{
    return FEidolonCampaignRoutePort::CheckSerialization(*this);
}

bool FEidolonCampaignRoutePort::CheckSerialization(FAutomationTestBase& Test)
{
    using namespace EidolonRoute;
    // Do not initialize a live GameInstance or access a player slot. Load the
    // real chapter manifest into a fresh subsystem and start from a schema 1 fixture.
    TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
    TStrongObjectPtr<UEidolonCampaignSubsystem> Subject(NewObject<UEidolonCampaignSubsystem>(Instance.Get()));
    if (!Test.TestTrue(TEXT("Load campaign definitions"), Subject->LoadDefinitions() && Subject->NewCampaign()))
        return false;
    auto* Initial = Subject->State.Get();
    Initial->Chapter = 4;
    Initial->FirstDescentCursor = static_cast<int32>(EidolonFirstDescent::Steps.size());
    Initial->AuthoredAbyssCompletedFloor = Initial->AbyssFloor = 100;
    Initial->bAuthoredAbyssRicordaHeard = true;
    Initial->AbyssSluiceProgress = Initial->AbyssFernBasinProgress = EidolonSluice::AllControls;
    Initial->AbyssMarrowLatchStage = static_cast<uint8>(EidolonMarrowLatch::Stage::Open);
    Initial->AbyssCounterweightLocation = static_cast<uint8>(EidolonCounterweight::Location::Installed);
    Initial->AbyssCounterweightRevision = 2;
    Initial->AbyssFirstMirrorOrientation = EidolonMirror::FirstGoal;
    Initial->AbyssSecondMirrorOrientation = EidolonMirror::SecondGoal;
    Initial->AbyssMirrorRevision = EidolonMirror::FirstGoal + EidolonMirror::SecondGoal;
    Initial->AbyssPincerWinchStage = static_cast<uint8>(EidolonPincerWinch::Stage::Open);
    Initial->AbyssBranchLatchRoute = static_cast<uint8>(EidolonBranchLatch::Route::First);
    Initial->AbyssDoubleClearingLatchStep = EidolonAbyss::DoubleClearingLatchMaxStep;
    Initial->ObjectiveCount = 1;
    Initial->Flags.Add(TEXT("chapter_1_resolved"));
    Initial->Flags.Add(TEXT("chapter_2_resolved"));
    Initial->Flags.Add(TEXT("chapter_3_riven_spoken"));
    Initial->Flags.Add(TEXT("chapter_3_resolved"));
    Initial->Memories.Add(TEXT("family_before_noah"));
    Initial->Memories.Add(TEXT("abyss_ricorda"));
    Initial->RealityRevision = 1;
    Initial->Flags.Add(TEXT("abyss_guardian_defeated"));
    Initial->Flags.Add(TEXT("noah_present"));
    Initial->Inventory.Add(TEXT("legacy_item"), 2);
    FEidolonCampaignRoutePort Port(*Subject.Get());
    if (!Test.TestTrue(TEXT("Guardian handoff"), AcceptsDescent(*Subject.Get()) && Port.CanResume()))
        return false;
    Initial->Flags.Remove(TEXT("chapter_3_riven_spoken"));
    if (!Test.TestFalse(TEXT("Missing Riven receipt"), Port.CanResume())) return false;
    Initial->Flags.Add(TEXT("chapter_3_riven_spoken"));
    TArray<uint8> BeforeChoice;
    bool bReject = false;
    Port.MemoryWriter = [&]()
    {
        if (bReject || !Subject->IsValidCheckpoint(Subject->State.Get())) return false;
        TArray<uint8> Bytes;
        if (!UGameplayStatics::SaveGameToMemory(Subject->State.Get(), Bytes)) return false;
        auto* Loaded = Cast<UEidolonCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if (!Subject->IsValidCheckpoint(Loaded)) return false;
        Subject->State = Loaded;
        return true;
    };
    if (!Test.TestTrue(TEXT("Load previous schema through SaveGame"), Port.MemoryWriter())) return false;
    for (int32 Index = 0; Index < 500 && Subject->GetEnding().IsNone(); ++Index)
    {
        const auto Options = Available(Port);
        if (!Test.TestFalse(TEXT("Route has a successor"), Options.empty())) return false;
        auto Selected = Options.front();
        for (const auto& Option : Options)
            if (Option.Kind == Input::Memory || Option.Id == "freedom") Selected = Option;
        if (Selected.Kind == Input::Ending &&
            !UGameplayStatics::SaveGameToMemory(Subject->State.Get(), BeforeChoice)) return false;
        const auto Map = Destination(Port);
        const auto* Original = Subject->State.Get();
        bReject = true;
        if (Commit(Port, Map, Selected) || Original != Subject->State.Get())
        {
            Test.AddError(TEXT("Rejected write published a mutation"));
            return false;
        }
        bReject = false;
        if (!Commit(Port, Map, Selected) || Commit(Port, Map, Selected))
        {
            Test.AddError(FString::Printf(TEXT("Commit or replay failed at %s"), UTF8_TO_TCHAR(Selected.Id.c_str())));
            return false;
        }
    }
    const auto* Final = Subject->State.Get();
    Test.TestEqual(TEXT("Ending"), Final->Ending, FName(TEXT("freedom")));
    Test.TestEqual(TEXT("Giant total"), Final->GiantsDefeated, 100);
    Test.TestEqual(TEXT("Stair total"), Final->StairFloor, 100);
    Test.TestTrue(TEXT("Noah restored"), Final->Flags.Contains(TEXT("noah_present")));
    Test.TestFalse(TEXT("Vareth erased"), Final->Flags.Contains(TEXT("vareth_present")));
    Test.TestEqual(TEXT("Riven helped once"), Final->Relationships.FindRef(TEXT("riven")), 1);
    Test.TestEqual(TEXT("Diary granted once"), Final->Inventory.FindRef(TEXT("edran_diary")), 1);
    Test.TestEqual(TEXT("Previous inventory preserved"), Final->Inventory.FindRef(TEXT("legacy_item")), 2);
    Test.TestTrue(TEXT("Discrepancy memories"), Final->Memories.Contains(TEXT("noah_forgotten")) &&
        Final->Memories.Contains(TEXT("vareth_survivor")));
    // Branch from the same serialized pre-choice save. Never touch a player slot.
    if (!Test.TestFalse(TEXT("Pre-choice snapshot captured"), BeforeChoice.IsEmpty())) return false;
    for (int32 I = 0; I < 4; ++I)
    {
        auto* Loaded = Cast<UEidolonCampaignSave>(UGameplayStatics::LoadGameFromMemory(BeforeChoice));
        if (!Subject->IsValidCheckpoint(Loaded)) return false;
        Subject->State = Loaded;
        const Step Choice{Input::Ending, 5, Endings[I], {}, I + 1};
        const auto Map = Destination(Port);
        bReject = true;
        if (Commit(Port, Map, Choice) || Subject->State.Get() != Loaded || !Subject->GetEnding().IsNone())
            return false;
        bReject = false;
        if (!Commit(Port, Map, Choice) || Subject->GetEnding() != Name(Choice.Id) ||
            Subject->GetEpilogue().IsEmpty() || !Port.CanResume() || !Available(Port).empty() ||
            Port.Has("noah_present") != (Choice.Id != "origin") || Commit(Port, Map, Choice))
        {
            Test.AddError(TEXT("Invalid terminal checkpoint after SaveGame round trip"));
            return false;
        }
    }
    return true;
}
#endif
