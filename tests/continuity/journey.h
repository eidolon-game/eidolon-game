// Read-only observation of the subsystem. All transitions use production methods.
struct Probe
{
    static const UEidolonCampaignSave& Live(const UEidolonCampaignSubsystem& Game)
    {
        return *Game.State.Get();
    }
};

using Store = UGameplayStatics;
struct Journey
{
    UEidolonCampaignSubsystem Game;
    FEidolonCampaignRoutePort Port{Game};
    UWorld& World = Game.GetGameInstance()->World;
    AEidolonCharacter Player{World};
    AActor Anchor{World}, Other{World};
    int Rejections = 0;
    int Lines = 0;
    int NamedChecks = 0;

    template<class Reach> void CheckAnchor(Reach CanReach, double Radius)
    {
        Anchor.Position.X = Radius + 0.01;
        assert(!CanReach());
        Anchor.Position.X = Radius;
        World.Occluder = &Other;
        assert(!CanReach());
        World.Occluder = &Anchor;
        assert(CanReach());
        World.Occluder = nullptr;
        Anchor.Authority = false;
        assert(!CanReach());
        Anchor.Authority = true;
        Player.Controlled = false;
        assert(!CanReach());
        Player.Controlled = true;
        UWorld Wrong;
        Anchor.World = &Wrong;
        assert(!CanReach());
        Anchor.World = &World;
        assert(CanReach());
    }

    Journey()
    {
        FSubsystemCollectionBase Collection;
        Game.Initialize(Collection);
    }
    const UEidolonCampaignSave& Live() const { return Probe::Live(Game); }
    template<class Attempt> void Reject(Attempt Try)
    {
        const auto Before = Live();
        const int Count = Store::Writes;
        const auto Disk = Store::Slot;
        assert(!Try());
        assert(Count == Store::Writes && Same(Before, Live()));
        assert(Disk.has_value() == Store::Slot.has_value() && (!Disk || Same(*Disk, *Store::Slot)));
        ++Rejections;
    }

    // Force a failed write at each durable step, retry the exact event, load
    // a distinct snapshot and compare every declared SaveGame field.
    template<class Attempt> void Accept(Attempt Try)
    {
        const int Attempts = Store::Attempts;
        Store::WriteFailure = true;
        Reject(Try);
        assert(Store::Attempts == Attempts + 1);
        Store::WriteFailure = false;
        const auto Before = Store::Writes;
        assert(Try());
        assert(Store::Attempts == Attempts + 2);
        assert(Store::Writes == Before + 1 && Store::Slot && Same(*Store::Slot, Live()));
        const auto* Old = &Live();
        assert(Game.LoadCampaign() && Old != &Live() && Same(*Old, Live()));
    }

