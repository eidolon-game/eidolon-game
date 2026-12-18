#include "EidolonValdrisPrologueGameMode.h"

#include "../EidolonCampaignSubsystem.h"
#include "../EidolonCharacter.h"
#include "EidolonCampaignEntry.h"
#include "EidolonCampaignProbe.h"
#include "Engine/GameInstance.h"
#include "Engine/TargetPoint.h"
#include "Engine/StaticMeshActor.h"
#include "Sound/SoundWave.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

namespace
{
    using namespace EidolonFirstDescent;
    constexpr double InteractionRange = 220.0;
    constexpr int32 Registration = 0;
    constexpr int32 Descent = 1;
    constexpr int32 Return = 4;
    constexpr int32 Dormitory = 5;
    constexpr int32 Reveal = 6;

    const FString AbyssMap = TEXT("/Game/Eidolon/Maps/AbyssFloor001");
    const FName PrologueMap = TEXT("/Game/Eidolon/Maps/ValdrisPrologue");

#if UE_BUILD_DEVELOPMENT
    // Same predicate after the successful write and on a fresh process, before any input.
    bool IsNoahCheckpoint(const UEidolonCampaignSubsystem& Campaign)
    {
        const auto Saved = Campaign.ReadRouteCheckpoint();
        return Saved.Chapter == 3 && Saved.Cursor == EidolonCampaignEntry::FinalCursor &&
            Saved.ObjectiveCount == 0 && !Saved.RivenSpoken && !Saved.SecondDayResolved &&
            !Saved.HasEnding && Saved.Abyss.CompletedFloor == 0 && !Saved.Abyss.RicordaHeard &&
            Campaign.GetFloor(false) == 0 && Campaign.GetFloor(true) == 0 &&
            Campaign.HasFlag(TEXT("chapter_1_resolved")) && Campaign.HasFlag(TEXT("chapter_2_resolved")) &&
            !Campaign.HasFlag(TEXT("noah_disappeared")) && Campaign.HasVeyrEvidence();
    }
#endif

    const TCHAR* Display(const TCHAR* English, const TCHAR* Italian)
    {
        return FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("it")
            ? Italian : English;
    }

    ATargetPoint* FindAnchor(UWorld* World, FName Tag)
    {
        ATargetPoint* Match = nullptr;
        for (TActorIterator<ATargetPoint> It(World); It; ++It)
        {
            if (!It->ActorHasTag(Tag)) continue;
            if (Match)
            {
                UE_LOG(LogTemp, Error, TEXT("Valdris has multiple targets for %s"), *Tag.ToString());
                return nullptr;
            }
            Match = *It;
        }
        if (!Match) UE_LOG(LogTemp, Error, TEXT("Valdris target %s is missing"), *Tag.ToString());
        return Match;
    }
}

UEidolonCampaignSubsystem* AEidolonValdrisPrologueGameMode::GetCampaign() const
{
    const auto* Instance = GetGameInstance();
    return Instance ? Instance->GetSubsystem<UEidolonCampaignSubsystem>() : nullptr;
}

