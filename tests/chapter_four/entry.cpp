#include "services.h"
#include "producer.inc"
#include <iostream>

#define CHECK(test) do { if (!(test)) { std::cerr << __LINE__ << ": " #test "\n"; std::exit(1); } } while (false)
namespace V1 = EidolonChapterFourHandoff;
using Store = UGameplayStatics;

struct Harness
{
    CampaignType Source;
    AEidolonValdrisPrologueGameMode Guild{Source};

    Harness()
    {
        const auto Chapter = [this](int id, const char* type, int target)
        {
            FEidolonChapter spec;
            spec.Id = id;
            spec.Type = type;
            spec.Target = target;
            Source.Chapters.push_back(spec);
        };
#include "chapters.inc"
    }
    const Save& Active() const { return *Source.State.Get(); }
    void Touch(int index)
    {
        Guild.QuestInteraction.Nearby = index;
        Guild.Interact(&Store::Player);
    }
    void WrongObjective() { Source.Chapters.at(3).Target = 2; }
};

static auto Fields(const Save& s)
{
    return std::tie(
#include "fields.inc"
    );
}

// Independent, read-only surrogate for the entry requirements reported by 08.
// It has neither a campaign reference nor a writer. No Route API is emulated.
static bool Consumer(const V1::FEntryV1& row)
{
    const auto& s = row.Committed;
    return row.ContractVersion == 1 && s.Chapter == 4 && s.Cursor == 7 &&
        s.RivenSpoken && s.SecondDayResolved && !s.HasEnding &&
        s.ObjectiveCount == 0 && row.ObjectiveTarget == 1 &&
        (s.Abyss.CompletedFloor == 0 || s.Abyss.CompletedFloor == 1) && !s.Abyss.RicordaHeard &&
        row.EffectiveFloor == 1 && row.TargetFloor == 2 && row.ExpectedRevision == 1;
}

// Inputs and expected results from 08's text handoff, Game 5791c74.
// Compare our read model to those results. No Route code is linked.
static void CompareReportedCases(Save& slot)
{
    slot = Save{};
    slot.Flags.Add("family_original");
    WorldFixture.Level = "ValdrisPrologue";
    const int initialWrites = Store::Writes;
    {
        Harness run;
        auto& source = run.Source;
        CHECK(source.LoadCampaign() && source.BeginValdrisFirstDescent());
        const auto step = [&](std::size_t i)
        {
            return source.CommitFirstDescentEvent({2, "mq_02", i, EidolonFirstDescent::Steps.at(i)});
        };
        CHECK(step(0) && !step(1)); // still in Valdris
        WorldFixture.Level = "AbyssFloor001";
        CHECK(step(1) && step(2) && step(3));
        CHECK(source.RequestFirstDescentSurfaceReturn() && !source.CompleteFirstDescentSurfaceReturn());
        WorldFixture.Level = "ValdrisPrologue";
        CHECK(source.CompleteFirstDescentSurfaceReturn() && step(5));
        CHECK(slot.Chapter == 2 && slot.FirstDescentCursor == 6 && !IsNoahCheckpoint(source));
        const Save night = slot;
        Store::RejectWrite = true;
        CHECK(!step(6) && Fields(run.Active()) == Fields(night) && Fields(slot) == Fields(night));
        Store::RejectWrite = false;
        CHECK(step(6) && !step(6) && IsNoahCheckpoint(source));
        CHECK(Store::Writes == initialWrites + 8 && Fields(run.Active()) == Fields(slot));
    }
    const Save saved = slot;
    CHECK(saved.RealityRevision == 1);
    Harness producer;
    CHECK(producer.Source.LoadCampaign() && IsNoahCheckpoint(producer.Source));
    CHECK(Fields(producer.Active()) == Fields(saved) && Store::Writes == initialWrites + 8);
    std::cout << "PASS: Valdris -> floor 1 -> return -> dormitory -> Noah retry -> fresh load, 29 fields equal, pre-Riven\n";
    WorldFixture.Level = "AbyssFloor001";
    CHECK(producer.Source.CommitRivenConversation() && !IsNoahCheckpoint(producer.Source));
    WorldFixture.Level = "ValdrisPrologue";

    Save riven;
    riven.Chapter = 3;
    riven.FirstDescentCursor = 7;
    riven.RealityRevision = 1;
    for (auto id : {"family_original", "chapter_1_resolved", "chapter_2_resolved",
                    "chapter_3_riven_spoken", "noah_present"}) riven.Flags.Add(id);
    riven.Memories.Add("family_before_noah");
    CHECK(Fields(slot) == Fields(riven));
    producer.Touch(Registration);
    CHECK(producer.Guild.bWarningHeard && Fields(slot) == Fields(riven));
    producer.Touch(Registration);
    Save entry = riven;
    entry.Chapter = 4;
    entry.Flags.Add("chapter_3_resolved");
    CHECK(Fields(slot) == Fields(entry) && Fields(producer.Active()) == Fields(entry));

    const auto probe = [&](const char* name, const Save& input, bool load, bool accept)
    {
        slot = input;
        const int attempts = Store::Attempts, writes = Store::Writes;
        Harness fresh;
        auto& source = fresh.Source;
        CHECK(source.LoadCampaign() == load);
        const auto* original = load ? &fresh.Active() : nullptr;
        for (int read = 0; read < 2; ++read)
        {
            const auto view = V1::Read(source, 1);
            CHECK(view.has_value() == accept);
            if (view) CHECK(Consumer(*view));
            if (load) CHECK(&fresh.Active() == original && Fields(fresh.Active()) == Fields(input));
        }
        if (accept)
        {
            Store::RejectRead = true;
            CHECK(!source.LoadCampaign() && &fresh.Active() == original && Fields(fresh.Active()) == Fields(input));
            Store::RejectRead = false;
            CHECK(source.LoadCampaign() && &fresh.Active() != original && Fields(fresh.Active()) == Fields(input));
            CHECK(V1::Read(source, 1));
        }
        CHECK(Fields(slot) == Fields(input) && Store::Attempts == attempts && Store::Writes == writes);
        std::cout << "MATCH text 08 | " << name << " | load=" << load << " V1=" << accept << '\n';
    };
    probe("after_riven", riven, true, false);
    probe("entry", entry, true, true);
    auto v = entry;
    v.AuthoredAbyssCompletedFloor = 1;
    probe("explicit_floor", v, true, true);
    v = entry;
    v.RealityRevision = 0;
    v.Flags.erase("family_original");
    probe("descriptive_only", v, true, true);
    v = entry;
    v.Flags.erase("chapter_3_riven_spoken");
    probe("missing_riven", v, true, false);
    v = entry;
    v.Memories.erase("family_before_noah");
    probe("missing_memory", v, true, false);
    v = entry;
    v.ObjectiveCount = 1;
    probe("early_credit", v, true, false);
    v = entry;
    v.AbyssFloor = 1;
    probe("wrong_counter", v, true, false);
    v = entry;
    v.FirstDescentCursor = 0;
    probe("missing_cursor", v, true, false);
    v = entry;
    v.Flags.Add("route_guild_door");
    probe("premature_return", v, true, false);
    v = entry;
    v.Schema = 2;
    probe("bad_schema", v, false, false);
}

