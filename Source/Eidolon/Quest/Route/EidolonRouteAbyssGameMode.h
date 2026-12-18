#pragma once

#include "../../Dungeons/EidolonAuthoredAbyssGameMode.h"
#include "EidolonRouteAbyssGameMode.generated.h"

// Replace a generated floor by assigning its authored GameMode and layout at the same package path.
UCLASS()
class EIDOLON_API AEidolonRouteAbyssGameMode : public AEidolonAuthoredAbyssGameMode
{
    GENERATED_BODY()

public:
    void Interact(AEidolonCharacter* Player) override;
    FString GetNarrative() const override;
    FString GetDialogue() const override;
    FString GetPrompt() const override;

protected:
    FEidolonAbyssEncounter GetEncounter() const override;
    bool ConfigureEnemy(AEidolonArenaEnemy& Enemy) override;
    bool TryCompleteControl(UEidolonCampaignSubsystem& Campaign, AEidolonCharacter& Player,
        const ATargetPoint& Control) override;
    FString GetControlPrompt() const override;

private:
    void SpeakerDefeated(AEidolonArenaEnemy& Enemy);
    TWeakObjectPtr<AEidolonArenaEnemy> Speaker;
    int32 SpeakerRevision = INDEX_NONE;
    bool bHeardLastWord = false;
    FString RouteNotice;
};
