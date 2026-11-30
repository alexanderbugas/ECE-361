/*
 * test_aux.c: unit tests for aux.h / aux.c, the history stack
 *
 * The sheet's aux tests: pop and peek on an empty stack; push past 8 so that
 * it grows; last in, first out after growing; destroy a stack that is not
 * empty. Also: the oldest notes are overwritten when the stack cannot grow,
 * and NULL for every function.
 *
 * Every test creates and destroys its own stacks, so the sanitizers report
 * any block a test path leaves behind.
 */
#include <stddef.h>
#include "check.h"
#include "aux.h"

#define UNTOUCHED 99                            /* a time no test pushes: shows *note was not written */

/* a note whose time is n, so the tests can tell notes apart */
static aux_note_t make_note(int n) {
    aux_note_t note = { .when = n, .action = A_START_OPEN,
                        .cause = E_COOL_ENABLE, .next = OPENING };
    return note;
}

/* pushes notes 0, 1, ..., n - 1; 1 if every push returned expected */
static int push_range(aux_t *stack, int n, int expected) {
    int all_ok = 1;                             /* stays 1 unless a push returns something else */
    for (int i = 0; i < n; i++) {
        aux_note_t note = make_note(i);
        if (aux_push(stack, &note) != expected) {
            all_ok = 0;
        }
    }
    return all_ok;
}

/* pops every note; 1 if their times are first, first - 1, ..., down to last */
static int pops_down(aux_t *stack, int first, int last) {
    aux_note_t note;
    for (int want = first; want >= last; want--) {
        if (aux_pop(stack, &note) != 0 || note.when != want) {
            return 0;
        }
    }
    return aux_is_empty(stack);                 /* nothing left over */
}

/* pop and peek on an empty stack: -1, and *note is not written */
static void test_empty(void) {
    aux_t *stack = aux_create(0);
    aux_note_t note = make_note(UNTOUCHED);

    check(stack != NULL, "aux empty: created");
    check(aux_count(stack) == 0 && aux_is_empty(stack), "aux empty: count 0, is_empty");
    check(aux_capacity(stack) == AUX_START, "aux empty: room for 8");
    check(aux_pop(stack, &note) == -1 && note.when == UNTOUCHED, "aux empty: pop gives -1, note untouched");
    check(aux_peek(stack, &note) == -1 && note.when == UNTOUCHED, "aux empty: peek gives -1, note untouched");
    check(!aux_overwrote(stack), "aux empty: nothing overwritten");
    aux_destroy(stack);
}

/* a pushed note comes back whole, and peek does not remove it */
static void test_fields(void) {
    aux_t *stack = aux_create(0);
    aux_note_t in = { .when = 1791273605, .action = A_START_CLOSE,
                      .cause = E_WIND_ALARM_ON, .next = CLOSING };
    aux_note_t out = make_note(UNTOUCHED);

    aux_push(stack, &in);
    check(aux_peek(stack, &out) == 0, "aux fields: peek gives 0");
    check(out.when == in.when && out.action == in.action
          && out.cause == in.cause && out.next == in.next, "aux fields: every field comes back");
    check(aux_count(stack) == 1, "aux fields: peek leaves the note");
    aux_destroy(stack);
}

/* the 9th push doubles the room to 16, then last in, first out */
static void test_grow(void) {
    aux_t *stack = aux_create(0);

    check(push_range(stack, AUX_START, 0), "aux grow: 8 pushes give 0");
    check(aux_capacity(stack) == AUX_START, "aux grow: still room for 8 when full");
    aux_note_t note = make_note(AUX_START);
    check(aux_push(stack, &note) == 0, "aux grow: the 9th push gives 0");
    check(aux_capacity(stack) == 2 * AUX_START, "aux grow: room for 16 after the 9th");
    check(aux_count(stack) == AUX_START + 1, "aux grow: count 9");
    check(pops_down(stack, AUX_START, 0), "aux grow: pops give 8 down to 0");
    aux_destroy(stack);
}

