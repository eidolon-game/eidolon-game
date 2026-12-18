#pragma once

#include "EidolonRouteAnchors.h"
#include <array>
#include <string>
#include <vector>
#include "../EidolonFirstDescentRules.h"
#include "../../World/EidolonWorldAccess.h"

// No persistent state here. The production adapter reads the campaign subsystem,
// and writes through its checkpoint transaction. All text is presentation only.
namespace EidolonRoute
{
    enum class Input { Inspect, Defeat, Dialogue, Memory, Depart, Ending };
    struct Step
    {
        Input Kind;
        int Station;
        std::string Id;
        std::string Profile;
        int Ordinal = 0;

        bool operator==(const Step& Other) const
        {
            return Kind == Other.Kind && Station == Other.Station && Id == Other.Id &&
                   Profile == Other.Profile && Ordinal == Other.Ordinal;
        }
    };

    // Projection of existing counters and durable receipts. No new save schema.
    struct View
    {
        int Chapter;
        int Objective;
        int Target;
        int Abyss;
        int Stair;
        int Giants;
        int DescentCursor;
        int Lines;
        bool Ended;
        bool Continuous;
    };

    inline constexpr std::array<const char*, 6> Cities{{
        "ignareth", "thalassar", "nordheim", "solkar", "elyndor", "aureth"
    }};
    inline constexpr std::array<const char*, 4> Endings{{"custodian", "origin", "guild", "freedom"}};

    inline std::string LineId(int Chapter, int Line)
    {
        return "route_dialogue_" + std::to_string(Chapter) + "_" + std::to_string(Line);
    }

    inline std::string MapName(int Chapter, int Stair, bool Ascending)
    {
        if (Chapter < 4 || Chapter > 26 || Stair < 0 || Stair > 100) return {};
        if (Chapter == 23 && Ascending && Stair < 100)
            return "StairFloor" + std::to_string(1001 + Stair).substr(1);
        return "CampaignChapter" + std::to_string(100 + Chapter).substr(1);
    }

    template<class T>
    std::string Destination(const T& Port)
    {
        const auto V = Port.Read();
        return MapName(V.Chapter, V.Stair, Port.Has("route_stair_open"));
    }

    template<class T>
    bool Eligible(const T& Port, const View& V, bool Resume = false)
    {
        using EidolonWorld::Region;
        if (V.Chapter < 4 || V.Chapter > 26 || !V.Continuous || (V.Ended && !Resume) || V.Abyss != 100 ||
            V.DescentCursor != static_cast<int>(EidolonFirstDescent::Steps.size()) ||
            !Port.Has("abyss_guardian_defeated") || V.Lines < 2 ||
            V.Objective < 0 || V.Objective > V.Target || V.Stair < 0 || V.Stair > 100 ||
            (V.Chapter == 4 && (V.Target != 1 || V.Objective != V.Target)) ||
            (V.Chapter == 6 && V.Giants != 1) ||
            (V.Chapter == 23 && ((V.Objective == 1) != (V.Stair == 100))) ||
            (V.Chapter >= 23 && !Port.Has("noah_found_in_oblivion")) ||
            (V.Chapter == 7 && (V.Giants != V.Objective || V.Target != 100)) ||
            (V.Chapter < 23 && V.Stair != 0)) return false;
        // Preserve veteran rewards without backfilling fresh ones from a chapter number.
        // Partial key transactions and out-of-order local receipts must fail closed.
        if (V.Chapter >= 23)
        {
            const bool First = Port.Has("route_key_one");
            const bool Second = Port.Has("route_key_two");
            const bool Open = Port.Has("route_stair_open");
            if (First != Port.Owns("founder_key_one") || Second != Port.Owns("founder_key_two") ||
                (Second && !First) || (Open && !Second) || (V.Stair > 0 && !Open)) return false;
        }
        if (V.Chapter == 22 && ((Port.Has("route_noah_passage") && !Port.Has("noah_disappeared")) ||
            (Port.Has("noah_found_in_oblivion") && !Port.Has("route_noah_passage")))) return false;
        if (V.Chapter == 9 && Port.Has("route_fragment_two") && !Port.Has("route_fragment_one")) return false;
        if (V.Chapter == 17 && static_cast<int>(Port.Has("route_call_riven")) +
            static_cast<int>(Port.Has("route_call_iris")) + static_cast<int>(Port.Has("route_call_selene")) > 1)
            return false;
        if (V.Chapter >= 24) return Port.CanEnter(Region::Empyrea);
        if (V.Chapter == 23) return Port.CanEnter(Region::Stair);
        if (V.Chapter == 22 && !Port.Has("noah_disappeared")) return Port.CanEnter(Region::Valdris);
        if (V.Chapter >= 20) return Port.CanEnter(Region::Oblivion);
        if (V.Chapter == 10) return Port.CanEnter(Region::Vareth);
        if (V.Chapter >= 8) return Port.CanEnter(Region::Continent);
        return Port.CanEnter(V.Chapter == 4 ? Region::Valdris : Region::GiantTerritory);
    }

