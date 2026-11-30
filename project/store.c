#include <math.h>       /* floorf */
#include <stdlib.h>     /* malloc, free */
#include "store.h"

/* keeps every record in a binary search tree, ordered by key; the caller uses
   it only through store.h. One node per key (0.5 C step), holding a list of
   its records in the order they arrived (SPEC.md, "The store": option A).
   Insert, find and destroy follow hw08/bst.c; the list follows hw07's rule of
   giving back the first block when the second cannot be had. */

struct entry {                         /* one record in a node's list */
    record_t record;
    struct entry *next;                /* the next record with this key, by tick; NULL at the end */
};

struct node {                          /* one 0.5 C step */
    int key;                           /* store_key of every record in the list, worked out once */
    struct entry *first;               /* the oldest record with this key */
    struct entry *last;                /* the newest: appending is one step, not a walk down the list */
    struct node *left;                 /* smaller keys */
    struct node *right;                /* larger keys */
};

struct store {                         /* completes store_t from store.h */
    struct node *root;                 /* NULL when the store is empty */
    int count;                         /* records, not nodes */
};

/* the 0.5 C step of a temperature; floorf rounds down below 0 as well */
int store_key(float temp_c) {
    return (int)floorf(temp_c * 2.0f);
}

/* compare the keys, not the temperatures: 21.2 and 21.4 are equal */
int record_compare(const record_t *a, const record_t *b) {
    int ka = store_key(a->reading.temp_c);
    int kb = store_key(b->reading.temp_c);

    return (ka > kb) - (ka < kb);       /* -1, 0 or 1 */
}

/* a new, empty store; NULL if memory runs out (hw08 bst_create) */
store_t *store_create(void) {
    store_t *s = malloc(sizeof *s);
    if (s == NULL) {
        return NULL;
    }
    s->root = NULL;
    s->count = 0;
    return s;
}

/* frees one node's list of records */
static void free_list(struct entry *entry) {
    while (entry != NULL) {
        struct entry *next = entry->next;   /* save the link before freeing */
        free(entry);
        entry = next;
    }
}

/* frees every node, every record, and the store; NULL does nothing.
   hw08's rotate-and-free loop: no recursion and no extra memory */
void store_destroy(store_t *s) {
    if (s == NULL) {
        return;
    }
    while (s->root != NULL) {                   /* until every node is freed */
        struct node *node = s->root;            /* the current root */
        if (node->left == NULL) {               /* nothing on the left to lose */
            s->root = node->right;              /* save the right side first */
            free_list(node->first);             /* this key's records */
            free(node);                         /* then the node itself */
        } else {                                /* rotate the left child up */
            struct node *child = node->left;    /* saved first: the next lines change node->left */
            node->left = child->right;          /* its right subtree moves under node */
            child->right = node;                /* node goes below it, on the right */
            s->root = child;                    /* the left child becomes the root */
        }
    }
    free(s);                                    /* the struct store itself, last */
}

/* adds a copy of r: to its key's list, or in a new node. The entry is
   allocated before anything changes, so a failure leaves the store as it was */
int store_insert(store_t *s, const record_t *r) {
    if (s == NULL || r == NULL) {
        return -1;
    }

    struct entry *entry = malloc(sizeof *entry);            /* block 1: the record's copy */
    if (entry == NULL) {
        return -1;
    }
    entry->record = *r;
    entry->next = NULL;                                     /* it goes at the end of a list */

    int key = store_key(r->reading.temp_c);
    struct node *current = s->root;                         /* walks down: one path, a loop as in hw08 */
    struct node *parent = NULL;                             /* the node current came from */
    while (current != NULL && current->key != key) {
        parent = current;
        current = key < current->key ? current->left : current->right;
    }

    if (current != NULL) {                                  /* the key has a node: append to its list */
        current->last->next = entry;
        current->last = entry;                              /* equal keys stay in tick order */
        s->count++;
        return 0;
    }

    struct node *node = malloc(sizeof *node);               /* a new key: block 2, the node */
    if (node == NULL) {
        free(entry);                                        /* give block 1 back: nothing changed */
        return -1;
    }
    node->key = key;
    node->first = node->last = entry;                       /* a list of one */
    node->left = node->right = NULL;
    if (parent == NULL) {                                   /* the tree was empty */
        s->root = node;
    } else if (key < parent->key) {                         /* the empty spot the walk ended in */
        parent->left = node;
    } else {
        parent->right = node;
    }
    s->count++;
    return 0;
}

/* every record with this key: one path down to its node, then its list */
int store_find(const store_t *s, int key, store_visit_t visit, void *ctx) {
    if (s == NULL) {
        return 0;
    }

    const struct node *node = s->root;
    while (node != NULL && node->key != key) {              /* as hw08 bst_contains */
        node = key < node->key ? node->left : node->right;
    }
    if (node == NULL) {                                     /* no node: no record has this key */
        return 0;
    }

    int found = 0;
    for (const struct entry *entry = node->first; entry != NULL; entry = entry->next) {
        if (visit != NULL) {
            visit(&entry->record, ctx);
        }
        found++;
    }
    return found;
}

/* in-order: smaller keys, this key's records in tick order, larger keys.
   Recursion: as deep as the tree is tall, at most one level per 0.5 C step */
static void walk_node(const struct node *node, store_visit_t visit, void *ctx) {
    if (node == NULL) {
        return;
    }
    walk_node(node->left, visit, ctx);                      /* smaller keys first */
    for (const struct entry *entry = node->first; entry != NULL; entry = entry->next) {
        visit(&entry->record, ctx);                         /* this key, oldest first */
    }
    walk_node(node->right, visit, ctx);                     /* then larger keys */
}

/* every record, in key order */
void store_walk(const store_t *s, store_visit_t visit, void *ctx) {
    if (s == NULL || visit == NULL) {
        return;
    }
    walk_node(s->root, visit, ctx);
}

/* number of records; 0 for NULL */
int store_count(const store_t *s) {
    if (s == NULL) {
        return 0;
    }
    return s->count;
}

/* the nodes on the longest path from node down; 0 for NULL (hw08 bst_height) */
static int node_height(const struct node *node) {
    if (node == NULL) {
        return 0;
    }
    int left_height = node_height(node->left);
    int right_height = node_height(node->right);
    return 1 + (left_height > right_height ? left_height : right_height);   /* the node, plus the taller side */
}

/* the height of the tree, in nodes (keys); 0 for an empty store or NULL */
int store_height(const store_t *s) {
    if (s == NULL) {
        return 0;
    }
    return node_height(s->root);
}
