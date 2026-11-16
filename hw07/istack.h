/*
 * istack: a stack of int that grows as it fills. It starts with room for
 * ISTACK_START values and doubles when full; the room never shrinks.
 */
#ifndef ISTACK_H
#define ISTACK_H

#include <stddef.h>                                          /* size_t */
#include <stdbool.h>                                         /* bool */

#define ISTACK_START 8                                       /* room at first; doubles when full */

typedef struct istack istack_t;                              /* opaque */

istack_t *istack_create(void);                               /* takes:   nothing */
                                                             /* returns: a new, empty stack with room for ISTACK_START values; */
                                                             /*          NULL if memory runs out (and nothing leaked) */
                                                             /* assumes: the caller gives it back with istack_destroy */

void istack_destroy(istack_t *stack);                        /* takes:   stack, a stack from istack_create, or NULL */
                                                             /* returns: nothing; frees the stack and everything it holds; */
                                                             /*          NULL does nothing */
                                                             /* assumes: stack is not used again and is not destroyed twice */

int istack_push(istack_t *stack, int value);                 /* takes:   stack, a stack; value, the value to push */
                                                             /* returns: 0; if the stack is full, first doubles the room; */
                                                             /*          -1 if stack is NULL or memory runs out: then the */
                                                             /*          stack is unchanged */
                                                             /* assumes: nothing */

int istack_pop(istack_t *stack, int *value);                 /* takes:   stack, a stack; value, where the top value goes */
                                                             /*          (may be NULL) */
                                                             /* returns: 0, with the top value in *value and removed from */
                                                             /*          the stack; -1 if stack is NULL or empty: then */
                                                             /*          *value is unchanged */
                                                             /* assumes: nothing */

int istack_peek(const istack_t *stack, int *value);          /* takes:   stack, a stack; value, where the top value goes */
                                                             /*          (may be NULL) */
                                                             /* returns: 0, with the top value in *value; the stack is not */
                                                             /*          changed; -1 if stack is NULL or empty: then *value */
                                                             /*          is unchanged */
                                                             /* assumes: nothing */

size_t istack_count(const istack_t *stack);                  /* takes:   stack, a stack */
                                                             /* returns: the number of values held; 0 for NULL */
                                                             /* assumes: nothing */

bool istack_is_empty(const istack_t *stack);                 /* takes:   stack, a stack */
                                                             /* returns: true if the stack holds no values; true for NULL */
                                                             /* assumes: nothing */

size_t istack_capacity(const istack_t *stack);               /* takes:   stack, a stack */
                                                             /* returns: the room right now, in values; 0 for NULL */
                                                             /* assumes: nothing */

int *istack_to_array(const istack_t *stack, size_t *n);      /* takes:   stack, a stack; n, where the number of values goes */
                                                             /* returns: a new array of the values, bottom first, and their */
                                                             /*          number in *n; NULL and *n = 0 if stack is NULL or */
                                                             /*          empty, or memory runs out; NULL if n is NULL */
                                                             /* assumes: the caller owns the array and frees it */

#endif /* ISTACK_H */
