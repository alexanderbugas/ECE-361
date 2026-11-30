/*
 * aux: a stack of the vent's event history, most recent on top: every vent
 * movement and storm event, with its tick. It starts with room for
 * AUX_START notes and doubles when full, as hw07/istack does. When it
 * cannot grow (memory runs out, or it reached the maximum given to
 * aux_create), it overwrites its oldest note. main prints the last 5 notes
 * on exit.
 */
#ifndef AUX_H
#define AUX_H

#include <stddef.h>                                          /* size_t */
#include <stdbool.h>                                         /* bool */
#include <time.h>                                            /* time_t */
#include "fsm.h"                                             /* action_t, event_t, state_t */

#define AUX_START 8                                          /* room at first; doubles when full */

typedef struct {                                             /* one history note */
    time_t when;                                             /* the tick's timestamp */
    action_t action;                                         /* what happened: START_OPEN, STOP, STORM, ... */
    event_t cause;                                           /* why: the event that caused it */
    state_t next;                                            /* the state after it */
} aux_note_t;

typedef struct aux aux_t;                                    /* opaque */

aux_t *aux_create(size_t max);                               /* takes:   max, the most notes it may hold; 0 for no limit */
                                                             /* returns: a new, empty stack with room for AUX_START notes; */
                                                             /*          NULL if memory runs out (and nothing leaked) */
                                                             /* assumes: max is 0 or at least AUX_START; the room only */
                                                             /*          doubles while it stays at or below max */

void aux_destroy(aux_t *stack);                              /* takes:   stack, a stack from aux_create, or NULL */
                                                             /* returns: nothing; frees the stack and every note; */
                                                             /*          NULL does nothing */
                                                             /* assumes: stack is not used again afterwards */

int aux_push(aux_t *stack, const aux_note_t *note);          /* takes:   stack, a stack; note, the note to copy in */
                                                             /* returns: 0; 1 if the stack could not grow, so the oldest */
                                                             /*          note was overwritten; -1 if stack or note is */
                                                             /*          NULL: then nothing changes */
                                                             /* assumes: nothing */

int aux_pop(aux_t *stack, aux_note_t *note);                 /* takes:   stack, a stack; note, where the top note goes, */
                                                             /*          or NULL */
                                                             /* returns: 0, with the top note in *note and removed; */
                                                             /*          -1 if stack is NULL or empty: *note unchanged */
                                                             /* assumes: nothing */

int aux_peek(const aux_t *stack, aux_note_t *note);          /* takes:   stack, a stack; note, where the top note goes, */
                                                             /*          or NULL */
                                                             /* returns: 0, with the top note in *note; the stack is not */
                                                             /*          changed; -1 if stack is NULL or empty */
                                                             /* assumes: nothing */

size_t aux_count(const aux_t *stack);                        /* returns: the number of notes held; 0 for NULL */

bool aux_is_empty(const aux_t *stack);                       /* returns: true if no notes are held; true for NULL */

size_t aux_capacity(const aux_t *stack);                     /* returns: the room right now, in notes; 0 for NULL */

bool aux_overwrote(const aux_t *stack);                      /* returns: true once any note has been overwritten; */
                                                             /*          false for NULL */

#endif /* AUX_H */
