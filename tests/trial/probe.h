#ifdef NDEBUG
#error Enable assertions
#endif

template<class T> T* UWorld::SpawnActor(UClass* Type,FVector Pos,FRotator,FActorSpawnParameters)
{
    if (!Enemy) return nullptr;
    assert(Type->Dragon ? Cast<AEidolonTrialDragon>(Enemy)!=nullptr : Cast<AEidolonOssuaryTick>(Enemy)!=nullptr);
    Enemy->World=this;
    Enemy->Pos=Pos;
    Enemy->Facing={-1,0,0};
    Actors.push_back(Enemy);
    Enemy->BeginPlay();
    return Cast<T>(Enemy);
}

struct Probe
{
    UWorld World;
    AController Controller;
    AEidolonTrialGameMode Mode;
    AEidolonCharacter Initial;
    std::vector<std::unique_ptr<AActor>> Actors;

    template<class T> T& Add(FName Tag,FVector Pos)
    {
        auto Object=std::make_unique<T>();
        auto& Value=*Object;
        Value.World=&World; Value.Pos=Pos;
        Value.Tags.Add(Tag);
        World.Actors.push_back(&Value);
        Actors.push_back(std::move(Object));
        return Value;
    }
    AEidolonCharacter& Player() { return *Cast<AEidolonCharacter>(Controller.Pawn); }
    Probe()
    {
        World.PC=&Controller; World.Mode=&Mode; Mode.World=&World;
        Initial.World=&World; Controller.Possess(&Initial);
        #include "markers.inl"
        Initial.Pos=EidolonAbyss::FindTaggedActor<APlayerStart>(World,"trial_start")->Pos;
    }
    void Frame(double Dt=.05)
    {
        Player().Tick(float(Dt));
        Mode.Tick(float(Dt));
    }
    enum class Pose { Invalid, Neutral, Evading, Defeated, Wall };
    void CheckPose(APawn* Owner, Pose Expected) const
    {
        // Start with every output set, as if the animation graph cached a previous pawn.
        bool Evading=true, Dead=true, OnWall=true;
        const bool Valid=Mode.ReadTrialPawnState(Owner,Evading,Dead,OnWall);
        assert(Valid==(Expected!=Pose::Invalid));
        assert(Evading==(Expected==Pose::Evading));
        assert(Dead==(Expected==Pose::Defeated));
        assert(OnWall==(Expected==Pose::Wall));
    }
    void PawnState()
    {
        auto& P=Player();
        CheckPose(&P,Pose::Invalid);
        Mode.StartPlay();
        CheckPose(nullptr,Pose::Invalid);
        CheckPose(&P,Pose::Neutral);
        AEidolonCharacter Other;
        AController Second;
        Other.World=&World;
        Second.Possess(&Other);
        CheckPose(&Other,Pose::Invalid);
        P.StartBlock();
        P.Dodge();
        CheckPose(&P,Pose::Neutral);
        P.EndBlock();
        P.Dodge();
        CheckPose(&P,Pose::Evading);
        const auto Stamina=P.GetStaminaFraction();
        CheckPose(&P,Pose::Evading);
        assert(P.GetStaminaFraction()==Stamina);
        P.Tick(.23f);
        CheckPose(&P,Pose::Evading);
        assert(P.TakeDamage(100,{},nullptr,nullptr)==0);
        P.Tick(.08f);
        CheckPose(&P,Pose::Neutral);
        P.TakeDamage(100,{},nullptr,nullptr);
        CheckPose(&P,Pose::Defeated);
        assert(Mode.Run.Current==Stage::Motion && !Mode.Run.RecoveredDeath && Instance.Campaign.Calls==0);
        std::cout<<"PASS active pawn, blocked Q, immunity at 230 ms, vulnerable at 310 ms, lethal hit\n";
    }
    void Walk(double Distance)
    {
        const auto Step=Player().Move.MaxWalkSpeed*.05;
        for(double X=0; X<Distance; X+=Step)
        {
            Player().Pos.X+=Step;
            Player().Move.Velocity.X=Player().Move.MaxWalkSpeed;
            Frame();
        }
    }
    void Motion()
    {
        Mode.StartPlay();
        assert(Mode.bReady);
        auto& P=Player();
        P.MoveForward({1.f});
        assert(P.Desired.X==1.);
        P.Pos=Point(World,"trial_motion")->Pos;
        P.Interact();
        assert(Mode.Run.Current==Stage::Motion);
        P.Pos={0,0,96};
        Frame(); Walk(250);
        P.StartSprint(); Walk(400); P.StopSprint();
        P.StartJump();
        for (int I=1; I<=20; ++I)
        {
            const double T=I*.05;
            P.Pos.Z=96+500*T-490*T*T;
            P.Move.Velocity.Z=500-980*T;
            Frame();
        }
        assert(!Mode.Run.Moves.Jumped);
        P.Pos.Z=96; P.Move.Ground=true; Frame();
        P.Dodge();
        assert(P.IsDodging() && P.Move.Velocity.X==850 && P.TakeDamage(90,{},nullptr,nullptr)==0);
        for(int I=0; I<4; ++I) { P.Pos.X+=42.5; Frame(); }
        P.Move.Ground=true;
        for(int I=0; I<5; ++I) Frame();
        assert(Mode.Run.Moves.Ready());
        P.Interact();
        assert(Mode.Run.Current==Stage::Motion);
        P.Pos=Point(World,"trial_motion")->Pos;
        P.Interact();
        assert(Mode.Run.Current==Stage::Crossing);
        std::cout<<"PASS motion observations, Q immunity, E proximity and motion checkpoint\n";
    }
    void Restart(AEidolonCharacter& Fresh, const char* Tag)
    {
        auto& Old=Player();
        World.Replacement=&Fresh;
        Old.RestartArena();
        World.Replacement=nullptr;
        assert(Old.Dead && Controller.Pawn==&Fresh && !Fresh.IsDefeated() && Fresh.GetHealthFraction()==1.f);
        assert(FVector::DistSquared(Fresh.Pos,Point(World,Tag)->Pos)==0.);
        CheckPose(&Old,Pose::Invalid);
        CheckPose(&Fresh,Pose::Neutral);
    }

