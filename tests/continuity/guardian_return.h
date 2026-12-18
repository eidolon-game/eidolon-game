#ifdef NDEBUG
#error The Guardian probe requires assertions.
#endif

using Store = UGameplayStatics;
struct Probe
{
    UEidolonCampaignSubsystem Game;
    FEidolonCampaignRoutePort Port{Game};
    UWorld& World = Game.GetGameInstance()->World;
    AEidolonCharacter Player{World};
    AController Controller{&Player};
    const UEidolonCampaignSave& Live() const { return *Game.State.Get(); }
    Probe()
    {
        FSubsystemCollectionBase Collection;
        Game.Initialize(Collection);
        Game.GetGameInstance()->Campaign = &Game;
        World.Player = &Player;
        World.Controller = &Controller;
        if (Store::Slot) assert(Same(*Store::Slot, Live()));
    }
};

struct Chamber : Probe
{
    AEidolonRouteAbyssGameMode Mode;
    APlayerStart Start{World}, Checkpoint{World};
    AStaticMeshActor Gate{World};
    ATargetPoint Spawn{World}, Arena{World}, Exit{World}, Lever{World};
    explicit Chamber(int Floor = 100)
    {
        World.Mode = &Mode;
        World.Level = FString::Printf("AbyssFloor%03d", Floor);
        Mode.FixtureInstance = Game.GetGameInstance();
        const auto Bind = [&](AActor& Actor, const char* Role)
        {
            const auto Tag = FloorTag(Floor, Role);
            Actor.Tags.Add(Tag);
            Actor.Position = FloorMarkers.at(Tag);
            World.Actors.push_back(&Actor);
        };
        Bind(Start, "player_start");
        Bind(Checkpoint, "checkpoint_start");
        Bind(Spawn, "spawn");
        Bind(Arena, "encounter");
        Bind(Exit, "exit");
        if (Floor == 70) Bind(Lever, "lever");
        Gate.Tags.Add(FloorTag(Floor, "gate"));
        World.Actors.push_back(&Gate);
        Mode.StartPlay();
        Player.Position = Exit.Position;
    }
};

void OrdinaryEncounter(int Floor)
{
    Chamber R(Floor);
    const auto Before = R.Live();
    const auto Attempts = Store::Attempts;
    assert(Before.AuthoredAbyssCompletedFloor == Floor - 1 && R.Port.AcceptsDescent(R.Game));
    assert(R.Gate.Collision && !R.Port.CanResume());
    R.Player.Interact(); // too early at the exit
    assert(R.World.TravelRequest.empty() && !R.World.SpawnCalls);
    AEidolonArenaEnemy Enemy(R.World);
    R.World.SpawnResult = &Enemy;
    R.Player.Position = R.Arena.Position;
    R.Player.Interact();
    assert(R.World.SpawnCalls == 1 && Enemy.Ordinal == Floor && Store::Attempts == Attempts);
    assert(Enemy.Profile == (Floor % 10 == 0 ? "boss" : "dungeon"));
    Enemy.Health = 0;
    Enemy.OnEncounterDefeated.Broadcast(Enemy);
    if (Floor == 70)
    {
        R.Player.Interact(); // the encounter point cannot replace the lever
        assert(R.Gate.Collision && Store::Attempts == Attempts && Same(Before, R.Live()));
        assert(R.Mode.GetPrompt().find("leva") != FString::npos);
        R.Player.Position = R.Lever.Position;
        R.Player.Interact();
    }
    assert(R.Live().AuthoredAbyssCompletedFloor == Floor && R.Live().Experience == Before.Experience);
    assert(Same(*Store::Slot, R.Live()) && !R.Gate.Collision && R.Gate.Hidden);
    R.Player.Position = R.Exit.Position;
    R.Player.Interact();
    assert(Store::Attempts == Attempts + 1 && R.World.TravelRequest == Root + FloorName(Floor + 1));
}

