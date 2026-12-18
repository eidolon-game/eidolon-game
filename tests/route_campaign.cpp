#include "../Source/Eidolon/Quest/Route/EidolonCampaignRouteText.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <set>

using namespace EidolonRoute;

// Standalone port fixture. Exercise the same policy with save/load interruptions.
// Native USaveGame and actor authority have separate Unreal tests and playtest gates.
struct Checkpoint
{
    View V{4, 1, 1, 100, 0, 0, static_cast<int>(EidolonFirstDescent::Steps.size()), 2, false, true};
    std::set<std::string> Flags{"abyss_guardian_defeated", "noah_present"};
    std::set<std::string> Memories;
    std::map<std::string, int> Items;
    std::string Ending;
    std::map<std::string, int> Relationships;
};

struct Fixture
{
    Checkpoint State, Saved;
    bool Fail = false;
    bool RejectGrant = false;
    View Read() const { return State.V; }
    bool Has(const std::string& Id) const { return State.Flags.count(Id); }
    bool Owns(const std::string& Id) const { return State.Items.count(Id); }
    void Flag(const std::string& Id) { State.Flags.insert(Id); }
    void Remember(const std::string& Id) { State.Memories.insert(Id); }
    void LoseNoah() { State.Flags.erase("noah_present"); Remember("noah_forgotten"); }
    bool Grant(const std::string& Id) { ++State.Items[Id]; return !RejectGrant; }
    bool Support(const std::string& Id) { ++State.Relationships[Id]; return true; }
    bool Credit()
    {
        if (State.V.Objective >= State.V.Target) return false;
        if (State.V.Chapter == 5 || State.V.Chapter == 7) ++State.V.Giants;
        ++State.V.Objective;
        return true;
    }
    bool Reach(int Floor)
    {
        if (Floor != State.V.Stair + 1 || Floor > 100) return false;
        State.V.Stair = Floor;
        return true;
    }
    bool CanEnter(EidolonWorld::Region Region) const
    {
        const auto V = Read();
        return EidolonWorld::CanEnter(Region, {V.Chapter, V.Giants, V.Stair,
            Has("sigil_aegis"), Has("sigil_horizon")});
    }
    bool Advance()
    {
        auto& V = State.V;
        if (V.Objective != V.Target || V.Chapter >= 26) return false;
        if (V.Chapter == 4) Flag("sigil_aegis");
        if (V.Chapter == 7) Flag("sigil_horizon");
        if (V.Chapter == 10) Remember("vareth_survivor");
        ++V.Chapter;
        V.Objective = V.Chapter == 7 ? V.Giants : 0;
        V.Target = V.Chapter == 7 ? 100 :
            (V.Chapter == 5 || V.Chapter == 9 || V.Chapter == 23 || V.Chapter >= 25 ? 1 : 0);
        return true;
    }
    bool CanChoose(const std::string& Id) const
    {
        return !State.V.Ended && State.V.Chapter == 26 && State.V.Objective == 1 &&
            (Id != "freedom" || (Has("origin_truth") && Has("lost_memories") && Has("eidolon_aid")));
    }
    bool Choose(const std::string& Id)
    {
        if (!CanChoose(Id)) return false;
        State.V.Ended = true;
        State.Ending = Id;
        return true;
    }
    template<class Mutation> bool Atomic(Mutation Apply)
    {
        const auto Original = State;
        if (!Apply() || Fail) { State = Original; return false; }
        Saved = State;
        return true;
    }
};

static void Exercise(Fixture& F, const Step& Action)
{
    const auto Map = Destination(F);
    const auto Original = F.State;
    const auto Options = Available(F);
    assert(*Caption(Action, false) && *Caption(Action, true));
    if (Map.find("CampaignChapter") == 0)
    {
        const auto* Target = FindAnchor(F.Read().Chapter, Action.Id);
        assert(Target && Target->Station == Action.Station && Target->Station >= 0 && Target->Station < 9);
        if (Action.Kind == Input::Dialogue)
            assert(*DialogueCue(F.Read().Chapter, Action, true) && *DialogueCue(F.Read().Chapter, Action, false));
    }
    auto Wrong = Action;
    Wrong.Station += 1;
    assert(!Commit(F, Map, Wrong));
    Wrong = Action;
    Wrong.Kind = Wrong.Kind == Input::Inspect ? Input::Defeat : Input::Inspect;
    assert(!Commit(F, Map, Wrong));
    Wrong = Action;
    ++Wrong.Ordinal;
    assert(!Commit(F, Map, Wrong));
    assert(!Commit(F, "Arena", Action));
    assert(!Commit(F, "AbyssFloor100", Action));
    F.Fail = true;
    assert(!Commit(F, Map, Action));
    assert(Available(F) == Options && F.State.Flags == Original.Flags &&
        F.State.Items == Original.Items && F.State.Memories == Original.Memories);
    F.Fail = false;
    if (Action.Id == "lost_memories" || Action.Id == "route_key_two")
    {
        F.RejectGrant = true;
        assert(!Commit(F, Map, Action) && F.State.Items == Original.Items && !F.Has(Action.Id));
        F.RejectGrant = false;
    }
    assert(Commit(F, Map, Action));
    const auto Expected = Available(F);
    F.State = {};
    F.State = F.Saved;
    assert(Available(F) == Expected && !Commit(F, Map, Action));
}

