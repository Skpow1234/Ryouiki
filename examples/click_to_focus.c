/* Headless demo: scripted mouse events (Ryouiki's own event struct, no terminal)
   move focus between a list and an input line, with a non-focusable label
   floating on top of the list. A press on the label falls through to the list;
   a press on empty space is not handled; with the mouse disabled nothing
   happens. The label is also skipped by Tab and refused by set_focus. The demo checks the resulting focus sequence and prints a verdict. */
#include <stdio.h>

#include "ryouiki/ryouiki.h"

enum {
    ID_LIST = 1,
    ID_INPUT = 2,
    ID_LABEL = 3 /* drawn over the list, never takes focus */
};

static const char *name_of(RyouikiId id)
{
    switch (id) {
    case ID_LIST: return "list";
    case ID_INPUT: return "input";
    case ID_LABEL: return "label";
    default: return "(none)";
    }
}

static void on_focus(void *user, RyouikiFocusEvent event, RyouikiId id)
{
    (void)user;
    printf("    %s %s\n", event == RYOUIKI_FOCUS_GAIN ? "focus" : "blur ", name_of(id));
}

static RyouikiMouseEvent mouse(RyouikiMouseKind kind, RyouikiMouseButton button, int col, int row)
{
    RyouikiMouseEvent e;
    e.kind = kind;
    e.button = button;
    e.col = col;
    e.row = row;
    e.mods = 0;
    return e;
}

int main(void)
{
    static const struct {
        const char *what;
        RyouikiMouseEvent ev;
        int handled;
        RyouikiId expected; /* focus afterwards */
        int mouse_on;
    } script[] = {
        { "click the list", { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, 5, 2, 0 }, 1, ID_LIST, 1 },
        { "click the input", { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, 5, 9, 0 }, 1, ID_INPUT, 1 },
        { "click the label (falls through to the list)",
          { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, 2, 1, 0 }, 1, ID_LIST, 1 },
        { "click empty space", { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, 60, 20, 0 }, 0, ID_LIST, 1 },
        { "move over the input", { RYOUIKI_MOUSE_MOVE, RYOUIKI_BUTTON_NONE, 5, 9, 0 }, 0, ID_LIST, 1 },
        { "right-click the input", { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_SECONDARY, 5, 9, 0 }, 0, ID_LIST, 1 },
        { "click the input, mouse disabled", { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, 5, 9, 0 }, 0, ID_LIST, 0 },
        { "click the input, mouse enabled again", { RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, 5, 9, 0 }, 1, ID_INPUT, 1 },
    };
    RyouikiRegion storage[4];
    RyouikiStore store;
    size_t i;
    int mismatches = 0;

    if (ryouiki_init(&store, storage, sizeof storage / sizeof storage[0]) != RYOUIKI_OK ||
        ryouiki_set_focus_handler(&store, on_focus, NULL) != RYOUIKI_OK) {
        return 1;
    }
    /* Registration order = z-order: the label is registered last, so it is on top. */
    if (ryouiki_add(&store, ID_LIST, 0, 0, 30, 8) != RYOUIKI_OK ||
        ryouiki_add(&store, ID_INPUT, 0, 8, 30, 3) != RYOUIKI_OK ||
        ryouiki_add(&store, ID_LABEL, 0, 0, 10, 2) != RYOUIKI_OK ||
        ryouiki_set_skip(&store, ID_LABEL, 1) != RYOUIKI_OK) {
        return 1;
    }

    for (i = 0; i < sizeof script / sizeof script[0]; i++) {
        int rc;
        RyouikiMouseEvent ev = mouse(script[i].ev.kind, script[i].ev.button, script[i].ev.col,
                                     script[i].ev.row);
        RyouikiId got;

        ryouiki_set_mouse_enabled(&store, script[i].mouse_on);
        printf("%s (hit says: %s)\n", script[i].what, name_of(ryouiki_hit(&store, ev.col, ev.row)));
        rc = ryouiki_mouse_event(&store, &ev);
        got = ryouiki_focus(&store);
        printf("  -> %s, focus = %s%s\n", rc == RYOUIKI_MOUSE_HANDLED ? "handled" : "not handled",
               name_of(got), (rc == script[i].handled && got == script[i].expected) ? "" : "  <-- MISMATCH");
        if (rc != script[i].handled || got != script[i].expected) {
            mismatches++;
        }
    }

    /* The skip flag also holds for the keyboard: Tab passes over the label
       (wrapping past it) and focusing it directly is refused. */
    printf("Tab, Tab, then set_focus(label)\n");
    if (ryouiki_focus_next(&store) != ID_LIST || ryouiki_focus_next(&store) != ID_INPUT) {
        printf("  -> Tab visited the wrong region  <-- MISMATCH\n");
        mismatches++;
    } else if (ryouiki_set_focus(&store, ID_LABEL) != RYOUIKI_ERR_SKIPPED ||
               ryouiki_focus(&store) != ID_INPUT) {
        printf("  -> label was focusable  <-- MISMATCH\n");
        mismatches++;
    } else {
        printf("  -> Tab: list, input (label skipped); set_focus(label) refused\n");
    }

    if (mismatches != 0) {
        printf("%d mismatch(es)\n", mismatches);
        return 1;
    }
    printf("click-to-focus sequence matches\n");
    return 0;
}
