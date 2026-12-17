#pragma once
// Ported from La Gola (GolaGear.cpp: DaiABS, Usura, ProgressoRamo; Dark Cloud style weapons).
// Proposal under D011, not wired. Owner 03 RPG adopts; complements PR #10 economy (no overlap: no weapons there).
#include <algorithm>
#include <vector>

namespace EidolonWeaponGrowth
{
    struct FStats { float Attack = 0, Defense = 0, Speed = 0, Magic = 0; };
    struct FWeapon
    {
        int Level = 1; float Abs = 0; float Whp = 40, WhpMax = 40; FStats Base; bool bStarter = false;
        float AbsPerLevel() const { return 30.f + 12.f * Level; }
    };

    // Kill experience (ABS). One level at a time: the excess is lost. A level fully repairs and grows the weapon.
    inline int GiveAbs(FWeapon& W, float Points)
    {
        W.Abs += Points;
        if (W.Abs < W.AbsPerLevel()) return 0;
        W.Abs = 0; ++W.Level;
        W.Base.Attack += 1; W.Base.Defense += 1; W.Base.Speed += .5f; W.Base.Magic += .5f;
        W.WhpMax += 2; W.Whp = W.WhpMax;
        return 1;
    }

    // Wear per hit, slowed by Defense. Returns true when the weapon has just broken: it loses half its ABS.
    // Callers remove a broken weapon unless it is the starter one.
    inline bool Wear(FWeapon& W, float Amount = 1.f)
    {
        const float Loss = Amount * 100.f / (100.f + W.Base.Defense * 2.f);
        const bool bWasWhole = W.Whp > 0; W.Whp = std::max(0.f, W.Whp - Loss);
        if (bWasWhole && W.Whp <= 0) { W.Abs *= .5f; return true; }
        return false;
    }
    inline bool IsLost(const FWeapon& W) { return W.Whp <= 0 && !W.bStarter; }
    inline void Repair(FWeapon& W, float Fraction = 1.f) { W.Whp = std::min(W.WhpMax, W.Whp + W.WhpMax * Fraction); }

    // Evolution branch: average progress over the required stats (0 = no requirement). Ready at 100%.
    inline float BranchProgress(const FStats& Have, const FStats& Need)
    {
        float Sum = 0; int N = 0;
        const auto One = [&](float H, float R) { if (R <= 0) return; Sum += std::clamp(H / R, 0.f, 1.f); ++N; };
        One(Have.Attack, Need.Attack); One(Have.Defense, Need.Defense); One(Have.Speed, Need.Speed); One(Have.Magic, Need.Magic);
        return N ? Sum / N : 1.f;
    }
    inline bool BranchReady(const FStats& Have, const FStats& Need) { return BranchProgress(Have, Need) >= .999f; }

    // Five attributes with perk tiers at 4 / 9 / 15 / 20 (Cyberpunk-style trees in La Gola).
    constexpr int TierCount(int Attribute) { return (Attribute >= 4) + (Attribute >= 9) + (Attribute >= 15) + (Attribute >= 20); }
}
