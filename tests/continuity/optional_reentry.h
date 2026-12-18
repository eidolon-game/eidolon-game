// Only the initial checkpoint and the fork for the two button orders are supplied
// by the fixture. All subsequent state changes go through the production port.
#ifdef NDEBUG
#error This standalone probe requires assertions.
#endif

using Store = UGameplayStatics;
using Button = void (AEidolonCharacter::*)();
constexpr Button E = &AEidolonCharacter::Interact;
constexpr Button M = &AEidolonCharacter::RecoverMemory;
constexpr Button Four = &AEidolonCharacter::ChooseFour;
enum Outcome { Ignored, WriteFailed, Saved };

struct Probe
{
    UEidolonCampaignSubsystem Game;
    FEidolonCampaignRoutePort Port{Game};
    UWorld& World = Game.GetGameInstance()->World;
    const UEidolonCampaignSave& Live() const { return *Game.State.Get(); }
    Probe()
    {
        FSubsystemCollectionBase Collection;
        Game.Initialize(Collection);
        if (Store::Slot) assert(Same(Live(), *Store::Slot) && Port.CanResume());
    }
};

// Fixture preparation only. Consume mandatory receipts up to each breakpoint.
// This does not exercise fights, physical travel or any of the four endings.
void StopBefore(const std::string& Id)
{
    using namespace EidolonRoute;
    Probe P;
    for (int N = 0; N < 500; ++N)
    {
        auto Options = Available(P.Port);
        assert(!Options.empty());
        const auto& Next = Options.front();
        if (Next.Id == Id) return;
        assert(Next.Kind != Input::Memory && Next.Kind != Input::Ending);
        P.World.Level = Destination(P.Port);
        assert(Commit(P.Port, P.World.Level, Next) && Same(P.Live(), *Store::Slot));
    }
    assert(false && "unreachable breakpoint");
}

struct Room : Probe
{
    AEidolonCampaignRouteGameMode Scene;
    AEidolonCharacter Player{World};
    std::deque<ATargetPoint> Markers;

    Room()
    {
        World.Level = EidolonRoute::Destination(Port);
        Scene.FixtureInstance = Game.GetGameInstance();
        Scene.FixtureInstance->Campaign = &Game;
        World.Mode = &Scene;
        World.Player = &Player;
        for (int I = 0; I <= StationCount; ++I)
        {
            auto& Marker = Markers.emplace_back(World);
            Marker.Position = Positions[I];
            BindFixtureTags(World.Level, I, Marker);
            World.Actors.push_back(&Marker);
        }
        Scene.StartPlay();
        assert(Scene.ResumeMap(Game) == Root + World.Level);
    }

    void Hint(const char* Text) const { assert(Scene.GetPrompt().find(Text) != FString::npos); }

    void Press(const char* Id, Button Key, Outcome Expected)
    {
        // Resolve even a currently unavailable action from authoring, never from Available().
        const auto& Target = Targets.at({Root + World.Level, Id});
        const auto& Marker = Markers.at(Target.Slot);
        assert(Marker.ActorHasTag(Target.Role) && FVector::DistSquared(Target.Position, Marker.Position) == 0);
        Player.Position = Target.Position;
        const auto Before = Live();
        const int Attempts = Store::Attempts, Writes = Store::Writes;
        Store::WriteFailure = Expected == WriteFailed;
        (Player.*Key)();
        Store::WriteFailure = false;
        assert(Store::Attempts == Attempts + (Expected != Ignored) && Store::Writes == Writes + (Expected == Saved));
        assert(!World.SpawnCalls && World.TravelRequest.empty() && Port.CanResume() && Same(Live(), *Store::Slot));
        if (Expected == Saved) assert(!Before.Flags.Contains(Id) && Port.Has(Id));
        else assert(Same(Before, Live()));
        if (Expected == WriteFailed) Hint("Salvataggio fallito");
    }

    void Restart()
    {
        const auto* Before = &Live();
        const auto Attempts = Store::Attempts;
        Player.RestartArena();
        assert(World.TravelRequest == Root + World.Level && Attempts == Store::Attempts);
        assert(&Live() != Before && Same(*Before, Live()) && Same(Live(), *Store::Slot));
    }
};

void ChooseIris()
{
    StopBefore("route_call_riven");
    {
        Room R;
        assert(!R.Port.Has("route_edran_met") && !R.Port.Owns("edran_diary"));
        R.Press("lost_memories", M, Ignored);
        R.Press("route_aid_requested", M, Ignored); // role exists before the fracture
        R.Press("route_aid_beacon", M, Ignored); // Iris's own marker
        R.Press("route_edran_met", M, Saved);
        R.Press("route_call_iris", E, WriteFailed);
        R.Restart();
    }
    {
        Room R;
        R.Hint("Iris");
        R.Press("route_call_iris", E, Saved);
        R.Restart();
    }
    Room R;
    R.Press("route_call_iris", E, Ignored);
    R.Press("route_call_selene", E, Ignored);
    assert(R.Scene.GetDialogue().empty());
    R.Hint("Riven");
    R.Press("route_dialogue_17_0", E, Saved); // former call point now acknowledges dialogue only
    R.Press("route_call_riven", E, Ignored);
    R.Hint("Selene");
    assert(R.Live().Relationships.FindRef("iris") == 1 && !R.Port.Has("route_call_riven") &&
           !R.Port.Has("route_call_selene") && R.Live().Relationships.size() == 1);
    std::cout << "PASS 17 delayed diary, failed choice, ally revisit and dialogue order" << std::endl;
}

