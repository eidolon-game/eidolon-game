// Check all F bindings, including alternate allies, without replaying endings.
using namespace EidolonRoute;
int Generic = 0, Premature = 0, Spoilers = 0, Samples = 0;

void CheckBindings()
{
    std::set<std::string> Ids;
    int Lines = 0;
    for (const auto& Entry : Anchors)
    {
        const std::string Id(Entry.Action);
        assert(Ids.insert(Id).second);
        const bool Line = Id.find("route_dialogue_") == 0;
        const bool Ending = std::find(Endings.begin(), Endings.end(), Id) != Endings.end();
        Step Action{Line ? Input::Dialogue : Ending ? Input::Ending : Input::Inspect, Entry.Station, Id, {}};
        Lines += Line;
        for (bool It : {true, false})
        {
            const std::string Label = Line ? DialogueCue(Entry.Chapter, Action, It) : Caption(Action, It);
            assert(!Label.empty() && Label.find("route_") == std::string::npos);
            if (Line && Label == (It ? "Ascolta" : "Listen")) ++Generic;
        }
    }
    assert(Ids.size() == 100 && Lines == 44);
}

struct Display
{
    FString Title, Prompt, Dialogue;
};

Display Read(Room& R, const Step& Action)
{
    R.Player.Position = Positions[StationCount + 1];
    assert(R.Scene.GetDialogue().empty());
    const auto Title = R.Scene.GetNarrative();
    const auto Prompt = R.Scene.GetPrompt();
    assert(!Title.empty() && !Prompt.empty() && Prompt.find("route_") == FString::npos);
    const auto* Entry = FindAnchor(R.Live().Chapter, Action.Id);
    assert(Entry && Entry->Station == Action.Station && R.Markers.at(Action.Station).ActorHasTag(Entry->Tag));
    const auto Point = FString::Printf("[%d]", Action.Station + 1);
    assert(Prompt.find(Point) != FString::npos);
    R.Player.Position = Positions[Action.Station];
    const auto Dialogue = R.Scene.GetDialogue();
    if (Action.Kind == Input::Dialogue)
    {
        const auto Chapter = R.Game.CurrentChapter();
        assert(Dialogue == Chapter.Dialogue.at(Action.Ordinal) && !Dialogue.empty());
        assert(Prompt.find(DialogueCue(Chapter.Id, Action, Italian)) != FString::npos);
        assert(Prompt.find(Dialogue) == FString::npos && Title.find(Dialogue) == FString::npos);
    }
    else if (Action.Kind == Input::Ending)
    {
        assert(!R.Port.CanChoose("freedom") && Prompt.find(Italian ? "Libertà" : "Freedom") == FString::npos);
    }
    else if (Action.Id.find("route_call_") != 0)
        assert(Prompt.find(Caption(Action, Italian)) != FString::npos);
    if ((Action.Id == "route_heart" && Prompt.find(Italian ? "furto" : "theft") != FString::npos) ||
        (Action.Id == "route_survivor" && Prompt.find("Vareth") != FString::npos))
        ++Spoilers;
    if (R.Live().Chapter == 22)
    {
        const auto C = R.Game.CurrentChapter();
        if (!R.Port.Has("route_noah_passage"))
        {
            if (Title.find(C.Title) != FString::npos || Title.find(C.Region) != FString::npos ||
                Title.find("Valdris") == FString::npos) ++Premature;
        }
        else assert(Title.find(C.Title) != FString::npos && Title.find(C.Region) != FString::npos);
    }
    return {Title, Prompt, Dialogue};
}

void Compare(const Step& Action)
{
    const auto Checkpoint = *Store::Slot;
    const auto Attempts = Store::Attempts;
    for (bool It : {true, false})
    {
        Italian = It;
        Room Before;
        const auto A = Read(Before, Action);
        Before.Restart();
        Room After;
        const auto B = Read(After, Action);
        assert(A.Title == B.Title && A.Prompt == B.Prompt && A.Dialogue == B.Dialogue);
        assert(Same(Checkpoint, After.Live()) && Same(Checkpoint, *Store::Slot) && Attempts == Store::Attempts);
        std::cout << Checkpoint.Chapter << '\t' << Action.Id << '\t' << (It ? "it" : "en") << '\t'
                  << Action.Station + 1 << '\t' << FindAnchor(Checkpoint.Chapter, Action.Id)->Tag << '\t'
                  << B.Title << '\t' << B.Prompt << '\t' << B.Dialogue << '\t'
                  << After.Game.CurrentChapter().Objective << '\n';
    }
    ++Samples;
}

int main()
{
    CheckBindings();
    std::cout << "chapter\taction\tlocale\tpoint\trole\tnarrative\tprompt_at_start\tdialogue_at_point\tshared_objective\n";
    Probe Initial;
    Store::Slot = Initial.Live();
    Seed(&*Store::Slot);
    Probe Prep;
    std::set<int> Chapters;
    std::set<std::string> Lines;
    // Prepare a single set of checkpoints. Ignore repeated fights and Stair rooms.
    // Never choose an ending. Only compare public outputs, not playthrough results.
    for (int N = 0; N < 500; ++N)
    {
        const auto Options = Available(Prep.Port);
        assert(!Options.empty());
        const auto& Step = Options.front();
        const int Chapter = Prep.Live().Chapter;
        Prep.World.Level = Destination(Prep.Port);
        if (Prep.World.Level.StartsWith("CampaignChapter"))
        {
            const bool First = Chapters.insert(Chapter).second;
            if (Step.Kind == Input::Dialogue) Lines.insert(Step.Id);
            if (First || Step.Kind == Input::Dialogue || Chapter == 22 || Chapter == 26)
                Compare(Step);
        }
        if (Step.Kind == Input::Ending) break;
        assert(Commit(Prep.Port, Prep.World.Level, Step));
    }
    assert(Chapters.size() == 23 && Lines.size() == 44 && Prep.Port.CanChoose("custodian"));
    std::cerr << "Standalone IT/EN, 100 IDs, 23 chapters, 44 lines, " << Samples
              << " checkpoints per locale, generic dialogue labels=" << Generic
              << ", premature or misplaced chapter 22 headings=" << Premature
              << ", premature prompts in chapters 14 and 19=" << Spoilers << std::endl;
    return Generic || Premature || Spoilers;
}
