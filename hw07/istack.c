#include <stdlib.h>     /* malloc, realloc, free */
#include "istack.h"

/* a stack of int in one array on the heap; the caller uses it only
   through istack.h. This is the only place struct istack is completed. */
struct istack {
    int *values;            /* the array on the heap; values[0] is the bottom */
    size_t count;           /* values held; the top is values[count - 1] */
    size_t capacity;        /* values the array has room for right now */
};

/* a new, empty stack with room for ISTACK_START values; NULL if memory
   runs out */
istack_t *istack_create(void) {
    istack_t *stack = malloc(sizeof *stack);                        /* block 1: the struct */
    if (stack == NULL) {
        return NULL;
    }

    stack->values = malloc(ISTACK_START * sizeof *stack->values);   /* block 2: the array */
    if (stack->values == NULL) {
        free(stack);                                                /* give block 1 back: nothing leaked */
        return NULL;
    }

    stack->count = 0;
    stack->capacity = ISTACK_START;
    return stack;
}

/* frees the stack and everything it holds; NULL does nothing */
void istack_destroy(istack_t *stack) {
    if (stack == NULL) {
        return;
    }
    free(stack->values);   /* the array first: stack holds the only pointer to it */
    free(stack);
}

/* doubles the room. Returns 0, or -1 if memory runs out: then the stack
   is unchanged */
static int grow(istack_t *stack) {
    size_t double_stack = 2 * stack->capacity;
    int *bigger = realloc(stack->values, double_stack * sizeof *bigger);   /* into a second pointer */
    if (bigger == NULL) {
        return -1;                                                         /* stack->values is still valid */
    }

    stack->values = bigger;                                                /* realloc may have moved the array */
    stack->capacity = double_stack;
    return 0;
}

/* pushes value, growing first if the stack is full; 0, or -1 */
int istack_push(istack_t *stack, int value) {
    if (stack == NULL) {
        return -1;
    }
    if (stack->count == stack->capacity && grow(stack) != 0) {   /* full, and no more memory */
        return -1;
    }

    stack->values[stack->count] = value;                         /* the first free slot */
    stack->count++;
    return 0;
}

/* the top value into *value, and removes it; 0, or -1 */
int istack_pop(istack_t *stack, int *value) {
    if (stack == NULL || stack->count == 0) {
        return -1;    /* *value is not touched */
    }
    if (value != NULL) {
        *value = stack->values[stack->count - 1];
    }
    stack->count--;   /* the room stays: it never shrinks */
    return 0;
}

/* the top value into *value; the stack is not changed; 0, or -1 */
int istack_peek(const istack_t *stack, int *value) {
    if (stack == NULL || stack->count == 0) {
        return -1;   /* *value is not touched */
    }
    if (value != NULL) {
        *value = stack->values[stack->count - 1];
    }
    return 0;
}

/* the number of values held; 0 for NULL */
size_t istack_count(const istack_t *stack) {
    if (stack == NULL) {
        return 0;
    }
    return stack->count;
}

/* true if the stack holds no values; true for NULL */
bool istack_is_empty(const istack_t *stack) {
    return stack == NULL || stack->count == 0;
}

/* the room right now, in values; 0 for NULL */
size_t istack_capacity(const istack_t *stack) {
    if (stack == NULL) {
        return 0;
    }
    return stack->capacity;
}

/* a new array of the values, bottom first, and their number in *n; the
   caller frees it. NULL if n is NULL; NULL and *n = 0 if stack is NULL or
   empty, or memory runs out */
int *istack_to_array(const istack_t *stack, size_t *n) {
    if (n == NULL) {
        return NULL;
    }
    *n = 0;                           /* the answer for every failure below */
    if (stack == NULL || stack->count == 0) {
        return NULL;
    }

    int *copy = malloc(stack->count * sizeof *copy);
    if (copy == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < stack->count; i++) {
        copy[i] = stack->values[i];   /* index 0 is the bottom */
    }

    *n = stack->count;
    return copy;
}
