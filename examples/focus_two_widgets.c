/* Headless demo: a list and an input line share the keyboard. A scripted
   sequence of Tab / Shift+Tab / other key presses (a tiny own key enum, no
   terminal, no mouse, no other library) moves focus between them; the focus
   handler prints every blur/focus and keeps each widget's "focused" flag.
   The demo checks the resulting focus sequence and prints a final verdict. */
#include <stdio.h>

#include "ryouiki/ryouiki.h"

enum {
    ID_LIST = 1,
    ID_INPUT = 2
};

typedef enum {
    KEY_TAB,
    KEY_SHIFT_TAB,
    KEY_DOWN, /* meaningful to the list only */
    KEY_CHAR  /* meaningful to the input only */
} Key;

typedef struct {
    const char *name;
    int focused;  /* driven by the focus handler */
    int received; /* keys delivered while focused */
} Widget;

static Widget list_widget = { "list", 0, 0 };
static Widget input_widget = { "input", 0, 0 };

static Widget *widget_for(RyouikiId id)
{
    return id == ID_LIST ? &list_widget : id == ID_INPUT ? &input_widget : NULL;
}

/* The one callback: Ryouiki calls it as BLUR(old) then GAIN(new). */
static void on_focus(void *user, RyouikiFocusEvent event, RyouikiId id)
{
    Widget *w = widget_for(id);
    (void)user;
    if (w == NULL) {
        return;
    }
    w->focused = event == RYOUIKI_FOCUS_GAIN;
    printf("    %s %s\n", event == RYOUIKI_FOCUS_GAIN ? "focus" : "blur ", w->name);
}

static const char *key_name(Key k)
{
    switch (k) {
    case KEY_TAB: return "Tab";
    case KEY_SHIFT_TAB: return "Shift+Tab";
    case KEY_DOWN: return "Down";
    case KEY_CHAR: return "x";
    }
    return "?";
}

/* Tab / Shift+Tab move focus; every other key goes to the focused widget only. */
static void dispatch(RyouikiStore *store, Key k)
{
    Widget *w;

    if (k == KEY_TAB) {
        ryouiki_focus_next(store);
    } else if (k == KEY_SHIFT_TAB) {
        ryouiki_focus_prev(store);
    } else if ((w = widget_for(ryouiki_focus(store))) != NULL) {
        w->received++;
    }
}

int main(void)
{
    static const struct {
        Key key;
        RyouikiId expected; /* focus after the key */
    } script[] = {
        { KEY_CHAR, RYOUIKI_ID_NONE }, /* nothing focused yet: key is dropped */
        { KEY_TAB, ID_LIST },
        { KEY_DOWN, ID_LIST },
        { KEY_TAB, ID_INPUT },
        { KEY_CHAR, ID_INPUT },
        { KEY_TAB, ID_LIST }, /* wraps around */
        { KEY_SHIFT_TAB, ID_INPUT }, /* wraps backwards */
        { KEY_SHIFT_TAB, ID_LIST },
    };
    RyouikiRegion storage[4];
    RyouikiStore store;
    size_t i;
    int mismatches = 0;

    if (ryouiki_init(&store, storage, sizeof storage / sizeof storage[0]) != RYOUIKI_OK ||
        ryouiki_set_focus_handler(&store, on_focus, NULL) != RYOUIKI_OK) {
        return 1;
    }
    /* Focus order is registration order: list first, then input. */
    if (ryouiki_add(&store, ID_LIST, 0, 0, 30, 8) != RYOUIKI_OK ||
        ryouiki_add(&store, ID_INPUT, 0, 8, 30, 1) != RYOUIKI_OK) {
        return 1;
    }

    printf("start: focus = (none)%s\n",
           ryouiki_focus(&store) == RYOUIKI_ID_NONE ? "" : "  <-- MISMATCH");
    for (i = 0; i < sizeof script / sizeof script[0]; i++) {
        RyouikiId got;
        const Widget *w;

        printf("key %-9s\n", key_name(script[i].key));
        dispatch(&store, script[i].key);
        got = ryouiki_focus(&store);
        w = widget_for(got);
        printf("  -> focus = %s%s\n", w != NULL ? w->name : "(none)",
               got == script[i].expected ? "" : "  <-- MISMATCH");
        if (got != script[i].expected) {
            mismatches++;
        }
    }

    printf("\nkeys delivered: list=%d input=%d\n", list_widget.received, input_widget.received);
    if (list_widget.received != 1 || input_widget.received != 1) {
        mismatches++;
    }
    /* The handler flags must agree with the store at the end. */
    if (!list_widget.focused || input_widget.focused) {
        mismatches++;
    }

    if (mismatches != 0) {
        printf("%d mismatch(es)\n", mismatches);
        return 1;
    }
    printf("focus sequence matches\n");
    return 0;
}
