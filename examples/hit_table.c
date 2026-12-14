/* Headless demo: register a small "screen" of overlapping regions, print a
   hit-test table for a few probe points and an ASCII map of the whole screen.
   No terminal, no Chakai, no other dependency: plain stdout. */
#include <stdio.h>

#include "ryouiki/ryouiki.h"

enum {
    ID_HEADER = 1,
    ID_LIST = 2,
    ID_INPUT = 3,
    ID_POPUP = 4 /* registered last: on top of the list and the input */
};

typedef struct {
    int col;
    int row;
    RyouikiId expected;
    const char *why;
} Probe;

static char glyph(RyouikiId id)
{
    switch (id) {
    case ID_HEADER: return 'H';
    case ID_LIST: return 'L';
    case ID_INPUT: return 'I';
    case ID_POPUP: return 'P';
    default: return '.';
    }
}

static const char *name_of(RyouikiId id)
{
    switch (id) {
    case ID_HEADER: return "header";
    case ID_LIST: return "list";
    case ID_INPUT: return "input";
    case ID_POPUP: return "popup";
    default: return "(miss)";
    }
}

int main(void)
{
    static const Probe probes[] = {
        { 0, 0, ID_HEADER, "top-left corner is inside" },
        { 29, 0, ID_HEADER, "last header column" },
        { 30, 0, RYOUIKI_ID_NONE, "x + w is outside (half-open)" },
        { 5, 3, ID_LIST, "list body" },
        { 12, 5, ID_POPUP, "popup covers the list (registered later)" },
        { 12, 8, ID_POPUP, "popup covers the input too" },
        { 3, 10, ID_INPUT, "input line" },
        { 29, 12, RYOUIKI_ID_NONE, "below everything" },
        { -1, 3, RYOUIKI_ID_NONE, "left of the screen" },
    };
    RyouikiRegion storage[8];
    RyouikiStore store;
    size_t i;
    int mismatches = 0;
    int row;
    int col;

    if (ryouiki_init(&store, storage, sizeof storage / sizeof storage[0]) != RYOUIKI_OK) {
        return 1;
    }
    /* Registration order is z-order: header, list, input, then the popup on top. */
    if (ryouiki_add(&store, ID_HEADER, 0, 0, 30, 1) != RYOUIKI_OK ||
        ryouiki_add(&store, ID_LIST, 0, 1, 30, 8) != RYOUIKI_OK ||
        ryouiki_add(&store, ID_INPUT, 0, 9, 30, 2) != RYOUIKI_OK ||
        ryouiki_add(&store, ID_POPUP, 10, 4, 12, 6) != RYOUIKI_OK) {
        return 1;
    }
    printf("%zu regions registered\n\n", ryouiki_count(&store));

    printf("col row  hit  name    note\n");
    for (i = 0; i < sizeof probes / sizeof probes[0]; i++) {
        RyouikiId got = ryouiki_hit(&store, probes[i].col, probes[i].row);
        printf("%3d %3d  %3u  %-7s %s%s\n", probes[i].col, probes[i].row, (unsigned)got,
               name_of(got), probes[i].why, got == probes[i].expected ? "" : "  <-- MISMATCH");
        if (got != probes[i].expected) {
            mismatches++;
        }
    }

    printf("\nmap (H header, L list, I input, P popup, . miss):\n");
    for (row = 0; row < 12; row++) {
        for (col = 0; col < 32; col++) {
            putchar(glyph(ryouiki_hit(&store, col, row)));
        }
        putchar('\n');
    }

    /* Clear-each-frame policy: rebuild without the popup and probe again. */
    ryouiki_clear(&store);
    ryouiki_add(&store, ID_LIST, 0, 1, 30, 8);
    printf("\nafter clear + re-add of the list only: hit(12, 5) = %u\n",
           (unsigned)ryouiki_hit(&store, 12, 5));
    if (ryouiki_hit(&store, 12, 5) != ID_LIST) {
        mismatches++;
    }

    if (mismatches != 0) {
        printf("%d probe(s) mismatched\n", mismatches);
        return 1;
    }
    printf("all probes match\n");
    return 0;
}
