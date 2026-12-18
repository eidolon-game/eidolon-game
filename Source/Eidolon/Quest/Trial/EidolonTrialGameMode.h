#pragma once

#include "../../EidolonGameMode.h"
#include "Templates/SubclassOf.h"
#include "EidolonTrialRules.h"
#include "EidolonTrialGameMode.generated.h"

class AEidolonArenaEnemy;
class AEidolonCharacter;
class AEidolonTrialDragon;
class AEidolonOssuaryTick;
class APawn;

UCLASS()
class EIDOLON_API AEidolonTrialGameMode : public AEidolonGameMode
{
    GENERATED_BODY()
public:
    AEidolonTrialGameMode();
    void StartPlay() override;
    void Tick(float DeltaSeconds) override;
    void Interact(AEidolonCharacter* Player) override;
    void ReloadCheckpoint() override;
    void SelectEnding(int32) override {}
    void RecoverMemory(AEidolonCharacter*) override {}
    FString GetNarrative() const override;
    FString GetDialogue() const override;
    FString GetPrompt() const override;
    bool ShowsArenaObjectiveCounter() const override { return false; }
    UFUNCTION(BlueprintPure, Category="Trial")
    bool IsOnTrialWall() const { return Run.Moves.Running; }

    // Sample on the game thread using the animation instance's pawn owner.
    // The dodge window measures immunity, not the length of the roll clip.
    UFUNCTION(BlueprintPure, Category="Trial")
    bool ReadTrialPawnState(APawn* Subject, bool& bDodgeInvulnerable, bool& bDefeated, bool& bWallRunning) const;

protected:
    UPROPERTY(EditDefaultsOnly, Category="Trial")
    TSubclassOf<AEidolonOssuaryTick> MonsterClass;
    UPROPERTY(EditDefaultsOnly, Category="Trial")
    TSubclassOf<AEidolonTrialDragon> DragonClass;

private:
    void RestoreGravity();
    void Defeated(AEidolonArenaEnemy& Source);
    void RecordStep(const TCHAR* What) const;
    EidolonTrial::Run Run;
    TWeakObjectPtr<AEidolonArenaEnemy> Opponent;
    TWeakObjectPtr<AEidolonCharacter> Runner;
    float BaseGravity = 1.f;
    double StartedAt = -1.;
    bool bReady = false;
    bool bFighting = false;
    FString Notice;
};
