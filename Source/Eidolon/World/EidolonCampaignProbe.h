#pragma once
#include "CoreMinimal.h"

#if UE_BUILD_DEVELOPMENT
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"

namespace EidolonCampaignProbe
{
    struct Session
    {
        bool Requested = false;
        FString Profile;
        FString Run;
        FString Slot;
    };

    inline const Session& Get()
    {
        static const Session Current = []
        {
            Session Result;
            const TCHAR* Args = FCommandLine::Get();
            Result.Requested = FParse::Param(Args, TEXT("EidolonSmokeLog"))
                || FCString::Stristr(Args, TEXT("-EidolonSmokeProfile=")) != nullptr;
            if (!Result.Requested || !FParse::Param(Args, TEXT("EidolonAuthoredCampaign"))
                || !FParse::Param(Args, TEXT("EidolonSmokeLog"))) return Result;

            FString Value;
            FGuid Profile;
            if (!FParse::Value(Args, TEXT("-EidolonSmokeProfile="), Value)
                || !FGuid::ParseExact(Value, EGuidFormats::Digits, Profile) || !Profile.IsValid())
                return Result;
            Result.Profile = Profile.ToString(EGuidFormats::Digits);
            Result.Run = FGuid::NewGuid().ToString(EGuidFormats::Digits);
            Result.Slot = FString(TEXT("EidolonQA_")) + Result.Profile;
            return Result;
        }();
        return Current;
    }

    inline void Lifecycle(const TCHAR* Event)
    {
        const Session& Probe = Get();
        if (Probe.Slot.IsEmpty()) return;
        UE_LOG(LogTemp, Display, TEXT("EIDOLON_QA event=%s profile=%s run=%s pid=%u ticks=%lld"),
            Event, *Probe.Profile, *Probe.Run, FPlatformProcess::GetCurrentProcessId(),
            static_cast<long long>(FDateTime::UtcNow().GetTicks()));
    }
}
#endif
