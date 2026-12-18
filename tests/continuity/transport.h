// Standalone services for the contract probe only. No physics, UHT,
// Unreal name table, garbage collection, file I/O or binary save compatibility.
#pragma once

#include "Dungeons/EidolonAbyssProgression.h"
#include "Dungeons/EidolonBranchLatchRules.h"
#include "Dungeons/EidolonCounterweightRules.h"
#include "Dungeons/EidolonMarrowLatchRules.h"
#include "Dungeons/EidolonMirrorRules.h"
#include "Dungeons/EidolonPincerWinchRules.h"
#include "Dungeons/EidolonSluiceRules.h"
#include "Quest/Route/EidolonCampaignRouteInput.h"
#include "Quest/Route/EidolonRouteAbyssRules.h"
#include "Quest/EidolonInteractionRange.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <deque>
#include <iostream>
#include <map>
#include <set>

#define UCLASS(...)
#define USTRUCT(...)
#define UFUNCTION(...)
#define UPROPERTY(...)
struct Probe;
#define GENERATED_BODY() friend struct Probe;
#define EIDOLON_API
#define WITH_DEV_AUTOMATION_TESTS 0
#define TEXT(Value) Value
#define UTF8_TO_TCHAR(Value) Value
#define UE_LOG(...) do {} while (false)
using int32 = std::int32_t;
using uint8 = std::uint8_t;
using uint32 = std::uint32_t;
using int64 = std::int64_t;
constexpr auto MAX_int32 = INT32_MAX;
struct USaveGame {};
struct FSubsystemCollectionBase {};
struct FString : std::string
{
    using std::string::string;
    FString(std::string S) : std::string(std::move(S)) {}
    FString() = default;
    void Reset() { clear(); }
    FString Right(int N) const { return substr(size() - N); }
    bool StartsWith(FString Prefix) const { return find(Prefix) == 0; }
    const char* operator*() const { return c_str(); }
    bool IsNone() const { return empty(); }
    bool IsEmpty() const { return empty(); }
    FString ToString() const { return *this; }
    template<class... Args> static FString Printf(const char* Format, Args... Values)
    {
        char Text[512];
        std::snprintf(Text, sizeof(Text), Format, Values...);
        return Text;
    }
};
using FName = FString;
const FName NAME_None{};
template<class T> struct TArray : std::vector<T>
{
    using std::vector<T>::vector;
    template<class V> void Emplace(V Value) { this->emplace_back(Value); }
    int Num() const { return static_cast<int>(this->size()); }
    bool IsValidIndex(int I) const { return I >= 0 && I < Num(); }
};
template<class T> struct TSet : std::set<T>
{
    void Add(T Value) { this->insert(Value); }
    void Remove(T Value) { this->erase(Value); }
    bool Contains(T Value) const { return this->count(Value); }
};
template<class K, class V> struct TMap : std::map<K,V>
{
    const V* Find(const K& Key) const { return this->count(Key) ? &this->at(Key) : nullptr; }
    void Add(K Key, V Value) { (*this)[Key] = Value; }
    V& FindOrAdd(const K& Key) { return (*this)[Key]; }
    V FindRef(const K& Key) const { return this->count(Key) ? this->at(Key) : V{}; }
};
template<class T> struct TObjectPtr
{
    T* Ptr;
    TObjectPtr(T* P = nullptr) : Ptr(P) {}
    T* Get() const { return Ptr; }
    bool IsValid() const { return Ptr != nullptr; }
    void Reset() { Ptr = nullptr; }
    T* operator->() const { return Ptr; }
    operator T*() const { return Ptr; }
};
template<class T> using TStrongObjectPtr = TObjectPtr<T>;
template<class T, class V> T* Cast(V* Value) { return dynamic_cast<T*>(Value); }
template<class T> inline std::deque<T> Pool;
template<class T> T* NewObject(void*) { return &Pool<T>.emplace_back(); }
template<class T> T* DuplicateObject(T* Original, void* Outer)
{
    auto* Copy = NewObject<T>(Outer);
    *Copy = *Original;
    return Copy;
}
struct FMath
{
    template<class T> static T Min(T A, T B) { return std::min(A, B); }
    template<class T> static T Max(T A, T B) { return std::max(A, B); }
    template<class T> static T Clamp(T V, T A, T B) { return std::clamp(V, A, B); }
};
struct FCommandLine { static bool Get() { return true; } };
struct FParse { static bool Param(bool Enabled, const char*) { return Enabled; } };
inline bool IsInGameThread() { return true; }
// Only input observations are simulated. The binding, ownership, distance
// and line-of-sight decisions come from EidolonFirstDescentInteraction.cpp.
template<class T> using TWeakObjectPtr = TObjectPtr<T>;
struct AActor;
struct FVector
{
    double X = 0., Y = 0., Z = 0.;
    FVector() = default;
    FVector(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
    FVector operator+(FVector V) const { return FVector(X + V.X, Y + V.Y, Z + V.Z); }
    static double DistSquared(FVector A, FVector B) { return (A.X - B.X) * (A.X - B.X) +
        (A.Y - B.Y) * (A.Y - B.Y) + (A.Z - B.Z) * (A.Z - B.Z); }
    bool ContainsNaN() const { return !std::isfinite(X); }
};
struct FRotator {};
struct FHitResult
{
    AActor* Hit = nullptr;
    AActor* GetActor() { return Hit; }
};
#define SCENE_QUERY_STAT(Name) 0
struct FCollisionQueryParams { FCollisionQueryParams(int, bool, const AActor*) {} };
constexpr int ECC_Visibility = 0;
struct UWorld
{
    struct AEidolonGameMode* Mode = nullptr;
    class AEidolonCharacter* Player = nullptr;
    struct AController* Controller = nullptr;
    AController* GetFirstPlayerController() const { return Controller; }
    AActor* SpawnResult = nullptr;
    int SpawnCalls = 0;
    std::vector<AActor*> Actors;
    FString TravelRequest;
    template<class T> T* GetAuthGameMode() { return Mode; }
    template<class T, class Params> T* SpawnActor(FVector, FRotator, Params)
    {
        ++SpawnCalls;
        return static_cast<T*>(SpawnResult);
    }
    template<class T, class Params> T* SpawnActor(bool ClassSet, FVector P, FRotator R, Params Options)
    {
        return ClassSet ? SpawnActor<T>(P, R, Options) : nullptr;
    }
    AActor* Occluder = nullptr;
    bool LineTraceSingleByChannel(FHitResult& Result, FVector, FVector, int, FCollisionQueryParams)
    {
        Result.Hit = Occluder;
        return Occluder != nullptr;
    }
    FString Path = "/Game/Eidolon/Maps";
    FString Level = "ValdrisPrologue";
    UWorld* GetPackage() { return this; }
    FString GetName() const { return Path; }
};
struct FPackageName
{
    static FString GetLongPackagePath(FString Path) { return Path; }
    static inline bool PackageExists = true;
    static inline FString MissingPackage;
    static bool DoesPackageExist(const FString& Package) { return PackageExists && Package != MissingPackage; }
};
struct AActor
{
    virtual ~AActor() = default;
    TSet<FName> Tags;
    bool ActorHasTag(const FName& Tag) const { return Tags.Contains(Tag); }
    explicit AActor(UWorld& InWorld) : World(&InWorld) {}
    UWorld* World;
    FVector Position;
    bool Authority = true, Destroyed = false;
    bool HasAuthority() const { return Authority; }
    bool IsActorBeingDestroyed() const { return Destroyed; }
    UWorld* GetWorld() const { return World; }
    FVector GetActorLocation() const { return Position; }
};
struct APawn : AActor
{
    using AActor::AActor;
    bool Controlled = true;
    bool IsPlayerControlled() const { return Controlled; }
    void GetActorEyesViewPoint(FVector& Eyes, FRotator&) const { Eyes = Position; }
};
struct UGameInstance
{
    class UEidolonCampaignSubsystem* Campaign = nullptr;
    template<class T> T* GetSubsystem() { return Campaign; }
    UWorld* GetWorld() const { return &World; }
    mutable UWorld World;
};
struct UGameInstanceSubsystem
{
    using Super = UGameInstanceSubsystem;
    virtual void Initialize(FSubsystemCollectionBase&) {}
    UGameInstance* GetGameInstance() const { return &FixtureInstance; }
    mutable UGameInstance FixtureInstance;
};
