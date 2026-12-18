#pragma once

#include "../EidolonGameMode.h"
#include "../Quest/EidolonFirstDescentInteraction.h"
#include "EidolonValdrisPrologueGameMode.generated.h"

class UEidolonCampaignSubsystem;
class AEidolonCharacter;

UCLASS()
class EIDOLON_API AEidolonValdrisPrologueGameMode : public AEidolonGameMode
{
    GENERATED_BODY()

public:
    void StartPlay() override;
    void Interact(AEidolonCharacter* Player) override;
    void ReloadCheckpoint() override;
    FString GetPrompt() const override;
    FString GetDialogue() const override;
    const AActor* FirstDescentDestination() const override;
    bool UsesFirstDescentHUD() const override { return true; }
    bool ShowsArenaObjectiveCounter() const override { return false; }
    void SelectEnding(int32) override {}
    void RecoverMemory(AEidolonCharacter*) override {}

private:
    UEidolonCampaignSubsystem* GetCampaign() const;

    void RefreshHousehold();
    TWeakObjectPtr<AActor> Toy;
    int32 EvidenceLine = 0;
    FEidolonFirstDescentInteraction FarewellInteraction;
    FEidolonFirstDescentInteraction QuestInteraction;
    TWeakObjectPtr<AActor> Farewell;
    TMap<int32, TWeakObjectPtr<AActor>> Anchors;
    FString PromptOverride;
    FString Dialogue;
    int32 FarewellLine = 0;
    bool bWarningHeard = false;
};
