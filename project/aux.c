#include <stdlib.h>     /* malloc, realloc, free */
#include "aux.h"

/* hw07/istack.c's stack, holding history notes instead of ints. Until a note
   is overwritten, notes[0] is the bottom, as in istack. Once one is, the
   array is used as a circle: the bottom moves up one slot per overwrite, and
   the note i places above the bottom is notes[(bottom + i) % capacity].
   This is the only place struct aux is completed. */
struct aux {
    aux_note_t *notes;      /* the array on the heap */
    size_t bottom;          /* where the oldest note is; 0 until an overwrite */
    size_t count;           /* notes held */
    size_t capacity;        /* notes the array has room for right now */
    size_t max;             /* the most room allowed; 0 for no limit */
    bool overwrote;         /* true once a note has been overwritten */
};

/* a new, empty stack with room for AUX_START notes; NULL if memory runs out */
aux_t *aux_create(size_t max) {
    aux_t *stack = malloc(sizeof *stack);                       /* block 1: the struct */
    if (stack == NULL) {
        return NULL;
    }

    stack->notes = malloc(AUX_START * sizeof *stack->notes);    /* block 2: the array */
    if (stack->notes == NULL) {
        free(stack);                                            /* give block 1 back: nothing leaked */
        return NULL;
    }

    stack->bottom = 0;
    stack->count = 0;
    stack->capacity = AUX_START;
    stack->max = max;
    stack->overwrote = false;
    return stack;
}

/* frees the stack and every note; NULL does nothing */
void aux_destroy(aux_t *stack) {
    if (stack == NULL) {
        return;
    }
    free(stack->notes);     /* the array first: stack holds the only pointer to it */
    free(stack);
}

/* doubles the room. Returns 0, or -1 if the maximum or memory stops it:
   then the stack is unchanged */
static int grow(aux_t *stack) {
    size_t double_stack = 2 * stack->capacity;
    if (stack->max != 0 && double_stack > stack->max) {                     /* past the maximum */
        return -1;
    }
    aux_note_t *bigger = realloc(stack->notes, double_stack * sizeof *bigger); /* into a second pointer */
    if (bigger == NULL) {
        return -1;                                                          /* stack->notes is still valid */
    }

    stack->notes = bigger;                                                  /* realloc may have moved the array */
    stack->capacity = double_stack;
    return 0;
}

/* the slot of the note i places above the bottom */
static size_t slot(const aux_t *stack, size_t i) {
    return (stack->bottom + i) % stack->capacity;
}

/* pushes a copy of note. Full: doubles first, or, if it cannot, overwrites
   the oldest note; 0, 1 for an overwrite, or -1 */
int aux_push(aux_t *stack, const aux_note_t *note) {
    if (stack == NULL || note == NULL) {
        return -1;
    }

    bool full = stack->count == stack->capacity;
    if (full && (stack->overwrote || grow(stack) != 0)) {      /* once circular, it never grows: realloc
                                                                   would break the circle's order */
        stack->notes[stack->bottom] = *note;                    /* the oldest note's slot becomes the top */
        stack->bottom = (stack->bottom + 1) % stack->capacity;  /* the next oldest is the new bottom */
        stack->overwrote = true;
        return 1;
    }

    stack->notes[slot(stack, stack->count)] = *note;            /* the first free slot */
    stack->count++;
    return 0;
}

/* the top note into *note, and removes it; 0, or -1 */
int aux_pop(aux_t *stack, aux_note_t *note) {
    if (stack == NULL || stack->count == 0) {
        return -1;          /* *note is not touched */
    }
    if (note != NULL) {
        *note = stack->notes[slot(stack, stack->count - 1)];
    }
    stack->count--;         /* the room stays: it never shrinks */
    return 0;
}

/* the top note into *note; the stack is not changed; 0, or -1 */
int aux_peek(const aux_t *stack, aux_note_t *note) {
    if (stack == NULL || stack->count == 0) {
        return -1;          /* *note is not touched */
    }
    if (note != NULL) {
        *note = stack->notes[slot(stack, stack->count - 1)];
    }
    return 0;
}

/* the number of notes held; 0 for NULL */
size_t aux_count(const aux_t *stack) {
    if (stack == NULL) {
        return 0;
    }
    return stack->count;
}

/* true if no notes are held; true for NULL */
bool aux_is_empty(const aux_t *stack) {
    return stack == NULL || stack->count == 0;
}

/* the room right now, in notes; 0 for NULL */
size_t aux_capacity(const aux_t *stack) {
    if (stack == NULL) {
        return 0;
    }
    return stack->capacity;
}

/* true once any note has been overwritten; false for NULL */
bool aux_overwrote(const aux_t *stack) {
    return stack != NULL && stack->overwrote;
}