    void Prologue()
    {
        using namespace EidolonFirstDescent;
        assert(Live().Chapter == 1 && Game.HasFlag("family_original"));
        World.Level = "AbyssFloor001";
        Reject([&]{ return Game.BeginValdrisFirstDescent(); });
        World.Level = "ValdrisPrologue";
        Accept([&]{ return Game.BeginValdrisFirstDescent(); });
        assert(Live().Chapter == 2 && Game.HasFlag("chapter_1_resolved"));
        Reject([&]{ return Game.BeginValdrisFirstDescent(); });
        for (std::size_t I = 0; I < Steps.size(); ++I)
        {
            assert(Game.GetFirstDescentCursor() == static_cast<int>(I));
            assert(!Game.HasFlag("noah_present") && !Game.HasFlag("chapter_2_resolved"));
            assert(EidolonRoute::Available(Port).empty());
            World.Level = (I >= 1 && I <= 3) ? "AbyssFloor001" : "ValdrisPrologue";
            const Event Current{2, "mq_02", I, Steps[I]};
            FEidolonFirstDescentInteraction Bindings;
            const int Index = static_cast<int>(I);
            assert(Bindings.BindTarget(Index, Current.Payload.Target, Anchor));
            assert(!Bindings.BindTarget(Index, Current.Payload.Target, Other));
            const double Radius = I >= 1 && I <= 4 ? 180. : 220.;
            assert(!Bindings.CanInteract(Player, Other, Index, Current, Radius));
            CheckAnchor([&]{ return Bindings.CanInteract(Player, Anchor, Index, Current, Radius); }, Radius);
            auto Bad = Current;
            Bad.Payload.Target = "unregistered";
            Reject([&]{ return Game.CommitFirstDescentEvent(Bad); });
            Bad = Current;
            Bad.Payload.Source = Current.Payload.Source == Producer::Encounter
                ? Producer::StorySequence : Producer::Encounter;
            Reject([&]{ return Game.CommitFirstDescentEvent(Bad); });
            Reject([&]{ return Game.CommitFirstDescentEvent({2, "mq_02", I + 1, Steps.back()}); });
            if (I == 4)
            {
                Reject([&]{ return Game.CommitFirstDescentEvent(Current); });
                Reject([&]{ return Game.RequestFirstDescentSurfaceReturn(); });
                World.Level = "AbyssFloor001";
                assert(Game.RequestFirstDescentSurfaceReturn());
                Reject([&]{ return Game.CompleteFirstDescentSurfaceReturn(); });
                assert(Game.LoadCampaign());
                World.Level = "ValdrisPrologue";
                Reject([&]{ return Game.CompleteFirstDescentSurfaceReturn(); });
                World.Level = "AbyssFloor001";
                assert(Game.RequestFirstDescentSurfaceReturn());
                World.Level = "ValdrisPrologue";
                Accept([&]{ return Game.CompleteFirstDescentSurfaceReturn(); });
            }
            else Accept([&]{ return Game.CommitFirstDescentEvent(Current); });
            Reject([&]{ return Game.CommitFirstDescentEvent(Current); });
        }
        assert(Live().Chapter == 3 && Live().RealityRevision == 1 && Game.HasFlag("noah_present"));
        assert(Game.HasFlag("chapter_2_resolved") && Live().Memories.Contains("family_before_noah"));
        Reject([&]{ return Game.FinishSecondDay(); });
        Reject([&]{ return Game.CommitRivenConversation(); });
        World.Level = "AbyssFloor001";
        CheckAnchor([&]{ return EidolonQuest::CanReachInteractionTarget(Player, Anchor, 180.); }, 180.);
        Accept([&]{ return Game.CommitRivenConversation(); });
        Reject([&]{ return Game.CommitRivenConversation(); });
        Reject([&]{ return Game.FinishSecondDay(); });
        World.Level = "ValdrisPrologue";
        FEidolonFirstDescentInteraction Guild;
        assert(Guild.BindTarget(0, Steps[0].Target, Anchor));
        assert(!Guild.CanReachTarget(Player, Other, 0, 220.));
        CheckAnchor([&]{ return Guild.CanReachTarget(Player, Anchor, 0, 220.); }, 220.);
        Store::ReadFailure = true;
        Reject([&]{ return Game.LoadCampaign(); });
        Reject([&]{ return Game.FinishSecondDay(); });
        Reject([&]{ return Game.SaveCampaign(); });
        Store::ReadFailure = false;
        Accept([&]{ return Game.FinishSecondDay(); });
        Reject([&]{ return Game.FinishSecondDay(); });
        assert(Live().Chapter == 4 && Game.HasFlag("chapter_3_riven_spoken") && Game.HasFlag("chapter_3_resolved"));
        assert(Game.GetAuthoredAbyssCompletedFloor() == 1 && Game.GetFloor(false) == 0);
        assert(Game.GetObjectiveCount() == 0 && Game.CurrentChapter().Target == 1);
        assert(Port.AcceptsDescent(Game));
        const auto Valid = *Store::Slot;
        const auto InvalidHandoff = [&](auto Inject)
        {
            Inject(*Store::Slot);
            Journey Restart;
            assert(!Restart.Port.AcceptsDescent(Restart.Game) && !Restart.Port.CanResume());
            Store::Slot = Valid;
        };
        InvalidHandoff([](auto& S){ S.FirstDescentCursor = 0; });
        InvalidHandoff([](auto& S){ S.Flags.Remove("chapter_2_resolved"); });
        InvalidHandoff([](auto& S){ S.Flags.Remove("chapter_3_riven_spoken"); });
        InvalidHandoff([](auto& S){ S.Flags.Remove("noah_present"); });
        InvalidHandoff([](auto& S){ S.Flags.Add("route_guild_door"); });
        InvalidHandoff([](auto& S){ S.ObjectiveCount = 1; });
        assert(EidolonRoute::Available(Port).empty());
    }

