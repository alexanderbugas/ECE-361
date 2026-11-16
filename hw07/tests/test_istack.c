/*
 * test_istack.c: unit tests for the istack ADT (HW7 Part 1)
 *
 * Prints PASS or FAIL for each test and a summary. Exits with 1 if any test
 * fails, so that make test fails.
 *
 * Tests the handout requires, at least:
 * -pop and peek on an empty stack leave *value alone;
 * -last in, first out;
 * -full at 8, and the 9th push doubles the room to 16 and keeps every value;
 * -1000 pushes and pops;
 * -istack_to_array is bottom first and a copy;
 * -NULL arguments;
 * -two stacks are independent;
 * -destroying a stack that is not empty.
 *
 * Every test creates and destroys its own stacks, so that make memcheck
 * reports any block a test path leaves behind.
 */

#include <stdio.h>
#include <stdlib.h>     /* free, for the array from istack_to_array */
#include "istack.h"

#define UNTOUCHED 99    /* a value no test pushes: shows that *value was left alone */

static int passed = 0;
static int failed = 0;

/* record one result: cond is nonzero if the test passed */
static void check(int cond, const char *name) {
    if (cond) {
        printf("PASS  %s\n", name);
        passed++;
    } else {
        printf("FAIL  %s\n", name);
        failed++;
    }
}

/* pushes first, first + 1, ... (n values); returns how many pushes failed */
static int push_run(istack_t *stack, int first, int n) {
    int wrong = 0;

    for (int i = 0; i < n; i++) {
        if (istack_push(stack, first + i) != 0) {
            wrong++;
        }
    }
    return wrong;
}

/* pops n values and expects first, first - 1, ...; returns how many pops
   failed or gave another value */
static int pop_run(istack_t *stack, int first, int n) {
    int wrong = 0;

    for (int i = 0; i < n; i++) {
        int value = UNTOUCHED;
        if (istack_pop(stack, &value) != 0 || value != first - i) {
            wrong++;
        }
    }
    return wrong;
}

/*
 * A new stack is empty and has room for ISTACK_START values
 *
 * Why: every other test starts from this state.
 */
static void test_create(void) {
    istack_t *stack = istack_create();

    check(stack != NULL, "create: gives a stack");
    check(istack_count(stack) == 0, "create: count is 0");
    check(istack_is_empty(stack), "create: is empty");
    check(istack_capacity(stack) == ISTACK_START, "create: room for ISTACK_START");
    check(ISTACK_START == 8, "create: ISTACK_START is 8");
    istack_destroy(stack);
}

/*
 * Pop and peek on an empty stack return -1 and leave *value alone
 *
 * Why: the caller's variable must keep its old value when there is nothing
 * to give. The stack is empty twice here: new, and after its only value was
 * popped (count is back at 0, but the old value is still in the array).
 */
static void test_empty(void) {
    istack_t *stack = istack_create();
    int value = UNTOUCHED;

    check(istack_pop(stack, &value) == -1 && value == UNTOUCHED, "empty: pop is -1, *value unchanged");
    check(istack_peek(stack, &value) == -1 && value == UNTOUCHED, "empty: peek is -1, *value unchanged");

    istack_push(stack, 5);
    istack_pop(stack, NULL);
    check(istack_pop(stack, &value) == -1 && value == UNTOUCHED, "empty again: pop is -1, *value unchanged");
    check(istack_peek(stack, &value) == -1 && value == UNTOUCHED, "empty again: peek is -1, *value unchanged");
    check(istack_is_empty(stack), "empty again: is empty");
    istack_destroy(stack);
}

/*
 * Last in, first out; peek looks without removing
 *
 * Why: this is what makes it a stack. Peek twice gives the same value and
 * the same count; pop gives the values in the reverse order of the pushes.
 */
