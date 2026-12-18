#include "EidolonCampaignRouteGameMode.h"

#include "EidolonCampaignRoutePort.h"
#include "EidolonCampaignRouteInput.h"
#include "EidolonCampaignRouteText.h"
#include "../EidolonFirstDescentInteraction.h"
#include "../../Dungeons/EidolonAbyssActorBindings.h"
#include "../../EidolonArenaEnemy.h"
#include "../../EidolonCharacter.h"
#include "Engine/GameInstance.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"

namespace
{
    bool IsItalian()
    {
        return FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("it");
    }
    const TCHAR* Local(const TCHAR* It, const TCHAR* En) { return IsItalian() ? It : En; }
    const FString Root = TEXT("/Game/Eidolon/Maps/");
    constexpr int32 ExitStation = 5;
    constexpr int32 StationCount = 9;
    // Validate the old room's exit after a checkpoint changes the destination.
    // This binding is never committed as a second departure.
    const EidolonRoute::Step TravelExit{EidolonRoute::Input::Depart, ExitStation, "route_depart", {}};
}

UEidolonCampaignSubsystem* AEidolonCampaignRouteGameMode::Campaign() const
{
    auto* Instance = GetGameInstance();
    return Instance ? Instance->GetSubsystem<UEidolonCampaignSubsystem>() : nullptr;
}

FString AEidolonCampaignRouteGameMode::ResumeMap(UEidolonCampaignSubsystem& Subsystem)
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("EidolonAuthoredCampaign"))) return {};
    FEidolonCampaignRoutePort Port(Subsystem);
    if (!Port.CanResume()) return {};
    const auto Name = EidolonRoute::Destination(Port);
    return Root + UTF8_TO_TCHAR(Name.c_str());
}

void AEidolonCampaignRouteGameMode::StartPlay()
{
    AGameModeBase::StartPlay();
    auto* Subsystem = Campaign();
    auto* World = GetWorld();
    Here = Root + UGameplayStatics::GetCurrentLevelName(this);
    if (!World || !Subsystem || FPackageName::GetLongPackagePath(World->GetPackage()->GetName()) + TEXT("/") != Root ||
        Here != ResumeMap(*Subsystem)) return;
    for (int32 I = 0; I < StationCount; ++I)
    {
        auto* Marker = EidolonAbyss::FindTaggedActor<ATargetPoint>(*World,
            FName(*FString::Printf(TEXT("route_%d"), I)));
        // A broken optional station must not disable the entire chapter.
        if (Marker)
            for (const auto& Previous : Stations)
                if (Previous.Get() == Marker) return;
        Stations.Emplace(Marker);
    }
    SpawnPoint = EidolonAbyss::FindTaggedActor<ATargetPoint>(*World, TEXT("route_spawn"));
    if (SpawnPoint.IsValid())
        for (const auto& Station : Stations)
            if (Station.Get() == SpawnPoint.Get()) return;

    // Stair trials use the existing floor-specific markers. Chapter actions
    // require a unique role on the corresponding authored TargetPoint.
    if (!Here.StartsWith(Root + TEXT("StairFloor")))
    {
        SceneChapter = Subsystem->CurrentChapter().Id;
        for (const auto& Entry : EidolonRoute::Anchors)
        {
            if (Entry.Chapter != SceneChapter && Entry.Chapter != 0) continue;
            const FName Tag(UTF8_TO_TCHAR(Entry.Tag));
            if (BoundTargets.Contains(Tag) || !Stations.IsValidIndex(Entry.Station)) continue;
            const auto* Target = EidolonAbyss::FindTaggedActor<ATargetPoint>(*World, Tag);
            if (Target && Target == Stations[Entry.Station].Get()) BoundTargets.Add(Tag);
        }
    }
    bBound = true;
}

bool AEidolonCampaignRouteGameMode::HasTarget(const EidolonRoute::Step& Action) const
{
    if (!bBound || !Stations.IsValidIndex(Action.Station) ||
        (Action.Kind == EidolonRoute::Input::Defeat && !SpawnPoint.IsValid())) return false;
    const auto* Marker = Stations[Action.Station].Get();
    if (!Marker || Marker->IsActorBeingDestroyed() || Marker->GetWorld() != GetWorld() ||
        !Marker->HasAuthority() ||
        !Marker->ActorHasTag(FName(*FString::Printf(TEXT("route_%d"), Action.Station)))) return false;
    if (SceneChapter == 0)
        return Action == TravelExit || Action.Id == "route_trial" || Action.Id.find("route_mark_") == 0;
    const auto* Entry = EidolonRoute::FindAnchor(SceneChapter, Action.Id);
    if (!Entry || Entry->Station != Action.Station) return false;
    const FName Tag(UTF8_TO_TCHAR(Entry->Tag));
    return BoundTargets.Contains(Tag) && Marker->ActorHasTag(Tag);
}