    void FloorStep(int Floor)
    {
        using namespace EidolonAbyss;
        const int Revision = Game.GetAuthoredAbyssRevision();
        auto Submit = [&](EventKind Kind, Producer From, Target Actor)
        {
            const Event Input{Chapter, Floor, Floor, Revision, Kind, From, Actor};
            Accept([&]{ return Game.CommitAuthoredAbyssEvent(Input); });
            Reject([&]{ return Game.CommitAuthoredAbyssEvent(Input); });
        };
        switch (Floor)
        {
            case SluiceFloor:
            case FernBasinFloor:
                Accept([&]{ return Game.CommitAbyssDrain(Floor, EidolonSluice::Control::Inlet, 0); });
                Accept([&]{ return Game.CommitAbyssDrain(Floor, EidolonSluice::Control::Outlet, 1); });
                break;
            case MarrowFloor:
            {
                using namespace EidolonMarrowLatch;
                Accept([&]{ return Game.CommitAbyssMarrowLatch(Signal::RamDefeat, Stage::Locked); });
                Accept([&]{ return Game.CommitAbyssMarrowLatch(Signal::OperateLatch, Stage::ReleasedByDefeat); });
                break;
            }
            case CounterweightFloor:
            {
                using namespace EidolonCounterweight;
                Accept([&]{ return Game.CommitAbyssCounterweight({Game.GetAbyssCounterweightProgress(),
                    Action::Collect, Evidence::Source}); });
                Accept([&]{ return Game.CommitAbyssCounterweight({Game.GetAbyssCounterweightProgress(),
                    Action::Install, Evidence::Winch}); });
                break;
            }
            case MirrorFloor:
            {
                using EidolonMirror::Control;
                for (auto Mirror : {Control::First, Control::Second, Control::Second})
                    Accept([&]{ return Game.CommitAbyssMirror({Game.GetAbyssMirrorProgress(), Mirror}); });
                break;
            }
            case PincerWinchFloor:
            {
                using EidolonPincerWinch::Signal;
                for (auto S : {Signal::ConfirmPincerDefeat, Signal::EngageFirstWinch,
                               Signal::ConfirmCrawlerDefeat, Signal::EngageSecondWinch})
                    Accept([&]{ return Game.CommitAbyssPincerWinch(S, Game.GetAbyssPincerWinchStage()); });
                break;
            }
            case BranchLatchFloor:
            {
                using EidolonBranchLatch::Route;
                Accept([&]{ return Game.CommitAbyssBranchLatch(Route::First, Route::Unselected); });
                break;
            }
            case RootclawFloor: Submit(EventKind::RootclawDefeated, Producer::Encounter, Target::Rootclaw); break;
            case ObliqueClearingFloor:
            case VeinOverlookFloor: Submit(EventKind::FloorTraversed, Producer::Traversal, Target::TraversalExit); break;
            case BranchTerraceFloor: Submit(EventKind::BranchStairReleased, Producer::Puzzle, Target::BranchStairRelease); break;
            case HollowTrunkFloor: Submit(EventKind::HollowTrunkPinSeated, Producer::Puzzle, Target::HollowTrunkSocket); break;
            case RootletCanalFloor: Submit(EventKind::RootletCounterweightReleased, Producer::Puzzle, Target::RootletCounterweight); break;
            case SuspendedTrunksFloor: Submit(EventKind::SuspendedBridgeAligned, Producer::Puzzle, Target::SuspendedBridgeControl); break;
            case DoubleClearingFloor:
                Accept([&]{ return Game.CommitAbyssDoubleClearingLatchStep(0); });
                Accept([&]{ return Game.CommitAbyssDoubleClearingLatchStep(1); });
                break;
            case RiftrootFloor: Submit(EventKind::RiftrootDefeated, Producer::Encounter, Target::Riftroot); break;
            case QuarryThresholdFloor:
                Reject([&]{ return Game.CommitAuthoredAbyssEvent({Chapter, Floor, Floor, Revision,
                    EventKind::QuarryLatchOpened, Producer::Puzzle, Target::QuarryLatch}); });
                Accept([&]{ return Game.CommitQuarryArrival(); });
                Submit(EventKind::QuarryLatchOpened, Producer::Puzzle, Target::QuarryLatch);
                break;
            case SpeakerFloor:
                for (bool Observed : {true, false})
                {
                    const auto Receipt = EidolonRoute::SpeakerReceipt(Floor, Game.GetAuthoredAbyssCompletedFloor(),
                        Game.GetAuthoredAbyssRevision(), Observed, Revision);
                    assert(Receipt);
                    Accept([&]{ return Game.CommitAuthoredAbyssEvent(*Receipt); });
                    assert(Live().Memories.Contains("abyss_ricorda"));
                }
                break;
            case GuardianFloor: Submit(EventKind::GuardianDefeated, Producer::Encounter, Target::AbyssGuardian); break;
            default: Submit(EventKind::FloorCleared, Producer::Encounter, Target::FloorEncounter);
        }
    }