    void Wall(bool Slip)
    {
        auto& P=Player();
        auto* Wall=EidolonAbyss::FindTaggedActor<AStaticMeshActor>(World,"trial_wall");
        assert(Wall);
        P.MoveForward({1.f});
        assert(P.Desired.X==1.);
        P.Move.GravityScale=1.1f;
        P.StartSprint();
        Frame();
        Walk(500);
        P.StartJump();
        for(int I=0; I<3; ++I)
        {
            P.Pos.X+=32.5; P.Pos.Z+=21.;
            World.Hit=I==0?nullptr:Wall;
            World.Normal=I==1?FVector(0,0,1):FVector(0,1,0);
            Frame();
            assert(Mode.IsOnTrialWall()==(I==2));
            CheckPose(&P,I==2 ? Pose::Wall : Pose::Neutral);
        }
        assert(P.Move.GravityScale==0 && P.Move.Velocity.X==750.);
        for(int I=0; I<65 && Mode.IsOnTrialWall(); ++I)
        {
            P.Pos=P.Pos+P.Move.Velocity*.05;
            if (Slip && I==6) World.Hit=nullptr;
            Frame();
        }
        World.Hit=nullptr;
        assert(P.Move.GravityScale==1.1f && !Mode.IsOnTrialWall());
        CheckPose(&P,Pose::Neutral);
        if (Slip)
        {
            assert(P.Pos.X<3800);
            P.Pos={4100,-580,-180};
            Frame();
            assert(P.IsDefeated() && P.Move.Disabled && Mode.Run.Current==Stage::Crossing);
            P.Interact();
            P.RestartArena();  // no replacement available
            assert(Controller.Pawn==&P && P.Collision && !P.Dead && !Mode.Run.RecoveredDeath);
            CheckPose(&P,Pose::Defeated);
            assert(Mode.GetPrompt().find("Ripresa fallita")!=FString::npos);
            return;
        }
        assert(P.Pos.X>=5350. && Mode.Run.Current==Stage::Crossing);
        for(int I=1; I<=6; ++I)
        {
            P.Pos.Z-=10.; P.Pos.X+=30.; Frame();
        }
        P.Move.Ground=true; P.Pos.Z=96; Frame();
        assert(Mode.Run.Current==Stage::Monster && Mode.Run.RecoveredDeath);
        std::cout<<"PASS wall contact, release, fall, failed and successful R, grounded landing\n";
    }

