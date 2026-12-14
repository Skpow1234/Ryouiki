/* Hit testing: point -> topmost region id. */
#include "ryouiki/ryouiki.h"

RyouikiId ryouiki_hit(const RyouikiStore *s, int col, int row)
{
    size_t i;

    if (s == NULL) {
        return RYOUIKI_ID_NONE;
    }
    /* Newest first: the first containing region is the topmost. Stored
       regions satisfy x + w and y + h fit in int (checked by add), so the
       sums below cannot overflow. */
    for (i = s->count; i > 0; i--) {
        const RyouikiRegion *r = &s->regions[i - 1];
        if (col >= r->x && col < r->x + r->w && row >= r->y && row < r->y + r->h) {
            return r->id;
        }
    }
    return RYOUIKI_ID_NONE;
}