int main()
{
    const FString slot = "EidolonAuthoredCampaign01";
    Save& persisted = Store::Slots[slot];
    persisted.Chapter = 2;
    persisted.FirstDescentCursor = 6; // after dormitory, before Noah
    persisted.Flags.Add("chapter_1_resolved");
    persisted.Flags.Add("family_original");
    persisted.Memories.Add("fixture_memory");
    persisted.Relationships["Riven"] = 8;
    persisted.Inventory["fixture_item"] = 2;
    persisted.Experience = 57;
    persisted.Gold = 33;
    persisted.RealityRevision = 7; // separate from the authored revision

    Harness scene;
    auto& campaign = scene.Source;
    CHECK(campaign.LoadCampaign());
    CHECK(campaign.CommitFirstDescentEvent({2, "mq_02", 6, EidolonFirstDescent::Steps.at(6)}));
    CHECK(campaign.HasVeyrEvidence() && campaign.CurrentChapter().Id == 3);
    scene.Touch(Registration);
    CHECK(!scene.Guild.bWarningHeard && !campaign.FinishSecondDay());
    WorldFixture.Level = "AbyssFloor001";
    CHECK(campaign.CommitRivenConversation());
    CHECK(!campaign.FinishSecondDay()); // wrong map
    WorldFixture.Level = "ValdrisPrologue";
    const Save before = persisted;
    const int attempts = Store::Attempts, writes = Store::Writes;
    CHECK(before.Chapter == 3 && before.Flags.Contains("chapter_3_riven_spoken"));
    scene.Touch(Registration);
    CHECK(scene.Guild.bWarningHeard && !scene.Guild.Dialogue.IsEmpty());
    CHECK(Store::Attempts == attempts && !V1::Read(campaign, 1));

    Store::RejectWrite = true;
    scene.Touch(Registration);
    CHECK(Store::Attempts == attempts + 1 && Store::Writes == writes);
    CHECK(!scene.Guild.PromptOverride.IsEmpty() && !V1::Read(campaign, 1));
    CHECK(Fields(scene.Active()) == Fields(before) && Fields(persisted) == Fields(before));
    Harness afterFailure;
    CHECK(afterFailure.Source.LoadCampaign() && Fields(afterFailure.Active()) == Fields(before));
    CHECK(!V1::Read(afterFailure.Source, 1));
    std::cout << "PASS: Riven -> Guild warning -> write failure, 29 fields unchanged, no delivery\n";

    Store::RejectWrite = false;
    scene.Touch(Registration);
    CHECK(scene.Guild.Dialogue.IsEmpty() && scene.Guild.PromptOverride.IsEmpty());
    CHECK(Store::Attempts == attempts + 2 && Store::Writes == writes + 1);
    Save expected = before;
    expected.Chapter = 4;
    expected.Flags.Add("chapter_3_resolved");
    CHECK(Fields(scene.Active()) == Fields(expected) && Fields(persisted) == Fields(expected));
    const auto entry = V1::Read(campaign, 1);
    CHECK(entry && Consumer(*entry) && entry->Committed.Abyss.CompletedFloor == 0);
    CHECK(!V1::Read(campaign, 2));
    scene.Touch(Registration);
    CHECK(!campaign.FinishSecondDay() && Store::Travel.empty());
    CHECK(Store::Attempts == attempts + 2 && Store::Writes == writes + 1);
    CHECK(Fields(persisted) == Fields(expected));
    std::cout << "PASS: retry -> one commit, raw 0 / effective 1, dungeon 0/1, target 2, revision 1\n";

    Harness resumed;
    CHECK(resumed.Source.LoadCampaign());
    CHECK(&resumed.Active() != &scene.Active() && Fields(resumed.Active()) == Fields(expected));
    CHECK(!resumed.Source.FinishSecondDay());
    const auto restored = V1::Read(resumed.Source, 1);
    CHECK(restored && Consumer(*restored) && restored->Committed.Abyss.CompletedFloor == 0);
    Store::Travel.clear();
    FPackageName::Available = false;
    resumed.Touch(Descent);
    CHECK(Store::Travel.empty() && !resumed.Guild.PromptOverride.IsEmpty());
    FPackageName::Available = true;
    resumed.Touch(Descent);
    CHECK(Store::Travel.size() == 1 && Store::Travel[0] == "/Game/Eidolon/Maps/AbyssFloor002");
    CHECK(Fields(resumed.Active()) == Fields(expected) && Fields(persisted) == Fields(expected));
    CHECK(Store::Attempts == attempts + 2);
    std::cout << "PASS: fresh subsystem, 29 fields restored, missing package -> retry, one travel request\n";

    // Real LoadCampaign accepts some schema-valid but non-entry states. Fail closed
    // at the read boundary instead of repairing them or replacing the stored slot.
    auto reject = [&](auto corrupt, bool shouldLoad)
    {
        persisted = expected;
        corrupt(persisted);
        const Save original = persisted;
        Harness other;
        CHECK(other.Source.LoadCampaign() == shouldLoad);
        CHECK(!V1::Read(other.Source, 1));
        CHECK(Fields(persisted) == Fields(original));
    };
    reject([](Save& s) { s.AbyssFloor = 14; }, true); // previous noncanonical test seed
    reject([](Save& s) { s.StairFloor = 1; }, true);
    reject([](Save& s) { s.Flags.erase("noah_present"); }, true);
    for (const auto* forbidden : {"chapter_4_resolved", "noah_disappeared", "abyss_guardian_defeated"})
        reject([&](Save& s) { s.Flags.Add(forbidden); }, true);
    reject([](Save& s) { s.Flags.erase("chapter_1_resolved"); }, true);
    reject([](Save& s) { s.Flags.erase("chapter_2_resolved"); }, true);
    reject([](Save& s) { s.Flags.erase("chapter_3_resolved"); }, true);
    reject([](Save& s) { s.AuthoredAbyssCompletedFloor = 2; }, true);
    persisted = expected;
    persisted.AuthoredAbyssCompletedFloor = 1;
    Harness explicitFloor;
    CHECK(explicitFloor.Source.LoadCampaign());
    const auto explicitView = V1::Read(explicitFloor.Source, 1);
    CHECK(explicitView && Consumer(*explicitView) && explicitView->Committed.Abyss.CompletedFloor == 1);
    explicitFloor.WrongObjective();
    CHECK(!V1::Read(explicitFloor.Source, 1));
    CHECK(Store::Attempts == attempts + 2 && Store::Writes == writes + 1);
    CompareReportedCases(persisted);
    FParse::Authored = false;
    CHECK(!V1::Read(resumed.Source, 1));
    std::cout << "PASS: incompatible version, schema, receipts, objective, later floor and Arena rejected\n";
}
