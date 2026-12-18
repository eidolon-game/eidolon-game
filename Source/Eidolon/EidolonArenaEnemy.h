#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EidolonArenaEnemy.generated.h"
class AEidolonArenaEnemy;
class UStaticMeshComponent;
DECLARE_MULTICAST_DELEGATE_OneParam(FOnArenaEnemyDefeated, AEidolonArenaEnemy&);
UCLASS()
class EIDOLON_API AEidolonArenaEnemy : public AActor
{
    GENERATED_BODY()
public:
    AEidolonArenaEnemy();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    void Configure(FName Type, int32 Difficulty);
    float GetHealth() const { return Health; }
    FOnArenaEnemyDefeated OnEncounterDefeated;
protected:
    void SetEncounterReach(float Centimetres) { Reach = Centimetres; }
    float GetEncounterReach() const { return Reach; }
    bool IsInWindup() const { return bWindingUp; }
    float RecoveryRemaining() const { return AttackCooldown; }
    float AttackPreparation() const
    {
        return bWindingUp ? 1.f - FMath::Clamp(Windup / WindupDuration, 0.f, 1.f) : 0.f;
    }
private:
    void OnLethalDamage();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    float Health = 60.f;
    float AttackCooldown = 0.f;
    float Windup = 0.f;
    float Damage = 12.f;
    float Speed = 180.f;
    float Reach = 140.f;
    float Recovery = 1.25f;
    float WindupDuration = .55f;
    bool bWindingUp = false;
    FName ObjectiveType;
    int32 OriginChapter = 0;
};
