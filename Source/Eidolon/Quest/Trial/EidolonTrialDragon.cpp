#include "EidolonTrialDragon.h"

#include "../../EidolonCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AEidolonTrialDragon::AEidolonTrialDragon()
{
    // Geometry only for the collision and facing test. No gameplay sockets.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube.Succeeded()) return;
    const auto Part = [&](const TCHAR* Name, FVector Offset, FVector Size, FRotator Rotation)
    {
        auto* Piece = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        Piece->SetupAttachment(GetRootComponent());
        Piece->SetStaticMesh(Cube.Object);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetRelativeLocationAndRotation(Offset, Rotation);
        Piece->SetRelativeScale3D(Size);
        Piece->ComponentTags.Add(TEXT("trial_proxy"));
    };
    Part(TEXT("TrialSnout"), {48,0,24}, {.56,.32,.26}, {0,0,0});
    Part(TEXT("TrialTail"), {-65,0,0}, {1.05,.17,.15}, {12,0,0});
    for (int Sign : {-1,1})
        Part(Sign < 0 ? TEXT("TrialWingL") : TEXT("TrialWingR"),
            {-15.,Sign*67.,43.}, {.45,1.25,.06}, {0.,Sign*22.,-Sign*32.});
}

void AEidolonTrialDragon::Tick(float DeltaSeconds)
{
    // Replace the arena's automatic melee tick, never run two attacks together.
    AActor::Tick(DeltaSeconds);
    auto* Player = Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!HasAuthority() || !IsValid(Player) || Player->IsDefeated() || GetHealth() <= 0.f) return;
    const FVector Offset = Player->GetActorLocation() - GetActorLocation();
    const double Range = Offset.Size2D();
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TrialAttack), false, this);
    const bool Sight = !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(),
        Player->GetActorLocation(), ECC_Visibility, Query) || Hit.GetActor() == Player;
    if (!IsWaving() && !IsStriking())
    {
        if (!Sight || FMath::Abs(Offset.Z) > 175.) return;
        if (Range > 480.)
        {
            SetActorRotation(Offset.GetSafeNormal2D().Rotation());
            AddActorWorldOffset(Offset.GetSafeNormal2D() * FMath::Min(155. * DeltaSeconds, Range - 480.), true);
            return;
        }
        Strike.Begin(EidolonRootclaw::Move::Thrust, false);
    }
    if (Strike.Current == EidolonRootclaw::Phase::Aim && Sight)
        SetActorRotation(Offset.GetSafeNormal2D().Rotation());
    const double Ahead = FVector::DotProduct(Offset, GetActorForwardVector());
    const double Side = FVector::DotProduct(Offset, GetActorRightVector());
    if (IsWaving())
    {
        if (Wave.TryHit(Sight, Ahead, Side, Offset.Z))
            UGameplayStatics::ApplyDamage(Player, 26.f, nullptr, this, nullptr);
        Wave.AdvanceTime(DeltaSeconds);
    }
    else
    {
        if (Strike.TryHit(Sight, Ahead, Side, Offset.Z, DeltaSeconds))
            UGameplayStatics::ApplyDamage(Player, 35.f, nullptr, this, nullptr);
        Strike.AdvanceTime(DeltaSeconds);
        if (!IsStriking()) Wave.Begin(EidolonRiftroot::Move::RockWedge);
    }
}

float AEidolonTrialDragon::TakeDamage(float Amount, const FDamageEvent& Event, AController* DamageInstigator, AActor* Causer)
{
    auto* Player = Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!HasAuthority() || !IsValid(Player) || Player->IsDefeated() || Player != Causer ||
        !DamageInstigator || DamageInstigator != Player->GetController() || !FMath::IsFinite(Amount)) return 0.f;
    return Super::TakeDamage(Amount, Event, DamageInstigator, Causer);
}