void LastWord()
{
    const auto Before = *Store::Slot;
    const int Writes = Store::Writes;
    const FName Signal = "abyss_090_encounter";
    const FName Spawn = "abyss_090_spawn";
    {
        Chamber R(90);
        R.Player.Position = R.Arena.Position;
        const auto Attempts = Store::Attempts;
        assert(R.Mode.GetDialogue().IsEmpty() && R.Gate.Collision);
        R.Spawn.Tags.Remove(Spawn);
        R.Player.Interact();
        const auto Missing = R.Mode.GetPrompt();
        R.Arena.Tags.Add(Spawn); // one point cannot be both the control and the spawn
        R.Player.Interact();
        R.Arena.Tags.Remove(Spawn);
        R.Spawn.Tags.Add(Spawn);
        R.Arena.Tags.Remove(Signal); // lost after StartPlay
        R.Player.Interact();
        std::cout << "90 missing spawn: " << Missing << ", invalid spawn calls=" << R.World.SpawnCalls << std::endl;
        assert(Missing.find("comparsa") != FString::npos && !R.World.SpawnCalls);
        assert(Attempts == Store::Attempts && Same(R.Live(), Before) && Same(*Store::Slot, Before));
        R.Arena.Tags.Add(Signal);
        AEidolonArenaEnemy Enemy(R.World);
        R.World.SpawnResult = &Enemy;
        R.Player.Interact();
        assert(R.World.SpawnCalls == 1 && Enemy.Ordinal == 90 && R.Mode.GetDialogue().IsEmpty());
        Enemy.OnEncounterDefeated.Broadcast(Enemy); // still alive
        R.Player.Interact();
        assert(R.Mode.GetDialogue().IsEmpty() && R.World.SpawnCalls == 1);
        Enemy.Health = 0;
        Enemy.OnEncounterDefeated.Broadcast(Enemy);
        assert(R.Mode.GetDialogue() == "«Ricorda.»" && R.Mode.GetPrompt().find("ricordo") != FString::npos);
        Store::WriteFailure = true;
        R.Player.Interact();
        Store::WriteFailure = false;
        assert(Store::Attempts == Attempts + 1 && Same(Before, *Store::Slot) && Same(Before, R.Live()));
        Chamber Unconfirmed(90);
        assert(Unconfirmed.Mode.GetDialogue().IsEmpty() && Unconfirmed.Gate.Collision);
        R.Player.Interact();
        assert(Store::Writes == Writes + 1 && R.Gate.Collision && R.World.SpawnCalls == 1);
        assert(R.Mode.GetPrompt().find("passaggio") != FString::npos);
        assert(R.Game.GetAuthoredAbyssCompletedFloor() == 89 && R.Game.GetAuthoredAbyssRevision() == 90);
        assert(R.Live().Memories.Contains("abyss_ricorda") && Same(R.Live(), *Store::Slot));
    }
    const auto Heard = *Store::Slot;
    {
        Chamber R(90);
        FInternationalization::Italian = false;
        R.Player.Position = R.Arena.Position;
        R.Spawn.Tags.Remove(Spawn); // already earned the word, never require another creature
        assert(R.Mode.GetDialogue() == "“Remember.”" && R.Mode.GetPrompt().find("gate") != FString::npos);
        const int Attempts = Store::Attempts;
        ATargetPoint Duplicate(R.World);
        Duplicate.Tags.Add(Signal);
        R.World.Actors.push_back(&Duplicate);
        R.Player.Interact();
        R.World.Actors.pop_back();
        R.Arena.Tags.Remove(Signal);
        R.Player.Interact();
        assert(R.Gate.Collision && !R.World.SpawnCalls && Store::Attempts == Attempts);
        assert(R.Mode.GetPrompt().find("marker") != FString::npos && Same(Heard, *Store::Slot));
        R.Arena.Tags.Add(Signal);
        Store::WriteFailure = true;
        R.Player.Interact();
        Store::WriteFailure = false;
        assert(Store::Attempts == Attempts + 1 && R.Gate.Collision && Same(Heard, *Store::Slot));
        assert(Same(Heard, R.Live()) && !R.World.SpawnCalls);
    }
    Chamber Reload(90);
    Reload.Player.Position = Reload.Arena.Position;
    Reload.Player.Interact();
    Reload.Player.Interact();
    assert(!Reload.Gate.Collision && !Reload.World.SpawnCalls && Store::Writes == Writes + 2);
    assert(Reload.Game.GetAuthoredAbyssCompletedFloor() == 90 && Reload.Game.GetAuthoredAbyssRevision() == 91);
    assert(Reload.Live().Experience == Before.Experience && Same(Reload.Live(), *Store::Slot));
    Reload.Player.Position = Reload.Exit.Position;
    Reload.Player.Interact();
    assert(Reload.World.TravelRequest == Root + "AbyssFloor091" && Store::Writes == Writes + 2);
    FInternationalization::Italian = true;
    std::cout << "PASS 90 last word, both writes denied and retried, reload, no second fight, exit 91" << std::endl;
}