static void test_lifo(void) {
    istack_t *stack = istack_create();
    int value = UNTOUCHED;

    check(push_run(stack, 1, 3) == 0, "lifo: push 1, 2, 3");
    check(istack_count(stack) == 3 && !istack_is_empty(stack), "lifo: count is 3, not empty");
    check(istack_peek(stack, &value) == 0 && value == 3, "lifo: peek gives 3");
    check(istack_peek(stack, &value) == 0 && value == 3, "lifo: peek again gives 3");
    check(istack_count(stack) == 3, "lifo: peek removed nothing");
    check(pop_run(stack, 3, 3) == 0, "lifo: pop gives 3, 2, 1");
    check(istack_is_empty(stack), "lifo: empty after the pops");
    istack_destroy(stack);
}

/*
 * Pop and peek with a NULL value
 *
 * Why: the handout allows it. Pop still removes the top; peek still says
 * whether there is one.
 */
static void test_null_value(void) {
    istack_t *stack = istack_create();
    int value = UNTOUCHED;

    push_run(stack, 1, 2);
    check(istack_peek(stack, NULL) == 0 && istack_count(stack) == 2, "NULL value: peek is 0, removes nothing");
    check(istack_pop(stack, NULL) == 0 && istack_count(stack) == 1, "NULL value: pop is 0, removes the top");
    check(istack_peek(stack, &value) == 0 && value == 1, "NULL value: the value below is now on top");
    istack_destroy(stack);
}

/*
 * Full at 8; the 9th push doubles the room to 16 and keeps every value
 *
 * Why: growing is the new part of this homework. The room must stay 8 up
 * to the 8th push (growing too early), become exactly 16 on the 9th, and
 * the 8 old values must survive realloc moving the array.
 */
static void test_grow(void) {
    istack_t *stack = istack_create();

    check(push_run(stack, 1, 8) == 0, "grow: 8 pushes");
    check(istack_count(stack) == 8 && istack_capacity(stack) == 8, "grow: full at 8, room still 8");
    check(istack_push(stack, 9) == 0, "grow: the 9th push");
    check(istack_count(stack) == 9 && istack_capacity(stack) == 16, "grow: room doubled to 16");
    check(pop_run(stack, 9, 9) == 0, "grow: every value kept, last in first out");
    check(istack_capacity(stack) == 16, "grow: the room does not shrink");
    istack_destroy(stack);
}

/*
 * 1000 pushes and pops
 *
 * Why: seven doublings in a row (8 to 1024), each one possibly moving the
 * array. 1024 is the first power of two times 8 that holds 1000 values.
 */
static void test_thousand(void) {
    istack_t *stack = istack_create();

    check(push_run(stack, 0, 1000) == 0, "1000: pushes");
    check(istack_count(stack) == 1000, "1000: count is 1000");
    check(istack_capacity(stack) == 1024, "1000: room is 1024");
    check(pop_run(stack, 999, 1000) == 0, "1000: pops give 999 down to 0");
    check(istack_is_empty(stack) && istack_capacity(stack) == 1024, "1000: empty, room still 1024");
    istack_destroy(stack);
}

/*
 * istack_to_array is bottom first and a copy
 *
 * Why: index 0 must be the first value pushed, and the caller owns the
 * array: writing to it must not reach the stack. 10 values, so that the
 * copy is made from an array that has already grown.
 */
static void test_to_array(void) {
    istack_t *stack = istack_create();
    size_t n = 0;
    int value = UNTOUCHED;
    int wrong = 0;

    push_run(stack, 1, 10);
    int *copy = istack_to_array(stack, &n);
    check(copy != NULL && n == 10, "to_array: an array of 10");
    for (size_t i = 0; copy != NULL && i < n; i++) {
        if (copy[i] != (int)i + 1) {
            wrong++;
        }
    }
    check(wrong == 0, "to_array: bottom first");

    if (copy != NULL) {
        copy[0] = -1;       /* the bottom of the copy */
        copy[9] = -1;       /* the top of the copy */
    }
    check(istack_peek(stack, &value) == 0 && value == 10, "to_array: a copy, the stack's top is unchanged");
    check(istack_count(stack) == 10, "to_array: the stack keeps its values");
    free(copy);             /* the caller owns it */
    check(pop_run(stack, 10, 10) == 0, "to_array: a copy, every value in the stack unchanged");
    istack_destroy(stack);
}

