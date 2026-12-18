#pragma once
namespace EidolonVeyrReferences
{
    struct Shot
    {
        int X, Y, Z, AimX, AimY, AimZ, HorizontalFov;
    };
    constexpr Shot Shots[] = {
        {-1480, -55,162, -1370,-596,164, 65},
        {-1200,-289,151, -1370,-595,133, 48},
        {-1480,-448,107, -1554,-598, 77, 40}
    };
    constexpr int Count = sizeof(Shots)/sizeof(Shots[0]);
    constexpr bool CanCapture(int Chapter, bool Revealed)
    {
        return (Chapter == 1 && !Revealed) || (Chapter == 3 && Revealed);
    }
}
