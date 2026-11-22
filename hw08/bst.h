#ifndef BST_H
#define BST_H

#include <stddef.h>
#include <stdbool.h>

typedef struct bst bst_t;          
/* opaque */ 
bst_t  *bst_create(void);                                      /* a new, empty tree
                                                                  takes:   nothing
                                                                  assumes: nothing
                                                                  returns: the new tree; NULL if memory runs out */
void    bst_destroy(bst_t *t);                                 /* frees every node and the tree; NULL does nothing
                                                                  takes:   t, a tree from bst_create, or NULL
                                                                  assumes: t is not used again after this call
                                                                  returns: nothing */
int     bst_insert(bst_t *t, int key);                         /* adds key; smaller keys go left, all others right,
                                                                  so an equal key is kept, to the right
                                                                  takes:   t, a tree from bst_create, or NULL; key, any int
                                                                  assumes: nothing about key; duplicates are allowed
                                                                  returns: 0; -1 if t is NULL or memory runs out,
                                                                           and then the tree is unchanged */
bool    bst_contains(const bst_t *t, int key, size_t *visits); /* original's search, without printing
                                                                  takes:   t, a tree from bst_create, or NULL; key, any int;
                                                                           visits, where to store the count, or NULL
                                                                  assumes: visits is NULL or points to a size_t
                                                                  returns: whether key is in the tree; if visits != NULL,
                                                                           *visits is the number of nodes compared, found
                                                                           or not; for a NULL t: false, 0 visits */
size_t  bst_size(const bst_t *t);                              /* the number of keys
                                                                  takes:   t, a tree from bst_create, or NULL
                                                                  assumes: nothing
                                                                  returns: the number of keys; for NULL: 0 */
size_t  bst_height(const bst_t *t);                            /* the number of nodes on the longest path from the root down
                                                                  takes:   t, a tree from bst_create, or NULL
                                                                  assumes: nothing
                                                                  returns: the height (empty: 0, one node: 1); for NULL: 0 */

#endif