static Fixture Traverse(bool Diary, bool Aid, bool Late, int Ally)
{
    Fixture F;
    std::set<int> Chapters;
    int Trials = 0, Hunts = 0;
    for (int I = 0; I < 500; ++I)
    {
        const auto V = F.Read();
        Chapters.insert(V.Chapter);
        const auto Actions = Available(F);
        assert(!Actions.empty());
        auto Pick = Actions.begin();
        if (V.Chapter == 8 && I % 2 == 0)
            for (auto It = Actions.begin(); It != Actions.end(); ++It)
                if (It->Kind == Input::Inspect) Pick = It;
        if (!Late || V.Chapter == 26)
            for (auto It = Actions.begin(); It != Actions.end(); ++It)
                if (It->Kind == Input::Memory && ((Diary && (It->Station == 6 || It->Station == 7)) ||
                    (Aid && It->Station != 6 && It->Station != 7))) Pick = It;
        if (V.Chapter == 17 && Pick->Id.find("route_call_") == 0) Pick += Ally;
        if (V.Chapter == 25 && Pick->Id.find("route_guard_") == 0) assert(Pick->Station == Ally + 1);
        if (Pick->Kind == Input::Ending) break;
        if (V.Chapter == 6 && !Diary) assert(Pick->Kind != Input::Dialogue);
        if (V.Chapter == 7 && V.Giants < 100) assert(!F.CanEnter(EidolonWorld::Region::Continent));
        if (V.Chapter > 7) assert(V.Giants == 100 && F.Has("sigil_horizon"));
        if (V.Chapter == 11) assert(!F.CanEnter(EidolonWorld::Region::Vareth));
        if (Pick->Id == "route_hunt") ++Hunts;
        if (Pick->Id == "route_trial")
        {
            assert(F.Owns("founder_key_one") && F.Owns("founder_key_two") && Pick->Ordinal == ++Trials);
            if (Trials % 10 == 0) assert(Pick->Kind == Input::Defeat && Pick->Profile == "boss");
            if (Trials % 10 != 0 && TrialLaw(Trials) == Law::Will && Diary) ++Pick;
            auto Invalid = F;
            Invalid.State.Items.erase("founder_key_two");
            assert(Available(Invalid).empty());
        }
        if (Pick->Id == "noah_found_in_oblivion")
            assert(F.Has("noah_disappeared") && !F.Has("noah_present") && F.Has("route_noah_passage"));
        if (Pick->Id == "route_aurelion")
            assert(F.Has(LineId(26, V.Lines - 1)) && !F.CanChoose("custodian"));
        Exercise(F, *Pick);
    }
    assert(Chapters.size() == 23 && Trials == 100 && Hunts == 99);
    assert(F.State.Relationships.size() == 1 && F.State.Relationships.begin()->second == 1);
    assert(F.State.V.Chapter == 26 && F.State.V.Objective == 1 && F.Has("origin_truth"));
    assert(F.Has("lost_memories") == Diary && F.Has("eidolon_aid") == Aid);
    assert(F.State.Memories.count("edran_diary") == Diary && F.State.Items["edran_diary"] == int(Diary));
    assert(F.State.Memories.count("eidolon_aid") == Aid && F.State.Memories.count("noah_forgotten"));
    assert(F.State.Items["founder_key_one"] == 1 && F.State.Items["founder_key_two"] == 1);
    return F;
}

static void CheckCityOrders()
{
    Fixture Entry;
    Entry.State.V.Chapter = 8;
    Entry.State.V.Giants = 100;
    Entry.State.V.Objective = Entry.State.V.Target = 0;
    Entry.Flag("sigil_aegis");
    Entry.Flag("sigil_horizon");
    Entry.Flag("lost_memories");
    std::array<int, 6> Order{{0, 1, 2, 3, 4, 5}};
    int Count = 0;
    do
    {
        Fixture F = Entry;
        const auto Map = Destination(F);
        for (const int I : Order)
        {
            const Step City{Input::Inspect, I, std::string("route_city_") + Cities[I], {}};
            assert(!Commit(F, Map, {Input::Depart, 5, "route_depart", {}}));
            assert(Commit(F, Map, City));
            assert(!Commit(F, Map, City));
            assert(*MarkerLine(City, true) && *MarkerLine(City, false));
        }
        const auto Actions = Available(F);
        assert(Actions.size() == 1 && Actions.front().Kind == Input::Dialogue);
        ++Count;
    } while (std::next_permutation(Order.begin(), Order.end()));
    assert(Count == 720);
}