void AEidolonValdrisPrologueGameMode::StartPlay()
{
    AGameModeBase::StartPlay();
    if (!UEidolonCampaignSubsystem::UsesAuthoredCampaignSlot())
    {
        PromptOverride = Display(TEXT("Start the campaign with Launch-Campaign-Prototype.bat."),
                                 TEXT("Avvia la campagna con Launch-Campaign-Prototype.bat."));
        return;
    }
    UWorld* World = GetWorld();
    if (!World || UGameplayStatics::GetCurrentLevelName(this) != TEXT("ValdrisPrologue") ||
        FPackageName::GetLongPackagePath(World->GetPackage()->GetName()) != TEXT("/Game/Eidolon/Maps"))
    {
        PromptOverride = Display(TEXT("Valdris prologue layout is unavailable."),
                                 TEXT("Il prologo di Valdris non è disponibile."));
        return;
    }

    if (auto* Anchor = FindAnchor(World, TEXT("veyr_farewell")))
    {
        if (FarewellInteraction.BindTarget(Registration, Steps[Registration].Target, *Anchor))
            Farewell = Anchor;
    }

    const TPair<int32, FName> Layout[] = {
        {Registration, TEXT("guild_registration")}, {Descent, TEXT("abyss_entrance")},
        {Dormitory, TEXT("guild_dormitory")}, {Reveal, TEXT("veyr_reveal_door")}
    };
    for (const auto& Entry : Layout)
    {
        if (auto* Anchor = FindAnchor(World, Entry.Value))
        {
            if (QuestInteraction.BindTarget(Entry.Key, Steps[Entry.Key].Target, *Anchor))
                Anchors.Add(Entry.Key, Anchor);
        }
    }

    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        if (It->ActorHasTag(TEXT("veyr_after_reveal")))
        {
            It->SetActorHiddenInGame(true);
            Toy = *It;
        }
    }
    if (auto* Campaign = GetCampaign())
    {
        if (Campaign->HasPendingFirstDescentSurfaceReturn() && !Campaign->CompleteFirstDescentSurfaceReturn())
            PromptOverride = Display(TEXT("Checkpoint failed. Retry at the Abyss entrance."),
                                     TEXT("Salvataggio fallito. Riprova all'ingresso dell'Abisso."));
        RefreshHousehold();
#if UE_BUILD_DEVELOPMENT
        if (!EidolonCampaignProbe::Get().Slot.IsEmpty() && Anchors.Num() == 4 && Farewell.IsValid())
        {
            const int32 ChapterId = Campaign->CurrentChapter().Id;
            const int32 Cursor = Campaign->GetFirstDescentCursor();
            const TCHAR* Next = ChapterId == 1 && Cursor == 0 ? TEXT("veyr_farewell") :
                ChapterId == 2 && Cursor == Descent ? TEXT("abyss_floor_1") :
                ChapterId == 2 && Cursor == Dormitory ? TEXT("dormitory_night") :
                Toy.IsValid() && IsNoahCheckpoint(*Campaign) ? TEXT("meet_riven") : TEXT("other");
            UE_LOG(LogTemp, Display,
                TEXT("EIDOLON_QA event=map name=ValdrisPrologue chapter=%d cursor=%d objective=%s"),
                ChapterId, Cursor, Next);
        }
#endif
    }
}

void AEidolonValdrisPrologueGameMode::RefreshHousehold()
{
    const auto* Campaign = GetCampaign();
    if (auto* Prop = Toy.Get())
        Prop->SetActorHiddenInGame(!Campaign || !Campaign->HasVeyrEvidence());
}