    void ReleaseAtEdge(bool PastEdge, double Hz)
    {
        const double Dt=1./Hz;
        auto& P=Player();
        auto* Wall=EidolonAbyss::FindTaggedActor<AStaticMeshActor>(World,"trial_wall");
        assert(Wall && Mode.Run.Current==Stage::Crossing);
        P.MoveForward({1.f});
        P.StartSprint();
        P.Pos.Z=98.;
        P.Move.Velocity.X=P.Move.MaxWalkSpeed;
        Frame(Dt);
        for(int I=0; I<2*Hz && P.Pos.X<3360.; ++I)
        {
            P.Pos.X+=P.Move.MaxWalkSpeed*Dt;
            Frame(Dt);
        }
        P.StartJump();
        World.Hit=Wall;
        for(int I=0; I<20 && !Mode.IsOnTrialWall(); ++I)
        {
            P.Move.Velocity.Z-=980.*Dt;
            P.Pos=P.Pos+P.Move.Velocity*Dt;
            Frame(Dt);
        }
        assert(Mode.IsOnTrialWall());
        // The player releases W while still airborne. Only samples with
        // contact count, including the last one before the release.
        const double ReleaseX=EidolonTrial::Landing+(PastEdge ? 20. : -EidolonTrial::WallSpeed*Dt);
        for(int I=0; I<4*Hz && P.Pos.X<ReleaseX; ++I)
        {
            P.Pos=P.Pos+P.Move.Velocity*Dt;
            Frame(Dt);
            assert(Mode.IsOnTrialWall());
        }
        assert((P.Pos.X>=EidolonTrial::Landing)==PastEdge);
        assert(P.Pos.X<EidolonTrial::Release);
        const auto LastContact=P.Pos.X;
        P.MoveForward({0.f});
        P.Pos=P.Pos+P.Move.Velocity*Dt;
        assert(P.Pos.X>=EidolonTrial::Landing);
        Frame(Dt);
        World.Hit=nullptr;
        assert(!Mode.IsOnTrialWall() && P.Move.GravityScale==1.f && Mode.Run.Current==Stage::Crossing);
        for(int I=0; I<60 && !P.Move.Ground; ++I)
        {
            P.Move.Velocity.Z-=980.*Dt;
            P.Pos=P.Pos+P.Move.Velocity*Dt;
            if (P.Pos.Z<=98.) { P.Pos.Z=98.; P.Move.Ground=true; }
            Frame(Dt);
        }
        assert(P.Move.Ground && P.Pos.X>=EidolonTrial::Landing);
        std::cout<<"OBS "<<Hz<<" Hz last contact="<<LastContact<<" landing="<<P.Pos.X
                 <<" prompt="<<Mode.GetPrompt()<<std::endl;
        if (PastEdge)
        {
            assert(Mode.Run.Current==Stage::Monster && !Mode.Run.RecoveredDeath);
            return;
        }
        assert(Mode.Run.Current==Stage::Crossing && !Mode.bFighting);
        for(bool It : {false,true})
        {
            FInternationalization::Italian=It;
            assert(Mode.GetPrompt().find("R / Y")!=FString::npos);
            assert(Mode.GetPrompt().find(It?"punto 1":"marker 1")!=FString::npos);
            assert(Mode.GetDialogue().empty());
        }
        P.Interact();
        assert(!Mode.bFighting && Mode.Run.Current==Stage::Crossing);
        AEidolonCharacter Back;
        Restart(Back,"trial_motion");
        assert(!Mode.Run.RecoveredDeath && Mode.Run.Current==Stage::Crossing);
        assert(Mode.GetPrompt().find("due linee")!=FString::npos);
    }

