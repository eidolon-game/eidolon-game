#include "EidolonTrialGameMode.h"
#include "EidolonTrialDragon.h"
#include "../EidolonFirstDescentInteraction.h"
#include "../Route/EidolonCampaignRouteInput.h"
#include "../../Dungeons/EidolonAbyssActorBindings.h"
#include "../../Dungeons/EidolonOssuaryTick.h"
#include "../../Dungeons/EidolonOssuaryTickRules.h"
#include "../../EidolonCharacter.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

namespace
{
    using EidolonTrial::Stage;

    const TCHAR* TrialText(const TCHAR* It, const TCHAR* En)
    {
        return FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("it") ? It : En;
    }

    ATargetPoint* Point(UWorld& World, FName Tag)
    {
        return EidolonAbyss::FindTaggedActor<ATargetPoint>(World, Tag);
    }

    AEidolonCharacter* Hero(const AEidolonTrialGameMode* Mode)
    {
        return Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(Mode, 0));
    }
}

AEidolonTrialGameMode::AEidolonTrialGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    MonsterClass = AEidolonOssuaryTick::StaticClass();
    DragonClass = AEidolonTrialDragon::StaticClass();
}

void AEidolonTrialGameMode::StartPlay()
{
    // Do not run Arena scenery, encounters or automatic campaign credit.
    AGameModeBase::StartPlay();
    auto* World = GetWorld();
    if (!HasAuthority() || !World ||
        UGameplayStatics::GetCurrentLevelName(this) != TEXT("Trial08") ||
        FPackageName::GetLongPackagePath(World->GetPackage()->GetName()) != TEXT("/Game/Eidolon/QA") ||
        !EidolonAbyss::FindTaggedActor<APlayerStart>(*World, TEXT("trial_start")) ||
        !EidolonAbyss::FindTaggedActor<AStaticMeshActor>(*World, TEXT("trial_wall"))) return;
    TSet<ATargetPoint*> Points;
    for (const TCHAR* Id : {TEXT("trial_motion"), TEXT("trial_monster"), TEXT("trial_dragon"),
                             TEXT("trial_monster_spawn"), TEXT("trial_dragon_spawn")})
    {
        auto* Marker = Point(*World, Id);
        if (!Marker || Points.Contains(Marker)) return;
        Points.Add(Marker);
    }
    bReady = true;
}

bool AEidolonTrialGameMode::ReadTrialPawnState(APawn* Subject, bool& bDodgeInvulnerable,
                                               bool& bDefeated, bool& bWallRunning) const
{
    bDodgeInvulnerable = bDefeated = bWallRunning = false;
    if (!bReady || !IsValid(Subject) || Subject->GetWorld() != GetWorld() || !Subject->IsPlayerControlled())
        return false;
    const auto* Player = Hero(this);
    if (Subject != Player) return false;
    bDefeated = Player->IsDefeated();
    bDodgeInvulnerable = !bDefeated && Player->IsDodging();
    bWallRunning = !bDefeated && Runner.Get() == Player && IsOnTrialWall();
    return true;
}

void AEidolonTrialGameMode::RestoreGravity()
{
    if (auto* Active = Runner.Get()) Active->GetCharacterMovement()->GravityScale = BaseGravity;
    Runner.Reset();
}

void AEidolonTrialGameMode::RecordStep(const TCHAR* What) const
{
    if (StartedAt >= 0.)
        UE_LOG(LogTemp, Display, TEXT("TRIAL08 %s elapsed_game_s=%.2f"), What, GetWorld()->GetTimeSeconds() - StartedAt);
}

void AEidolonTrialGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bReady) return;
    auto* Player = Hero(this);
    if (!IsValid(Player) || Player->IsDefeated() || !Player->IsPlayerControlled())
    {
        RestoreGravity();
        Run.Moves.Interrupt();
        return;
    }
    const auto Position = Player->GetActorLocation();
    if (Position.Z < -150.)
    {
        RestoreGravity();
        Run.Moves.Interrupt();
        UGameplayStatics::ApplyDamage(Player, 1000.f, nullptr, this, nullptr);
        return;
    }
    if (Run.Current != Stage::Motion && Run.Current != Stage::Crossing) return;
    auto* Movement = Player->GetCharacterMovement();
    const auto Input = Player->GetLastMovementInputVector();
    if (StartedAt < 0. && (!Input.IsNearlyZero() || Movement->Velocity.Z > 180. || Player->IsDodging()))
        StartedAt = GetWorld()->GetTimeSeconds();
    bool Contact = false;
    if (Run.Current == Stage::Crossing && Movement->IsFalling())
    {
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(TrialWall), false, Player);
        Contact = GetWorld()->LineTraceSingleByChannel(Hit, Position, Position - FVector(0,125,0), ECC_Visibility, Q)
            && Hit.GetActor() && Hit.ImpactNormal.Y > .93 &&
            Hit.GetActor() == EidolonAbyss::FindTaggedActor<AStaticMeshActor>(*GetWorld(), TEXT("trial_wall"));
    }
    const bool HadCrossing = Run.Current == Stage::Crossing;
    const bool WasRunning = Run.Moves.Running;
    const bool HadMotion = Run.Moves.Ready();
    Run.Observe({Position.X,Position.Y,Position.Z,Movement->Velocity.X,Movement->Velocity.Z,
                 Input.X,Movement->IsMovingOnGround(),Movement->IsFalling(),Player->IsDodging(),Contact,
                 !Input.IsNearlyZero(),Movement->MaxWalkSpeed > 500.f}, DeltaSeconds);
    if (!HadMotion && Run.Moves.Ready()) RecordStep(TEXT("motion"));
    if (!WasRunning && Run.Moves.Running) RecordStep(TEXT("wall_contact"));
    if (HadCrossing && Run.Current == Stage::Monster) RecordStep(TEXT("landed"));
    if (!Run.Moves.Running)
    {
        RestoreGravity();
        return;
    }
    if (Runner.Get() != Player)
    {
        RestoreGravity();
        Runner = Player;
        BaseGravity = Movement->GravityScale;
    }
    // CharacterMovement still sweeps the capsule. No teleport or position credit.
    Movement->GravityScale = 0.f;
    Movement->Velocity = FVector(EidolonTrial::WallSpeed, 0, 0);
}

void AEidolonTrialGameMode::Interact(AEidolonCharacter* Player)
{
    if (!bReady || !IsValid(Player) || Player != Hero(this) || Player->IsDefeated() ||
        !Player->GetCharacterMovement()->IsMovingOnGround() || bFighting) return;
    Notice.Reset();
    const bool Monster = Run.Current == Stage::Monster;
    if (Run.Current != Stage::Motion && !Monster && Run.Current != Stage::Dragon) return;
    auto* Trigger = Point(*GetWorld(), Run.Current == Stage::Motion ? TEXT("trial_motion") :
        Monster ? TEXT("trial_monster") : TEXT("trial_dragon"));
    if (!Trigger)
    {
        Notice = TrialText(TEXT("Punto di prova mancante o duplicato."), TEXT("Trial marker missing or duplicated."));
        return;
    }
    if (!EidolonQuest::CanReachInteractionTarget(*Player, *Trigger, 180.)) return;
    if (Run.Current == Stage::Motion)
    {
        if (Run.StartCrossing()) RecordStep(TEXT("checkpoint_wall"));
        return;
    }
    auto* Spawn = Point(*GetWorld(), Monster ? TEXT("trial_monster_spawn") : TEXT("trial_dragon_spawn"));
    UClass* Type = Monster ? MonsterClass.Get() : DragonClass.Get();
    if (Spawn && Type && Spawn != Trigger)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        auto* Enemy = GetWorld()->SpawnActor<AEidolonArenaEnemy>(Type, Spawn->GetActorLocation(),
            Spawn->GetActorRotation(), Params);
        if (IsValid(Enemy))
        {
            Enemy->Configure(Monster ? TEXT("ossuary_tick") : TEXT("boss"), Monster ? 2 : 25, false);
            Enemy->OnEncounterDefeated.AddUObject(this, &AEidolonTrialGameMode::Defeated);
            Opponent = Enemy;
            bFighting = true;
            RecordStep(Monster ? TEXT("monster_start") : TEXT("dragon_start"));
            return;
        }
    }
    Notice = TrialText(TEXT("Comparsa fallita. Libera la zona e riprova con E / X."),
                       TEXT("Spawn failed. Clear the area and retry with E / X."));
}

