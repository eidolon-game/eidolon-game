#pragma once

#include "EidolonFirstDescentRules.h"

namespace EidolonFirstDescent
{
    enum class Scene { Other, Valdris, FloorOne };

    // The map adapter still verifies the actual pawn, actor, line of sight and defeat.
    inline std::optional<std::size_t> Propose(std::size_t Cursor, const Event& Input,
                                               Scene Here, bool ReturnRequested)
    {
        const auto Next = Advance(Cursor, Input);
        if (!Next) return std::nullopt;
        const Scene Expected = Cursor >= 1 && Cursor <= 3 ? Scene::FloorOne : Scene::Valdris;
        if (Here != Expected || (Cursor == 4 && !ReturnRequested)) return std::nullopt;
        return Next;
    }

    inline bool ShowFamilyEvidence(int Chapter, int Cursor, bool NoahPresent, bool OriginalMemory)
    {
        return Chapter >= 3 && Chapter < 22 && Cursor == static_cast<int>(Steps.size())
            && NoahPresent && OriginalMemory;
    }

    inline bool OpenTutorialGate(int Chapter, int Cursor)
    {
        return (Chapter == 2 && (Cursor == 3 || Cursor == 4))
            || (Chapter == 3 && Cursor == static_cast<int>(Steps.size()));
    }
}
