#include "../Source/Eidolon/Combat/EidolonElementAffinity.h"
#include <iostream>
using namespace EidolonElements;
static int Fail(const char* M) { std::cerr << M << '\n'; return 1; }
int main()
{
    for (int I = 0; I < Count; ++I)
    {
        const auto E = static_cast<EElement>(I);
        if (!BeatenBy(E)) return Fail("every element must have a counter");
        if (BeatenBy(E) & Bit(E)) return Fail("an element cannot beat itself");
        const FAffinity A = Aligned(E);
        if (Multiplier(E, A.Weak, A.Resist) != .25f) return Fail("aligned creature resists its own element");
    }
    const FAffinity Fire = Aligned(EElement::Fire);
    if (Multiplier(EElement::Water, Fire.Weak, Fire.Resist) != 2.f) return Fail("water beats fire");
    if (Multiplier(EElement::Holy, Fire.Weak, Fire.Resist) != 1.f) return Fail("holy is neutral on fire");
    if (Multiplier(EElement::Count, Fire.Weak, Fire.Resist) != 1.f) return Fail("physical is neutral");
    if (Multiplier(EElement::Fire, Bit(EElement::Fire), Bit(EElement::Fire)) != 2.f) return Fail("weakness wins over resistance");
    if (!(BeatenBy(EElement::Holy) & Bit(EElement::Void)) || !(BeatenBy(EElement::Void) & Bit(EElement::Holy))) return Fail("holy and void counter each other");
    const auto P = Bond(EBond::Pact, EElement::Frost, EElement::Fire);
    if (P.HitElement != EElement::Frost || P.ExtraWeakness != BeatenBy(EElement::Frost)) return Fail("pact");
    const auto B = Bond(EBond::Betrayal, EElement::Frost, EElement::Fire);
    if (B.HitElement != EElement::Fire || B.ExtraWeakness != Bit(EElement::Frost)) return Fail("betrayal");
    if (Bond(EBond::None, EElement::Frost, EElement::Fire).HitElement != EElement::Count) return Fail("no bond");
    std::cout << "Element affinity rules passed.\n";
}
