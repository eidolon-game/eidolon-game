#pragma once

// Centimetres, seconds. Shared by the runtime and standalone tests.
namespace EidolonCrawlerReview
{
    constexpr float StockReach = 140.f;
    constexpr float Impact = .55f;
    constexpr float Duration = 1.8f;

    constexpr float ReachForTrial(int Requested)
    {
        return Requested == 190 ? 190.f : StockReach;
    }

    constexpr float ShoulderForTrial(int Requested)
    {
        return Requested == 0 || Requested == 60 || Requested == 100
            ? static_cast<float>(Requested) : 45.f;
    }

    constexpr float ClipTime(bool WindingUp, float Preparation, float RecoveryLeft)
    {
        if (WindingUp) return Preparation <= 0 ? 0.f : Preparation >= 1.f ? Impact : Preparation * Impact;
        if (RecoveryLeft <= 0.f) return 0.f;
        return RecoveryLeft >= Duration - Impact ? Impact : Duration - RecoveryLeft;
    }
}
