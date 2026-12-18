#pragma once

namespace EidolonLayout
{
    constexpr int CaptionPercent(int Value)
    {
        return Value == 125 || Value == 150 ? Value : 100;
    }

    constexpr int NextCaption(int Current)
    {
        return CaptionPercent(Current) == 150 ? 100 : CaptionPercent(Current) + 25;
    }

    struct Layout
    {
        float Scale, Left, Top, Right, Bottom, Width, CardX, CardY;
    };

    constexpr Layout Arrange(float W, float H)
    {
        const float S = W / 1280.f < H / 720.f ? W / 1280.f : H / 720.f;
        const float X = .05f * W, Y = .05f * H;
        const float Width = W - 2*X < 780*S ? W - 2*X : 780*S;
        const float CardX = W - X - Width;
        return {S, X, Y, W-X, H-Y, Width, CardX, Y + (CardX < X+320*S ? 80*S : 0.f)};
    }
}