void LoseNoah()
{
    StopBefore("noah_disappeared");
    const int Revision = Store::Slot->RealityRevision;
    {
        Room R;
        R.Press("route_aid_beacon", M, Ignored);
        R.Press("route_aid_requested", M, Saved);
        R.Press("eidolon_aid", M, Ignored); // same actor, beacon still missing
        R.Press("route_noah_passage", E, Ignored);
        R.Press("noah_disappeared", E, WriteFailed);
        R.Restart();
    }
    {
        Room R;
        assert(R.Port.Has("noah_present") && !R.Live().Memories.Contains("noah_forgotten"));
        R.Press("noah_disappeared", E, Saved);
        R.Restart();
    }
    Room R;
    R.Press("noah_disappeared", E, Ignored);
    R.Press("noah_found_in_oblivion", E, Ignored);
    R.Hint("Segui il ricordo");
    assert(!R.Port.Has("noah_present") && R.Live().Memories.Contains("noah_forgotten") &&
           R.Live().RealityRevision == Revision + 1);
    R.Press("route_noah_passage", E, Saved);
    std::cout << "PASS 22 premature aid and passage, rollback and restart on either side of Noah" << std::endl;
}

void SharedMarker()
{
    StopBefore("route_guard_iris");
    const auto Fork = *Store::Slot;
    const auto& Guard = Targets.at({Root + "CampaignChapter25", "route_guard_iris"});
    const auto& Beacon = Targets.at({Root + "CampaignChapter25", "route_aid_beacon"});
    assert(Guard.Slot == Beacon.Slot && Guard.Role != Beacon.Role);
    assert(Fork.Flags.Contains("route_edran_met") && !Fork.Flags.Contains("lost_memories") &&
           Fork.Flags.Contains("route_aid_requested") && !Fork.Flags.Contains("route_aid_beacon"));
    std::optional<UEidolonCampaignSave> FirstOrder;
    for (bool MemoryFirst : {true, false})
    {
        Store::Slot = Fork;
        const auto* First = MemoryFirst ? "route_aid_beacon" : "route_guard_iris";
        const auto* Second = MemoryFirst ? "route_guard_iris" : "route_aid_beacon";
        {
            Room R;
            R.Hint("E / X [3]");
            R.Hint("M / R3 [3]");
            R.Press("route_guard_selene", E, Ignored);
            R.Press(First, MemoryFirst ? M : E, Saved);
            assert(!R.Port.Has(Second));
            R.Restart();
        }
        Room R;
        R.Press(First, MemoryFirst ? M : E, Ignored);
        R.Press(Second, MemoryFirst ? E : M, Saved);
        R.Press(Second, MemoryFirst ? E : M, Ignored);
        R.Hint("Affronta gli alleati");
        if (FirstOrder) assert(Same(*FirstOrder, R.Live()));
        else FirstOrder = R.Live();
    }
    {
        Room R;
        R.Press("lost_memories", M, WriteFailed);
        R.Restart();
    }
    {
        Room R;
        R.Press("lost_memories", M, Saved);
        R.Restart();
    }
    Room R;
    R.Press("lost_memories", M, Ignored);
    assert(R.Live().Inventory.FindRef("edran_diary") == 1 && R.Live().Memories.Contains("edran_diary"));
    std::cout << "PASS 25 Iris and beacon, identical checkpoints in both orders, one diary" << std::endl;
}

void LockedChoice()
{
    StopBefore("custodian");
    {
        Room R;
        assert(R.Port.CanChoose("custodian") && R.Port.CanChoose("origin") && R.Port.CanChoose("guild"));
        assert(R.Port.Has("lost_memories") && R.Port.Has("origin_truth") && R.Port.Has("route_aid_beacon") &&
               !R.Port.Has("eidolon_aid") && !R.Port.CanChoose("freedom"));
        R.Press("freedom", Four, Ignored);
        assert(R.Scene.GetPrompt().find("4 Libertà") == FString::npos);
        R.Hint("Guida gli Eidolon");
        R.Press("eidolon_aid", M, Saved);
        R.Restart();
    }
    Room R;
    R.Press("eidolon_aid", M, Ignored);
    R.Press("lost_memories", M, Ignored);
    R.Hint("4 Libertà");
    assert(R.Port.CanChoose("freedom") && R.Live().Ending.IsNone() && R.Live().Memories.Contains("eidolon_aid"));
    std::cout << "PASS 26 locked fourth input, deferred aid after beacon, no ending selected" << std::endl;
}

int main()
{
    Probe Initial;
    Store::Slot = Initial.Live();
    Seed(&*Store::Slot);
    ChooseIris();
    LoseNoah();
    SharedMarker();
    LockedChoice();
}
