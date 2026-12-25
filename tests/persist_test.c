#include "adapter_util.h"
#include "simcore.h"

/* Expected settings across a power cut: T (old) or T with field F set to Tn[F] (new). */
static int32_t T[3] = { 500, 10, 100 };
static int32_t Tn[3];
static int F = -1;
static const char *const names[3] = { "period", "window", "gain" };

static int cut_set(void)
{
    char cmd[48];
    snprintf(cmd, sizeof cmd, "set %s %ld", names[F], (long)Tn[F]);
    return same(sim_cmd(cmd), "OK\n") ? 0 : 3;
}

/* Exit status: 0 = old state, 1 = new state, 2 = neither. */
static int verify(void)
{
    static const char *const get[3] = { "get period", "get window", "get gain" };
    int32_t u[3];
    int old = 1, neu = 1;

    for (int i = 0; i < 3; i++) u[i] = (int32_t)value_of(sim_cmd(get[i]));
    for (int i = 0; i < 3; i++) {
        if (u[i] != T[i]) old = 0;
        int32_t e = (i == F) ? Tn[i] : T[i];
        if (u[i] != e) neu = 0;
    }
    if (old) return 0;
    if (F >= 0 && neu) return 1;
    return 2;
}

static int32_t new_value(int f, int i)
{
    if (f == 0) return 100 + i * 7;      /* period */
    if (f == 1) return 1 + (i % 100);    /* window */
    return 1 + i * 3;                    /* gain */
}

int main(void)
{
    /* Sweep a power cut over every byte of one save (erase 256 + body 12 + CRC 2 = 270). */
    const int total_ops = 270;

    sim_factory();
    F = -1;
    CHECK_AS(sim_boot(verify) == 0, "initial defaults");

    for (int i = 0; i <= total_ops; i++) {
        int r, v;

        F = i % 3;
        for (int k = 0; k < 3; k++) Tn[k] = T[k];
        Tn[F] = new_value(F, i);

        sim_powercut_at(i + 1);
        r = sim_boot(cut_set);
        CHECK_AS(r == 99 || r == 0, "op %d: the set ran", i + 1);

        v = sim_boot(verify);
        CHECK_AS(v == 0 || v == 1, "op %d: old or new, never mixed", i + 1);
        CHECK_AS(r != 0 || v == 1, "op %d: a completed save is kept", i + 1);
        if (v == 1) T[F] = Tn[F];
    }
    /* settings survive a clean reboot */
    F = -1;
    CHECK_AS(sim_boot(verify) == 0, "final reboot");
    return 0;
}