    void TickContact()
    {
        using namespace EidolonOssuaryTick;
        assert(Mode.Run.Current==Stage::Monster && !Mode.Run.RecoveredDeath);
        auto& P=Player();
        P.Pos=Point(World,"trial_monster")->Pos;
        AEidolonOssuaryTick Tick, Retry;
        World.Enemy=&Tick;
        P.Interact();
        assert(Mode.Opponent.Get()==&Tick);
        const auto FullHealth=Tick.GetHealth();
        AStaticMeshActor Barrier;
        Barrier.World=&World;
        enum class Action { Obstacle, Dodge, Block, Exposed };
        auto Impact=[&](Action Reaction,float ExpectedHP)
        {
            // Let the real attack establish sight, lock its bearing and start a leap.
            for(int I=0; I<60 && Tick.Attack.Current!=Phase::Leap; ++I)
            {
                Tick.Tick(.05f);
                Frame();
            }
            assert(Tick.Attack.Current==Phase::Leap);
            for(int I=0; I<7 && (Tick.Pos-P.Pos).Size2D()>120.; ++I) { Tick.Tick(.05f); Frame(); }
            assert(Tick.Attack.Current==Phase::Leap && (Tick.Pos-P.Pos).Size2D()<=120.);
            if (Reaction==Action::Dodge) P.Dodge();
            if (Reaction==Action::Block) P.StartBlock();
            const auto Stamina=P.Stamina;
            World.NextSweepBlocker=Reaction==Action::Obstacle ? static_cast<AActor*>(&Barrier) : &P;
            Tick.Tick(.05f);
            assert(!World.NextSweepBlocker && Tick.Attack.Current==Phase::Recovery);
            assert(Tick.Attack.Remaining==(Reaction==Action::Obstacle ? MissRecoverySeconds : HitRecoverySeconds));
            assert(P.Health==ExpectedHP && P.Stamina==Stamina-(Reaction==Action::Block ? 12.f : 0.f));
            if (Reaction==Action::Block) P.EndBlock();
            if (Reaction==Action::Dodge) assert(P.IsDodging());
            for(int I=0; I<8; ++I) { Tick.Tick(.05f); Frame(); }
            P.Move.Ground=true; // simulated landing
            assert(P.Health==ExpectedHP && !P.IsDodging() && Mode.Run.Current==Stage::Monster);
            assert(Mode.bFighting && !Mode.Run.RecoveredDeath && Instance.Campaign.Calls==0);
        };
        Impact(Action::Obstacle,100.f);
        Impact(Action::Dodge,100.f);
        Impact(Action::Block,96.25f);
        P.LightAttack();
        assert(Tick.GetHealth()==FullHealth-20.f);
        for(int I=1; I<=6; ++I) Impact(Action::Exposed,96.25f-15.f*I);
        Impact(Action::Exposed,0.f);
        CheckPose(&P,Pose::Defeated);
        AEidolonCharacter Fresh;
        Restart(Fresh,"trial_monster");
        assert(Tick.Dead && !Mode.bFighting && Mode.Run.RecoveredDeath && Mode.Run.Current==Stage::Monster);
        World.Enemy=&Retry;
        Fresh.Interact();
        assert(Mode.bFighting && Mode.Opponent.Get()==&Retry && Retry.GetHealth()==FullHealth);
        assert(Fresh.GetHealthFraction()==1.f && Instance.Campaign.Calls==0);
        std::cout<<"PASS simulated Tick sweep: obstacle, Q, F, seven direct hits, death, R at 2 and fresh encounter\n";
    }

