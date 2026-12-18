#include "../Source/Eidolon/Quest/EidolonDescentScene.h"

#include <cassert>
#include <iostream>

using namespace EidolonFirstDescent;

int main()
{
    constexpr std::array<Scene, 7> Route{
        Scene::Valdris, Scene::FloorOne, Scene::FloorOne, Scene::FloorOne,
        Scene::Valdris, Scene::Valdris, Scene::Valdris
    };
    // Treat only the last successful proposal as durable. Exercise the same
    // policy as the UE adapter, without claiming physical save-file coverage.
    std::size_t saved = 0;
    for (std::size_t i = 0; i < Steps.size(); ++i)
    {
        const Event e{2, "mq_02", i, Steps[i]};
        for (auto scene : {Scene::Other, Scene::Valdris, Scene::FloorOne})
            for (bool requested : {false,true})
                assert(Propose(saved, e, scene, requested).has_value() ==
                       (scene == Route[i] && (i != 4 || requested)));
        const auto candidate = Propose(saved, e, Route[i], i == 4);
        assert(candidate && *candidate == i + 1);
        // Discard the first result as on write failure, then retry after reload.
        assert(!ShowFamilyEvidence(2, saved, true, true));
        assert(OpenTutorialGate(2, saved) == (i == 3 || i == 4));
        auto retry = Propose(saved, e, Route[i], i == 4);
        assert(retry == candidate);
        saved = *retry;
        assert(!Propose(saved, e, Route[i], i == 4));
    }
    for (int chapter = 0; chapter <= 26; ++chapter)
        for (int cursor = -1; cursor <= 8; ++cursor)
            for (bool noah : {false, true})
                for (bool memory : {false, true})
                {
                    bool expected = chapter >= 3 && chapter < 22 && cursor == 7 && noah && memory;
                    assert(ShowFamilyEvidence(chapter, cursor, noah, memory) == expected);
                    assert(OpenTutorialGate(chapter, cursor) ==
                        ((chapter == 2 && (cursor == 3 || cursor == 4)) || (chapter == 3 && cursor == 7)));
                }
    std::cout << "First Descent: 42 scene/return cases, retry and replay, 1080 household states passed\n";
}
