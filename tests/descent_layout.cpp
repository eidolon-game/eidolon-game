#include "../Source/Eidolon/UI/EidolonVeyrReferences.h"
static_assert(EidolonVeyrReferences::Count == 3);
static_assert(EidolonVeyrReferences::CanCapture(1, false));
static_assert(EidolonVeyrReferences::CanCapture(3, true));
static_assert(!EidolonVeyrReferences::CanCapture(3, false));
static_assert(!EidolonVeyrReferences::CanCapture(2, true));
static_assert(!EidolonVeyrReferences::CanCapture(1, true));

#include "../Source/Eidolon/UI/EidolonDescentLayout.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main()
{
    using namespace EidolonLayout;
    assert(CaptionPercent(-1) == 100 && CaptionPercent(200) == 100);
    assert(NextCaption(100)==125 && NextCaption(125)==150 && NextCaption(150)==100);
    int cases = 0;
    for (int width : {960,1024,1280,1920,2560,3440,3840})
        for (int height : {540,720,768,1080,1440,2160}) {
            const auto m = Arrange(float(width),float(height));
            assert(m.Scale>0 && m.Left>=width*.049f && m.Top>=height*.049f);
            assert(m.CardX >= m.Left-.01f && m.CardX+m.Width <= m.Right+.01f);
            assert(m.CardX>=m.Left+305*m.Scale || m.CardY>=m.Top+69*m.Scale);
            for (int percent : {100,125,150}) {
                const float lineHeight=m.Scale*(8.f + 22.f*percent/100.f);
                assert(m.CardY+85.1f*m.Scale < m.Bottom-46.f*m.Scale-6*lineHeight);
                ++cases;
            }
        }
    std::cout << cases << " HUD layout envelopes passed, no font rasterization\n";
}
