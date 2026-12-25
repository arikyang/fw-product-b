/* D6：設定變更紀錄。只記成功的 set，最多 8 筆，log 由舊到新印出後清空，不跨越重新上電。 */
#include "adapter_util.h"
#include "simcore.h"

static int boot1(void)
{
    char want[256];

    CHECK(same(sim_cmd("log"), "empty\n"));
    CHECK(same(sim_cmd("log now"), "ERR args\n"));

    /* 成功的 set 依序記錄，log 印出後清空 */
    CHECK(same(sim_cmd("set window 5"), "OK\n"));
    CHECK(same(sim_cmd("set gain 50"), "OK\n"));
    CHECK(same(sim_cmd("log"), "window=5\ngain=50\n"));
    CHECK(same(sim_cmd("log"), "empty\n"));

    /* 失敗的 set 不記錄：超出範圍、格式錯、名稱錯、參數個數錯 */
    CHECK(same(sim_cmd("set window 0"), "ERR value\n"));
    CHECK(same(sim_cmd("set period 9"), "ERR value\n"));
    CHECK(same(sim_cmd("set gain x"), "ERR value\n"));
    CHECK(same(sim_cmd("set nope 1"), "ERR name\n"));
    CHECK(same(sim_cmd("set gain"), "ERR args\n"));
    CHECK(same(sim_cmd("log"), "empty\n"));

    /* 同一個值再設一次也算一次變更 */
    CHECK(same(sim_cmd("set gain 50"), "OK\n"));
    CHECK(same(sim_cmd("set gain 50"), "OK\n"));
    CHECK(same(sim_cmd("log"), "gain=50\ngain=50\n"));

    /* 超過 8 筆：只留最近 8 筆，舊的先丟 */
    for (int i = 1; i <= 10; i++) {
        snprintf(want, sizeof want, "set window %d", i);
        CHECK(same(sim_cmd(want), "OK\n"));
    }
    CHECK(same(sim_cmd("log"),
               "window=3\nwindow=4\nwindow=5\nwindow=6\nwindow=7\nwindow=8\nwindow=9\nwindow=10\n"));
    CHECK(same(sim_cmd("log"), "empty\n"));

    /* 混合設定：最後 8 筆是 g1 p200 w2 g2 p300 w3 g3 p400 */
    CHECK(same(sim_cmd("set period 100"), "OK\n"));
    CHECK(same(sim_cmd("set window 1"), "OK\n"));
    CHECK(same(sim_cmd("set gain 1"), "OK\n"));
    CHECK(same(sim_cmd("set period 200"), "OK\n"));
    CHECK(same(sim_cmd("set window 2"), "OK\n"));
    CHECK(same(sim_cmd("set gain 2"), "OK\n"));
    CHECK(same(sim_cmd("set period 300"), "OK\n"));
    CHECK(same(sim_cmd("set window 3"), "OK\n"));
    CHECK(same(sim_cmd("set gain 3"), "OK\n"));
    CHECK(same(sim_cmd("set period 400"), "OK\n"));
    CHECK(same(sim_cmd("log"),
               "gain=1\nperiod=200\nwindow=2\ngain=2\nperiod=300\nwindow=3\ngain=3\nperiod=400\n"));
    CHECK(same(sim_cmd("log"), "empty\n"));
    CHECK(same(sim_cmd("get period"), "period=400\n"));

    /* 清空後再記錄，從頭計數 */
    CHECK(same(sim_cmd("set gain 7"), "OK\n"));
    CHECK(same(sim_cmd("log"), "gain=7\n"));
    return 0;
}

static int boot2(void)
{
    /* 紀錄不跨越重新上電；設定本身保留 */
    CHECK(same(sim_cmd("log"), "empty\n"));
    CHECK(same(sim_cmd("get period"), "period=400\n"));
    CHECK(same(sim_cmd("get gain"), "gain=7\n"));
    return 0;
}

int main(void)
{
    sim_factory();
    int r = sim_boot(boot1);
    if (r) return r;
    return sim_boot(boot2);
}
