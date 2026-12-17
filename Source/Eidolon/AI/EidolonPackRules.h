#pragma once
// Ported from La Gola (GolaFoe.cpp: pack hesitation, hobgoblin turns, king waves, reinforcements,
// boss immunity to minions). Proposal under D011, not wired. Owner 04 AI adopts.
#include <cstdint>

namespace EidolonPack
{
    enum class ELeader : std::uint8_t { None, Captain, King };

    struct FMember
    {
        ELeader Leader = ELeader::None;
        bool bHasToken = false;        // captain: only the token holder attacks
        double Hesitation = 0.0;       // seconds left before a leaderless member commits
        bool bAllyWindingUpNearby = false;
    };

    // Leaderless packs are uncoordinated: random hesitation (0..1.4 s, injected as Roll01) and they
    // often wait when an ally within 1.4 m is already winding up. Captains attack in turns.
    // Kings release synchronized waves at WaveSignalTime.
    struct FDecision { bool bAttack = false; double Hesitation = 0.0; };
    inline FDecision MayAttack(const FMember& M, double Now, double WaveSignalTime, double Roll01, double Dt)
    {
        switch (M.Leader)
        {
        case ELeader::Captain: return {M.bHasToken, 0.0};
        case ELeader::King:    return {M.bHasToken && Now >= WaveSignalTime, 0.0};
        default: break;
        }
        if (M.Hesitation > 0.0) { const double Left = M.Hesitation - Dt; return {Left <= 0.0, Left > 0.0 ? Left : 0.0}; }
        if (M.bAllyWindingUpNearby && Roll01 < .5) return {false, .2 + .4 * Roll01 * 2.0};
        return {true, 0.0};
    }

    // The last member alive calls reinforcements once per floor.
    struct FFloorReinforcements { bool bUsed = false; };
    inline bool CallReinforcements(FFloorReinforcements& R, int AlivePackMembers)
    {
        if (R.bUsed || AlivePackMembers != 1) return false;
        R.bUsed = true; return true;
    }

    // Minions never attack nor damage a boss, and small creatures flee from it.
    constexpr bool MayDamage(bool bAttackerIsBoss, bool bTargetIsBoss) { return bAttackerIsBoss || !bTargetIsBoss; }
    constexpr bool ShouldFleeFromBoss(bool bIsBoss, double DistanceToBossCm, double FleeRadiusCm = 1200.0)
    {
        return !bIsBoss && DistanceToBossCm < FleeRadiusCm;
    }
    // The boss stays 12% faster than any creature on its floor.
    constexpr double BossSpeed(double FastestCreatureSpeed, double BaseBossSpeed)
    {
        return BaseBossSpeed > FastestCreatureSpeed * 1.12 ? BaseBossSpeed : FastestCreatureSpeed * 1.12;
    }
}
