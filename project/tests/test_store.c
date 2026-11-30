/*
 * test_store.c: unit tests for store.h / store.c
 *
 * The sheet's store tests, height included, on the tree inside store.c
 * (one node per key, a list of records in each). Every test destroys its
 * stores, so the sanitizers report any record or node left behind.
 */
#include <stddef.h>
#include <stdlib.h>
#include "check.h"
#include "store.h"

/* a record with only what the tests look at: the temperature and a tick */
static record_t make_record(float temp_c, time_t t) {
    record_t r = { .reading = { .t = t, .temp_c = temp_c, .rh_pct = 50.0f },
                   .state = CLOSED, .status = 0 };
    return r;
}

#define SEEN_MAX 200        /* more than any one test inserts */

/* collects the records a visit sees, in order, for the tests to look at */
struct seen {
    record_t records[SEEN_MAX];
    int n;
};

static void remember(const record_t *r, void *ctx) {
    struct seen *seen = ctx;
    seen->records[seen->n++] = *r;
}

static struct seen seen;    /* static: too big for the stack */

/*
 * record_compare: the sheet's three cases, the boundary from both sides, and
 * one pair below 0 C
 *
 * Why: a value exactly on a boundary starts the step above (SPEC.md), and
 * the key must round down for negative temperatures too.
 */
static void test_compare(void) {
    record_t a, b;

    a = make_record(21.2f, 0); b = make_record(21.4f, 0);
    check(record_compare(&a, &b) == 0, "store: 21.2 and 21.4 are the same step");
    a = make_record(21.4f, 0); b = make_record(21.6f, 0);
    check(record_compare(&a, &b) < 0, "store: 21.4 is in the step below 21.6");
    a = make_record(21.5f, 0); b = make_record(21.4f, 0);
    check(record_compare(&a, &b) > 0, "store: boundary 21.5 is above 21.4");
    a = make_record(21.5f, 0); b = make_record(21.9f, 0);
    check(record_compare(&a, &b) == 0, "store: boundary 21.5 is in the step of 21.9");
    a = make_record(-0.2f, 0); b = make_record(0.2f, 0);
    check(record_compare(&a, &b) < 0, "store: -0.2 and 0.2 are different steps");
    check(store_key(21.4f) == 42 && store_key(21.5f) == 43 && store_key(-0.1f) == -1,
          "store: keys of 21.4, 21.5 and -0.1 are 42, 43, -1");
}

/*
 * Insert into an empty store, count after 1, 2 and 100, destroy an empty one
 */
static void test_insert_count(void) {
    store_t *s = store_create();
    record_t r = make_record(25.0f, 0);

    check(s != NULL && store_count(s) == 0, "store: a new store is empty");
    check(store_insert(s, &r) == 0 && store_count(s) == 1, "store: insert into an empty store, count 1");
    r = make_record(22.0f, 1);
    store_insert(s, &r);
    check(store_count(s) == 2, "store: count after 2 inserts");
    for (int i = 2; i < 100; i++) {
        r = make_record(20.0f + (i % 17) * 0.3f, i);
        store_insert(s, &r);
    }
    check(store_count(s) == 100, "store: count after 100 inserts");
    store_destroy(s);

    s = store_create();
    store_destroy(s);
    check(1, "store: destroy an empty store");
    store_destroy(NULL);
    check(1, "store: destroy NULL does nothing");
}

/*
 * Insert duplicates and find every one of them, in the order they arrived;
 * find a key that is not there
 *
 * Why: the sheet requires it, and it is why a count was not used.
 */
static void test_duplicates(void) {
    store_t *s = store_create();
    record_t r;

    float temps[] = { 30.1f, 22.0f, 30.4f, 30.0f, 31.0f, 30.2f, 30.3f };
    for (int i = 0; i < 7; i++) {
        r = make_record(temps[i], 100 + i);
        store_insert(s, &r);
    }

    seen.n = 0;
    int n = store_find(s, store_key(30.0f), remember, &seen);
    int in_order = n == 5 && seen.n == 5;
    time_t want[] = { 100, 102, 103, 105, 106 };    /* 30.1 30.4 30.0 30.2 30.3 */
    for (int i = 0; in_order && i < 5; i++) {
        if (seen.records[i].reading.t != want[i]) {
            in_order = 0;
        }
    }
    check(n == 5, "store: find returns all 5 records with key 60");
    check(in_order, "store: duplicates come back in the order they were inserted");
    check(store_find(s, store_key(40.0f), remember, &seen) == 0, "store: find a key that is not there gives 0");
    check(store_find(s, store_key(22.0f), NULL, NULL) == 1, "store: find with no visit only counts");
    store_destroy(s);
}

/*
 * The in-order walk visits records in key order
 */
static void test_walk(void) {
    store_t *s = store_create();
    float temps[] = { 26.0f, 19.5f, 33.2f, 19.5f, -3.0f, 26.4f };
    record_t r;

    for (int i = 0; i < 6; i++) {
        r = make_record(temps[i], i);
        store_insert(s, &r);
    }
    seen.n = 0;
    store_walk(s, remember, &seen);

    int sorted = seen.n == 6;
    for (int i = 1; sorted && i < seen.n; i++) {
        if (record_compare(&seen.records[i - 1], &seen.records[i]) > 0) {
            sorted = 0;
        }
    }
    check(sorted, "store: the walk visits records in key order");
    check(seen.n == 6 && seen.records[0].reading.temp_c == -3.0f, "store: the walk starts at the lowest key");
    store_destroy(s);
}