    void Abyss()
    {
        using namespace EidolonAbyss;
        for (int Floor = 2; Floor <= GuardianFloor; ++Floor)
        {
            assert(Game.GetAuthoredAbyssCompletedFloor() == Floor - 1 && Game.GetObjectiveCount() == 0);
            assert(EidolonRoute::Available(Port).empty());
            Reject([&]{ return Game.AdvanceChapter(); });
            const auto Basic = [&](int Level){ return Game.CommitAuthoredAbyssEvent({Chapter, Level, Level,
                Game.GetAuthoredAbyssRevision(), EventKind::FloorCleared, Producer::Encounter, Target::FloorEncounter}); };
            World.Level = FString::Printf("AbyssFloor%03d", Floor + 1);
            Reject([&]{ return Basic(Floor + 1); });
            Reject([&]{ return Basic(Floor); });
            World.Level = FString::Printf("AbyssFloor%03d", Floor);
            World.Path = "/Game/Other";
            Reject([&]{ return Basic(Floor); });
            World.Path = "/Game/Eidolon/Maps";
            FloorStep(Floor);
            assert(Game.GetAuthoredAbyssCompletedFloor() == Floor && Port.AcceptsDescent(Game));
        }
        assert(Live().Chapter == 4 && Game.GetFloor(false) == 100 && Game.GetObjectiveCount() == 1);
        assert(Live().Experience == 25 && Game.HasFlag("abyss_guardian_defeated"));
        const auto Actions = EidolonRoute::Available(Port);
        assert(Actions.size() == 1 && Actions.front().Id == "route_guild_door");
    }

    // Only fault-injected copies of the durable slot are edited here.
    // A corrupt save must neither replace live progress nor be repaired silently.
    template<class Fault> void Corrupt(Fault Inject)
    {
        const auto Valid = *Store::Slot;
        Inject(*Store::Slot);
        assert(!Same(Valid, *Store::Slot));
        Reject([&]{ return Port.Reload(); });
        Store::Slot = Valid;
        assert(Port.Reload() && Same(Valid, Live()));
    }

    void EnterRoute()
    {
        assert(Port.CanResume() && EidolonRoute::Destination(Port) == "CampaignChapter04");
        Corrupt([](auto& S){ S.Chapter = 5; S.ObjectiveCount = 0; S.Flags.Add("sigil_aegis"); });
        Corrupt([](auto& S){ S.FirstDescentCursor = 6; });
        Corrupt([](auto& S){ S.ObjectiveCount = 0; });
        Corrupt([](auto& S){ S.AbyssFloor = 0; });
        Corrupt([](auto& S){ S.Flags.Remove("chapter_3_riven_spoken"); });
        Corrupt([](auto& S){ S.Memories.Remove("family_before_noah"); });
        Corrupt([](auto& S){ S.Memories.Remove("abyss_ricorda"); });
        Corrupt([](auto& S){ S.Flags.Add("route_dialogue_4_0"); });
        Corrupt([](auto& S){ S.Flags.Add("chapter_5_resolved"); });
        Corrupt([](auto& S){ S.Ending = "guild"; });
    }