/* 100 pushes: the room doubles to 128, and the order holds */
static void test_lifo_after_growing(void) {
    aux_t *stack = aux_create(0);

    check(push_range(stack, 100, 0), "aux lifo: 100 pushes give 0");
    check(aux_capacity(stack) == 128, "aux lifo: room 8, 16, 32, 64, 128");
    check(!aux_overwrote(stack), "aux lifo: no limit, nothing overwritten");
    check(pops_down(stack, 99, 0), "aux lifo: pops give 99 down to 0");
    aux_destroy(stack);
}

/* the maximum stops the doubling: the oldest notes are overwritten */
static void test_overwrite(void) {
    aux_t *stack = aux_create(16);

    check(push_range(stack, 16, 0), "aux overwrite: 16 pushes give 0");
    aux_note_t note;
    int all_one = 1;                            /* stays 1 unless a push past 16 does not give 1 */
    for (int i = 16; i < 20; i++) {
        note = make_note(i);
        if (aux_push(stack, &note) != 1) {
            all_one = 0;
        }
    }
    check(all_one, "aux overwrite: pushes 17 to 20 give 1");
    check(aux_capacity(stack) == 16, "aux overwrite: room stays 16");
    check(aux_count(stack) == 16, "aux overwrite: count stays 16");
    check(aux_overwrote(stack), "aux overwrite: overwrote is true");
    check(aux_peek(stack, &note) == 0 && note.when == 19, "aux overwrite: newest on top");
    check(pops_down(stack, 19, 4), "aux overwrite: pops give 19 down to 4; 0 to 3 are gone");
    aux_destroy(stack);
}

/* after an overwrite, pop then push again: the circle keeps its order */
static void test_overwrite_then_pop_push(void) {
    aux_t *stack = aux_create(8);

    push_range(stack, 10, 0);                   /* 0 to 9: 8 and 9 overwrite 0 and 1 (result not needed) */
    aux_pop(stack, NULL);                       /* 9 goes */
    aux_pop(stack, NULL);                       /* 8 goes */
    aux_note_t note = make_note(50);
    check(aux_push(stack, &note) == 0, "aux circle: a push with room gives 0");
    check(aux_count(stack) == 7, "aux circle: count 7");
    int ok = aux_pop(stack, &note) == 0 && note.when == 50;
    check(ok && pops_down(stack, 7, 2), "aux circle: 50, then 7 down to 2");
    aux_destroy(stack);
}

/* a maximum of 8: the 9th push overwrites, the room never doubles */
static void test_max_start(void) {
    aux_t *stack = aux_create(AUX_START);

    push_range(stack, AUX_START, 0);
    aux_note_t note = make_note(AUX_START);
    check(aux_push(stack, &note) == 1, "aux max 8: the 9th push gives 1");
    check(aux_capacity(stack) == AUX_START, "aux max 8: room stays 8");
    aux_destroy(stack);
}

/* NULL for every function */
static void test_null(void) {
    aux_note_t note = make_note(UNTOUCHED);
    check(aux_push(NULL, &note) == -1, "aux NULL: push to NULL gives -1");
    check(aux_pop(NULL, &note) == -1 && note.when == UNTOUCHED, "aux NULL: pop gives -1");
    check(aux_peek(NULL, &note) == -1, "aux NULL: peek gives -1");
    check(aux_count(NULL) == 0 && aux_is_empty(NULL), "aux NULL: count 0, is_empty");
    check(aux_capacity(NULL) == 0 && !aux_overwrote(NULL), "aux NULL: room 0, not overwritten");

    aux_t *stack = aux_create(0);
    check(aux_push(stack, NULL) == -1 && aux_count(stack) == 0, "aux NULL: pushing a NULL note gives -1");
    aux_destroy(stack);
    aux_destroy(NULL);                          /* must not crash */
}

/* a stack that is not empty, destroyed: the sanitizers report any leak */
static void test_destroy_full(void) {
    aux_t *stack = aux_create(0);
    push_range(stack, 20, 0);                   /* grown twice: three arrays were in use */
    aux_destroy(stack);
    check(1, "aux destroy: a stack of 20 destroyed");  /* the leak check is the sanitizer's */
}

void test_aux(void) {
    test_empty();
    test_fields();
    test_grow();
    test_lifo_after_growing();
    test_overwrite();
    test_overwrite_then_pop_push();
    test_max_start();
    test_null();
    test_destroy_full();
}