/* inserts n records whose temperatures are temps[0..n-1]; tick i for the ith */
static store_t *store_of(const float temps[], int n) {
    store_t *s = store_create();
    for (int i = 0; i < n; i++) {
        record_t r = make_record(temps[i], i);
        store_insert(s, &r);
    }
    return s;
}

/* fills steps[*n...] with the 0.5 C steps 20.0 + 0.5 * k for k in lo..hi,
   middle first, then each half the same way: the order that builds the most
   balanced tree, worked out the same way every run */
static void middle_first(float steps[], int *n, int lo, int hi) {
    if (lo > hi) {
        return;
    }
    int mid = (lo + hi) / 2;
    steps[(*n)++] = 20.0f + 0.5f * mid;
    middle_first(steps, n, lo, mid - 1);
    middle_first(steps, n, mid + 1, hi);
}

/*
 * Height after 1, 2 and 100 inserts
 *
 * Why: the sheet asks for them, and the three ways of inserting 100 show
 * what the tree does: duplicates share a node (option A), sorted keys make a
 * chain (hw08's lesson), and the best order gives the shortest tree.
 */
static void test_height(void) {
    float temps[100];
    store_t *s;

    s = store_create();
    check(store_height(s) == 0, "store height: empty store, 0");
    store_destroy(s);

    temps[0] = 25.0f;
    s = store_of(temps, 1);
    check(store_height(s) == 1, "store height: 1 insert, 1");
    store_destroy(s);

    temps[0] = 25.0f; temps[1] = 26.0f;
    s = store_of(temps, 2);
    check(store_height(s) == 2, "store height: 2 inserts, different keys, 2");
    store_destroy(s);

    temps[0] = 25.1f; temps[1] = 25.3f;
    s = store_of(temps, 2);
    check(store_height(s) == 1, "store height: 2 inserts, one key, 1");
    store_destroy(s);

    for (int i = 0; i < 100; i++) {
        temps[i] = 25.0f;
    }
    s = store_of(temps, 100);
    check(store_count(s) == 100 && store_height(s) == 1, "store height: 100 of one temperature, 1 (one node)");
    store_destroy(s);

    for (int i = 0; i < 100; i++) {
        temps[i] = 20.0f + 0.5f * i;            /* 100 rising steps */
    }
    s = store_of(temps, 100);
    check(store_height(s) == 100, "store height: 100 rising steps, 100 (a chain)");
    store_destroy(s);

    int n = 0;
    middle_first(temps, &n, 0, 99);             /* the same 100 steps, middle first */
    s = store_of(temps, n);
    check(n == 100 && store_count(s) == 100 && store_height(s) == 7,
          "store height: the same 100 steps middle first, 7 (balanced)");
    store_destroy(s);

    check(store_height(NULL) == 0, "store height: NULL, 0");
}

/*
 * The walk keeps tick order inside each key, with several keys
 */
static void test_walk_ticks(void) {
    float temps[] = { 30.1f, 22.0f, 30.4f, 22.3f, 30.0f, 25.0f, 22.1f };
    store_t *s = store_of(temps, 7);
    seen.n = 0;
    store_walk(s, remember, &seen);
    time_t want[] = { 1, 3, 6, 5, 0, 2, 4 };    /* key 44: ticks 1 3 6; key 50: 5; key 60: 0 2 4 */
    int same = seen.n == 7;
    for (int i = 0; same && i < 7; i++) {
        if (seen.records[i].reading.t != want[i]) {
            same = 0;
        }
    }
    check(same, "store: the walk gives each key's records in tick order");
    store_destroy(s);
}

/* two stores at once do not share records */
static void test_two_stores(void) {
    store_t *a = store_create();
    store_t *b = store_create();
    record_t r = make_record(25.0f, 0);

    store_insert(a, &r);
    store_insert(a, &r);
    store_insert(b, &r);
    check(a != b && store_count(a) == 2 && store_count(b) == 1, "store: two stores keep their own records");
    store_destroy(a);
    check(store_find(b, store_key(25.0f), NULL, NULL) == 1, "store: destroying one leaves the other");
    store_destroy(b);
}

/* NULL for every function */
static void test_null(void) {
    store_t *s = store_create();
    record_t r = make_record(25.0f, 0);

    check(store_insert(NULL, &r) == -1, "store NULL: insert into NULL gives -1");
    check(store_insert(s, NULL) == -1 && store_count(s) == 0, "store NULL: inserting NULL gives -1, nothing added");
    check(store_count(NULL) == 0, "store NULL: count 0");
    check(store_find(NULL, 50, remember, &seen) == 0, "store NULL: find gives 0");
    seen.n = 0;
    store_walk(NULL, remember, &seen);
    store_walk(s, NULL, NULL);
    check(seen.n == 0, "store NULL: walk visits nothing");
    store_destroy(s);
}

/* a full tree with long lists, destroyed: the sanitizers report any leak */
static void test_destroy_full(void) {
    store_t *s = store_create();
    for (int i = 0; i < 1000; i++) {
        record_t r = make_record(15.0f + (float)(rand() % 300) / 10.0f, i);   /* 60 keys, lists of about 17 */
        store_insert(s, &r);
    }
    check(store_count(s) == 1000, "store: 1000 records in, before destroy");
    store_destroy(s);
    check(1, "store: a full tree destroyed");    /* the leak check is the sanitizer's */
}

void test_store(void) {
    test_compare();
    test_insert_count();
    test_duplicates();
    test_walk();
    test_height();
    test_walk_ticks();
    test_two_stores();
    test_null();
    test_destroy_full();
}
