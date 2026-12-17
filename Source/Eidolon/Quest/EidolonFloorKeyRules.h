#pragma once
// Ported from La Gola (GolaGameMode.cpp: key carrier, footprints, mercy drop). Proposal under D011, not wired.
// Owners 08 Quest / 17 Levels adopt; the authored First Descent floors keep their own gates.
#include <cstdint>

namespace EidolonFloorKey
{
    constexpr double FootprintsAfterSeconds = 360.0;  // 6 minutes without the key
    constexpr int MercyKills = 25;                    // pity drop after this many kills on the floor
    constexpr double MinCarrierDistanceCm = 3000.0;   // carrier spawns away from the arrival

    enum class EKeyState : std::uint8_t { Carried, OnGround, Held, Lost };

    struct FFloor
    {
        EKeyState Key = EKeyState::Carried;
        double SecondsWithoutKey = 0.0;
        int Kills = 0;
        bool bCarrierAlive = true;
    };

    constexpr bool IsValidCarrierSpawn(double DistanceFromArrivalCm) { return DistanceFromArrivalCm >= MinCarrierDistanceCm; }

    constexpr bool ShowFootprints(const FFloor& F)
    {
        return F.Key == EKeyState::Carried && F.bCarrierAlive && F.SecondsWithoutKey >= FootprintsAfterSeconds;
    }

    // Returns the state after a kill. The carrier always drops the key; otherwise mercy after MercyKills,
    // and a carrier that died off-screen (Lost) is also resolved by mercy so the floor never soft-locks.
    constexpr FFloor OnKill(FFloor F, bool bWasCarrier)
    {
        ++F.Kills;
        if (F.Key == EKeyState::Held || F.Key == EKeyState::OnGround) return F;
        if (bWasCarrier) { F.bCarrierAlive = false; F.Key = EKeyState::OnGround; return F; }
        if (F.Kills >= MercyKills) { F.bCarrierAlive = false; F.Key = EKeyState::OnGround; }
        return F;
    }

    constexpr FFloor OnPickUp(FFloor F) { if (F.Key == EKeyState::OnGround) F.Key = EKeyState::Held; return F; }
    constexpr bool ExitOpens(const FFloor& F) { return F.Key == EKeyState::Held; }
}