void AEidolonTrialGameMode::Defeated(AEidolonArenaEnemy& Source)
{
    auto* Player = Hero(this);
    if (!bFighting || !IsValid(Player) || Player->IsDefeated() ||
        !EidolonRoute::ConfirmDefeat(Opponent.Get(), &Source, Source.GetWorld() == GetWorld(),
                                     Source.HasAuthority(), Source.GetHealth())) return;
    if (!Run.Won(Run.Current)) return;
    Opponent.Reset();
    bFighting = false;
    RecordStep(Run.Current == Stage::Finished ? TEXT("dragon_down") : TEXT("monster_down"));
    if (Run.Current == Stage::Finished && Run.RecoveredDeath) RecordStep(TEXT("trial_complete"));
}

void AEidolonTrialGameMode::ReloadCheckpoint()
{
    if (!bReady) return;
    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Old = Hero(this);
    if (!PC || !IsValid(Old) || PC->GetPawn() != Old) return;
    AActor* Anchor = nullptr;
    if (Run.Current == Stage::Motion)
        Anchor = EidolonAbyss::FindTaggedActor<APlayerStart>(*GetWorld(), TEXT("trial_start"));
    else Anchor = Point(*GetWorld(), Run.Current == Stage::Crossing ? TEXT("trial_motion") :
                        Run.Current == Stage::Monster ? TEXT("trial_monster") : TEXT("trial_dragon"));
    Notice = TrialText(TEXT("Ripresa fallita. Verifica il punto e riprova con R / Y."),
                       TEXT("Restart failed. Check the marker and retry with R / Y."));
    if (!Anchor) return;
    auto* Enemy = Opponent.Get();
    const bool Dead = Old->IsDefeated();
    const bool OldCollision = Old->GetActorEnableCollision();
    const bool EnemyCollision = Enemy && Enemy->GetActorEnableCollision();
    Old->SetActorEnableCollision(false);
    if (Enemy) Enemy->SetActorEnableCollision(false);
    // Keep the original pawn and encounter until a replacement is possessed.
    const FTransform At(FRotator::ZeroRotator, Anchor->GetActorLocation());
    auto* NewPawn = SpawnDefaultPawnAtTransform(PC, At);
    auto* Fresh = Cast<AEidolonCharacter>(NewPawn);
    if (IsValid(Fresh) && !Fresh->IsDefeated()) PC->Possess(Fresh);
    if (!IsValid(Fresh) || Fresh->IsDefeated() || PC->GetPawn() != Fresh)
    {
        if (NewPawn) NewPawn->Destroy();
        if (PC->GetPawn() != Old) PC->Possess(Old);
        Old->SetActorEnableCollision(OldCollision);
        if (Enemy) Enemy->SetActorEnableCollision(EnemyCollision);
        return;
    }
    RestoreGravity();
    bFighting = false;
    Opponent.Reset();
    if (Enemy) Enemy->Destroy();
    Old->Destroy();
    PC->SetControlRotation(FRotator(-10,0,0));
    Run.Respawned(Dead);
    Notice.Reset();
    RecordStep(Dead ? TEXT("death_restart") : TEXT("restart"));
}

FString AEidolonTrialGameMode::GetNarrative() const
{
    return TrialText(TEXT("PROVA 08 | Fuori storia. Ignora l'obiettivo della campagna qui sotto."),
                     TEXT("TRIAL 08 | Outside the story. Ignore the campaign objective below."));
}

FString AEidolonTrialGameMode::GetDialogue() const
{
    if (!bReady) return {};
    if (Run.Current == Stage::Finished && Run.RecoveredDeath) return {};
    if (Run.Current == Stage::Crossing && Run.Moves.Missed) return {};
    if (Run.Current == Stage::Motion)
        return TrialText(TEXT("WASD | Maiusc corsa | Spazio salto | Q schivata"),
                         TEXT("WASD | Shift sprint | Space jump | Q dodge"));
    if (Run.Current == Stage::Crossing)
        return TrialText(TEXT("Costeggia il muro sinistro. Tieni avanti. Se cadi, premi R / Y."),
                         TEXT("Hug the left wall. Hold forward. If you fall, press R / Y."));
    if (bFighting && Opponent.IsValid())
        return FString::Printf(TEXT("%s %.0f"), TrialText(TEXT("Vita avversario"), TEXT("Enemy health")),
                               Opponent->GetHealth());
    return Run.RecoveredDeath ? TrialText(TEXT("Ripresa dopo morte verificata."), TEXT("Restart after defeat verified."))
        : TrialText(TEXT("Prova morte ancora da fare. Lasciati colpire, poi R / Y."),
                    TEXT("Death test pending. Take lethal damage, then R / Y."));
}

