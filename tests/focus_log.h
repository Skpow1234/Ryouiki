/* Test helper: a focus handler that records every call into a small log. */
#ifndef RYOUIKI_FOCUS_LOG_H
#define RYOUIKI_FOCUS_LOG_H

#include "test_util.h"

#define LOG_MAX 64

typedef struct {
    RyouikiFocusEvent event;
    RyouikiId id;
} LogEntry;

typedef struct {
    LogEntry e[LOG_MAX];
    int n;
    int overflow;
    int focus_seen_in_handler; /* ryouiki_focus() as seen during the last call */
    RyouikiStore *probe;       /* optional: store to query from inside the handler */
} Log;

static void log_handler(void *user, RyouikiFocusEvent event, RyouikiId id)
{
    Log *l = (Log *)user;
    if (l->n < LOG_MAX) {
        l->e[l->n].event = event;
        l->e[l->n].id = id;
        l->n++;
    } else {
        l->overflow = 1;
    }
    if (l->probe != NULL) {
        l->focus_seen_in_handler = (int)ryouiki_focus(l->probe);
    }
}

/* Attach a fresh log to the store. */
static inline void log_attach(RyouikiStore *s, Log *l)
{
    memset(l, 0, sizeof *l);
    ryouiki_set_focus_handler(s, log_handler, l);
}

/* Register regions 1..count (small boxes in a row), in that order. */
static inline void add_row(RyouikiStore *s, int count)
{
    int i;
    for (i = 1; i <= count; i++) {
        ryouiki_add(s, (RyouikiId)i, (i - 1) * 4, 0, 3, 1);
    }
}

/* True if the log holds exactly n entries: event/id pairs in order. */
static inline int log_is(const Log *l, int n, const LogEntry *want)
{
    int i;
    if (l->n != n || l->overflow) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (l->e[i].event != want[i].event || l->e[i].id != want[i].id) {
            return 0;
        }
    }
    return 1;
}

#define B(id) { RYOUIKI_FOCUS_BLUR, (id) }
#define G(id) { RYOUIKI_FOCUS_GAIN, (id) }

#endif /* RYOUIKI_FOCUS_LOG_H */