    // Drive the actual character callbacks and GameMode with mock engine services.
    void Drive(const EidolonRoute::Step& Action)
    {
        using namespace EidolonRoute;
        using Mode = AEidolonCampaignRouteGameMode;
        const auto Here = Mode::ResumeMap(Game);
        assert(!Here.IsEmpty());
        if (World.Level == "AbyssFloor100") assert(Here == Root + "CampaignChapter04");
        else if (World.TravelRequest.empty()) assert(Here == Root + World.Level);
        else assert(Here == World.TravelRequest);
        World.Level = Here.substr(Root.size());
        World.TravelRequest.Reset();
        Mode Scene;
        Scene.FixtureInstance = Game.GetGameInstance();
        Scene.FixtureInstance->Campaign = &Game;
        World.Mode = &Scene;
        World.Player = &Player;
        std::deque<ATargetPoint> Markers;
        for (int I = 0; I <= StationCount; ++I)
        {
            auto& Marker = Markers.emplace_back(World);
            Marker.Position = Positions[I];
            BindFixtureTags(World.Level, I, Marker);
            World.Actors.push_back(&Marker);
        }
        Scene.StartPlay();
        const auto InputEvent = [&]
        {
            if (Action.Kind == Input::Memory) Player.RecoverMemory();
            else if (Action.Kind == Input::Ending)
            {
                using Button = void (AEidolonCharacter::*)();
                constexpr Button Controls[] = {&AEidolonCharacter::ChooseOne, &AEidolonCharacter::ChooseTwo,
                                             &AEidolonCharacter::ChooseThree, &AEidolonCharacter::ChooseFour};
                assert(Action.Ordinal >= 1 && Action.Ordinal <= 4);
                (Player.*Controls[Action.Ordinal - 1])();
            }
            else Player.Interact();
        };
        const auto Ignored = [&]
        {
            const int N = Store::Attempts, Spawns = World.SpawnCalls;
            const auto Prior = *Store::Slot;
            InputEvent();
            assert(Store::Attempts == N && World.SpawnCalls == Spawns && World.TravelRequest.empty());
            assert(Same(Prior, Live()) && Same(Prior, *Store::Slot));
        };
        Player.Position = Positions[StationCount + 1];
        Ignored();
        assert(Scene.GetDialogue().IsEmpty());
        Player.Position = Positions[Action.Station];
        auto& Point = Markers.at(Action.Station);
        const auto* Binding = FindAnchor(Live().Chapter, Action.Id);
        if (World.Level.StartsWith("CampaignChapter"))
        {
            assert(Binding && Binding->Station == Action.Station && Point.ActorHasTag(Binding->Tag));
            // Retain the numbered station but remove the role from its point.
            // The live scene must not display or confirm a stale conversation.
            Point.Tags.Remove(Binding->Tag);
            Ignored();
            if (Action.Kind == Input::Dialogue) assert(Scene.GetDialogue().empty());
            const auto Unbound = [&]
            {
                Mode Broken;
                Broken.FixtureInstance = Game.GetGameInstance();
                World.Mode = &Broken;
                Broken.StartPlay();
                Ignored();
                if (Action.Kind == Input::Dialogue) assert(Broken.GetDialogue().empty());
                assert(Broken.GetPrompt().find("Bersaglio assente") != std::string::npos);
                World.Mode = &Scene;
            };
            Unbound();
            ATargetPoint Rogue(World);
            Rogue.Position = Point.Position;
            Rogue.Tags.Add(Binding->Tag);
            World.Actors.push_back(&Rogue);
            Unbound(); // correct role attached to another actor at the same location
            Point.Tags.Add(Binding->Tag);
            Unbound(); // duplicate role
            World.Actors.pop_back();
            Point.Authority = false;
            Unbound();
            Point.Authority = true;
            Point.Destroyed = true;
            Ignored();
            Point.Destroyed = false;
            const auto StationTag = FString::Printf("route_%d", Action.Station);
            Point.Tags.Remove(StationTag);
            Unbound();
            Point.Tags.Add(StationTag);
            World.Actors.erase(World.Actors.begin() + Action.Station);
            Unbound(); // no actor at the station
            World.Actors.insert(World.Actors.begin() + Action.Station, &Point);
            if (Action.Kind == Input::Dialogue && (Live().Chapter == 17 || Live().Chapter == 26))
            {
                const auto* Name = Live().Chapter == 26 ? "Aurelion" : (Action.Ordinal == 0 ? "Riven" : "Selene");
                assert(Scene.GetPrompt().find(Name) != std::string::npos);
                Player.Position = Positions[ExitStation]; // former generic dialogue point
                Ignored();
                assert(Scene.GetDialogue().empty());
                if (Live().Chapter == 17)
                {
                    Player.Position = Positions[Action.Ordinal ? 1 : 3];
                    Ignored();
                    assert(Scene.GetDialogue().empty());
                }
                Player.Position = Positions[Action.Station];
            }
            ++NamedChecks;
        }
        else assert(World.Level.StartsWith("StairFloor") && !Binding);
        World.Occluder = &Other;
        Ignored();
        assert(Scene.GetDialogue().IsEmpty());
        World.Occluder = nullptr;
        Player.Dead = true;
        Ignored();
        Player.Dead = false;
        assert(!Scene.GetPrompt().IsEmpty());
        if (Action.Kind == Input::Dialogue)
        {
            const auto Chapter = Game.CurrentChapter();
            assert(Chapter.Dialogue.IsValidIndex(Action.Ordinal));
            assert(Scene.GetDialogue() == Chapter.Dialogue[Action.Ordinal] && !Scene.GetDialogue().IsEmpty());
            if (Action.Ordinal > 0) assert(Port.Has(LineId(Chapter.Id, Action.Ordinal - 1)));
            ++Lines;
        }
        AEidolonArenaEnemy Enemy(World), Intruder(World);
        if (Action.Kind == Input::Defeat)
        {
            const int N = Store::Writes, Spawns = World.SpawnCalls;
            InputEvent(); // failed engine spawn
            assert(World.SpawnCalls == Spawns + 1 && Store::Writes == N && Same(Live(), *Store::Slot));
            World.SpawnResult = &Enemy;
            InputEvent();
            assert(World.SpawnCalls == Spawns + 2 && Store::Writes == N);
            assert(Enemy.Profile == Action.Profile && Enemy.Ordinal == Action.Ordinal);
            Ignored();
            Intruder.Health = 0;
            Enemy.OnEncounterDefeated.Broadcast(Intruder);
            Enemy.OnEncounterDefeated.Broadcast(Enemy); // still alive
            assert(Store::Writes == N && Same(Live(), *Store::Slot));
            Enemy.Health = 0;
            if (Action.Id == "route_aurelion")
            {
                Point.Tags.Remove(Binding->Tag);
                Enemy.OnEncounterDefeated.Broadcast(Enemy);
                assert(Store::Writes == N && Game.GetObjectiveCount() == 0);
                Ignored();
                Point.Tags.Add(Binding->Tag);
            }
        }
        const int Spawns = World.SpawnCalls;
        Accept([&]
        {
            const int Before = Store::Writes;
            if (Action.Kind == Input::Defeat && Action.Id != "route_aurelion" && Store::WriteFailure)
                Enemy.OnEncounterDefeated.Broadcast(Enemy);
            else InputEvent(); // retry a denied defeat at its marker without another kill
            return Store::Writes != Before;
        });
        assert(World.SpawnCalls == Spawns);
        const auto Next = Mode::ResumeMap(Game);
        assert(!Next.IsEmpty());
        if (Action.Kind == Input::Depart) assert(World.TravelRequest == Next);
        else if (Here != Next)
        {
            assert(World.TravelRequest.IsEmpty());
            Player.Position = Positions[ExitStation];
            FPackageName::PackageExists = false;
            Player.Interact();
            assert(World.TravelRequest.IsEmpty() && Same(Live(), *Store::Slot));
            FPackageName::PackageExists = true;
            Player.Interact();
            assert(World.TravelRequest == Next);
        }
        if (Action.Kind == Input::Ending)
        {
            assert(Scene.GetDialogue() == Game.GetEpilogue());
            Ignored();
            Store::ReadFailure = true;
            Player.RestartArena();
            assert(World.TravelRequest == Here && Same(Live(), *Store::Slot));
            Store::ReadFailure = false;
            World.TravelRequest.Reset();
            Player.RestartArena();
            assert(World.TravelRequest == Here && Scene.GetDialogue() == Game.GetEpilogue());
        }
        World.Actors.clear();
        World.Mode = nullptr;
        World.SpawnResult = nullptr;
    }