FString AEidolonTrialGameMode::GetPrompt() const
{
    if (!bReady) return TrialText(TEXT("Mappa di prova incompleta."), TEXT("Trial map incomplete."));
    if (!Notice.IsEmpty()) return Notice;
    const auto* Player = Hero(this);
    if (!IsValid(Player) || Player->IsDefeated())
        return TrialText(TEXT("R / Y per ripartire dal checkpoint."), TEXT("R / Y to restart at the checkpoint."));
    if (bFighting)
    {
        if (!Opponent.IsValid()) return TrialText(TEXT("Avversario assente. Premi R / Y."), TEXT("Enemy lost. Press R / Y."));
        if (const auto* Dragon = Cast<AEidolonTrialDragon>(Opponent.Get()))
            return Dragon->IsWaving() ? TrialText(TEXT("Onda frontale. Esci dalla traiettoria!"), TEXT("Frontal wave. Sidestep!"))
                : TrialText(TEXT("Drago di prova. Schiva di lato e colpisci il fianco."), TEXT("Trial dragon. Dodge sideways and flank."));
        const auto Offset = Opponent.Get()->GetActorLocation() - Player->GetActorLocation();
        if (Offset.SizeSquared2D() > FMath::Square(EidolonOssuaryTick::AggroRange))
            return TrialText(TEXT("Avvicinati alla Zecca per provocare il balzo."),
                             TEXT("Move closer to the Tick to bait its leap."));
        return TrialText(TEXT("Zecca d'ossario. Schiva il balzo e contrattacca."), TEXT("Ossuary Tick. Dodge the leap and counterattack."));
    }
    const auto& Moves = Run.Moves;
    switch (Run.Current)
    {
        case Stage::Motion:
            if (Moves.Walked < 200.) return TrialText(TEXT("Cammina per due metri."), TEXT("Walk two metres."));
            if (Moves.Sprinted < 300.) return TrialText(TEXT("Corri per tre metri."), TEXT("Sprint three metres."));
            if (!Moves.Jumped) return TrialText(TEXT("Salta e atterra."), TEXT("Jump and land."));
            if (Moves.Dodged < 60.) return TrialText(TEXT("Schiva a terra con Q / B."), TEXT("Dodge on the ground with Q / B."));
            return TrialText(TEXT("E / X al punto 1 prima del muro."), TEXT("E / X at marker 1 before the wall."));
        case Stage::Crossing:
            if (Moves.Missed)
                return TrialText(TEXT("Contatto interrotto. R / Y per tornare al punto 1."),
                                 TEXT("Wall contact lost. R / Y to return to marker 1."));
            if (Moves.Running) return TrialText(TEXT("Continua in avanti!"), TEXT("Keep moving forward!"));
            return TrialText(TEXT("Corri vicino al muro sinistro e salta tra le due linee."), TEXT("Sprint along the left wall and jump between the stripes."));
        case Stage::Monster:
            return TrialText(TEXT("Checkpoint 2. E / X al punto 2 per la Zecca."), TEXT("Checkpoint 2. E / X at marker 2 for the Tick."));
        case Stage::Dragon:
            return TrialText(TEXT("Checkpoint 3. E / X al punto 3 per il drago."), TEXT("Checkpoint 3. E / X at marker 3 for the dragon."));
        case Stage::Finished:
            return Run.RecoveredDeath ? TrialText(TEXT("Prova 08 conclusa."), TEXT("Trial 08 complete."))
                : TrialText(TEXT("Drago sconfitto. R / Y per riprovare la prova morte."), TEXT("Dragon down. Press R / Y to retry the death test."));
    }
    return {};
}
