#include "s2m_bodies_logic.h"

#include <cstdio>

namespace lg = m01::lg;

static int fails = 0;
static void check(bool ok, const char* what)
{
    if (!ok)
    {
        ++fails;
        std::printf("FAIL %s\n", what);
    }
}

int main()
{
    check(lg::pend_hit(true, false, 5000, 4000, 6000, 120, -90, 800), "new target body near the spawn point is ours before adoption");
    check(!lg::pend_hit(true, true, 5000, 4000, 6000, 120, -90, 800), "a target-range pawn that existed before the spawn request is not ours");
    check(!lg::pend_hit(true, false, 100, 4000, 6000, 10, 10, 800), "a stock NPC hp is not ours");
    check(!lg::pend_hit(true, false, 5000, 4000, 6000, 800, 0, 800), "800 cm from the spawn point is outside the adoption radius");
    check(lg::pend_hit(true, false, 5000, 4000, 6000, 799, 0, 800), "799 cm is inside the adoption radius");
    check(lg::pend_hit(false, true, 100000, 90000, 1e9, 3000, 0, 5000), "puppet adoption may take a body that existed before");
    check(!lg::pend_hit(false, false, 5000, 90000, 1e9, 0, 0, 5000), "a target hp is not a puppet");
    check(!lg::pend_hit(false, false, 100000, 90000, 1e9, 5000, 0, 5000), "puppet outside pupadoptr");
    check(!lg::pend_stale(true, 10.0, 10.0 + 65 - 0.1, 65), "pending request inside its window is kept");
    check(lg::pend_stale(true, 10.0, 10.0 + 65, 65), "pending request at its window expires");
    check(lg::pend_stale(true, 10.0, 600, 65), "pending request long past its window (partner stayed far) expires");
    check(!lg::pend_stale(false, 10.0, 600, 65), "no pending request: nothing to expire");
    check(!lg::pend_stale(true, std::nullopt, 600, 65), "pending request with no ask time is not expired");
    std::printf(fails ? "pend: %d FAIL\n" : "pend: all ok\n", fails);
    return fails ? 1 : 0;
}