void AEidolonValdrisPrologueGameMode::Interact(AEidolonCharacter* Player)
{
    auto* Campaign = GetCampaign();
    if (!UEidolonCampaignSubsystem::UsesAuthoredCampaignSlot() || !Campaign || !Player || Player != UGameplayStatics::GetPlayerCharacter(this, 0) || Player->IsDefeated()) return;
    PromptOverride.Reset();
    const auto Chapter = Campaign->CurrentChapter();
    const auto SaveFailure = [this]()
    {
        PromptOverride = Display(TEXT("Checkpoint failed. Interact to retry."),
                                 TEXT("Salvataggio fallito. Interagisci per riprovare."));
    };

    if (Chapter.Id == 1)
    {
        const AActor* Target = Farewell.Get();
        if (!Target || !FarewellInteraction.CanReachTarget(*Player, *Target, Registration, InteractionRange)) return;
        if (Chapter.Dialogue.IsValidIndex(FarewellLine))
        {
            Dialogue = Chapter.Dialogue[FarewellLine++];
            return;
        }
        if (!Campaign->BeginValdrisFirstDescent()) { SaveFailure(); return; }
        Dialogue.Reset();
        return;
    }
    const bool bAuthoredDescent = Chapter.Id == EidolonAbyss::Chapter;
    if (Chapter.Id != 2 && Chapter.Id != 3 && !bAuthoredDescent) return;

    const int32 Cursor = Campaign->GetFirstDescentCursor();
    const bool bSecondDay = Chapter.Id == 3;
    // Revisiting the bench never submits another quest event or reward.
    if (bSecondDay && Campaign->HasVeyrEvidence() && Toy.IsValid()
        && EidolonQuest::CanReachInteractionTarget(*Player, *Toy.Get(), InteractionRange))
    {
        const TCHAR* Lines[] = {
            Display(TEXT("Kael: Who made this little horse?"), TEXT("Kael: Chi ha fatto questo cavallino?")),
            Display(TEXT("Darius: We made it together for your brother."), TEXT("Darius: L'abbiamo fatto insieme per tuo fratello.")),
            Display(TEXT("Lyra: Noah takes it to bed every night."), TEXT("Lyra: Noah se lo porta a letto tutte le sere.")),
            Display(TEXT("Kael: Yesterday there were only four of us."), TEXT("Kael: Ieri eravamo solo in quattro."))
        };
        Dialogue = Lines[EvidenceLine];
        EvidenceLine = (EvidenceLine + 1) % UE_ARRAY_COUNT(Lines);
        return;
    }
    if (bSecondDay && Campaign->HasFlag(TEXT("chapter_3_riven_spoken")))
    {
        const auto* Guild = Anchors.Find(Registration);
        const auto* Target = Guild ? Guild->Get() : nullptr;
        if (!Target || !QuestInteraction.CanReachTarget(*Player, *Target, Registration, InteractionRange)) return;
        if (!bWarningHeard)
        {
            Dialogue = Display(TEXT("Adventurer: Whatever happens, don't tell the Guild Master."),
                               TEXT("Avventuriero: Qualunque cosa accada, non parlarne con il Maestro della Gilda."));
            bWarningHeard = true;
            return;
        }
        if (!Campaign->FinishSecondDay()) SaveFailure();
        else Dialogue.Reset();
        return;
    }
    if (bAuthoredDescent || bSecondDay || (Cursor >= Descent && Cursor <= Return))
    {
        const auto* Entrance = Anchors.Find(Descent);
        const auto* Target = Entrance ? Entrance->Get() : nullptr;
        if (!Target || !QuestInteraction.CanReachTarget(*Player, *Target, Descent, InteractionRange)) return;

        if (Chapter.Id == 2 && Cursor == Return && Campaign->HasPendingFirstDescentSurfaceReturn())
        {
            if (!Campaign->CompleteFirstDescentSurfaceReturn()) SaveFailure();
            return;
        }
        FString Destination = AbyssMap;
        if (bAuthoredDescent)
        {
            namespace Route = EidolonCampaignEntry;
            const auto Next = Route::Plan(Campaign->ReadRouteCheckpoint());
            if (Next.Result != Route::Status::Ready) return;
            const auto Verified = Route::Resolve(Campaign->ReadRouteCheckpoint(), Next.TargetFloor,
                Next.ExpectedRevision, [&Destination](int Floor)
                {
                    Destination = FString::Printf(TEXT("/Game/Eidolon/Maps/AbyssFloor%03d"), Floor);
                    return FPackageName::DoesPackageExist(Destination);
                });
            if (Verified.Result != Route::Status::Ready)
            {
                PromptOverride = FString::Printf(TEXT("%s %d %s"), Display(TEXT("Floor"), TEXT("Piano")),
                    Next.TargetFloor, Display(TEXT("unavailable. Checkpoint retained. Try again at the entrance."),
                    TEXT("non disponibile. Salvataggio conservato. Riprova all'ingresso.")));
                return;
            }
        }
        else if (!FPackageName::DoesPackageExist(Destination))
        {
            PromptOverride = Display(TEXT("The route to the Abyss is unavailable."),
                                     TEXT("Il passaggio per l'Abisso non è disponibile."));
            return;
        }
        UGameplayStatics::OpenLevel(this, FName(*Destination));
        return;
    }

    const auto* Entry = Anchors.Find(Cursor);
    const auto* Target = Entry ? Entry->Get() : nullptr;
    if (!Target || Cursor < 0 || static_cast<std::size_t>(Cursor) >= Steps.size()) return;

    const Event Input{2, "mq_02", static_cast<std::size_t>(Cursor), Steps[Cursor]};
    if (!QuestInteraction.CanInteract(*Player, *Target, Cursor, Input, InteractionRange)) return;
    if (!Campaign->CommitFirstDescentEvent(Input)) { SaveFailure(); return; }

    switch (Cursor)
    {
        case Registration:
#if UE_BUILD_DEVELOPMENT
            if (!EidolonCampaignProbe::Get().Slot.IsEmpty())
                UE_LOG(LogTemp, Display, TEXT("EIDOLON_QA event=completed objective=guild_register chapter=%d cursor=%d"),
                    Campaign->CurrentChapter().Id, Campaign->GetFirstDescentCursor());
#endif
            Dialogue = Display(TEXT("Registrar: Go down to the first floor and report back alive."),
                               TEXT("Addetto: Scendi al primo piano e torna a rapporto."));
            break;
        case Dormitory:
            Dialogue = Display(TEXT("The next morning, Kael set out for home."),
                               TEXT("La mattina seguente, Kael si incamminò verso casa."));
            break;
        case Reveal:
            RefreshHousehold();
#if UE_BUILD_DEVELOPMENT
            if (!EidolonCampaignProbe::Get().Slot.IsEmpty() && Toy.IsValid() && IsNoahCheckpoint(*Campaign))
                UE_LOG(LogTemp, Display, TEXT("EIDOLON_QA event=completed objective=noah_reveal chapter=%d cursor=%d"),
                    Campaign->CurrentChapter().Id, Campaign->GetFirstDescentCursor());
#endif
            Dialogue = Display(TEXT("Noah: Big brother!   Elara: Noah waited up for you all night."),
                               TEXT("Noah: Fratellone!   Elara: Noah ti ha aspettato tutta la notte."));
            if (auto* Theme = LoadObject<USoundWave>(nullptr,
                TEXT("/Game/Eidolon/FirstDescent/Audio/music_valdris_family.music_valdris_family")))
                UGameplayStatics::PlaySound2D(this, Theme, 0.6f);
            break;
    }
}