    void InputStep(const EidolonRoute::Step& Action)
    {
        using namespace EidolonRoute;
        const auto Map = Destination(Port);
        const auto Before = Port.Read();
        assert(Port.CanResume() && !Before.Ended && !Map.empty());
        auto Wrong = Action;
        ++Wrong.Station;
        Reject([&]{ return Commit(Port, Map, Wrong); });
        Reject([&]{ return Commit(Port, "ValdrisPrologue", Action); });
        if (Action.Kind != Input::Depart)
            Reject([&]{ return Commit(Port, Map, {Input::Depart, 5, "route_depart", {}}); });
        Drive(Action);
        Reject([&]{ return Commit(Port, Map, Action); });
        assert(Port.CanResume());
        assert(Live().Chapter == Before.Chapter + int(Action.Kind == Input::Depart));
        if (Action.Kind == Input::Depart)
        {
            assert(Before.Objective == Before.Target);
            assert(Game.HasFlag(FString::Printf("chapter_%d_resolved", Before.Chapter)));
            assert(Game.GetObjectiveCount() == (Live().Chapter == 7 ? 1 : 0));
        }
        if (Action.Kind == Input::Dialogue) assert(Port.Has(Action.Id));
        if (Action.Kind == Input::Ending || Action.Kind == Input::Depart || Before.Chapter == 26)
        {
            Journey Restart;
            assert(Same(Live(), Restart.Live()) && Restart.Port.CanResume());
            assert(Available(Port) == Available(Restart.Port));
            assert(Destination(Port) == Destination(Restart.Port));
            assert(Restart.Game.GetEpilogue() == Game.GetEpilogue());
        }
    }

