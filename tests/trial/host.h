// Standalone engine boundary. Movement observations are supplied by the test.
// No UE physics, input devices, serialization, renderer or gameplay timing.
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#undef UE_LOG
inline void PhaseLog(const char* Step,double) { std::cout << "Trial event " << Step << '\n'; }
#define UE_LOG(Category,Level,Format,...) PhaseLog(__VA_ARGS__)
#define TCHAR_TO_UTF8(Text) Text
using TCHAR = char;
struct FVector;
struct FRotator
{
    FVector Vector() const;
    double Yaw;
    FRotator(double = 0., double Y = 0., double = 0.) : Yaw(Y) {}
    static const FRotator ZeroRotator;
};
const FRotator FRotator::ZeroRotator;
struct FVector
{
    double X=0., Y=0., Z=0.;
    FVector() = default;
    explicit FVector(double S): X(S),Y(S),Z(S) {}
    FVector(double A,double B,double C): X(A),Y(B),Z(C) {}
    FVector operator+(FVector V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
    FVector operator-(FVector V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
    FVector operator*(double S) const { return {X*S,Y*S,Z*S}; }
    static double DotProduct(FVector A,FVector B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; }
    double SizeSquared() const { return DotProduct(*this,*this); }
    double SizeSquared2D() const { return X*X+Y*Y; }
    double Size2D() const { return std::hypot(X,Y); }
    static double DistSquared(FVector A,FVector B) { return (A-B).SizeSquared(); }
    bool IsNearlyZero() const { return SizeSquared()<1e-8; }
    bool ContainsNaN() const { return !std::isfinite(X+Y+Z); }
    FVector GetSafeNormal2D() const { return Size2D()>0 ? FVector(X/Size2D(),Y/Size2D(),0) : FVector(); }
    FRotator Rotation() const { return FRotator(0,std::atan2(Y,X)); }
    static const FVector ZeroVector;
};
const FVector FVector::ZeroVector;
FVector FRotator::Vector() const { return {std::cos(Yaw),std::sin(Yaw),0}; }
struct FInputActionValue
{
    float Axis;
    template<class T> T Get() const {return static_cast<T>(Axis);}
};
struct FTransform { FRotator R; FVector P; FTransform(FRotator Rot, FVector Pos):R(Rot),P(Pos){} };
struct FHitResult
{
    AActor* Hit = nullptr;
    AActor* GetActor() const { return Hit; }
    bool bBlockingHit = false;
    FVector ImpactNormal{0.,1.,0.};
};
#define SCENE_QUERY_STAT(Name) 0
struct FCollisionQueryParams
{
    FCollisionQueryParams(int=0,bool=false,const AActor* = nullptr){}
    void AddIgnoredActor(const AActor*) {}
};
struct FDamageEvent {};
struct AController;
struct APawn;
class AEidolonGameMode;
struct UClass { bool Dragon; };
template<class T> struct TSubclassOf
{
    UClass* Type=nullptr;
    UClass* Get() const { return Type; }
    void operator=(UClass* Value) { Type=Value; }
};
enum class ESpawnActorCollisionHandlingMethod { DontSpawnIfColliding };
struct FActorSpawnParameters { ESpawnActorCollisionHandlingMethod SpawnCollisionHandlingOverride; };
constexpr int ECC_Visibility=0, TG_PostPhysics=1;
struct UWorld
{
    AEidolonGameMode* Mode=nullptr;
    AController* PC=nullptr;
    AActor* Hit=nullptr;
    AActor* NextSweepBlocker=nullptr;
    FVector Normal{0.,1.,0.};
    std::vector<AActor*> Actors;
    AActor* Enemy=nullptr;
    APawn* Replacement=nullptr;
    FString Level="Trial08";
    template<class T> T* GetAuthGameMode() { return Mode; }
    AController* GetFirstPlayerController() { return PC; }
    double GetTimeSeconds() const { return 0.; } // No time claim.
    UWorld* GetPackage() { return this; }
    FString GetName() { return "/Game/Eidolon/QA"; }
    bool LineTraceSingleByChannel(FHitResult& R,FVector,FVector,int,FCollisionQueryParams)
    {
        R.Hit=Hit; R.ImpactNormal=Normal; return Hit!=nullptr;
    }
    template<class T> T* SpawnActor(UClass*,FVector,FRotator,FActorSpawnParameters);
};
struct FPackageName { static FString GetLongPackagePath(FString S){return S;} };
struct UEidolonCampaignSubsystem
{
    int Calls=0;
    struct Chapter { int Id=5; };
    Chapter CurrentChapter() const {return {};}
    void RecordObjective(FName) { ++Calls; }
};
struct UGameInstance
{
    UEidolonCampaignSubsystem Campaign;
    template<class T> T* GetSubsystem() {return &Campaign;}
} Instance;
struct AActor
{
    UWorld* World=nullptr;
    TSet<FName> Tags;
    FVector Pos, Facing{1,0,0};
    bool Dead=false, Collision=true, Authority=true;
    virtual ~AActor()=default;
    virtual void Tick(float) {}
    virtual void BeginPlay() {}
    virtual float TakeDamage(float,const FDamageEvent&, AController*,AActor*) {return 0.f;}
    bool HasAuthority() const { return Authority; }
    bool IsActorBeingDestroyed() const { return Dead; }
    void Destroy() { Dead=true; }
    void SetActorEnableCollision(bool C) { Collision=C; }
    bool GetActorEnableCollision() const { return Collision; }
    bool ActorHasTag(FName T) const { return Tags.Contains(T); }
    UWorld* GetWorld() const { return World; }
    UGameInstance* GetGameInstance() { return &Instance; }
    FVector GetActorLocation() const { return Pos; }
    FVector GetActorForwardVector() const { return Facing; }
    FVector GetActorRightVector() const { return {-Facing.Y,Facing.X,0}; }
    FRotator GetActorRotation() const { return Facing.Rotation(); }
    void SetActorRotation(FRotator Rot) { Facing={std::cos(Rot.Yaw),std::sin(Rot.Yaw),0}; }
    void SetActorScale3D(FVector) {}
    void AddActorWorldOffset(FVector D,bool Sweep,FHitResult* Result=nullptr)
    {
        // A single supplied sweep result, independent of visibility traces.
        if (Sweep && Result && World->NextSweepBlocker)
        {
            Result->Hit=std::exchange(World->NextSweepBlocker,nullptr);
            Result->bBlockingHit=true;
            return;
        }
        Pos=Pos+D;
    }
};
template<class T> bool IsValid(T* Value) { return Value && !Value->Dead; }
struct AStaticMeshActor : AActor {};
struct ATargetPoint : AActor {};
struct APlayerStart : AActor {};
struct APawn : AActor
{
    AController* Controller=nullptr;
    bool IsPlayerControlled() const { return Controller!=nullptr; }
    AController* GetController() const { return Controller; }
    void GetActorEyesViewPoint(FVector& P, FRotator&) const { P=Pos; }
};
struct AController
{
    APawn* Pawn=nullptr;
    bool Refuse=false;
    APawn* GetPawn() const { return Pawn; }
    void Possess(APawn* P)
    {
        if (Refuse) return;
        if (Pawn) Pawn->Controller=nullptr;
        Pawn=P; P->Controller=this;
    }
    FRotator GetControlRotation() const { return {}; }
    void SetControlRotation(FRotator) {}
};
struct Movement
{
    float GravityScale=1.f, MaxWalkSpeed=400.f;
    FVector Velocity;
    bool Ground=true, Disabled=false;
    bool IsMovingOnGround() const { return Ground && !Disabled; }
    bool IsFalling() const { return !Ground && !Disabled; }
    void DisableMovement() { Disabled=true; }
};
struct ACharacter : APawn
{
    Movement Move;
    FVector Desired;
    Movement* GetCharacterMovement(){return &Move;}
    FVector GetLastMovementInputVector() const { return Desired; }
    void AddMovementInput(FVector Dir,float V) { Desired=Dir*V; }
    void Jump() { Move.Ground=false; Move.Velocity.Z=500; }
    void StopJumping(){}
    void LaunchCharacter(FVector V,bool,bool) {Move.Ground=false; Move.Velocity=V;}
    virtual void PawnClientRestart(){}
    virtual void UnPossessed(){}
    virtual void SetupPlayerInputComponent(class UInputComponent*){}
};
struct AGameModeBase : AActor
{
    struct { bool bCanEverTick=false, bStartWithTickEnabled=false; int TickGroup=0; } PrimaryActorTick;
    virtual void StartPlay() {}
    APawn* SpawnDefaultPawnAtTransform(AController*, FTransform At)
    {
        auto* P=World->Replacement;
        if (P) { P->World=World; P->Pos=At.P; }
        return P;
    }
};
struct UGameplayStatics
{
    static APawn* GetPlayerCharacter(const AActor* A,int) { return A->World->PC->Pawn; }
    static FString GetCurrentLevelName(const AActor* A) { return A->World->Level; }
    static void ApplyDamage(AActor* Target,float D,AController* PC,AActor* Source,void*)
    {
        Target->TakeDamage(D,{},PC,Source);
    }
};
template<class T> struct TActorIterator
{
    std::vector<T*> Found;
    unsigned Index=0;
    explicit TActorIterator(UWorld* World)
    {
        for(auto* A : World->Actors) if(auto* Match=Cast<T>(A)) Found.push_back(Match);
    }
    explicit operator bool() const {return Index<Found.size();}
    void operator++(){++Index;}
    T* operator*() const {return Found[Index];}
    T* operator->() const {return **this;}
};
struct FInternationalization
{
    inline static bool Italian=true;
    static FInternationalization& Get() { static FInternationalization I; return I; }
    FInternationalization* GetCurrentLanguage(){return this;}
    FString GetTwoLetterISOLanguageName() const {return Italian?"it":"en";}
};
#define DECLARE_MULTICAST_DELEGATE_OneParam(Name,Type) struct Name { \
    std::function<void(Type)> F; \
    template<class T> void AddUObject(T* O,void(T::*M)(Type)) {F=[=](Type A){(O->*M)(A);};} \
    void Broadcast(Type A){if(F) F(A);} };
