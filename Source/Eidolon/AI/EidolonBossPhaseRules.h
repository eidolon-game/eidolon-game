#pragma once
// Ported from La Gola (GolaFoe.cpp: two health bars, evolution at the end of bar 1, phase 3 at half of bar 2).
// Proposal under D011, not wired. Owners 04 AI / 11 Creatures adopt for floor bosses every 10 floors.
#include <cstdint>

namespace EidolonBossPhase
{
    enum class EEvent : std::uint8_t { None, Evolve, Fury, PhaseThree, Defeated };
    struct FBoss { int Bar = 1; float Hp = 1, MaxHp = 1; bool bHalfDone = false; bool bEvolutionReady = false; bool bPhaseThreeReady = false; };

    // Call after damage. Bar 1 never kills: it ends in an evolution cutscene (if authored) or a fury refill.
    // Bar 2 triggers phase three once at half health, if authored. Any attacker counts, minions included.
    inline EEvent AfterDamage(FBoss& B)
    {
        if (B.Bar == 1 && B.Hp <= 0) { B.Bar = 2; B.Hp = B.MaxHp; return B.bEvolutionReady ? EEvent::Evolve : EEvent::Fury; }
        if (B.Bar == 2 && B.Hp <= 0) return EEvent::Defeated;
        if (B.Bar == 2 && !B.bHalfDone && B.Hp <= B.MaxHp * .5f) { B.bHalfDone = true; if (B.bPhaseThreeReady) return EEvent::PhaseThree; }
        return EEvent::None;
    }
    // The boss that beats the player evolves and roams the floor ("vagante evoluto"), at least 30 m from arrival and player.
    constexpr bool ValidRoamingSpawn(double FromArrivalCm, double FromPlayerCm) { return FromArrivalCm >= 3000 && FromPlayerCm >= 3000; }
}
