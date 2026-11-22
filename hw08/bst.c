#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "bst.h"

struct node {                      /* one node: complete only in this file */
    int key;
    struct node *left;                 /* keys smaller than key */
    struct node *right;                /* keys equal to or larger than key */
};

struct bst {                       /* completes bst_t from bst.h; no typedef here */
    struct node *root;                 /* NULL when the tree is empty */
};

bst_t  *bst_create(void){ /*a new, empty tree; NULL if memory runs out*/
    bst_t *t = malloc(sizeof(bst_t));
    if (t == NULL) {
        return NULL;
    }
    t->root = NULL;
    return t;
}

void    bst_destroy(bst_t *t) {                 /* new: the original never frees anything */
    if (t == NULL) {                            /* NULL does nothing */
        return;
    }
    while (t->root != NULL) {                   /* until every node is freed */
        struct node *node = t->root;            /* the current root */
        if (node->left == NULL) {               /* nothing on the left to lose */
            t->root = node->right;              /* save the right side first */
            free(node);                         /* then free this one node */
        } else {                                /* rotate the left child up */
            t->root = node->left;               /* left child becomes the root */
            node->left = t->root->right;        /* its right subtree moves under node */
            t->root->right = node;              /* node goes below it, on the right */
        }
    }
    free(t);                                    /* the struct bst itself, last */
}

int     bst_insert(bst_t *t, int key) { /*adds keys; smallest left, all others right, equal key kept
                                         0 or -1 if t is NULL. If memory runs out the tree is unchanged*/
    if (t == NULL) {
        return -1;
    }

    struct node *temp_node = malloc(sizeof(struct node));
    if (temp_node == NULL) {
        return -1;
    }

    temp_node->key = key;
    temp_node->left = temp_node->right = NULL;
    if (t->root == NULL) {
        t->root = temp_node;
        return 0;                               /* done: the new node is the whole tree */
    }
    struct node *current = t->root;             /* from the original's insert: walks down */
    struct node *parent;                        /* the node current came from */
    while (1) {                                 /* ends by a return inside */
        parent = current;
        if (key < parent->key) {                /* go left */
            current = current->left;
            if (current == NULL) {              /* empty spot: insert to the left */
                parent->left = temp_node;
                return 0;
            }
        } else {                                /* go right, equal keys too */
            current = current->right;
            if (current == NULL) {              /* empty spot: insert to the right */
                parent->right = temp_node;
                return 0;
            }
        }
    }
}

bool    bst_contains(const bst_t *t, int key, size_t *visits){ /*original's search, without printing:
                                                                 whether the key was found in tree.
                                                                If visits != NULL, *visits is number of
                                                                nodes compared, found or not. For a NULL t:
                                                                false, 0 visits*/
    if (visits != NULL) {                       /* 0 visits until a node is compared */
        *visits = 0;
    }
    if (t == NULL) {                            /* no tree: false, 0 visits */
        return false;
    }
    struct node *current = t->root;             /* from the original's search, loop and all */
    if (current == NULL) {                      /* fix: empty tree, no node to compare */
        return false;                           /* *visits is already 0 */
    }
    size_t count = 1;                           /* the root is the first node compared */
    while (current->key != key) {               /* compare current with key */
        if (current->key > key) {               /* key is smaller: go left */
            current = current->left;
        } else {                                /* key is equal or larger: go right */
            current = current->right;
        }
        if (current == NULL) {                  /* not found */
            if (visits != NULL) {
                *visits = count;
            }
            return false;
        }
        count++;                                /* one more node to compare */
    }
    if (visits != NULL) {                       /* found */
        *visits = count;
    }
    return true;
}

size_t  bst_size(const bst_t *t) { /*the number of kkeys; the number of nodes on the longest path from the*/
    if (t == NULL || t->root == NULL) {         /* new: NULL or empty tree has 0 keys */
        return 0;
    }
    struct bst left = { t->root->left };        /* left subtree, wrapped as a tree */
    struct bst right = { t->root->right };      /* right subtree, wrapped as a tree */
    return 1 + bst_size(&left) + bst_size(&right);  /* the root, plus both sides */
}

size_t  bst_height(const bst_t *t) { /*root down (empty:0, one node: 1). for NULL: 0.*/
    if (t == NULL || t->root == NULL) {         /* new: NULL or empty tree has height 0 */
        return 0;
    }
    struct bst left = { t->root->left };        /* left subtree, wrapped as a tree */
    struct bst right = { t->root->right };      /* right subtree, wrapped as a tree */
    size_t left_height = bst_height(&left);
    size_t right_height = bst_height(&right);
    if (left_height > right_height) {           /* the root, plus the taller side */
        return 1 + left_height;
    }
    return 1 + right_height;
}