// The slot, enemies and package services are simulated. The character callbacks,
// level binding, travel decision, reward transaction and checkpoint checks are real.
using namespace EidolonRoute;

void Prepare(int Chapter, int Stair, const std::string& Id)
{
    Probe P;
    for (int I = 0; I < 500; ++I)
    {
        const auto Options = Available(P.Port);
        assert(!Options.empty());
        const auto& Action = Options.front();
        if (P.Live().Chapter == Chapter && P.Live().StairFloor == Stair && Action.Id == Id) return;
        assert(Action.Kind != Input::Memory && Action.Kind != Input::Ending);
        P.World.Level = Destination(P.Port);
        assert(Commit(P.Port, P.World.Level, Action));
    }
    assert(false && "Unreachable checkpoint");
}

void VerifyTravel(const FString& From, const FString& To)
{
    const auto Before = *Store::Slot;
    const auto Attempts = Store::Attempts;
    FPackageName::MissingPackage = Root + To;
    Room R;
    assert(R.World.Level == From);
    const auto Action = Available(R.Port).at(0);
    const bool Boss = Action.Kind == Input::Defeat;
    R.Player.Position = Positions[Action.Station];
    AEidolonArenaEnemy Enemy(R.World);
    R.World.SpawnResult = &Enemy;
    R.Player.Interact();
    if (Boss)
    {
        assert(R.World.SpawnCalls == 1 && Store::Attempts == Attempts);
        Enemy.Health = 0;
        Enemy.OnEncounterDefeated.Broadcast(Enemy);
    }
    const auto Retained = [&] {
        assert(Same(Before, R.Live()) && Same(Before, *Store::Slot));
        assert(R.World.TravelRequest.empty() && Store::Attempts == Attempts);
        assert(R.Scene.ResumeMap(R.Game) == Root + From);
        R.Hint("Mappa assente");
    };
    Retained();
    R.Player.Interact();
    Retained();
    Room Cold;
    assert(Cold.World.Level == From && Available(Cold.Port).at(0) == Action);
    Cold.Restart();

    // Retry at the original marker. A denied disk write must still roll back,
    // and a confirmed boss in the same scene must not spawn or pay twice.
    FPackageName::MissingPackage.Reset();
    Store::WriteFailure = true;
    R.Player.Interact();
    Store::WriteFailure = false;
    assert(Store::Attempts == Attempts + 1 && Same(Before, R.Live()) && Same(Before, *Store::Slot));
    R.Hint("Salvataggio fallito");
    const auto Writes = Store::Writes;
    R.Player.Interact();
    assert(Store::Writes == Writes + 1 && Store::Attempts == Attempts + 2 && Same(R.Live(), *Store::Slot));
    assert(R.Scene.ResumeMap(R.Game) == Root + To && R.World.SpawnCalls == int(Boss));
    if (Boss)
    {
        Enemy.OnEncounterDefeated.Broadcast(Enemy);
        assert(R.Live().Experience == Before.Experience + 25 && R.Live().ObjectiveCount == 1);
    }
    if (Action.Kind != Input::Depart)
    {
        assert(R.World.TravelRequest.empty());
        R.Player.Position = Positions[ExitStation];
        auto& Exit = R.Markers.at(ExitStation);
        const auto Saved = R.Live();
        const auto Blocked = [&] {
            R.Player.Interact();
            assert(R.World.TravelRequest.empty() && Store::Attempts == Attempts + 2);
            assert(Same(Saved, R.Live()) && Same(Saved, *Store::Slot));
            R.Hint("R / Y");
        };
        Exit.Tags.Remove("route_5");
        Blocked();
        Exit.Tags.Add("route_5");
        if (From == "CampaignChapter23")
        {
            Exit.Tags.Remove("route_target_exit");
            Blocked();
            Exit.Tags.Add("route_target_exit");
        }
        Exit.Destroyed = true;
        Blocked();
        if (Boss)
        {
            R.Player.RestartArena(); // already earned the return to chapter 23
        }
        else
        {
            Exit.Destroyed = false;
            R.Hint("E / X");
            R.Player.Interact();
        }
    }
    assert(R.World.TravelRequest == Root + To && Store::Writes == Writes + 1);
    Room Reloaded;
    assert(Reloaded.World.Level == To && Same(R.Live(), Reloaded.Live()));
    std::cout << "PASS " << From << " -> " << To << " retained, retry, reload" << std::endl;
}

