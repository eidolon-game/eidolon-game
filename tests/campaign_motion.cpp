#include "../Source/Eidolon/World/EidolonProbeMotion.h"
#include <cassert>
#include <limits>

int main()
{
    EidolonCampaignProbe::Motion probe;
    for (int frame = 0; frame < 200; ++frame)
    {
        assert(!probe.Observe(false, frame * 10, 0, .02, 500)); // no input
        assert(!probe.Observe(true, 50, 50, .02, 500)); // stationary
    }
    assert(!probe.Observe(true, 5000, 5000, .02, 500)); // warp
    for (int i = 0; i < 10; ++i) assert(!probe.Observe(true, 5000 + i*10, 5000, .02, 500));
    assert(!probe.Observe(true, 5100, 5000, 2, 500)); // discontinuity
    assert(!probe.Observe(true, std::numeric_limits<double>::quiet_NaN(), 0, .02, 500));
    for (int i = 0; i < 10; ++i) assert(!probe.Observe(true, i*6, i*8, .02, 500));
    assert(probe.Observe(true, 60, 80, .02, 500) == 100);
    assert(!probe.Observe(true, 66, 88, .02, 500)); // one sample only
}
