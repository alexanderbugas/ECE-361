/*
 * treestats.c: what insertion order does to a tree (HW8 Part 3)
 *
 * ./treestats < file reads integers until the end of the input, inserts them
 * in that order, and prints one line:
 *   n 7, height 3                  exit status 0
 *   empty tree                     exit status 0
 *   not a number after 4 values    exit status 1
 */

#include <stdio.h>
#include "bst.h"

/* reads integers from stdin and inserts each one into tree, in order;
   *count is how many were inserted.
   returns 0 at the end of input, 1 if something is not a number,
   -1 if memory runs out */
static int insert_all(bst_t *tree, size_t *count) {
    int key;

    *count = 0;
    while (1) {                                 /* ends by a return inside */
        int read = scanf("%d", &key);           /* 1: a number, 0: not a number, EOF: the end */
        if (read == EOF) {                      /* end of input: every number is in */
            return 0;
        }
        if (read == 0) {                        /* the next text is not a number */
            return 1;
        }
        if (bst_insert(tree, key) != 0) {       /* out of memory */
            return -1;
        }
        (*count)++;                             /* one more value inserted */
    }
}

int main(void) {
    bst_t *tree = bst_create();
    size_t count;

    if (tree == NULL) {                         /* out of memory before any input */
        fprintf(stderr, "treestats: out of memory\n");
        return 1;
    }
    int result = insert_all(tree, &count);
    if (result == 1) {
        printf("not a number after %zu values\n", count);
    } else if (result == -1) {
        fprintf(stderr, "treestats: out of memory\n");
    } else if (count == 0) {
        printf("empty tree\n");
    } else {
        printf("n %zu, height %zu\n", bst_size(tree), bst_height(tree));
    }
    bst_destroy(tree);                          /* every path frees the tree */
    return result == 0 ? 0 : 1;                 /* 0 only if every value was read */
}
