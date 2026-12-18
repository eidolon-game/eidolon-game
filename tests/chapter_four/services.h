#pragma once
// Standalone substitutes only. No UE reflection, disk IO, actors or level travel.
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#define UCLASS(...)
#define USTRUCT(...)
#define UFUNCTION(...)
#define UPROPERTY(...)
#define GENERATED_BODY() friend struct Harness;
#define EIDOLON_API
#define UE_BUILD_DEVELOPMENT 0
#define UE_LOG(...) ((void)0)
#define TEXT(s) s
#define UE_ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

using int32 = std::int32_t;
using uint8 = std::uint8_t;
using uint32 = std::uint32_t;
using TCHAR = char;

struct FString : std::string
{
    using std::string::string;
    void Reset() { clear(); }
    bool IsNone() const { return empty(); }
    bool IsEmpty() const { return empty(); }
    bool StartsWith(const char* s) const { return find(s) == 0; }
    const char* operator*() const { return c_str(); }
    template<typename... Args>
    static FString Printf(const char* format, Args... args)
    {
        char s[256];
        std::snprintf(s, sizeof(s), format, args...);
        return s;
    }
};
using FName = FString;
template<class T> struct TSet : std::set<T>
{
    void Add(const T& v) { this->insert(v); }
    bool Contains(const T& v) const { return this->count(v) != 0; }
};
template<class K, class V> using TMap = std::map<K,V>;
template<class T> struct TArray : std::vector<T>
{
    bool IsValidIndex(int i) const { return i >= 0 && i < int(this->size()); }
};
template<class T> struct TObjectPtr
{
    T* Ptr = nullptr;
    TObjectPtr(T* p = nullptr) : Ptr(p) {}
    T* Get() const { return Ptr; }
    T* operator->() const { return Ptr; }
    operator T*() const { return Ptr; }
};

struct UWorld
{
    FString Level = "ValdrisPrologue";
    const UWorld* GetPackage() const { return this; }
    FString GetName() const { return Level; }
    const UWorld* GetWorld() const { return this; }
};
inline UWorld WorldFixture;
struct USaveGame {};
struct FSubsystemCollectionBase {};
struct UGameInstanceSubsystem
{
    virtual void Initialize(FSubsystemCollectionBase&) {}
    virtual void Deinitialize() {}
    const UWorld* GetGameInstance() const { return &WorldFixture; }
};

#include "EidolonCampaignSave.h"
#include "Integration/EidolonChapterFourHandoff.h"
#include "Dungeons/EidolonBranchLatchRules.h"
#include "Dungeons/EidolonCounterweightRules.h"
#include "Dungeons/EidolonSluiceRules.h"
#include "Dungeons/EidolonMarrowLatchRules.h"
#include "Dungeons/EidolonMirrorRules.h"
#include "Dungeons/EidolonPincerWinchRules.h"
#include "Quest/EidolonDescentScene.h"

inline void UEidolonCampaignSubsystem::Initialize(FSubsystemCollectionBase&) {}
inline void UEidolonCampaignSubsystem::Deinitialize() {}

using Save = UEidolonCampaignSave;
using CampaignType = UEidolonCampaignSubsystem;
inline constexpr int32 FinalFirstDescentCursor = EidolonCampaignEntry::FinalCursor;
inline bool IsInGameThread() { return true; }
inline std::deque<Save> Objects;
template<class T> T* DuplicateObject(T* value, CampaignType*)
{
    Objects.push_back(*value);
    return &Objects.back();
}
template<class T> T* Cast(Save* s) { return s; }
struct FCommandLine { static bool Get() { return true; } };
struct FParse
{
    inline static bool Authored = true;
    static bool Param(bool, const FString& name) { return Authored && name == "EidolonAuthoredCampaign"; }
};
struct FPackageName
{
    inline static bool Available = true;
    static FString GetLongPackagePath(const FString&) { return "/Game/Eidolon/Maps"; }
    static bool DoesPackageExist(const FString& path)
    {
        return Available && path == "/Game/Eidolon/Maps/AbyssFloor002";
    }
};

struct AActor {};
struct AEidolonCharacter { bool IsDefeated() const { return false; } };
struct USoundWave {};
template<class T> T* LoadObject(void*, const char*) { return nullptr; }
struct UGameplayStatics
{
    inline static AEidolonCharacter Player;
    inline static std::map<FString,Save> Slots;
    inline static bool RejectWrite = false, RejectRead = false;
    inline static int Attempts = 0, Writes = 0;
    inline static std::vector<FName> Travel;
    static FString GetCurrentLevelName(const UWorld* w) { return w->Level; }
    static bool DoesSaveGameExist(const FString& name, int) { return Slots.count(name) != 0; }
    static Save* LoadGameFromSlot(const FString& name, int)
    {
        if (RejectRead || Slots.count(name) == 0) return nullptr;
        Objects.push_back(Slots.at(name));
        return &Objects.back();
    }
    static bool SaveGameToSlot(const Save* s, const FString& name, int)
    {
        ++Attempts;
        if (RejectWrite) return false;
        Slots[name] = *s;
        ++Writes;
        return true;
    }
    static AEidolonCharacter* GetPlayerCharacter(void*, int) { return &Player; }
    static void OpenLevel(void*, const FName& name) { Travel.push_back(name); }
    static void PlaySound2D(void*, USoundWave*, float) {}
};

namespace EidolonQuest
{
    inline bool CanReachInteractionTarget(AEidolonCharacter&, const AActor&, double) { return false; }
}
inline const char* Display(const char* en, const char*) { return en; }

struct Anchor
{
    AActor Actor;
    const AActor* Get() const { return &Actor; }
    bool IsValid() const { return false; }
    const Anchor* Find(int) const { return this; }
};
struct Interaction
{
    int Nearby = 0;
    bool CanReachTarget(AEidolonCharacter&, const AActor&, int index, double) const
    { return index == Nearby; }
    bool CanInteract(AEidolonCharacter&, const AActor&, int, const EidolonFirstDescent::Event&, double) const
    { return false; }
};
struct AEidolonValdrisPrologueGameMode
{
    CampaignType& Source;
    explicit AEidolonValdrisPrologueGameMode(CampaignType& c) : Source(c) {}
    CampaignType* GetCampaign() const { return &Source; }
    Anchor Farewell, Toy, Anchors;
    Interaction FarewellInteraction, QuestInteraction;
    int FarewellLine = 0, EvidenceLine = 0;
    bool bWarningHeard = false;
    FString PromptOverride, Dialogue;
    void RefreshHousehold() {}
    void Interact(AEidolonCharacter*);
};