void DefeatGuardian()
{
    Chamber R;
    assert(R.Port.AcceptsDescent(R.Game) && !R.Port.CanResume() && R.Gate.Collision);
    R.Player.Interact(); // exit before the fight
    assert(!R.World.SpawnCalls && R.World.TravelRequest.empty());
    R.Player.Position = R.Arena.Position;
    const auto Before = R.Live();
    const int Writes = Store::Writes;
    AEidolonArenaEnemy Enemy(R.World);
    R.World.SpawnResult = &Enemy;
    R.Player.Interact();
    assert(R.World.SpawnCalls == 1 && Enemy.Profile == "boss" && Enemy.Ordinal == 100);
    Store::WriteFailure = true;
    Enemy.Health = 0;
    Enemy.OnEncounterDefeated.Broadcast(Enemy);
    Store::WriteFailure = false;
    assert(R.Gate.Collision && Same(Before, R.Live()) && Same(Before, *Store::Slot));
    R.Player.Interact(); // retry the receipt, never respawn the boss
    Enemy.OnEncounterDefeated.Broadcast(Enemy);
    assert(Store::Writes == Writes + 1 && R.World.SpawnCalls == 1 && R.Port.CanResume());
    assert(!R.Gate.Collision && R.Gate.Hidden && Same(R.Live(), *Store::Slot));
    assert(R.Live().Experience == Before.Experience + 25 && R.Live().ObjectiveCount == 1);
    std::cout << "PASS 100 one boss, denied write, retry, duplicate signal, one credit" << std::endl;
}

