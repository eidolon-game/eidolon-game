#pragma once

#include <string_view>

namespace EidolonRoute
{
    struct Anchor
    {
        int Chapter;
        std::string_view Action;
        int Station;
        const char* Tag;
    };

    inline constexpr Anchor Anchors[] = {
#define EIDOLON_ROUTE_ANCHOR(Chapter, Action, Station, Role) {Chapter, #Action, Station, "route_target_" #Role},
#include "EidolonRouteAnchors.inl"
#undef EIDOLON_ROUTE_ANCHOR
    };

    inline const Anchor* FindAnchor(int Chapter, std::string_view Id)
    {
        if (Chapter < 4 || Chapter > 26) return nullptr;
        for (const auto& Entry : Anchors)
            if ((Entry.Chapter == Chapter || Entry.Chapter == 0) && Entry.Action == Id) return &Entry;
        return nullptr;
    }
}