    void Route(int Ending)
    {
        using namespace EidolonRoute;
        EnterRoute();
        std::set<int> Visited;
        int Trials = 0, Hunts = 0;
        const std::string Id = Endings[Ending];
        const Step Choice{Input::Ending, 5, Id, {}, Ending + 1};
        const Step Secret{Input::Ending, 5, "freedom", {}, 4};
        const Step Boss{Input::Defeat, 0, "route_aurelion", "boss", 1};
        for (int I = 0; I < 500 && Game.GetEnding().IsNone(); ++I)
        {
            const auto V = Port.Read();
            Visited.insert(V.Chapter);
            const auto Options = Available(Port);
            assert(!Options.empty());
            auto Action = Options.front();
            if (V.Chapter == 26 && V.Objective == 0)
            {
                assert(!Port.CanChoose(Id));
                Reject([&]{ return Commit(Port, Destination(Port), Choice); });
                if (Action.Kind == Input::Dialogue)
                {
                    assert(Action.Station == 3);
                    assert(Action.Id == LineId(26, Action.Ordinal));
                    Reject([&]{ return Commit(Port, Destination(Port), Boss); });
                    Corrupt([](auto& S){ S.ObjectiveCount = 1; });
                }
                else assert(Action == Boss && Port.Has(LineId(26, 0)) && Port.Has(LineId(26, 1)));
            }
            if (Action.Kind == Input::Ending)
            {
                assert(V.Chapter == 26 && V.Objective == 1 && V.Target == 1);
                const bool Unlocked = Port.Has("eidolon_aid") && Port.Has("lost_memories") && Port.Has("origin_truth");
                assert(Port.CanChoose("freedom") == Unlocked);
                if (!Unlocked) Reject([&]{ return Commit(Port, Destination(Port), Secret); });
                Action = Choice;
                // Recover both missing side objectives after Aurelion, only on the secret path.
                if (Id == "freedom" && !Unlocked)
                {
                    for (const auto& Option : Options)
                        if (Option.Kind == Input::Memory) { Action = Option; break; }
                    assert(Action.Kind == Input::Memory);
                }
                if (Action.Kind == Input::Ending)
                {
                    assert(Port.CanChoose(Id));
                    for (int C = 1; C <= 25; ++C)
                        Corrupt([&](auto& S){ S.Flags.Remove(FString::Printf("chapter_%d_resolved", C)); });
                    Corrupt([](auto& S){ S.Flags.Remove("route_dialogue_26_0"); });
                    Corrupt([](auto& S){ S.Flags.Remove("route_dialogue_26_1"); });
                    Corrupt([](auto& S){ S.Flags.Remove("route_noah_passage"); });
                    Corrupt([](auto& S){ S.Inventory.erase("founder_key_two"); });
                    Corrupt([](auto& S){ S.Flags.Remove("origin_truth"); });
                    Store::ReadFailure = true;
                    Reject([&]{ return Port.Reload(); });
                    Reject([&]{ return Commit(Port, Destination(Port), Action); });
                    Store::ReadFailure = false;
                }
            }
            if (Action.Id == "route_trial") assert(Action.Ordinal == ++Trials);
            if (Action.Id == "route_hunt") assert(Action.Ordinal == ++Hunts + 1);
            InputStep(Action);
        }
        assert(Visited.size() == 23 && Hunts == 99 && Trials == 100 && Lines == 44);
        assert(Game.GetEnding() == Id && !Game.GetEpilogue().IsEmpty() && Available(Port).empty());
        assert(Live().RealityRevision == 4 && Live().StairFloor == 100 && Live().GiantsDefeated == 100);
        assert(Game.HasFlag("noah_present") == (Id != "origin"));
        for (const auto* Memory : {"family_before_noah","abyss_ricorda","vareth_survivor",
                                   "noah_forgotten","noah_found_in_oblivion"})
            assert(Live().Memories.Contains(Memory));
        assert(Live().Inventory.FindRef("edran_diary") == int(Id == "freedom"));
        assert(Live().Inventory.FindRef("founder_key_one") == 1 && Live().Inventory.FindRef("founder_key_two") == 1);
        assert(Live().Relationships.FindRef("riven") == 1);
        for (int I = 0; I < 4; ++I)
        {
            assert(!Port.CanChoose(Endings[I]));
            Reject([&]{ return Commit(Port, Destination(Port), {Input::Ending, 5, Endings[I], {}, I + 1}); });
        }
        Corrupt([](auto& S){ S.Ending = "unregistered"; });
        Corrupt([](auto& S){ S.ObjectiveCount = 0; });
        Corrupt([](auto& S){ S.Memories.Remove("noah_found_in_oblivion"); });
        Corrupt([](auto& S){ if (S.Flags.Contains("noah_present")) S.Flags.Remove("noah_present"); else S.Flags.Add("noah_present"); });
        if (Id == "freedom")
        {
            Corrupt([](auto& S){ S.Flags.Remove("lost_memories"); });
            Corrupt([](auto& S){ S.Flags.Remove("eidolon_aid"); });
        }
        std::cout << "PASS " << Id << " chapters=1..26 abyss=100 stair=100 mandatory_route_lines=" << Lines
                  << " named_steps_checked=" << NamedChecks << " writes_retried_and_reloaded=" << Store::Writes << " rejected=" << Rejections << std::endl;
    }
};

int main()
{
    std::set<FString> Epilogues;
    for (int Ending = 0; Ending < 4; ++Ending)
    {
        Store::Slot.reset();
        Store::Writes = 0;
        {
            Journey J;
            J.Prologue();
            J.Abyss();
            J.Route(Ending);
            Epilogues.insert(J.Game.GetEpilogue());
        }
        Pool<UEidolonCampaignSave>.clear();
    }
    assert(Epilogues.size() == 4);
}