void AEidolonValdrisPrologueGameMode::ReloadCheckpoint()
{
    if (auto* Campaign = GetCampaign(); Campaign && !Campaign->LoadCampaign())
        UE_LOG(LogTemp, Warning, TEXT("Valdris checkpoint unavailable. Keeping the current campaign."));
    UGameplayStatics::OpenLevel(this, PrologueMap);
}

FString AEidolonValdrisPrologueGameMode::GetPrompt() const
{
    if (!PromptOverride.IsEmpty()) return PromptOverride;
    const auto* Campaign = GetCampaign();
    if (!Campaign) return {};

    const int32 Chapter = Campaign->CurrentChapter().Id;
    if (Chapter == 1)
        return Display(TEXT("Speak to your family."), TEXT("Parla con la tua famiglia."));
    if (Chapter == 3)
        return Campaign->HasFlag(TEXT("chapter_3_riven_spoken"))
            ? Display(TEXT("Speak to the adventurer outside the Guild."), TEXT("Parla con l'avventuriero fuori dalla Gilda."))
            : Display(TEXT("Inspect the toy on the bench or meet Riven on floor one."),
                      TEXT("Esamina il gioco sulla panca o raggiungi Riven al primo piano."));
    if (Chapter == EidolonAbyss::Chapter)
    {
        const auto Next = EidolonCampaignEntry::Plan(Campaign->ReadRouteCheckpoint());
        if (Next.Result == EidolonCampaignEntry::Status::PreviewEnd)
            return Display(TEXT("End of preview. Your progress is saved."),
                           TEXT("Fine dell'anteprima. Progressi salvati."));
        if (Next.Result != EidolonCampaignEntry::Status::Ready)
            return Display(TEXT("Cannot resume from this checkpoint."), TEXT("Impossibile riprendere da questo salvataggio."));
        return FString::Printf(TEXT("%s %d."), Display(TEXT("Use the Abyss entrance to reach floor"),
            TEXT("Usa l'ingresso dell'Abisso per raggiungere il piano")), Next.TargetFloor);
    }
    if (Chapter != 2) return {};

    switch (Campaign->GetFirstDescentCursor())
    {
        case Registration:
            return Display(TEXT("Register at the Guild."), TEXT("Registrati alla Gilda."));
        case Descent: case 2: case 3: case Return:
            return Display(TEXT("Use the Abyss entrance."), TEXT("Usa l'ingresso dell'Abisso."));
        case Dormitory:
            return Display(TEXT("Rest at the Guild dormitory."), TEXT("Riposa nel dormitorio della Gilda."));
        case Reveal:
            return Display(TEXT("Return to the Veyr home."), TEXT("Torna a casa Veyr."));
        default:
            return {};
    }
}

FString AEidolonValdrisPrologueGameMode::GetDialogue() const
{
    return Dialogue;
}

const AActor* AEidolonValdrisPrologueGameMode::FirstDescentDestination() const
{
    const auto* Campaign = GetCampaign();
    if (!Campaign) return nullptr;
    const int32 Chapter = Campaign->CurrentChapter().Id;
    if (Chapter == 1) return Farewell.Get();
    int32 Step = Descent;
    if (Chapter == 2)
    {
        const int32 Cursor = Campaign->GetFirstDescentCursor();
        if (Cursor == Registration || Cursor == Dormitory || Cursor == Reveal) Step = Cursor;
    }
    else if (Chapter == 3 && Campaign->HasFlag(TEXT("chapter_3_riven_spoken")))
        Step = Registration;
    else if (Chapter == EidolonAbyss::Chapter)
    {
        if (EidolonCampaignEntry::Plan(Campaign->ReadRouteCheckpoint()).Result != EidolonCampaignEntry::Status::Ready)
            return nullptr;
    }
    else if (Chapter != 3)
        return nullptr;
    const auto* Destination = Anchors.Find(Step);
    return Destination ? Destination->Get() : nullptr;
}
