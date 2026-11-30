#ifndef HT_H
#define HT_H

#include <stddef.h>

typedef struct ht ht_t;                                     /* opaque */

ht_t   *ht_create(size_t nbuckets);                         /* a new, empty table, every bucket an empty chain
                                                               takes:   nbuckets, how many buckets
                                                               assumes: nothing
                                                               returns: the new table; NULL if nbuckets is 0
                                                                        or memory runs out (nothing leaked) */
void    ht_destroy(ht_t *t);                                /* frees every node, the bucket array, and the table
                                                               takes:   t, a table from ht_create, or NULL
                                                               assumes: t is not used again after this call
                                                               returns: nothing; NULL does nothing */
int     ht_add(ht_t *t, int key);                           /* counts one more of key, in bucket key % nbuckets;
                                                               a key already in that chain: its count goes up by 1;
                                                               a new key: a new node with count 1, at the front
                                                               takes:   t, a table from ht_create, or NULL; key
                                                               assumes: key is never negative
                                                               returns: 0; -1 if t is NULL or memory runs out,
                                                                        and then the table is unchanged */
size_t  ht_count(const ht_t *t, int key);                   /* how many times key was added
                                                               takes:   t, a table from ht_create, or NULL; key
                                                               assumes: key is never negative
                                                               returns: the count; 0 if never added, or if t is NULL */
size_t  ht_size(const ht_t *t);                             /* the number of different keys
                                                               takes:   t, a table from ht_create, or NULL
                                                               assumes: nothing
                                                               returns: the number of nodes in all chains; 0 for NULL */
size_t  ht_longest_chain(const ht_t *t);                    /* the number of nodes in the longest chain
                                                               takes:   t, a table from ht_create, or NULL
                                                               assumes: nothing
                                                               returns: the longest chain's length; 0 for an
                                                                        empty table or NULL */

#endif
