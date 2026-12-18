#pragma once

#include "../../EidolonArenaEnemy.h"
#include "../../Dungeons/EidolonRootclawRules.h"
#include "../../Dungeons/EidolonRiftrootRules.h"
#include "EidolonTrialDragon.generated.h"

// Non-canon test opponent. Existing health, target, impact and defeat owner.
UCLASS()
class EIDOLON_API AEidolonTrialDragon : public AEidolonArenaEnemy
{
    GENERATED_BODY()
public:
    AEidolonTrialDragon();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* DamageInstigator, AActor* Causer) override;
    UFUNCTION(BlueprintPure, Category="Trial")
    bool IsWaving() const { return Wave.Current != EidolonRiftroot::Phase::Ready; }
    UFUNCTION(BlueprintPure, Category="Trial")
    bool IsStriking() const { return Strike.Current != EidolonRootclaw::Phase::Ready; }
private:
    EidolonRootclaw::Attack Strike;
    EidolonRiftroot::Attack Wave;
};
