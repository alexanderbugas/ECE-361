/*
 * test_ht.c: unit tests for the ht ADT (HW9 Part 2)
 *
 * Prints PASS or FAIL for each test and a summary. Exits with 1 if any test
 * fails, so that make test fails.
 *
 * Tests the handout requires, at least:
 * -0 buckets gives NULL;
 * -an empty table;
 * -one key added three times (count 3, size 1);
 * -5 and 15 with 10 buckets both counted right, and 25 counted 0;
 * -1 to 1000 each counted once;
 * -the four rows of Table 2;
 * -NULL arguments;
 * -destroying full tables.
 * Extra: the Shine example, 12 5 22 5 with 10 buckets.
 *
 * Every test creates and destroys its own tables, so that make memcheck
 * reports any block a test path leaves behind.
 */

#include <stdio.h>
#include "ht.h"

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

/* add first, first + step, ... up to last; 1 if every add returned 0 */
static int add_range(ht_t *table, int first, int step, int last) {
    int all_ok = 1;                             /* stays 1 unless an add fails */
    for (int key = first; key <= last; key += step) {
        if (ht_add(table, key) != 0) {          /* -1: NULL table or out of memory */
            all_ok = 0;
        }
    }
    return all_ok;
}

/* 0 buckets: no table */
static void test_zero_buckets(void) {
    ht_t *table = ht_create(0);
    check(table == NULL, "0 buckets: NULL");
    ht_destroy(table);                          /* NULL does nothing; here in case the test fails */
}

/* a new table with nothing added */
static void test_empty(void) {
    ht_t *table = ht_create(10);
    check(table != NULL, "empty: created");
    check(ht_size(table) == 0, "empty: size 0");
    check(ht_longest_chain(table) == 0, "empty: longest chain 0");             /* every chain is empty */
    check(ht_count(table, 5) == 0, "empty: count of 5 is 0");
    ht_destroy(table);
}

/* the same key three times: one node, count 3 */
static void test_one_key_three_times(void) {
    ht_t *table = ht_create(10);
    int all_ok = (ht_add(table, 7) == 0);
    all_ok = all_ok && (ht_add(table, 7) == 0);
    all_ok = all_ok && (ht_add(table, 7) == 0);
    check(all_ok, "one key x3: every add returns 0");
    check(ht_count(table, 7) == 3, "one key x3: count 3");
    check(ht_size(table) == 1, "one key x3: size 1");                          /* a repeat is not a new key */
    check(ht_longest_chain(table) == 1, "one key x3: longest chain 1");        /* still one node */
    ht_destroy(table);
}

/* 5 and 15 with 10 buckets: both land in bucket 5 */
static void test_same_bucket(void) {
    ht_t *table = ht_create(10);
    ht_add(table, 5);
    ht_add(table, 15);
    check(ht_count(table, 5) == 1, "same bucket: count of 5 is 1");
    check(ht_count(table, 15) == 1, "same bucket: count of 15 is 1");
    check(ht_count(table, 25) == 0, "same bucket: 25, never added, is 0");    /* bucket 5 too, walks both nodes */
    check(ht_size(table) == 2, "same bucket: size 2");
    check(ht_longest_chain(table) == 2, "same bucket: longest chain 2");       /* 15 -> 5 */
    ht_destroy(table);
}

/* 1 to 1000, each added once */
static void test_one_to_thousand(void) {
    ht_t *table = ht_create(1000);
    check(add_range(table, 1, 1, 1000), "1..1000: every add returns 0");
    int all_once = 1;                           /* stays 1 unless a count is not 1 */
    for (int key = 1; key <= 1000; key++) {
        if (ht_count(table, key) != 1) {
            all_once = 0;
        }
    }
    check(all_once, "1..1000: each counted once");
    check(ht_size(table) == 1000, "1..1000: size 1000");
    ht_destroy(table);                          /* destroys a full table */
}

/* one row of Table 2: the longest chain for these keys and buckets */
static void check_table2_row(size_t nbuckets, int step, int last,
                             size_t expected, const char *name) {
    ht_t *table = ht_create(nbuckets);
    add_range(table, step, step, last);         /* step, 2*step, ..., last */
    check(ht_longest_chain(table) == expected, name);
    ht_destroy(table);                          /* destroys a full table */
}

/* the four rows of Table 2 */
static void test_table2(void) {
    check_table2_row(10,   1,  1000,  100, "table 2: 1..1000, 10 buckets: 100");
    check_table2_row(1000, 1,  1000,  1,   "table 2: 1..1000, 1000 buckets: 1");
    check_table2_row(1000, 10, 10000, 10,  "table 2: 10..10000, 1000 buckets: 10");
    check_table2_row(1009, 10, 10000, 1,   "table 2: 10..10000, 1009 buckets: 1");
}

/* every function given NULL */
static void test_null(void) {
    check(ht_add(NULL, 5) == -1, "NULL: add returns -1");
    check(ht_count(NULL, 5) == 0, "NULL: count 0");
    check(ht_size(NULL) == 0, "NULL: size 0");
    check(ht_longest_chain(NULL) == 0, "NULL: longest chain 0");
    ht_destroy(NULL);                           /* must not crash */
    check(1, "NULL: destroy does nothing");     /* reached only if it did not crash */
}

/* a full table with repeated keys and long chains, then destroyed */
static void test_destroy_full(void) {
    ht_t *table = ht_create(7);
    add_range(table, 0, 1, 999);                /* 1000 keys, chains of about 143 */
    add_range(table, 0, 2, 999);                /* the even keys again: counts of 2 */
    check(ht_size(table) == 1000, "destroy full: size 1000 before");
    check(ht_count(table, 998) == 2, "destroy full: count of 998 is 2");
    ht_destroy(table);                          /* make memcheck reports any node left behind */
    check(1, "destroy full: destroyed");        /* reached only if it did not crash */
}

/* extra: the Shine example, 12 5 22 5 with 10 buckets */
static void test_shine_example(void) {
    ht_t *table = ht_create(10);
    ht_add(table, 12);                          /* bucket 2: 12 */
    ht_add(table, 5);                           /* bucket 5: 5 */
    ht_add(table, 22);                          /* bucket 2: 22 -> 12, new key at the front */
    ht_add(table, 5);                           /* bucket 5: 5, count 2 */
    check(ht_count(table, 5) == 2, "shine: count of 5 is 2");
    check(ht_count(table, 12) == 1, "shine: count of 12 is 1");
    check(ht_count(table, 22) == 1, "shine: count of 22 is 1");
    check(ht_count(table, 32) == 0, "shine: 32, never added, is 0");          /* bucket 2: compares 22, then 12 */
    check(ht_size(table) == 3, "shine: size 3");
    check(ht_longest_chain(table) == 2, "shine: longest chain 2");             /* bucket 2 */
    ht_destroy(table);
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);           /* print each line at once, so a crash cannot lose them */
    test_zero_buckets();                        /* 0 buckets gives NULL */
    test_empty();                               /* an empty table */
    test_one_key_three_times();                 /* count 3, size 1 */
    test_same_bucket();                         /* 5 and 15 with 10 buckets, 25 never added */
    test_one_to_thousand();                     /* 1 to 1000, each counted once */
    test_table2();                              /* the four rows of Table 2 */
    test_null();                                /* NULL arguments */
    test_destroy_full();                        /* destroying a full table */
    test_shine_example();                       /* extra: the Shine example */

    printf("%d passed, %d failed\n", passed, failed);                           /* the summary line */
    return failed == 0 ? 0 : 1;                 /* 1 makes make test fail */
}