static void CheckStair()
{
    Fixture Entry;
    Entry.State.V.Chapter = 23;
    Entry.State.V.Giants = 100;
    Entry.State.V.Objective = 0;
    for (const char* Id : {"sigil_aegis", "sigil_horizon", "noah_found_in_oblivion",
                           "route_key_one", "route_key_two", "route_stair_open"}) Entry.Flag(Id);
    Entry.Grant("founder_key_one");
    Entry.Grant("founder_key_two");
    for (int Floor = 1; Floor <= 100; ++Floor)
    {
        Entry.State.V.Stair = Floor - 1;
        const auto Map = Destination(Entry);
        assert(Map == "StairFloor" + std::to_string(1000 + Floor).substr(1));
        for (int Branch = 0; Branch <= 1; ++Branch)
        {
            Fixture F = Entry;
            for (int I = 0; F.State.V.Stair == Floor - 1; ++I)
            {
                assert(I < 3);
                const auto Options = Available(F);
                assert(!Options.empty());
                const auto Action = Branch ? Options.back() : Options.front();
                if (Action.Id != "route_trial")
                    assert(!Commit(F, Map, {Input::Inspect, Action.Station, "route_trial", {}, Floor}));
                if (Floor % 10 == 0) assert(Action.Kind == Input::Defeat && Action.Profile == "boss");
                if (Action.Kind == Input::Defeat)
                    assert(!Commit(F, Map, {Input::Inspect, Action.Station, "route_trial", {}, Floor}));
                assert(Commit(F, Map, Action));
                F.State = F.Saved;
                assert(!Commit(F, Map, Action));
            }
            assert(F.State.V.Stair == Floor && F.State.V.Objective == (Floor == 100 ? 1 : 0));
        }
    }
}

static void CheckCompatibility()
{
    Fixture F;
    F.State.V.Chapter = 6;
    F.State.V.Objective = F.State.V.Target = 0;
    F.State.V.Giants = 1;
    F.Flag("sigil_aegis");
    F.Flag("route_edran_met");
    F.Grant("edran_diary");
    const Step Diary{Input::Memory, 7, "lost_memories", {}};
    assert(Commit(F, Destination(F), Diary));
    assert(F.State.Items["edran_diary"] == 1 && F.Has("lost_memories"));
    F.State.Items.clear();  // A legacy flag may predate the inventory item.
    assert(!Commit(F, Destination(F), Diary));
    F.State.V.Chapter = 22;
    F.State.V.Giants = 100;
    F.Flag("sigil_horizon");
    F.Flag("noah_found_in_oblivion");
    assert(Available(F).empty());
    F.State.V.Chapter = 23;
    F.State.V.Target = 1;
    F.Flag("route_key_one");
    assert(Available(F).empty());
    F.Grant("founder_key_one");
    assert(!Available(F).empty());
    F.Flag("route_stair_open");
    assert(Available(F).empty());
}

int main()
{
    CheckCompatibility();
    CheckCityOrders();
    CheckStair();
    Fixture Invalid;
    Invalid.State.V.Continuous = false;
    assert(Available(Invalid).empty());
    Invalid.State.V.Continuous = true;
    Invalid.State.V.Abyss = 99;
    assert(Available(Invalid).empty());
    Invalid.State.V.Abyss = 100;
    Invalid.State.V.DescentCursor = 0;
    assert(Available(Invalid).empty());
    for (int Mask = 0; Mask < 8; ++Mask)
    {
        const auto Final = Traverse(Mask & 1, Mask & 2, Mask & 4, Mask % 3);
        for (int I = 0; I < 4; ++I)
        {
            auto Branch = Final;
            const Step Choice{Input::Ending, 5, Endings[I], {}, I + 1};
            if (I == 3 && (Mask & 3) != 3)
                assert(!Commit(Branch, Destination(Branch), Choice));
            else
            {
                Exercise(Branch, Choice);
                assert(Available(Branch).empty() && Branch.State.Ending == Endings[I]);
            }
        }
        auto MissingTruth = Final;
        MissingTruth.State.Flags.erase("origin_truth");
        assert(!Commit(MissingTruth, Destination(MissingTruth), {Input::Ending, 5, "freedom", {}, 4}));
    }
    std::cout << "Route fixture: 8 traversals from Guardian through 26, 100 Giants, 100 Stair trials, "
                 "720 city orders, 3 allies, 7 laws, early/late/omitted quests, 4 endings and rejected/reloaded transactions\n";
}
