#include "EidolonRouteAbyssGameMode.h"

#include "EidolonRouteAbyssRules.h"
#include "EidolonCampaignRouteGameMode.h"
#include "EidolonCampaignRouteInput.h"
#include "EidolonCampaignRoutePort.h"
#include "../../Dungeons/EidolonAbyssActorBindings.h"
#include "../../EidolonArenaEnemy.h"
#include "../../EidolonCampaignSubsystem.h"
#include "../../EidolonCharacter.h"
#include "Engine/TargetPoint.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

namespace
{
    const TCHAR* Local(const TCHAR* It, const TCHAR* En)
    {
        return FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName()
            == TEXT("it") ? It : En;
    }

    FName Tag(int32 Floor, const TCHAR* Suffix)
    {
        return FName(*FString::Printf(TEXT("abyss_%03d_%s"), Floor, Suffix));
    }
}

FEidolonAbyssEncounter AEidolonRouteAbyssGameMode::GetEncounter() const
{
    using namespace EidolonAbyss;
    const auto Name = UGameplayStatics::GetCurrentLevelName(this);
    const int32 Floor = FCString::Atoi(*Name.Right(3));
    // BindFloor also checks the entire package path, exact level name and unique actors.
    if (Floor <= QuarryThresholdFloor || Floor > GuardianFloor) return {};
    FEidolonAbyssEncounter Result;
    Result.Floor = Floor;
    Result.SpawnTag = Tag(Floor, TEXT("spawn"));
    Result.GateTag = Tag(Floor, TEXT("gate"));
    Result.EnemyClass = AEidolonArenaEnemy::StaticClass();
    Result.SpawnHeight = Floor % 10 == 0 ? 130.0 : 55.0;
    Result.bRequiresLever = Floor == 70;
    Result.FightItalian = TEXT("Schiva il colpo e contrattacca.");
    Result.FightEnglish = TEXT("Evade the blow and counterattack.");
    if (Floor == SpeakerFloor) Result.CompletionControlTag = Tag(Floor, TEXT("encounter"));
    if (Floor == GuardianFloor)
    {
        Result.CompletionKind = EventKind::GuardianDefeated;
        Result.CompletionTarget = Target::AbyssGuardian;
        Result.FightItalian = TEXT("Sconfiggi il Custode dell'Abisso.");
        Result.FightEnglish = TEXT("Defeat the Abyss Guardian.");
    }
    return Result;
}

bool AEidolonRouteAbyssGameMode::ConfigureEnemy(AEidolonArenaEnemy& Enemy)
{
    const int32 Floor = GetEncounter().Floor;
    Enemy.Configure(Floor % 10 == 0 ? FName(TEXT("boss")) : FName(TEXT("dungeon")), Floor);
    return true;
}

void AEidolonRouteAbyssGameMode::SpeakerDefeated(AEidolonArenaEnemy& Enemy)
{
    if (!EidolonRoute::ConfirmDefeat(Speaker.Get(), &Enemy, Enemy.GetWorld() == GetWorld(),
        Enemy.HasAuthority(), Enemy.GetHealth())) return;
    Speaker.Reset();
    bHeardLastWord = true;
}

bool AEidolonRouteAbyssGameMode::TryCompleteControl(UEidolonCampaignSubsystem& Campaign,
    AEidolonCharacter& Player, const ATargetPoint& Control)
{
    using namespace EidolonAbyss;
    const auto Encounter = GetEncounter();
    if (Encounter.Floor != SpeakerFloor || Campaign.GetAuthoredAbyssCompletedFloor() != SpeakerFloor - 1 ||
        !CanInteractAt(Player, &Control) || Speaker.IsValid()) return false;
    // The dungeon cached the control on entry. Recheck its role before either
    // receipt, including after a reload between the word and the gate.
    if (FindTaggedActor<ATargetPoint>(*GetWorld(), Encounter.CompletionControlTag) != &Control)
    {
        RouteNotice = Local(TEXT("Segnale centrale non valido. Verifica la mappa del piano 90."),
                            TEXT("Invalid central marker. Check the floor 90 map."));
        return false;
    }

    // Revision 90 is a saved speech receipt on floor 89. Do not respawn the speaker on reload.
    if (!bHeardLastWord && Campaign.GetAuthoredAbyssRevision() == SpeakerFloor - 1)
    {
        const auto* Marker = FindTaggedActor<ATargetPoint>(*GetWorld(), Encounter.SpawnTag);
        if (!Marker || Marker == &Control)
        {
            RouteNotice = Local(TEXT("Punto di comparsa non valido. Verifica la mappa del piano 90."),
                                TEXT("Invalid spawn point. Check the floor 90 map."));
            return false;
        }
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        Speaker = GetWorld()->SpawnActor<AEidolonArenaEnemy>(Encounter.EnemyClass,
            Marker->GetActorLocation() + FVector(0, 0, Encounter.SpawnHeight), Marker->GetActorRotation(), Params);
        if (!Speaker.IsValid())
        {
            RouteNotice = Local(TEXT("Libera la zona e riprova."), TEXT("Clear the spawn and retry."));
            return false;
        }
        ConfigureEnemy(*Speaker.Get());
        SpeakerRevision = Campaign.GetAuthoredAbyssRevision();
        Speaker->OnEncounterDefeated.AddUObject(this, &AEidolonRouteAbyssGameMode::SpeakerDefeated);
        return false;
    }
    const auto Receipt = EidolonRoute::SpeakerReceipt(Encounter.Floor, Campaign.GetAuthoredAbyssCompletedFloor(),
        Campaign.GetAuthoredAbyssRevision(), bHeardLastWord, SpeakerRevision);
    if (!Receipt || !Campaign.CommitAuthoredAbyssEvent(*Receipt))
    {
        ReportCheckpointSaveFailure();
        return false;
    }
    ClearNotice();
    return Receipt->Kind == EventKind::FloorCleared;
}