    void Encounters()
    {
        auto& P=Player();
        P.Pos=Point(World,"trial_dragon")->Pos;
        P.Interact();
        assert(!Mode.bFighting);
        auto* Marker=Point(World,"trial_monster");
        P.Pos=Marker->Pos;
        Marker->Tags.Remove("trial_monster");
        P.Interact();
        assert(!Mode.bFighting && Mode.GetPrompt().find("mancante")!=FString::npos);
        Marker->Tags.Add("trial_monster");
        P.Interact(); // blocked spawn
        assert(Mode.GetPrompt().find("Comparsa fallita")!=FString::npos && !Mode.bFighting);
        AEidolonOssuaryTick Tick;
        World.Enemy=&Tick;
        World.Hit=EidolonAbyss::FindTaggedActor<AStaticMeshActor>(World,"trial_wall");
        P.Interact();
        assert(!Mode.bFighting);
        World.Hit=nullptr;
        // E/X is valid from the near side of the pad, outside the Tick's aggro radius.
        P.Pos=Marker->Pos-FVector(170,0,12);
        P.Interact();
        assert(Mode.bFighting && Mode.Opponent.Get()==&Tick);
        const auto Spawn=Point(World,"trial_monster_spawn")->Pos;
        const auto Distance=[&] { return (Tick.Pos-P.Pos).Size2D(); };
        assert(Distance()>EidolonOssuaryTick::AggroRange);
        for(int I=0; I<22; ++I) { Tick.Tick(.05f); Frame(); }
        assert(FVector::DistSquared(Spawn,Tick.Pos)==0. && P.GetHealthFraction()==1.f);
        auto CheckHint=[&](bool Far)
        {
            for(bool Italian : {false,true})
            {
                FInternationalization::Italian=Italian;
                const auto Text=Mode.GetPrompt();
                std::cout<<"OBS Tick "<<Distance()<<" cm "<<Text<<std::endl;
                assert((Text.find(Italian?"Avvicinati":"Move closer")!=FString::npos)==Far);
                assert((Text.find(Italian?"Schiva":"Dodge")!=FString::npos)!=Far);
            }
        };
        CheckHint(true);
        P.StopSprint();
        Walk(100.);
        assert(Distance()>EidolonOssuaryTick::AggroRange);
        CheckHint(true);
        Walk(20.);
        assert(Distance()==EidolonOssuaryTick::AggroRange);
        CheckHint(false);
        assert(Mode.Run.Current==Stage::Monster && !Tick.Dead && Instance.Campaign.Calls==0);
        Mode.Defeated(Tick);
        assert(Mode.Run.Current==Stage::Monster);
        AEidolonTrialDragon Boss, NewBoss;
        World.Enemy=&Boss;
        P.Interact();
        assert(Mode.Opponent.Get()==&Tick);
        const auto Health=Tick.GetHealth();
        P.LightAttack(); // outside melee range
        assert(Tick.GetHealth()==Health);
        for(int I=0; I<19; ++I) { Tick.Tick(.05f); Frame(); }
        assert(Tick.Pos.X<Spawn.X);
        P.Pos.X=Tick.Pos.X-180;
        P.HeavyAttack(); assert(Tick.GetHealth()==Health-40.f);
        P.HeavyAttack(); assert(Tick.GetHealth()==Health-40.f); // cooldown
        P.Tick(1.f); P.HeavyAttack();
        assert(Tick.Dead && !Mode.bFighting && Mode.Run.Current==Stage::Dragon);
        P.Pos=Point(World,"trial_dragon")->Pos;
        P.Interact();
        assert(Mode.Opponent.Get()==&Boss && Boss.GetHealth()==280.f);
        Tick.OnEncounterDefeated.Broadcast(Tick);
        assert(Mode.Run.Current==Stage::Dragon && Mode.bFighting);
        assert(Boss.TakeDamage(999.f,{},nullptr,&P)==0.f);
        bool SawWave=false, SawStrike=false;
        for(int I=0; I<500 && !P.IsDefeated(); ++I)
        {
            Boss.Tick(.05f); Frame();
            SawWave|=Boss.IsWaving(); SawStrike|=Boss.IsStriking();
        }
        assert(SawWave && SawStrike && P.IsDefeated());
        assert(Mode.Run.Current==Stage::Dragon && Mode.bFighting);
        AEidolonCharacter Failed, Fresh;
        Controller.Refuse=true; World.Replacement=&Failed;
        P.RestartArena();
        assert(Failed.Dead && !Boss.Dead && Boss.Collision && Mode.bFighting && P.Collision);
        CheckPose(&Failed,Pose::Invalid);
        CheckPose(&P,Pose::Defeated);
        Controller.Refuse=false;
        Restart(Fresh,"trial_dragon");
        assert(Boss.Dead && !Mode.bFighting && Mode.Run.Current==Stage::Dragon);
        World.Enemy=&NewBoss;
        Fresh.Interact();
        assert(Mode.Opponent.Get()==&NewBoss);
        Fresh.Pos.X=NewBoss.Pos.X-200.;
        // The player can dodge an actual locked thrust. The first strike
        // cannot damage again after the invulnerability window expires.
        for(int I=0; I<15; ++I) { NewBoss.Tick(.05f); Frame(); }
        Fresh.Dodge();
        for(int I=0; I<8; ++I) { NewBoss.Tick(.05f); Frame(); }
        assert(Fresh.GetHealthFraction()==1.f);
        Fresh.Move.Ground=true;
        // Fixed flank observation. No automatic healing, damage or credit.
        Fresh.Pos=NewBoss.Pos+FVector(0,205,0);
        Fresh.Facing={0,-1,0};
        for(int I=0; I<300 && !NewBoss.Dead; ++I)
        {
            Fresh.LightAttack();
            if (!NewBoss.Dead) NewBoss.Tick(.05f);
            Frame();
        }
        assert(NewBoss.Dead && !Fresh.IsDefeated() && Mode.Run.Current==Stage::Finished);
        assert(Mode.Run.RecoveredDeath && Mode.GetPrompt().find("conclusa")!=FString::npos);
        FInternationalization::Italian=false;
        assert(Mode.GetPrompt().find("complete")!=FString::npos);
        assert(Instance.Campaign.Calls==0);
        std::cout<<"PASS tick leap, attacks, stale callbacks, lethal dragon combo, retry, victory and zero campaign credit\n";
    }
};

