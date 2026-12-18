#pragma once

// Intentionally model only the slot boundary. Load returns a distinct object.
struct UGameplayStatics
{
    static inline std::optional<UEidolonCampaignSave> Slot;
    static inline bool WriteFailure = false;
    static inline bool ReadFailure = false;
    static inline int Attempts = 0;
    static inline int Writes = 0;
    static FString GetCurrentLevelName(UWorld* World) { return World->Level; }
    static FString GetCurrentLevelName(UGameInstance* Instance) { return Instance->World.Level; }
    static FString GetCurrentLevelName(const AEidolonGameMode* Mode) { return Mode->GetWorld()->Level; }
    static AEidolonCharacter* GetPlayerCharacter(const AEidolonGameMode* Mode, int Index)
    {
        assert(Index == 0);
        return Mode->GetWorld()->Player;
    }
    static void OpenLevel(AEidolonGameMode* Mode, FName Name) { Mode->GetWorld()->TravelRequest = Name; }
    static void OpenLevel(AEidolonGameMode* Mode, FName Name, bool Absolute, const FString& Option)
    {
        assert(Absolute && Option == "AbyssCheckpoint");
        OpenLevel(Mode, Name);
    }
    static bool HasOption(const FString& Options, const FString& Option) { return Options == Option; }
    static bool DoesSaveGameExist(const FString& Id, int Index)
    {
        assert(Id == "EidolonAuthoredCampaign01" && Index == 0);
        return Slot.has_value();
    }
    static UEidolonCampaignSave* LoadGameFromSlot(const FString& Id, int Index)
    {
        if (ReadFailure || !DoesSaveGameExist(Id, Index)) return nullptr;
        return DuplicateObject(&Slot.value(), nullptr);
    }
    static bool SaveGameToSlot(UEidolonCampaignSave* State, const FString& Id, int Index)
    {
        assert(Id == "EidolonAuthoredCampaign01" && Index == 0);
        ++Attempts;
        if (WriteFailure) return false;
        ++Writes;
        Slot = *State;
        return true;
    }
};
