/* Ring buffer of the most recent successful settings changes. */
#include "changelog.h"

typedef struct { int id; int32_t v; } entry_t;

static entry_t   ring[CHANGELOG_CAP];
static uint32_t  head;     /* index of the oldest entry */
static uint32_t  count;

void changelog_init(void) { head = 0u; count = 0u; }

void changelog_add(int id, int32_t v)
{
    if (count == CHANGELOG_CAP) {          /* full: the oldest entry makes room */
        head = (head + 1u) % CHANGELOG_CAP;
        count--;
    }
    entry_t *e = &ring[(head + count) % CHANGELOG_CAP];
    e->id = id;
    e->v = v;
    count++;
}

int changelog_take(int *id, int32_t *v)
{
    if (count == 0u) return 0;
    *id = ring[head].id;
    *v = ring[head].v;
    head = (head + 1u) % CHANGELOG_CAP;
    count--;
    return 1;
}