void CheckWallSamples()
{
    using namespace EidolonTrial;
    for (double Hz : {30.,60.,120.})
    {
        const double Dt=1./Hz;
        Run R;
        Sample S{3400,-580,96,650,0,1,true,false,false,false,true,false};
        R.Observe(S,Dt);
        for (int I=0; I<60; ++I)
        {
            S.X+=650*Dt;
            R.Observe(S,Dt);
        }
        // Coasting quickly without sprint and a teleport cannot earn credit.
        assert(R.Moves.Sprinted==0 && !R.StartCrossing());
        R.Current=Stage::Crossing;
        S.X=3400.;
        R.Observe(S,Dt);
        R.Observe(S,Dt);
        S.Ground=false; S.Falling=true; S.Wall=true; S.SpeedZ=410.;
        for (int I=0; I<10; ++I)
        {
            S.X+=650.*Dt; S.Z+=410.*Dt;
            R.Observe(S,Dt);
        }
        assert(!R.Moves.Running);
        S.Sprint=true; S.X+=650.*Dt; R.Observe(S,Dt);
        assert(R.Moves.Running);
        auto JumpCut=R;
        auto End=S;
        End.X=Release;
        JumpCut.Observe(End,Dt);
        End.Ground=true; End.Falling=false;
        JumpCut.Observe(End,Dt);
        assert(!JumpCut.Moves.Running && JumpCut.Current==Stage::Crossing);
        auto Lost=R;
        End=S; End.Forward=0.;
        Lost.Observe(End,Dt);
        assert(!Lost.Moves.Running);
        S.SpeedZ=0.;
        while (S.X<Release)
        {
            S.X+=WallSpeed*Dt;
            R.Observe(S,Dt);
        }
        assert(R.Current==Stage::Crossing && !R.Moves.Running);
        S.Ground=true; S.Falling=false;
        R.Observe(S,Dt);
        assert(R.Current==Stage::Monster && !R.Won(Stage::Dragon));
        R.Respawned(false);
        assert(!R.RecoveredDeath && R.Current==Stage::Monster);
    }
    std::cout<<"PASS 30/60/120 Hz observations, no sprint, cut, release, landing and manual R\n";
}

int main()
{
    Probe State;
    State.PawnState();
    CheckWallSamples();
    for(double Hz : {30.,60.,120.})
    {
        for(bool Past : {true,false})
        {
            Probe Edge;
            Edge.Motion();
            Edge.ReleaseAtEdge(Past,Hz);
            if (Past && Hz==60.) Edge.TickContact();
        }
    }
    Probe Invalid;
    Invalid.Add<ATargetPoint>("trial_dragon",{});
    Invalid.Mode.StartPlay();
    assert(Invalid.Mode.GetPrompt().find("incompleta")!=FString::npos);
    Probe P;
    P.Motion();
    P.Wall(true);
    AEidolonCharacter Recovered;
    P.Restart(Recovered,"trial_motion");
    P.Wall(false);
    P.Encounters();
}
