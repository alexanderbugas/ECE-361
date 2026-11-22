/*
 * test_bst.c: unit tests for the bst ADT (HW8 Part 2)
 *
 * Prints PASS or FAIL for each test and a summary. Exits with 1 if any test
 * fails, so that make test fails.
 *
 * Tests the handout requires, at least:
 * -the input that crashed the faithful port of search;
 * -the original's seven keys: size 7, height 3, 31 found in 3 visits,
 *  15 not found in 3;
 * -a duplicate is kept (size 2);
 * -keys inserted in increasing order give a height equal to their number;
 * -destroying a full tree.
 *
 * Every test creates and destroys its own trees, so that make memcheck
 * reports any block a test path leaves behind.
 */

#include <stdio.h>
#include "bst.h"

#define UNTOUCHED 99                            /* a count no test expects: shows *visits was written */

static int passed = 0;                          /* tests that passed so far */
static int failed = 0;                          /* tests that failed so far */

/* record one result: cond is nonzero if the test passed */
static void check(int cond, const char *name) { /* prints one result and counts it */
    if (cond) {                                 /* the test passed */
        printf("PASS  %s\n", name);
        passed++;
    } else {                                    /* the test failed */
        printf("FAIL  %s\n", name);
        failed++;
    }
}


/*
 * A search in an empty tree: not found, 0 visits
 *
 * Why: the original's main always inserts before it searches, so its search
 * was never run on an empty tree. This is the input that crashed the
 * faithful port, before bst_contains was fixed.
 */
static void test_empty(void) {
    bst_t *tree = bst_create();                 /* a new, empty tree for this test only */
    size_t visits = UNTOUCHED;                  /* changed only if bst_contains writes it */

    check(bst_size(tree) == 0, "empty: size 0");                                /* no keys inserted */
    check(bst_height(tree) == 0, "empty: height 0");                            /* no root */
    check(!bst_contains(tree, 5, &visits), "empty: 5 not found");               /* the input that crashed the faithful port */
    check(visits == 0, "empty: 0 visits");                                      /* no node to compare */
    bst_destroy(tree);                          /* free every node and the tree */
}

/*
 * The original's seven keys, in the original's order
 *
 * Why: these are the numbers the original's main prints, so the port must
 * give the same answers.
 */
static void test_seven_keys(void) {
    int keys[] = { 27, 14, 35, 10, 19, 31, 42 }; /* the original's array, same order */
    bst_t *tree = bst_create();                 /* a new, empty tree for this test only */
    size_t visits = UNTOUCHED;                  /* changed only if bst_contains writes it */

    for (int i = 0; i < 7; i++) {               /* insert like the original's main */
        bst_insert(tree, keys[i]);
    }
    check(bst_size(tree) == 7, "seven keys: size 7");                           /* every key was kept */
    check(bst_height(tree) == 3, "seven keys: height 3");                       /* 27, then 14 or 35, then a leaf */
    check(bst_contains(tree, 31, &visits), "seven keys: 31 found");             /* path 27, 35, 31 */
    check(visits == 3, "seven keys: 31 in 3 visits");                           /* one visit per node on that path */
    visits = UNTOUCHED;                         /* reset before the next search */
    check(!bst_contains(tree, 15, &visits), "seven keys: 15 not found");        /* path 27, 14, 19, then NULL */
    check(visits == 3, "seven keys: 15 in 3 visits");                           /* the NULL is not a node, so not counted */
    check(bst_contains(tree, 27, NULL), "seven keys: NULL visits is allowed");  /* no count wanted: must not crash */
    bst_destroy(tree);                          /* free every node and the tree */
}

/*
 * The same key twice is kept, to the right
 *
 * Why: the original sends equal keys right instead of dropping them.
 */
static void test_duplicate(void) {
    bst_t *tree = bst_create();                 /* a new, empty tree for this test only */

    check(bst_insert(tree, 5) == 0, "duplicate: first insert gives 0");         /* 5 becomes the root */
    check(bst_insert(tree, 5) == 0, "duplicate: second insert gives 0");        /* equal key: goes right of the root */
    check(bst_size(tree) == 2, "duplicate: size 2");                            /* both copies are in the tree */
    check(bst_height(tree) == 2, "duplicate: height 2, kept below the first");  /* second 5 is one level down */
    bst_destroy(tree);                          /* free every node and the tree */
}

/*
 * Keys in increasing order make a tree as tall as its number of keys
 *
 * Why: each key goes right of the last one, so the tree is a single path.
 */
static void test_increasing(void) {
    bst_t *tree = bst_create();                 /* a new, empty tree for this test only */
    size_t visits = UNTOUCHED;                  /* changed only if bst_contains writes it */

    for (int key = 1; key <= 100; key++) {      /* 1, 2, ..., 100 */
        bst_insert(tree, key);                  /* each key is larger: always goes right */
    }
    check(bst_size(tree) == 100, "increasing: size 100");                       /* every key was kept */
    check(bst_height(tree) == 100, "increasing: height 100");                   /* one long path to the right */
    check(bst_contains(tree, 100, &visits), "increasing: 100 found");           /* 100 is at the bottom of the path */
    check(visits == 100, "increasing: 100 in 100 visits");                      /* every node is compared on the way */
    bst_destroy(tree);                          /* free every node and the tree */
}

/*
 * Destroying a tree with nodes on both sides of every level
 *
 * Why: bst_destroy must free every node, not just the root; make memcheck
 * reports any node left behind.
 */
static void test_destroy_full(void) {
    int keys[] = { 50, 30, 70, 20, 40, 60, 80, 30, 70 }; /* both sides of every level, two duplicates */
    bst_t *tree = bst_create();                 /* a new, empty tree for this test only */

    for (int i = 0; i < 9; i++) {               /* insert all nine */
        bst_insert(tree, keys[i]);
    }
    check(bst_size(tree) == 9, "destroy full: size 9 before");                  /* nine nodes for destroy to free */
    bst_destroy(tree);                          /* free every node and the tree */
    check(1, "destroy full: returns");                                          /* reaching here means no crash; memcheck finds leaks */
}

/*
 * NULL for the tree is handled by every function
 *
 * Why: the table in the handout gives a result for NULL for each one.
 */
static void test_null(void) {
    size_t visits = UNTOUCHED;                  /* changed only if bst_contains writes it */

    check(bst_insert(NULL, 1) == -1, "NULL: insert gives -1");                  /* no tree to insert into */
    check(!bst_contains(NULL, 1, &visits), "NULL: contains is false");          /* no tree to search */
    check(visits == 0, "NULL: contains gives 0 visits");                        /* written, even with no tree */
    check(bst_size(NULL) == 0, "NULL: size 0");
    check(bst_height(NULL) == 0, "NULL: height 0");
    bst_destroy(NULL);                          /* must do nothing */
    check(1, "NULL: destroy does nothing");                                     /* reaching here means no crash */
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);           /* print each line at once, so a crash cannot lose them */
    test_empty();                               /* the input that crashed */
    test_seven_keys();                          /* the original's seven keys */
    test_duplicate();                           /* a duplicate is kept */
    test_increasing();                          /* height equals the number of keys */
    test_destroy_full();                        /* destroying a full tree */
    test_null();                                /* extra: NULL for every function */

    printf("%d passed, %d failed\n", passed, failed);                           /* the summary line */
    return failed == 0 ? 0 : 1;                 /* 1 makes make test fail */
}
