// Extra engine observations required by the authored Abyss GameMode.
constexpr int32 INDEX_NONE = -1;
template<class T> using TSubclassOf = bool;
struct AController
{
    AEidolonCharacter* Pawn;
    AEidolonCharacter* GetPawn() const { return Pawn; }
};
struct APlayerStart : AActor { using AActor::AActor; };
class AStaticMeshActor : public AActor
{
public:
    using AActor::AActor;
    bool Collision = true, Hidden = false;
    void SetActorEnableCollision(bool Enabled) { Collision = Enabled; }
    void SetActorHiddenInGame(bool Value) { Hidden = Value; }
};
struct FPaths
{
    static FString Combine(const FString& Dir, const FString& File) { return Dir + "/" + File; }
};
struct FInternationalization
{
    static inline bool Italian = true;
    static FInternationalization& Get() { static FInternationalization Current; return Current; }
    FInternationalization* GetCurrentLanguage() { return this; }
    FString GetTwoLetterISOLanguageName() const { return Italian ? "it" : "en"; }
};
