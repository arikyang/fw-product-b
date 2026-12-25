/* 已經有保存過的設定時，下一次保存在任何一步斷電，都要整組是舊值或新值。 */
#include "adapter_util.h"
#include "simcore.h"
static int want;
static int set_it(void) { char c[32]; snprintf(c, sizeof c, "set period %d", want); return same(sim_cmd(c), "OK\n") ? 0 : 3; }
static int look(void) { long p = value_of(sim_cmd("get period")); return p == want ? 1 : p == want - 1 ? 0 : 2; }
int main(void)
{
    for (int k = 1; k <= 271; k += 9) {
        sim_factory();
        want = 1000; CHECK_AS(sim_boot(set_it) == 0, "op %d: first save", k);
        want = 1001; sim_powercut_at(k);
        int r = sim_boot(set_it), v = sim_boot(look);
        CHECK_AS(r == 99 || r == 0, "op %d: the set ran", k);
        CHECK_AS(v == 0 || v == 1, "op %d: old or new, never lost", k);
    }
    return 0;
}
