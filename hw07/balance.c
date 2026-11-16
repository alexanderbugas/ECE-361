/*
 * balance.c: the bracket checker (HW7 Part 2)
 *
 * Usage:   ./balance < file
 *
 * Reads standard input one character at a time. It pushes each ( [ { onto
 * an istack and pops for each ) ] }. Every bracket counts, also in comments
 * and strings. It stops at the first error and prints exactly one line:
 *
 *   balanced: 6 pairs, deepest 3                    exit status 0
 *   line 1, column 8: found ')', expected ']'       exit status 1
 *   line 1, column 12: found ')', nothing open      exit status 1
 *   end of input: 2 still open, innermost '('       exit status 1
 *
 * Lines and columns count from 1. If memory runs out it prints a message on
 * stderr and exits with status 2.
 */

#include <stdio.h>
#include <stdbool.h>
#include "istack.h"

/* the exit status of balance */
#define STATUS_BALANCED   0     /* every bracket has its partner */
#define STATUS_UNBALANCED 1     /* one of the three bracket errors */
#define STATUS_NO_MEMORY  2     /* the stack could not be made or could not grow */

/* true for the three brackets that open */
static bool is_opener(int character) {
    return character == '(' || character == '[' || character == '{';
}

/* true for the three brackets that close */
static bool is_closer(int character) {
    return character == ')' || character == ']' || character == '}';
}

/* the bracket that closes opener; assumes is_opener(opener) */
static int closer_of(int opener) {
    if (opener == '(') {
        return ')';
    }
    if (opener == '[') {
        return ']';
    }
    return '}';
}

/* prints the out-of-memory message; returns the exit status for it */
static int no_memory(void) {
    fprintf(stderr, "balance: out of memory\n");
    return STATUS_NO_MEMORY;
}

/* matches the closer found at line, column with the innermost open bracket,
   and removes that bracket from the stack. Returns true if they are
   partners; otherwise prints the error line and returns false */
static bool close_bracket(istack_t *stack, int closer, long line, long column) {
    int opener;

    if (istack_pop(stack, &opener) != 0) {          /* the stack is empty */
        printf("line %ld, column %ld: found '%c', nothing open\n", line, column, closer);
        return false;
    }
    if (closer != closer_of(opener)) {              /* the wrong kind of bracket */
        printf("line %ld, column %ld: found '%c', expected '%c'\n", line, column, closer, closer_of(opener));
        return false;
    }
    return true;
}

/* called at the end of input: prints the last line and returns the exit
   status. Brackets still on the stack were never closed */
static int end_of_input(const istack_t *stack, size_t pairs, size_t deepest) {
    int innermost;

    if (istack_peek(stack, &innermost) == 0) {      /* something is still open */
        printf("end of input: %zu still open, innermost '%c'\n", istack_count(stack), innermost);
        return STATUS_UNBALANCED;
    }
    printf("balanced: %zu pairs, deepest %zu\n", pairs, deepest);
    return STATUS_BALANCED;
}

/* reads standard input to its end or to the first error, and prints the
   one line. Returns the exit status. Assumes stack is a new, empty stack */
static int check_input(istack_t *stack) {
    long line = 1;                  /* the line of the character just read */
    long column = 0;                /* its column; 0 before the first one on a line */
    size_t pairs = 0;               /* brackets closed by their partner so far */
    size_t deepest = 0;             /* the most brackets open at once so far */
    int character;                  /* int, not char: EOF is not a character */

    while ((character = getchar()) != EOF) {
        column++;
        if (is_opener(character)) {
            if (istack_push(stack, character) != 0) {
                return no_memory();
            }
            if (istack_count(stack) > deepest) {
                deepest = istack_count(stack);
            }
        } else if (is_closer(character)) {
            if (!close_bracket(stack, character, line, column)) {
                return STATUS_UNBALANCED;
            }
            pairs++;
        } else if (character == '\n') {     /* the next character starts a line */
            line++;
            column = 0;
        }
    }
    return end_of_input(stack, pairs, deepest);
}

/* one way in and one way out, so that the stack is destroyed on every path */
int main(void) {
    istack_t *stack = istack_create();
    if (stack == NULL) {
        return no_memory();         /* nothing to destroy */
    }

    int status = check_input(stack);

    istack_destroy(stack);
    return status;
}
