#pragma once

#include "../../Dungeons/EidolonAbyssProgression.h"

namespace EidolonRoute
{
    // Floor 90 has two ordered receipts. A persisted last word is proof the speaker
    // fell. The final gate can be retried after a failed write or process restart.
    inline std::optional<EidolonAbyss::Event> SpeakerReceipt(int Floor, int Completed, int CurrentRevision,
        bool DefeatObserved, int EncounterRevision)
    {
        using namespace EidolonAbyss;
        if (Floor != SpeakerFloor || Completed != SpeakerFloor - 1) return std::nullopt;
        if (CurrentRevision == SpeakerFloor)
            return Event{Chapter, Floor, Floor, CurrentRevision, EventKind::FloorCleared,
                         Producer::Encounter, Target::FloorEncounter};
        if (!DefeatObserved || CurrentRevision != Completed || EncounterRevision != CurrentRevision)
            return std::nullopt;
        return Event{Chapter, Floor, Floor, EncounterRevision, EventKind::RicordaHeard,
                     Producer::StorySequence, Target::NamelessSpeaker};
    }
}