void AEidolonRouteAbyssGameMode::Interact(AEidolonCharacter* Player)
{
    RouteNotice.Reset();
    auto* Campaign = GetCampaign();
    if (!Campaign || !FEidolonCampaignRoutePort::AcceptsDescent(*Campaign))
    {
        RouteNotice = Local(TEXT("Verifica il checkpoint della Prima Discesa."),
                            TEXT("Check the First Descent checkpoint."));
        return;
    }
    if (GetEncounter().Floor != EidolonAbyss::GuardianFloor ||
        Campaign->GetAuthoredAbyssCompletedFloor() != EidolonAbyss::GuardianFloor)
    {
        Super::Interact(Player);
        return;
    }
    if (UGameplayStatics::GetCurrentLevelName(this) != TEXT("AbyssFloor100") ||
        FPackageName::GetLongPackagePath(GetWorld()->GetPackage()->GetName()) != TEXT("/Game/Eidolon/Maps") ||
        !IsValid(Player) || !CanUseFloor(*Campaign) || !Campaign->HasFlag(TEXT("abyss_guardian_defeated"))) return;
    const auto* ReturnExit = EidolonAbyss::FindTaggedActor<ATargetPoint>(*GetWorld(), Tag(100, TEXT("exit")));
    if (!ReturnExit)
    {
        RouteNotice = Local(TEXT("Uscita non valida. Verifica la mappa del piano 100."),
                            TEXT("Exit unavailable. Check the floor 100 map."));
        return;
    }
    if (!CanInteractAt(*Player, ReturnExit)) return;
    const FString Destination = TEXT("/Game/Eidolon/Maps/CampaignChapter04");
    // The descent receipt alone does not guarantee that the Guild scene can
    // bind its objectives. Use the same read-only gate as the receiving map.
    if (AEidolonCampaignRouteGameMode::ResumeMap(*Campaign) != Destination)
    {
        RouteNotice = Local(TEXT("Verifica il checkpoint del ritorno a Valdris."),
                            TEXT("Check the Valdris return checkpoint."));
        return;
    }
    if (FPackageName::DoesPackageExist(Destination))
        UGameplayStatics::OpenLevel(this, FName(*Destination));
    else
        RouteNotice = Local(TEXT("Manca la mappa del ritorno a Valdris."), TEXT("Missing Valdris return map."));
}

FString AEidolonRouteAbyssGameMode::GetNarrative() const
{
    const int32 Floor = GetEncounter().Floor;
    const TCHAR* Names[] = {
        Local(TEXT("Miniere Perdute"), TEXT("Lost Mines")), Local(TEXT("Regno Sommerso"), TEXT("Sunken Kingdom")),
        Local(TEXT("Terre di Cristallo"), TEXT("Crystal Lands")), Local(TEXT("Necropoli"), TEXT("Necropolis")),
        Local(TEXT("Fucine Infernali"), TEXT("Infernal Forges")), Local(TEXT("Cittadella Inversa"), TEXT("Inverted Citadel")),
        Local(TEXT("Santuario del Silenzio"), TEXT("Sanctuary of Silence")), Local(TEXT("Cuore dell'Abisso"), TEXT("Heart of the Abyss"))
    };
    if (Floor <= 21 || Floor > 100) return {};
    return FString::Printf(TEXT("%s | %d/100"), Names[(Floor - 21) / 10], Floor);
}

FString AEidolonRouteAbyssGameMode::GetDialogue() const
{
    const auto* Campaign = GetCampaign();
    if (!Campaign || !CanUseFloor(*Campaign)) return {};
    const int32 Floor = GetEncounter().Floor;
    if (Floor == 70)
        return Local(TEXT("Kael — Una statua immensa. Ai piedi, creature più piccole."),
                     TEXT("Kael — A towering statue. Smaller creatures at its feet."));
    if (Floor == 90 && (bHeardLastWord || Campaign->GetAuthoredAbyssRevision() >= 90))
        return Local(TEXT("«Ricorda.»"), TEXT("“Remember.”"));
    if (Floor == 100 && Campaign->HasFlag(TEXT("abyss_guardian_defeated")))
        return Local(TEXT("Kael — Il simbolo della Gilda. La porta è chiusa dall'esterno."),
                     TEXT("Kael — The Guild emblem. The door is locked from outside."));
    return {};
}

FString AEidolonRouteAbyssGameMode::GetControlPrompt() const
{
    if (Speaker.IsValid()) return Local(TEXT("Sconfiggi la creatura."), TEXT("Defeat the creature."));
    const auto* Campaign = GetCampaign();
    if (Campaign && Campaign->GetAuthoredAbyssRevision() == EidolonAbyss::SpeakerFloor)
        return Local(TEXT("E / X al segnale centrale per aprire il passaggio."),
                     TEXT("E / X at the central marker to open the gate."));
    if (bHeardLastWord)
        return Local(TEXT("E / X al segnale centrale per salvare il ricordo."),
                     TEXT("E / X at the central marker to save the memory."));
    return Local(TEXT("E / X al segnale centrale."), TEXT("E / X at the central marker."));
}

FString AEidolonRouteAbyssGameMode::GetPrompt() const
{
    if (!RouteNotice.IsEmpty()) return RouteNotice;
    const auto* Campaign = GetCampaign();
    if (Campaign && GetEncounter().Floor == 100 && Campaign->GetAuthoredAbyssCompletedFloor() == 100)
        return Local(TEXT("E / X all'uscita per tornare a Valdris."), TEXT("E / X at the exit to return to Valdris."));
    return Super::GetPrompt();
}