void VerifyPendingReload()
{
    // OpenLevel has been requested, but the outgoing GameMode is still alive.
    // Fork the pre-boss checkpoint so each stale input is independently observable.
    const auto Before = *Store::Slot;
    const auto Unchanged = [](const Room& R, const UEidolonCampaignSave& Saved, int Attempts) {
        return R.World.TravelRequest == Root + R.World.Level && Store::Attempts == Attempts &&
               Same(Saved, R.Live()) && Same(Saved, *Store::Slot);
    };
    bool NoSpawn, NoMemory, NoDefeat, NoChoice;
    {
        Room R;
        const auto Attempts = Store::Attempts;
        R.Restart();
        R.Player.Position = Positions[0];
        R.Player.Interact();
        NoSpawn = Unchanged(R, Before, Attempts) && R.World.SpawnCalls == 0;
        R.Player.Position = Positions[Targets.at({Root + R.World.Level, "route_edran_met"}).Slot];
        R.Player.RecoverMemory();
        NoMemory = Unchanged(R, Before, Attempts);
    }
    Store::Slot = Before;
    {
        Room R;
        const auto Attempts = Store::Attempts;
        AEidolonArenaEnemy Enemy(R.World);
        R.World.SpawnResult = &Enemy;
        R.Player.Position = Positions[0];
        R.Player.Interact();
        assert(R.World.SpawnCalls == 1 && Enemy.Profile == "boss");
        R.Restart();
        Enemy.Health = 0;
        Enemy.OnEncounterDefeated.Broadcast(Enemy);
        NoDefeat = Unchanged(R, Before, Attempts);
    }
    Store::Slot = Before;
    {
        Room R;
        // A refused request never started travel. The room must remain interactive.
        FPackageName::MissingPackage = Root + R.World.Level;
        R.Player.RestartArena();
        assert(R.World.TravelRequest.empty());
        FPackageName::MissingPackage.Reset();
        AEidolonArenaEnemy Enemy(R.World);
        R.World.SpawnResult = &Enemy;
        R.Player.Position = Positions[0];
        R.Player.Interact();
        assert(R.World.SpawnCalls == 1);
        Enemy.Health = 0;
        Enemy.OnEncounterDefeated.Broadcast(Enemy);
        assert(R.Live().Experience == Before.Experience + 25 && R.Port.CanChoose("origin"));
        const auto Saved = R.Live();
        const auto Attempts = Store::Attempts;
        R.Player.Position = Positions[ExitStation];
        R.Restart();
        R.Player.ChooseTwo();
        NoChoice = Unchanged(R, Saved, Attempts);
    }
    std::cout << "Pending reload blocked spawn=" << NoSpawn << " memory=" << NoMemory
              << " defeat=" << NoDefeat << " ending=" << NoChoice << std::endl;
    assert(NoSpawn && NoMemory && NoDefeat && NoChoice);
    {
        Room R;
        const auto Saved = R.Live();
        const auto Attempts = Store::Attempts;
        R.Player.Position = Positions[Targets.at({Root + R.World.Level, "route_edran_met"}).Slot];
        assert(!R.Scene.GetDialogue().IsEmpty());
        R.Restart();
        R.Hint("R / Y");
        assert(R.Scene.GetDialogue().IsEmpty());
        R.World.TravelRequest.Reset(); // engine never delivered the new scene
        R.Restart();
        assert(Unchanged(R, Saved, Attempts));
    }
    Room Fresh;
    const auto Attempts = Store::Attempts;
    Fresh.Player.Position = Positions[ExitStation];
    Fresh.Player.ChooseTwo();
    Fresh.Player.ChooseTwo();
    assert(Store::Attempts == Attempts + 1 && Fresh.Live().Ending == "origin" &&
           !Fresh.Port.Has("noah_present") && Same(Fresh.Live(), *Store::Slot));
    std::cout << "PASS 26 refused travel stays interactive, fresh scene commits Origin once" << std::endl;
}

int main()
{
    Probe Initial;
    Store::Slot = Initial.Live();
    Seed(&*Store::Slot);
    Prepare(4, 0, "route_depart");
    VerifyTravel("CampaignChapter04", "CampaignChapter05");
    Prepare(22, 0, "route_depart");
    VerifyTravel("CampaignChapter22", "CampaignChapter23");
    Prepare(23, 0, "route_stair_open");
    VerifyTravel("CampaignChapter23", "StairFloor001");
    Prepare(23, 0, "route_trial");
    VerifyTravel("StairFloor001", "StairFloor002");
    Prepare(23, 99, "route_trial");
    VerifyTravel("StairFloor100", "CampaignChapter23");
    Prepare(23, 100, "route_depart");
    VerifyTravel("CampaignChapter23", "CampaignChapter24");
    Prepare(26, 100, "route_aurelion");
    VerifyPendingReload();
}