/*
 * istack_to_array with nothing to give
 *
 * Why: NULL and *n = 0 for an empty stack and for NULL; n starts at 7 so
 * that the 0 is seen to be written. With a NULL n there is nowhere to put
 * the number, so it returns NULL (and must not crash).
 */
static void test_to_array_none(void) {
    istack_t *stack = istack_create();
    size_t n = 7;

    check(istack_to_array(stack, &n) == NULL && n == 0, "to_array: empty stack is NULL, *n is 0");
    n = 7;
    check(istack_to_array(NULL, &n) == NULL && n == 0, "to_array: NULL stack is NULL, *n is 0");
    istack_push(stack, 1);
    check(istack_to_array(stack, NULL) == NULL, "to_array: NULL n is NULL");
    istack_destroy(stack);
}

/*
 * NULL arguments
 *
 * Why: every function takes a NULL stack without crashing and gives the
 * value the handout names: -1, -1, -1, 0, true, 0; destroy does nothing.
 */
static void test_null_stack(void) {
    int value = UNTOUCHED;

    check(istack_push(NULL, 1) == -1, "NULL stack: push is -1");
    check(istack_pop(NULL, &value) == -1 && value == UNTOUCHED, "NULL stack: pop is -1, *value unchanged");
    check(istack_peek(NULL, &value) == -1 && value == UNTOUCHED, "NULL stack: peek is -1, *value unchanged");
    check(istack_count(NULL) == 0, "NULL stack: count is 0");
    check(istack_is_empty(NULL), "NULL stack: is empty");
    check(istack_capacity(NULL) == 0, "NULL stack: capacity is 0");
    istack_destroy(NULL);
    check(1, "NULL stack: destroy does nothing");
}

/*
 * Two stacks are independent
 *
 * Why: each stack has its own struct and its own array. A static variable
 * inside istack.c would make them share. One grows, the other does not.
 */
static void test_two_stacks(void) {
    istack_t *first = istack_create();
    istack_t *second = istack_create();
    int value = UNTOUCHED;

    check(first != NULL && second != NULL && first != second, "two stacks: two different stacks");
    push_run(first, 100, 9);        /* first grows to 16 */
    push_run(second, 200, 2);
    check(istack_count(first) == 9 && istack_count(second) == 2, "two stacks: each has its own count");
    check(istack_capacity(first) == 16 && istack_capacity(second) == 8, "two stacks: only one grew");
    check(istack_peek(second, &value) == 0 && value == 201, "two stacks: second's top is its own");
    check(pop_run(first, 108, 9) == 0, "two stacks: first has its own values");
    check(pop_run(second, 201, 2) == 0, "two stacks: second has its own values");
    istack_destroy(first);
    istack_destroy(second);
}

/*
 * Destroying a stack that is not empty
 *
 * Why: destroy frees the array with whatever it holds. Nothing can be
 * checked afterwards without using freed memory, so the proof is make
 * memcheck: it reports a leak if either block is left.
 */
static void test_destroy_not_empty(void) {
    istack_t *stack = istack_create();

    push_run(stack, 1, 20);         /* grown twice: 8, 16, 32 */
    check(istack_count(stack) == 20 && istack_capacity(stack) == 32, "destroy: a stack of 20 with room for 32");
    istack_destroy(stack);
    check(1, "destroy: a stack that is not empty (make memcheck finds a leak)");
}

int main(void) {
    test_create();
    test_empty();
    test_lifo();
    test_null_value();
    test_grow();
    test_thousand();
    test_to_array();
    test_to_array_none();
    test_null_stack();
    test_two_stacks();
    test_destroy_not_empty();

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed > 0 ? 1 : 0;
}
