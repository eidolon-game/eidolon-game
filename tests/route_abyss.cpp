#include "../Source/Eidolon/Quest/Route/EidolonRouteAbyssRules.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace EidolonAbyss;
    using EidolonRoute::SpeakerReceipt;
    assert(!SpeakerReceipt(89, 89, 89, true, 89));
    assert(!SpeakerReceipt(90, 88, 89, true, 89));
    assert(!SpeakerReceipt(90, 89, 89, false, 89));
    assert(!SpeakerReceipt(90, 89, 89, true, 88));
    const Progress Before{89, false};
    const auto Word = SpeakerReceipt(90, 89, Revision(Before), true, 89);
    assert(Word && Word->Kind == EventKind::RicordaHeard);
    // Drop proposed state as on a failed write. A restart needs another defeat.
    assert(Advance(Before, *Word));
    assert(!SpeakerReceipt(90, 89, Revision(Before), false, -1));
    const auto Heard = Advance(Before, *Word);
    assert(Heard && Heard->RicordaHeard && Heard->CompletedFloor == 89 && !Advance(*Heard, *Word));
    const auto Clear = SpeakerReceipt(90, 89, Revision(*Heard), false, -1);
    assert(Clear && Clear->Kind == EventKind::FloorCleared && !Advance(Before, *Clear));
    const auto Saved = Advance(*Heard, *Clear);
    assert(Saved && Saved->CompletedFloor == 90 && !Advance(*Saved, *Clear));
    assert(!SpeakerReceipt(90, 90, Revision(*Saved), true, 89));
    std::cout << "Abyss 90: defeat, last word, interrupted write and restart verified\n";
}