int main()
{
    Probe Initial;
    Store::Slot = Initial.Live();
    Seed(&*Store::Slot);
    Store::Slot->Flags.Remove("abyss_guardian_defeated");
    Store::Slot->Flags.Add("abyss_rootclaw_defeated");
    Store::Slot->Flags.Add("abyss_quarry_arrived");
    Store::Slot->AbyssFloor = Store::Slot->ObjectiveCount = 0;
    Store::Slot->AuthoredAbyssCompletedFloor = 21;
    Store::Slot->bAuthoredAbyssRicordaHeard = false;
    Store::Slot->Memories.Remove("abyss_ricorda");
    for (int Floor = 22; Floor < 100; ++Floor)
    {
        if (Floor == 90) LastWord();
        else OrdinaryEncounter(Floor);
    }
    DefeatGuardian();
    assert(Store::Writes == 80 && Store::Slot->Memories.Contains("abyss_ricorda"));
    std::cout << "PASS 22..100 ordered encounters, lever 70, 80 confirmed writes" << std::endl;
    const auto Saved = *Store::Slot;
    const auto Attempts = Store::Attempts;
    Store::Slot->Flags.Add("route_dialogue_4_0"); // out of order, no Guild door receipt
    {
        Chamber Invalid;
        assert(Invalid.Port.AcceptsDescent(Invalid.Game) && !Invalid.Port.CanResume());
        Invalid.Player.Interact();
        std::cout << "Incompatible checkpoint travel=[" << Invalid.World.TravelRequest << "]" << std::endl;
        assert(Invalid.World.TravelRequest.empty() && Store::Attempts == Attempts);
        assert(Same(Invalid.Live(), *Store::Slot) && Invalid.Mode.GetPrompt().find("checkpoint") != FString::npos);
    }
    Store::Slot = Saved;
    Chamber R;
    assert(!R.Gate.Collision && R.Port.CanResume());
    const auto Blocked = [&] {
        R.Player.Interact();
        assert(R.World.TravelRequest.empty() && !R.World.SpawnCalls && Store::Attempts == Attempts);
        assert(Same(R.Live(), Saved) && Same(Saved, *Store::Slot));
    };
    R.Exit.Tags.Remove("abyss_100_exit");
    Blocked();
    assert(R.Mode.GetPrompt().find("Uscita") != FString::npos);
    R.Exit.Tags.Add("abyss_100_exit");
    ATargetPoint Duplicate(R.World);
    Duplicate.Tags.Add("abyss_100_exit");
    R.World.Actors.push_back(&Duplicate);
    FInternationalization::Italian = false;
    Blocked();
    assert(R.Mode.GetPrompt().find("Exit") != FString::npos);
    R.World.Actors.pop_back();
    R.Exit.Authority = false;
    Blocked();
    R.Exit.Authority = true;
    R.Player.Position = R.Start.Position;
    Blocked();
    R.Player.Position = R.Exit.Position;
    R.World.Occluder = &R.Gate;
    Blocked();
    R.World.Occluder = nullptr;
    const FString Destination = Root + "CampaignChapter04";
    FPackageName::MissingPackage = Destination;
    Blocked();
    assert(R.Mode.GetPrompt().find("Missing Valdris") != FString::npos);
    FPackageName::MissingPackage.Reset();
    R.Player.Interact();
    assert(R.World.TravelRequest == Destination && Same(Saved, *Store::Slot) && Store::Attempts == Attempts);
    std::cout << "PASS 100 checkpoint, exit role, distance, occlusion, package and retry" << std::endl;

    // Keep the same GameInstance and drive the first actual chapter interaction.
    R.World.Actors.clear();
    R.World.Level = "CampaignChapter04";
    AEidolonCampaignRouteGameMode Chapter;
    Chapter.FixtureInstance = R.Game.GetGameInstance();
    R.World.Mode = &Chapter;
    std::deque<ATargetPoint> Markers;
    for (int I = 0; I <= StationCount; ++I)
    {
        auto& Marker = Markers.emplace_back(R.World);
        BindFixtureTags(R.World.Level, I, Marker);
        Marker.Position = Positions[I];
        R.World.Actors.push_back(&Marker);
    }
    Chapter.StartPlay();
    const auto* Door = EidolonRoute::FindAnchor(4, "route_guild_door");
    assert(Door && !R.Port.Has("route_guild_door"));
    R.Player.Position = Positions[Door->Station];
    R.Player.Interact();
    assert(R.Port.Has("route_guild_door") && Store::Attempts == Attempts + 1 && Same(R.Live(), *Store::Slot));
    Probe Cold;
    assert(Chapter.ResumeMap(Cold.Game) == Destination && Same(Cold.Live(), R.Live()));
    assert(EidolonRoute::Available(Cold.Port).at(0).Id == "route_dialogue_4_0");
    std::cout << "PASS 4 Guild door, reloaded first dialogue, XP unchanged" << std::endl;
    assert(Cold.Live().Experience == Saved.Experience);
}
