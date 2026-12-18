#pragma once

#include <cmath>
#include "EidolonCampaignRoute.h"

namespace EidolonRoute
{
    enum class Request { Reject, Spawn, Submit };

    // Reach is the native player/actor authority, distance and visibility check.
    // Pressing a button can start an encounter but cannot credit its defeat.
    template<class Reach>
    Request ResolvePress(const Step& Action, bool MemoryKey, int Choice, Reach CanReach)
    {
        if ((Action.Kind == Input::Memory) != MemoryKey || (Action.Kind == Input::Ending) != (Choice != 0) ||
            (Choice && Action.Ordinal != Choice) || !CanReach(Action.Station)) return Request::Reject;
        return Action.Kind == Input::Defeat ? Request::Spawn : Request::Submit;
    }

    template<class Actor>
    bool ConfirmDefeat(const Actor* Registered, const Actor* Source, bool SameWorld, bool Authority, float Health)
    {
        return Registered && Source == Registered && SameWorld && Authority && std::isfinite(Health) && Health <= 0.f;
    }
}