bool AEidolonCampaignRouteGameMode::Near(const AEidolonCharacter* Player, int32 Station) const
{
    return bBound && IsValid(Player) && !Player->IsDefeated() &&
        Player == UGameplayStatics::GetPlayerCharacter(this, 0) && Stations.IsValidIndex(Station) &&
        Stations[Station].IsValid() && EidolonQuest::CanReachInteractionTarget(*Player, *Stations[Station].Get(), 180.0);
}

void AEidolonCampaignRouteGameMode::Travel(const FString& Package)
{
    if (!Package.IsEmpty() && FPackageName::DoesPackageExist(Package))
    {
        // OpenLevel queues travel. A same-map reload still matches Here until
        // the next world starts, so retire this scene's input and kill receipts.
        // ReloadCheckpoint remains callable if the engine cannot finish travel.
        bTravelRequested = true;
        Message.Reset();
        UGameplayStatics::OpenLevel(this, FName(*Package));
    }
    else Message = Local(TEXT("Mappa assente. Checkpoint conservato."), TEXT("Map unavailable. Checkpoint retained."));
}

void AEidolonCampaignRouteGameMode::ReloadCheckpoint()
{
    auto* Subsystem = Campaign();
    if (!Subsystem) return;
    FEidolonCampaignRoutePort Port(*Subsystem);
    if (!Port.Reload())
        UE_LOG(LogTemp, Warning, TEXT("Unable to read route checkpoint. Retaining in-memory state."));
    Travel(ResumeMap(*Subsystem));
}

void AEidolonCampaignRouteGameMode::Interact(AEidolonCharacter* Player) { Use(Player, false, 0); }
void AEidolonCampaignRouteGameMode::RecoverMemory(AEidolonCharacter* Player) { Use(Player, true, 0); }
void AEidolonCampaignRouteGameMode::SelectEnding(int32 Choice)
{
    if (Choice >= 1 && Choice <= 4)
        Use(Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)), false, Choice);
}

void AEidolonCampaignRouteGameMode::Use(AEidolonCharacter* Player, bool bMemory, int32 Choice)
{
    using namespace EidolonRoute;
    auto* Subsystem = Campaign();
    if (!bBound || bTravelRequested || !Subsystem || Opponent.IsValid() || !Subsystem->GetEnding().IsNone()) return;
    Message.Reset();
    const auto Next = ResumeMap(*Subsystem);
    if (Next != Here)
    {
        if (!bMemory && Choice == 0 && HasTarget(TravelExit) && Near(Player, ExitStation)) Travel(Next);
        return;
    }
    if (bRetryDefeat)
    {
        if (!bMemory && Choice == 0 && HasTarget(Encounter) && Near(Player, Encounter.Station)) SaveStep(Encounter);
        return;
    }
    FEidolonCampaignRoutePort Port(*Subsystem);
    for (const auto& Action : Available(Port))
    {
        if (!HasTarget(Action)) continue;
        const auto Command = ResolvePress(Action, bMemory, Choice,
            [this, Player](int Station) { return Near(Player, Station); });
        if (Command == Request::Reject) continue;
        if (Command == Request::Spawn) Spawn(Action);
        else SaveStep(Action);
        return;
    }
}

void AEidolonCampaignRouteGameMode::Spawn(const EidolonRoute::Step& Step)
{
    if (!SpawnPoint.IsValid() || Opponent.IsValid() || bRetryDefeat) return;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    const double Height = Step.Profile == "giant" ? 105.0 :
        (Step.Profile == "boss" || Step.Profile == "titan" ? 130.0 : 55.0);
    Opponent = GetWorld()->SpawnActor<AEidolonArenaEnemy>(SpawnPoint->GetActorLocation() + FVector(0, 0, Height),
        SpawnPoint->GetActorRotation(), Params);
    if (!Opponent.IsValid())
    {
        Message = Local(TEXT("Libera la zona e riprova al punto 1."), TEXT("Clear the area and retry at 1."));
        return;
    }
    Encounter = Step;
    // The delegate owns the transactional credit. Disable the legacy Arena auto-credit.
    Opponent->Configure(FName(UTF8_TO_TCHAR(Step.Profile.c_str())), Step.Ordinal, false);
    Opponent->OnEncounterDefeated.AddUObject(this, &AEidolonCampaignRouteGameMode::OnDefeated);
}

void AEidolonCampaignRouteGameMode::OnDefeated(AEidolonArenaEnemy& Enemy)
{
    if (!bBound || bTravelRequested || !EidolonRoute::ConfirmDefeat(Opponent.Get(), &Enemy,
        Enemy.GetWorld() == GetWorld(), Enemy.HasAuthority(), Enemy.GetHealth())) return;
    Opponent.Reset();
    bRetryDefeat = true;
    SaveStep(Encounter);
}