    enum class Law { Fate, Time, Memory, Life, Death, Matter, Will };
    inline Law TrialLaw(int Floor) { return static_cast<Law>(Floor % 7); }

    template<class T>
    void StairTrial(const T& Port, int Floor, std::vector<Step>& Options)
    {
        if (Floor % 10 == 0)
        {
            Options.push_back({Input::Defeat, 0, "route_trial", "boss", Floor});
            return;
        }
        const int Mark = 1 + (Floor / 7) % 4;
        const auto Prefix = "route_mark_" + std::to_string(Floor);
        const auto Touch = [&](int Station, const std::string& Id)
        {
            if (!Port.Has(Id)) Options.push_back({Input::Inspect, Station, Id, {}, Floor});
        };
        switch (TrialLaw(Floor))
        {
            case Law::Time:
                Touch(Mark, Prefix + "_first");
                if (Options.empty()) Touch(5 - Mark, "route_trial");
                break;
            case Law::Memory:
                Touch(5 - Mark, Prefix + "_first");
                if (Options.empty()) Touch(Mark, Prefix + "_second");
                if (Options.empty()) Touch(5 - Mark, "route_trial");
                break;
            case Law::Life:
            case Law::Death:
                Options.push_back({Input::Defeat, 0, "route_trial",
                    TrialLaw(Floor) == Law::Life ? "celestial" : "titan", Floor});
                break;
            case Law::Matter:
                Touch(1, Prefix + "_first");
                Touch(4, Prefix + "_second");
                if (Options.empty()) Touch(3, "route_trial");
                break;
            case Law::Will:
                Touch(1, "route_trial");
                Touch(4, "route_trial");
                break;
            case Law::Fate:
                Touch(Mark, "route_trial");
                break;
        }
    }

    template<class T>
    std::vector<Step> Available(const T& Port)
    {
        const auto V = Port.Read();
        std::vector<Step> Result;
        if (!Eligible(Port, V)) return Result;
        // A missing binding must leave the objective pending. Never omit a
        // required line just because its station is unknown.
        const auto Offer = [&](Input Kind, const std::string& Id, const char* Profile = "", int Ordinal = 0)
        {
            const auto* Target = FindAnchor(V.Chapter, Id);
            Result.push_back({Kind, Target ? Target->Station : -1, Id, Profile, Ordinal});
        };
        const auto Inspect = [&](const std::string& Id)
        {
            if (!Port.Has(Id)) Offer(Input::Inspect, Id);
        };
        const auto Fight = [&](const char* Id, const char* Profile, int Ordinal = 1)
        {
            Offer(Input::Defeat, Id, Profile, Ordinal);
        };
        const auto Line = [&](int Index)
        {
            const auto Id = LineId(V.Chapter, Index);
            if (!Port.Has(Id)) Offer(Input::Dialogue, Id, "", Index);
        };

        // Mandatory actions. Each receipt lives in the existing save or counter.
        switch (V.Chapter)
        {
            case 4: Inspect("route_guild_door"); break;
            case 5:
                if (!V.Objective) Fight("route_first_giant", "giant");
                else Inspect("route_capture");
                break;
            case 6: Inspect("route_outer_camp"); break;
            case 7:
                if (V.Objective < V.Target) Fight("route_hunt", "giant", V.Objective + 1);
                else Inspect("route_second_wall");
                break;
            case 8:
                for (int I = 0; I < 6; ++I) Inspect(std::string("route_city_") + Cities[I]);
                break;
            case 9:
                if (!V.Objective) Fight("route_titan", "titan");
                else if (!Port.Has("route_fragment_one")) Fight("route_fragment_one", "giant");
                else if (!Port.Has("route_fragment_two")) Fight("route_fragment_two", "giant");
                break;
            case 10:
                Line(0);
                if (Result.empty()) Inspect("route_vareth_camp");
                break;
            case 11: Inspect("route_observatory"); break;
            case 12: Inspect("route_seven_gods"); break;
            case 13:
                Inspect("route_archive_entrance");
                if (Result.empty()) Inspect("route_portraits");
                break;
            case 14: Inspect("route_heart"); break;
            case 15: Inspect("route_erased_names"); break;
            case 16: Inspect("route_market"); break;
            case 17:
                Inspect("route_eternal_aegis");
                Inspect("route_children_of_dawn");
                Inspect("route_unbound");
                if (Result.empty() && !Port.Has("route_call_riven") && !Port.Has("route_call_iris")
                    && !Port.Has("route_call_selene"))
                {
                    Inspect("route_call_riven");
                    Inspect("route_call_iris");
                    Inspect("route_call_selene");
                }
                break;
            case 18: Inspect("route_nhalor"); break;
            case 19: Inspect("route_survivor"); break;
            case 20: Inspect("route_fracture"); break;
            case 21: Inspect("route_alternate_family"); break;
            case 22:
                if (!Port.Has("noah_disappeared")) Inspect("noah_disappeared");
                else if (!Port.Has("route_noah_passage")) Inspect("route_noah_passage");
                else Inspect("noah_found_in_oblivion");
                break;
            case 23:
                if (!Port.Has("route_key_one")) Fight("route_key_one", "boss");
                else if (!Port.Has("route_key_two")) Fight("route_key_two", "boss");
                else if (Port.Has("route_stair_open") && V.Stair < 100)
                    StairTrial(Port, V.Stair + 1, Result);
                break;
            case 24: Inspect("route_elyria"); break;
            case 25:
                if (Port.Has("route_call_riven")) Inspect("route_guard_riven");
                else if (Port.Has("route_call_iris")) Inspect("route_guard_iris");
                else if (Port.Has("route_call_selene")) Inspect("route_guard_selene");
                if (Result.empty() && !V.Objective) Fight("route_divine_war", "boss");
                break;
            case 26: break; // Aurelion makes the offer before combat.
            default: return {};
        }
        // The ascent introduction occurs once, after earning both keys.
        if (V.Chapter != 6 && (V.Chapter != 23 || (!Port.Has("route_stair_open") &&
            Port.Has("route_key_one") && Port.Has("route_key_two"))))
        {
            for (int I = 0; I < V.Lines && Result.empty(); ++I)
            {
                if (V.Chapter == 23 && I == 1) Inspect("route_unlock_stair");
                if (Result.empty()) Line(I);
            }
            if (V.Chapter == 23 && Result.empty()) Inspect("route_stair_open");
        }
        if (Result.empty())
        {
            if (V.Chapter == 26)
            {
                if (!V.Objective) Fight("route_aurelion", "boss");
                else for (int I = 0; I < 4; ++I)
                    if (Port.CanChoose(Endings[I])) Offer(Input::Ending, Endings[I], "", I + 1);
            }
            else if (V.Objective == V.Target && (V.Chapter != 23 || V.Stair == 100))
                Offer(Input::Depart, "route_depart");
        }

        // Separate, replay-safe side objectives. Allow recovery up to the final choice.
        // On the Stair, return to a chapter map before attempting an optional errand.
        if (V.Chapter == 23 && Port.Has("route_stair_open") && V.Stair < 100) return Result;
        if (V.Chapter >= 6 && !Port.Has("lost_memories"))
        {
            const bool Started = Port.Has("route_edran_met");
            Offer(Input::Memory, Started ? "lost_memories" : "route_edran_met");
        }
        if (V.Chapter >= 20 && Port.Has("route_fracture") && !Port.Has("eidolon_aid"))
        {
            if (!Port.Has("route_aid_requested")) Offer(Input::Memory, "route_aid_requested");
            else if (!Port.Has("route_aid_beacon")) Offer(Input::Memory, "route_aid_beacon");
            else Offer(Input::Memory, "eidolon_aid");
        }
        return Result;
    }

