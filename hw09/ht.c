#include <stdlib.h>
#include <stddef.h>
#include "ht.h"

struct node {                            /* one key in a chain: complete only in this file */
    int key;
    size_t count;                        /* how many times key was added */
    struct node *next;                   /* the next node in the same bucket; NULL at the end */
};

struct ht {                              /* completes ht_t from ht.h; no typedef here */
    size_t nbuckets;                     /* how many buckets; never 0 */
    struct node **buckets;               /* nbuckets chain heads; NULL is an empty chain */
    size_t size;                         /* number of different keys */
};

ht_t   *ht_create(size_t nbuckets) {                 /* a new, empty table; NULL on 0 buckets or no memory */
    
    if (nbuckets == 0) {                            /* 0 buckets: no table */
        return NULL;
    }

    ht_t *t = malloc(sizeof *t);                    /* the table struct itself */
    
    if (t == NULL) {                                /* malloc failed */
        return NULL;                                /* nothing allocated yet, nothing to free */
    }
    t->nbuckets = nbuckets;                         /* kept for key % nbuckets */
    t->size = 0;                                    /* no keys yet */
    t->buckets = calloc(nbuckets, sizeof *t->buckets); /* calloc zeroes: every chain head starts NULL */
    if (t->buckets == NULL) {                       /* calloc failed */
        free(t);                                    /* undo the malloc, so nothing leaks */
        return NULL;
    }
    return t;                                       /* every bucket an empty chain */

}

void    ht_destroy(ht_t *t) {                        /* frees every node, the bucket array, and the table */

    if (t == NULL) {                                /* NULL does nothing */
        return;
    }

    for (size_t i = 0; i < t->nbuckets; i++) {         /* every bucket */
        struct node *n = t->buckets[i];             /* start at the head of this chain */
        while (n != NULL) {                         /* every node in this chain */
            struct node *next = n->next;            /* save the link before freeing */
            free(n);                                /* the node itself */
            n = next;                               /* move to the saved next node */
        }
    }
    free(t->buckets);                               /* the array of chain heads */
    free(t);                                        /* the table struct, last */
}

int     ht_add(ht_t *t, int key) {                   /* counts one more of key; 0, or -1 and the table unchanged */
    if (t == NULL) {                                /* no table: nothing to change */
        return -1;
    }

    size_t bucket = (size_t)key % t->nbuckets;      /* keys are never negative, so the cast is safe */
    for (struct node *n = t->buckets[bucket]; n != NULL; n = n->next) { /* walk this chain */
        if (n->key == key) {                        /* key already here */
            n->count++;                             /* one more of it */
            return 0;
        }
    }

    struct node *new_node = malloc(sizeof *new_node); /* key is new: one node for it */
    if (new_node == NULL) {                         /* malloc failed before anything changed, */
        return -1;                                  /* so the table is unchanged */
    }
    new_node->key = key;
    new_node->count = 1;                            /* added once so far */
    new_node->next = t->buckets[bucket];            /* old head goes behind the new node */
    t->buckets[bucket] = new_node;                  /* new node is now the front of the chain */
    t->size++;                                      /* one more different key */
    return 0;
}

size_t  ht_count(const ht_t *t, int key) {           /* how many times key was added; 0 if never or NULL */
    if (t == NULL) {                                /* no table: nothing to count */
        return 0;
    }
    size_t bucket = (size_t)key % t->nbuckets;      /* keys are never negative, so the cast is safe */
    for (struct node *n = t->buckets[bucket]; n != NULL; n = n->next) { /* walk this chain */
        if (n->key == key) {                        /* key found */
            return n->count;                        /* return how many times it was added */
        }
    }
    return 0;
}

size_t  ht_size(const ht_t *t) {                     /* how many different keys are in the table; 0 if NULL */
    if (t == NULL) {                                /* no table: nothing to count */
        return 0;
    }
    return t->size;
}

size_t  ht_longest_chain(const ht_t *t) {            /* how many nodes are in the longest chain; 0 if NULL */
    if (t == NULL) {                                /* no table: nothing to count */
        return 0;
    }
    size_t max = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t count = 0;
        for (struct node *n = t->buckets[i]; n != NULL; n = n->next) {
            count++;
        }
        if (count > max) {
            max = count;
        }
    }
    return max;
}