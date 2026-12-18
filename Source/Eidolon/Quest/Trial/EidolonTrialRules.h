#pragma once

#include <cmath>

// Observations in world centimetres, from the isolated straight course only.
// No input consumption or writes to campaign progress.
namespace EidolonTrial
{
    enum class Stage { Motion, Crossing, Monster, Dragon, Finished };
    constexpr double WallEntry = 3200., Lip = 3800., Landing = 5200., Release = 5350.;
    constexpr double WallSpeed = 750.;
    struct Sample
    {
        double X, Y, Z, SpeedX, SpeedZ, Forward;
        bool Ground, Falling, Dodging, Wall, Moving, Sprint;
    };

    struct Motion
    {
        double Walked = 0., Sprinted = 0., Dodged = 0., Rise = 0.;
        bool Jumped = false, Running = false, Crossed = false, Missed = false;
        bool Ready() const { return Walked >= 200. && Sprinted >= 300. && Jumped && Dodged >= 60.; }

        void Observe(const Sample& Now, double Dt, Stage Step)
        {
            if (!std::isfinite(Dt) || Dt <= 0. || Dt > .25 || !std::isfinite(Now.X) ||
                !std::isfinite(Now.Y) || !std::isfinite(Now.Z) || !std::isfinite(Now.SpeedX) ||
                !std::isfinite(Now.SpeedZ) || !std::isfinite(Now.Forward))
            {
                Interrupt();
                return;
            }
            if (!HasLast) { Last = Now; HasLast = true; return; }
            const double Dx = Now.X - Last.X;
            const double Distance = std::hypot(Dx, Now.Y - Last.Y);
            if (Distance > 1000. * Dt + 10. || std::abs(Now.Z - Last.Z) > 1600. * Dt + 12.)
            {
                Interrupt();
                return;
            }
            if (Step == Stage::Motion)
            {
                if (Now.Moving && Now.Ground && Last.Ground && !Now.Dodging && !Last.Dodging)
                {
                    if (Now.Sprint && Distance > 500. * Dt) Sprinted += Distance;
                    if (!Now.Sprint && Distance <= 500. * Dt) Walked += Distance;
                }
                if (Now.Dodging && Last.Dodging) Dodged += Distance;
                if (Now.Falling && Last.Ground && !Now.Dodging && Now.SpeedZ > 180.)
                {
                    InJump = true;
                    Takeoff = Last.Z;
                }
                if (InJump)
                {
                    Rise = std::fmax(Rise, Now.Z - Takeoff);
                    if (Now.Ground || Now.Dodging)
                    {
                        if (Now.Ground && !Now.Dodging && Rise >= 65.) Jumped = true;
                        InJump = false;
                        Rise = 0.;
                    }
                }
            }
            if (Step == Stage::Crossing)
            {
                const bool Contact = Now.Wall && Now.Falling && !Now.Dodging &&
                    Now.Forward > .4 && Now.SpeedX > 300. && Dx > 0. && Now.Z >= 118. && Now.Z <= 300.;
                if (Running)
                {
                    if (!Contact)
                    {
                        // The wall ends automatically after a short safety margin.
                        // A manual release is valid once contact covered the gap.
                        // Do not count the first unsupported frame as wall travel.
                        Across = Last.X >= Landing && Along >= Landing - Lip;
                        Running = false;
                    }
                    else
                    {
                        Along += Dx;
                        if (Now.X > Release + 240.) Interrupt();
                        else if (Now.X >= Release && Along >= Landing - Lip)
                        {
                            Running = false;
                            Across = true;
                        }
                    }
                }
                else if (Contact && Now.Sprint && Now.X >= WallEntry && Now.X < Lip && Now.SpeedZ > 0.)
                {
                    Running = true;
                    Along = 0.;
                }
                if (Now.Ground)
                {
                    if (Across && Now.X >= Landing) Crossed = true;
                    Missed = !Across && Now.X >= Landing;
                    Across = false;
                }
            }
            Last = Now;
            HasLast = true;
        }

        void Interrupt()
        {
            Running = Across = HasLast = InJump = false;
            Along = Rise = 0.;
        }
    private:
        Sample Last{};
        bool HasLast = false, InJump = false, Across = false;
        double Takeoff = 0., Along = 0.;
    };

    // Session only. R spawns a fresh pawn, it never reloads a player save.
    struct Run
    {
        Stage Current = Stage::Motion;
        Motion Moves;
        bool RecoveredDeath = false;

        bool StartCrossing()
        {
            if (Current != Stage::Motion || !Moves.Ready()) return false;
            Current = Stage::Crossing;
            return true;
        }
        void Observe(const Sample& Now, double Dt)
        {
            Moves.Observe(Now, Dt, Current);
            if (Current == Stage::Crossing && Moves.Crossed) Current = Stage::Monster;
        }
        bool Won(Stage Fight)
        {
            if (Current != Fight || (Fight != Stage::Monster && Fight != Stage::Dragon)) return false;
            Current = Fight == Stage::Monster ? Stage::Dragon : Stage::Finished;
            return true;
        }
        void Respawned(bool WasDead)
        {
            if (WasDead && Current != Stage::Motion) RecoveredDeath = true;
            if (Current == Stage::Finished) Current = Stage::Dragon;
            Moves = Motion{};
        }
    };
}
