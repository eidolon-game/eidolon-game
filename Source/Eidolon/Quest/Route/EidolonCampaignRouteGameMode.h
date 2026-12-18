#pragma once

#include "../../EidolonGameMode.h"
#include "EidolonCampaignRoute.h"
#include "EidolonCampaignRouteGameMode.generated.h"

class AEidolonArenaEnemy;
class ATargetPoint;
class UEidolonCampaignSubsystem;

UCLASS()
class EIDOLON_API AEidolonCampaignRouteGameMode : public AEidolonGameMode
{
    GENERATED_BODY()

public:
    void StartPlay() override;
    void Interact(AEidolonCharacter* Player) override;
    void RecoverMemory(AEidolonCharacter* Player) override;
    void SelectEnding(int32 Choice) override;
    void ReloadCheckpoint() override;
    FString GetPrompt() const override;
    FString GetDialogue() const override;
    FString GetNarrative() const override;
    bool ShowsArenaObjectiveCounter() const override { return false; }
    static FString ResumeMap(UEidolonCampaignSubsystem& Campaign);

private:
    UEidolonCampaignSubsystem* Campaign() const;
    bool HasTarget(const EidolonRoute::Step& Action) const;
    bool Near(const AEidolonCharacter* Player, int32 Station) const;
    void Use(AEidolonCharacter* Player, bool bMemory, int32 Choice);
    void Spawn(const EidolonRoute::Step& Step);
    void OnDefeated(AEidolonArenaEnemy& Enemy);
    void SaveStep(const EidolonRoute::Step& Step);
    void Travel(const FString& Package);
    FString Here;
    FString Message;
    int32 SceneChapter = 0;
    TSet<FName> BoundTargets;
    TArray<TWeakObjectPtr<ATargetPoint>> Stations;
    TWeakObjectPtr<ATargetPoint> SpawnPoint;
    TWeakObjectPtr<AEidolonArenaEnemy> Opponent;
    EidolonRoute::Step Encounter{};
    bool bRetryDefeat = false;
    bool bTravelRequested = false;
    bool bBound = false;
};