    // Reject delayed callbacks from a different scene, stale encounters, and
    // attempts to turn a proximity event into a kill or an unearned choice.
    template<class T>
    bool Commit(T& Port, const std::string& Map, const Step& Action)
    {
        if (Action.Station < 0 || Map != Destination(Port)) return false;
        bool Match = false;
        for (const auto& Expected : Available(Port))
            if (Action == Expected) Match = true;
        if (!Match) return false;
        const auto V = Port.Read();
        return Port.Atomic([&]()
        {
            const auto& Id = Action.Id;
            if (Action.Kind == Input::Ending) return Port.Choose(Id);
            if (Action.Kind == Input::Depart)
            {
                if (V.Chapter == 24) Port.Flag("origin_truth");
                return Port.Advance();
            }
            if (Id == "route_trial")
                return Port.Reach(Action.Ordinal) && (Action.Ordinal < 100 || Port.Credit());
            if (Action.Kind == Input::Defeat)
            {
                if (Id == "route_hunt" || Id == "route_first_giant" || Id == "route_titan" ||
                    Id == "route_divine_war" || Id == "route_aurelion") return Port.Credit();
                if (Id == "route_key_one" && !Port.Grant("founder_key_one")) return false;
                if (Id == "route_key_two" && !Port.Grant("founder_key_two")) return false;
            }
            if (Id == "lost_memories")
            {
                if (!Port.Owns("edran_diary") && !Port.Grant("edran_diary")) return false;
                Port.Remember("edran_diary");
            }
            if (Id == "eidolon_aid") Port.Remember("eidolon_aid");
            if (Id == "noah_disappeared") Port.LoseNoah();
            if (Id == "route_call_riven" && !Port.Support("riven")) return false;
            if (Id == "route_call_iris" && !Port.Support("iris")) return false;
            if (Id == "route_call_selene" && !Port.Support("selene")) return false;
            Port.Flag(Id);
            return true;
        });
    }
}
