#include "../Source/Eidolon/Combat/EidolonCrawlerReview.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main()
{
    using namespace EidolonCrawlerReview;
    assert(ShoulderForTrial(-1) == 45 && ShoulderForTrial(200) == 45);
    assert(ReachForTrial(-1) == 140 && ReachForTrial(260) == 140);
    int count = 0;
    for (int d : {140,190}) for (int y : {0,60,100}) {
        assert(ReachForTrial(d) == d && ShoulderForTrial(y) == y);
        for (int frame = 0; frame <= 108; ++frame) {
            const float t = frame/60.f;
            const float actual = ClipTime(frame < 33, t/Impact, Duration-t);
            assert(std::abs(actual - (frame == 108 ? 0.f : t)) < .00001f);
            ++count;
        }
    }
    assert(ClipTime(false,0.f,-.1f)==0.f && ClipTime(true,2.f,0.f)==Impact);
    std::cout << "Crawler trial settings and " << count << " animation clock samples passed\n";
}