void AEidolonCampaignRouteGameMode::SaveStep(const EidolonRoute::Step& Step)
{
    auto* Subsystem = Campaign();
    if (!Subsystem || !HasTarget(Step) || Here != ResumeMap(*Subsystem)) return;
    // A cold restart follows the checkpoint even before the player uses the exit.
    // Keep the previous checkpoint if the destination isn't installed.
    const bool bDepart = Step.Kind == EidolonRoute::Input::Depart;
    if (bDepart || Step.Id == "route_stair_open" || Step.Id == "route_trial")
    {
        const int32 Chapter = Subsystem->CurrentChapter().Id + (bDepart ? 1 : 0);
        const int32 Floor = Step.Id == "route_trial" ? Step.Ordinal : Subsystem->GetFloor(true);
        const auto Destination = EidolonRoute::MapName(Chapter, Floor, !bDepart);
        if (Destination.empty() || !FPackageName::DoesPackageExist(Root + UTF8_TO_TCHAR(Destination.c_str())))
        {
            Message = Local(TEXT("Mappa assente. Checkpoint conservato. Riprova allo stesso punto."),
                            TEXT("Map unavailable. Checkpoint retained. Retry at the same marker."));
            return;
        }
    }
    FEidolonCampaignRoutePort Port(*Subsystem);
    if (!EidolonRoute::Commit(Port, TCHAR_TO_UTF8(*UGameplayStatics::GetCurrentLevelName(this)), Step))
    {
        Message = Local(TEXT("Salvataggio fallito. Riprova allo stesso punto."),
                        TEXT("Checkpoint failed. Retry at the same marker."));
        return;
    }
    bRetryDefeat = false;
    Message.Reset();
    // Keep the previous room bound until the player reaches its exit. On cold
    // restart the checkpoint takes the player directly to the new destination.
    if (bDepart) Travel(ResumeMap(*Subsystem));
}

FString AEidolonCampaignRouteGameMode::GetPrompt() const
{
    using namespace EidolonRoute;
    auto* Subsystem = Campaign();
    if (!Subsystem || !bBound)
        return Local(TEXT("Controlla mappa e checkpoint."), TEXT("Check the map and checkpoint."));
    if (!Message.IsEmpty()) return Message;
    if (!Subsystem->GetEnding().IsNone()) return Local(TEXT("Fine."), TEXT("The End."));
    if (bTravelRequested)
        return Local(TEXT("Viaggio in corso. R / Y per riprovare."), TEXT("Travel pending. R / Y to retry."));
    if (Opponent.IsValid()) return Local(TEXT("Sconfiggi l'avversario."), TEXT("Defeat the opponent."));
    if (bRetryDefeat && !HasTarget(Encounter))
        return Local(TEXT("Bersaglio assente. R / Y per ricaricare."), TEXT("Missing target. R / Y to reload."));
    if (bRetryDefeat) return Local(TEXT("E / X al punto 1 per salvare."), TEXT("E / X at 1 to retry saving."));
    if (ResumeMap(*Subsystem) != Here)
    {
        if (!HasTarget(TravelExit))
            return Local(TEXT("Uscita assente. R / Y per riprendere dal checkpoint."),
                         TEXT("Exit unavailable. R / Y to resume from the checkpoint."));
        return Local(TEXT("E / X al punto 6 per uscire."), TEXT("E / X at 6 to leave."));
    }

    FEidolonCampaignRoutePort Port(*Subsystem);
    const auto Options = Available(Port);
    FString Main, Optional, Missing;
    const auto* Player = Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    bool bNearby = false;
    for (const auto& Action : Options)
    {
        if (!HasTarget(Action))
        {
            if (Action.Station < 0)
                Missing = Local(TEXT("Obiettivo senza bersaglio."), TEXT("Unbound objective."));
            else if (Missing.IsEmpty())
                Missing = FString::Printf(TEXT("%s [%d]. %s"),
                    Local(TEXT("Bersaglio assente"), TEXT("Missing target")), Action.Station + 1,
                    Local(TEXT("Verifica la mappa."), TEXT("Check the map.")));
            continue;
        }
        if (Action.Kind == Input::Memory)
        {
            Optional += FString::Printf(TEXT("  |  M / R3 [%d] %s"), Action.Station + 1,
                UTF8_TO_TCHAR(Caption(Action, IsItalian())));
        }
        else if (Action.Id.find("route_call_") == 0)
        {
            if (Main.IsEmpty()) Main = Local(TEXT("E / X · Chiedi aiuto"), TEXT("E / X · Ask for help"));
            const auto* Ally = Action.Id == "route_call_riven" ? TEXT("Riven") :
                (Action.Id == "route_call_iris" ? TEXT("Iris") : TEXT("Selene"));
            Main += FString::Printf(TEXT(" [%d] %s"), Action.Station + 1, Ally);
        }
        else if (Action.Kind == Input::Ending)
        {
            Main = Local(TEXT("[6] 1 Custode   2 Origine   3 Gilda"), TEXT("[6] 1 Custodian   2 Origin   3 Guild"));
            if (Port.CanChoose("freedom")) Main += Local(TEXT("   4 Libertà"), TEXT("   4 Freedom"));
            Main += TEXT("   (D-pad)");
        }
        else if (Main.IsEmpty() || (!bNearby && Near(Player, Action.Station)))
        {
            const auto* Hint = Action.Kind == Input::Dialogue
                ? DialogueCue(SceneChapter, Action, IsItalian()) : Caption(Action, IsItalian());
            Main = FString::Printf(TEXT("E / X [%d] %s"), Action.Station + 1, UTF8_TO_TCHAR(Hint));
            bNearby = Near(Player, Action.Station);
        }
    }
    if (!Missing.IsEmpty())
    {
        if (Main.IsEmpty()) Main = Missing;
        else Optional += TEXT("  |  ") + Missing;
    }
    return Main + Optional;
}

