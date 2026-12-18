#pragma once
// Deterministic observations at the engine boundary. The checked-out GameMode
// still binds its targets, handles input, requests spawns and decides travel.
#include "Quest/Route/EidolonCampaignRouteText.h"
#include <functional>

#define TCHAR_TO_UTF8(Value) Value
using TCHAR = char;
inline bool IsItalian() { return true; }
struct FCString { static int Atoi(const char* S) { return std::atoi(S); } };
template<class T> bool IsValid(T* P) { return P && !P->Destroyed; }

class AEidolonCharacter : public APawn
{
public:
    using APawn::APawn;
    bool Dead = false;
    bool IsDefeated() const { return Dead; }
    void RestartArena();
    void Interact();
    void RecoverMemory();
    void ChooseOne();
    void ChooseTwo();
    void ChooseThree();
    void ChooseFour();
};
class ATargetPoint : public AActor
{
public:
    using AActor::AActor;
    FRotator GetActorRotation() const { return {}; }
};
// Enumerate the fixture actors. Tag and uniqueness checks are the real
// EidolonAbyss::FindTaggedActor, compiled from the checked-out source.
template<class T> class TActorIterator
{
public:
    explicit TActorIterator(UWorld* InWorld) : World(InWorld) {}
    explicit operator bool() const { return Index < World->Actors.size(); }
    void operator++() { ++Index; }
    T* operator*() const { return World->Actors[Index]; }
    T* operator->() const { return **this; }
private:
    UWorld* World;
    std::size_t Index = 0;
};
enum class ESpawnActorCollisionHandlingMethod { DontSpawnIfColliding };
struct FActorSpawnParameters { ESpawnActorCollisionHandlingMethod SpawnCollisionHandlingOverride; };
class AEidolonArenaEnemy : public AActor
{
public:
    using AActor::AActor;
    static bool StaticClass() { return true; }
    void Destroy() { Destroyed = true; }
    float Health = 1.f;
    float GetHealth() const { return Health; }
    FName Profile;
    int Ordinal = 0;
    void Configure(FName Name, int Tier, bool Credit = true)
    {
        assert(!Credit || GetWorld()->Level.StartsWith("AbyssFloor"));
        Profile = Name;
        Ordinal = Tier;
    }
    struct Delegate
    {
        std::function<void(AEidolonArenaEnemy&)> Broadcast;
        template<class T> void AddUObject(T* Owner, void (T::*Callback)(AEidolonArenaEnemy&))
        {
            Broadcast = [=](auto& Source){ (Owner->*Callback)(Source); };
        }
    } OnEncounterDefeated;
};
struct AGameModeBase
{
    FString OptionsString;
    virtual AActor* ChoosePlayerStart_Implementation(AController*) { return nullptr; }
    virtual void StartPlay() {}
    virtual ~AGameModeBase() = default;
};
struct AEidolonGameMode : AGameModeBase
{
    using Super = AEidolonGameMode;
    UGameInstance* FixtureInstance = nullptr;
    UGameInstance* GetGameInstance() const { return FixtureInstance; }
    UWorld* GetWorld() const { return FixtureInstance->GetWorld(); }
    virtual void Interact(AEidolonCharacter*) = 0;
    virtual void RecoverMemory(AEidolonCharacter*) = 0;
    virtual void SelectEnding(int32) = 0;
    virtual void ReloadCheckpoint() = 0;
    virtual FString GetPrompt() const = 0;
    virtual FString GetDialogue() const = 0;
    virtual FString GetNarrative() const { return {}; }
    virtual bool ShowsArenaObjectiveCounter() const = 0;
};
