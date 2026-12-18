#pragma once

#include <cmath>

namespace EidolonCampaignProbe
{
    // Net movement during a single continuous grounded input, never camera or image changes.
    struct Motion
    {
        bool Recorded = false;
        bool Tracking = false;
        double StartX = 0, StartY = 0, LastX = 0, LastY = 0;

        int Observe(bool Walking, double X, double Y, double Seconds, double MaxSpeed)
        {
            if (Recorded) return 0;
            if (!Walking || !std::isfinite(X) || !std::isfinite(Y) ||
                !(Seconds > 0 && Seconds <= 0.25 && MaxSpeed > 0 && MaxSpeed <= 2000))
            {
                Tracking = false;
                return 0;
            }
            if (!Tracking || std::hypot(X - LastX, Y - LastY) > MaxSpeed * Seconds * 1.5 + 2)
            {
                StartX = X;
                StartY = Y;
                Tracking = true;
            }
            LastX = X;
            LastY = Y;
            const double Distance = std::hypot(X - StartX, Y - StartY);
            if (Distance < 100) return 0;
            Recorded = true;
            return static_cast<int>(Distance);
        }
    };
}