FString AEidolonCampaignRouteGameMode::GetDialogue() const
{
    using namespace EidolonRoute;
    auto* Subsystem = Campaign();
    if (!Subsystem || !bBound) return {};
    if (!Subsystem->GetEnding().IsNone()) return Subsystem->GetEpilogue();
    if (bTravelRequested || Opponent.IsValid() || Here != ResumeMap(*Subsystem)) return {};
    const auto* Player = Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    FEidolonCampaignRoutePort Port(*Subsystem);
    const auto Chapter = Subsystem->CurrentChapter();
    for (const auto& Action : Available(Port))
    {
        if (!HasTarget(Action) || !Near(Player, Action.Station)) continue;
        if (Action.Kind == Input::Dialogue && Chapter.Dialogue.IsValidIndex(Action.Ordinal))
            return Chapter.Dialogue[Action.Ordinal];
        if (Action.Id == "route_edran_met" || Action.Id == "lost_memories")
        {
            const int32 Index = Action.Id == "route_edran_met" ? 0 : 1;
            if (Chapter.Id == 6 && Chapter.Dialogue.IsValidIndex(Index)) return Chapter.Dialogue[Index];
            return Index == 0 ? Local(TEXT("Edran — Anche a me hanno cambiato i ricordi."),
                                     TEXT("Edran — My memories changed too."))
                              : Local(TEXT("Edran — Prendi il diario. Ricorda i loro nomi."),
                                      TEXT("Edran — Take my diary. Remember their names."));
        }
        if (Action.Id == "route_aid_requested")
            return Local(TEXT("Eidolon — Non vediamo la via del ritorno. Accendi il segnale e torna da noi."),
                         TEXT("Eidolon — We cannot see our way home. Light the beacon and come back for us."));
        if (Action.Kind == Input::Inspect)
        {
            const char* Scene = MarkerLine(Action, IsItalian());
            if (*Scene) return UTF8_TO_TCHAR(Scene);
        }
        if (Action.Id == "noah_disappeared")
            return Local(TEXT("Elara — Noah? Di chi parli?"), TEXT("Elara — Noah? Who do you mean?"));
    }
    return {};
}

FString AEidolonCampaignRouteGameMode::GetNarrative() const
{
    auto* Subsystem = Campaign();
    if (!Subsystem || !Subsystem->GetEnding().IsNone()) return Super::GetNarrative();
    const auto Chapter = Subsystem->CurrentChapter();
    // Chapter 22 opens at home. Its manifest title gives away the discovery
    // and its region describes the far side of the passage, even on reload.
    if (Chapter.Id == 22 && !Subsystem->HasFlag(TEXT("route_noah_passage")))
        return FString::Printf(TEXT("%s %d | %s %d | Valdris"), Local(TEXT("Atto"), TEXT("Act")), Chapter.Act,
            Local(TEXT("Capitolo"), TEXT("Chapter")), Chapter.Id);
    if (!bBound) return Super::GetNarrative();
    FString Title = Super::GetNarrative();
    if (Chapter.Id == 7)
        Title += FString::Printf(TEXT("  |  %d/100"), Subsystem->GetObjectiveCount());
    if (Chapter.Id == 23 && Here.StartsWith(Root + TEXT("StairFloor")))
        Title += FString::Printf(TEXT("  |  %d/100"), FCString::Atoi(*Here.Right(3)));
    return Title;
}
