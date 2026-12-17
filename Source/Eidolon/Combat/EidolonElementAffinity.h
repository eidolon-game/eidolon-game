#pragma once
// Ported from La Gola (gola/Source/LaGola/GolaGear.cpp, FGolaGear::DeboleA and damage rule).
// Proposal under D011: not wired into runtime. Owner 02 Combat adopts or maps it onto EidolonCombat::EDamage.
#include <array>
#include <cstdint>

namespace EidolonElements
{
    enum class EElement : std::uint8_t { Fire, Frost, Thunder, Wind, Holy, Void, Water, Grass, Count };
    constexpr int Count = static_cast<int>(EElement::Count);
    constexpr std::uint32_t Bit(EElement E) { return 1u << static_cast<int>(E); }

    // Elements that beat the given one (La Gola table: water and wind put out fire, and so on).
    constexpr std::uint32_t BeatenBy(EElement E)
    {
        switch (E)
        {
        case EElement::Fire:    return Bit(EElement::Water) | Bit(EElement::Wind);
        case EElement::Frost:   return Bit(EElement::Fire) | Bit(EElement::Thunder);
        case EElement::Thunder: return Bit(EElement::Grass) | Bit(EElement::Wind);
        case EElement::Wind:    return Bit(EElement::Frost) | Bit(EElement::Water);
        case EElement::Holy:    return Bit(EElement::Void);
        case EElement::Void:    return Bit(EElement::Holy);
        case EElement::Water:   return Bit(EElement::Grass) | Bit(EElement::Thunder);
        case EElement::Grass:   return Bit(EElement::Fire) | Bit(EElement::Frost);
        default:                return 0u;
        }
    }

    // Three-step rule: weak x2, neutral x1, resistant x0.25. Weakness wins over resistance.
    constexpr float Multiplier(EElement Attack, std::uint32_t DefenderWeak, std::uint32_t DefenderResist)
    {
        if (Attack == EElement::Count) return 1.f;
        if (DefenderWeak & Bit(Attack)) return 2.f;
        if (DefenderResist & Bit(Attack)) return .25f;
        return 1.f;
    }

    // A creature aligned to an element resists it and is weak to what beats it.
    struct FAffinity { std::uint32_t Weak = 0; std::uint32_t Resist = 0; };
    constexpr FAffinity Aligned(EElement E) { return E == EElement::Count ? FAffinity{} : FAffinity{BeatenBy(E), Bit(E)}; }

    // Pact: hits carry your element, you become weak to what beats it.
    // Betrayal: hits carry the element contrary to your karma, you become weak to the betrayed element.
    // Karma itself never changes (La Gola rule).
    enum class EBond : std::uint8_t { None, Pact, Betrayal };
    struct FBondEffect { EElement HitElement = EElement::Count; std::uint32_t ExtraWeakness = 0; };
    constexpr FBondEffect Bond(EBond Kind, EElement Karma, EElement Contrary)
    {
        if (Kind == EBond::Pact) return {Karma, BeatenBy(Karma)};
        if (Kind == EBond::Betrayal) return {Contrary, Bit(Karma)};
        return {};
    }
}
