#include "../ht.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static int total_tests = 0;
static int failed_tests = 0;

/* Helper to print PASS or FAIL per test and track failures */
static void record_test(const char *name, bool passed) {
    total_tests++;
    if (passed) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failed_tests++;
    }
}

/* 1. 0 buckets gives NULL */
static void test_zero_buckets(void) {
    ht_t *t = ht_create(0);
    record_test("0 buckets returns NULL", t == NULL);
}

/* 2. Empty table behavior */
static void test_empty_table(void) {
    ht_t *t = ht_create(10);
    bool ok = (t != NULL) &&
              (ht_size(t) == 0) &&
              (ht_longest_chain(t) == 0) &&
              (ht_count(t, 0) == 0) &&
              (ht_count(t, 42) == 0);
    ht_destroy(t);
    record_test("empty table has size 0, longest_chain 0, counts 0", ok);
}

/* 3. One key added three times gives count 3 and distinct size 1 */
static void test_duplicate_key(void) {
    ht_t *t = ht_create(10);
    bool ok = (t != NULL) &&
              (ht_add(t, 7) == 0) &&
              (ht_add(t, 7) == 0) &&
              (ht_add(t, 7) == 0) &&
              (ht_count(t, 7) == 3) &&
              (ht_size(t) == 1) &&
              (ht_longest_chain(t) == 1);
    ht_destroy(t);
    record_test("one key added 3 times gives count 3 and size 1", ok);
}

/* 4. Two keys in same bucket (5 and 15 with 10 buckets), plus absent 25 */
static void test_same_bucket_collision(void) {
    ht_t *t = ht_create(10);
    bool ok = (t != NULL) &&
              (ht_add(t, 5) == 0) &&
              (ht_add(t, 15) == 0) &&
              (ht_add(t, 15) == 0) &&
              (ht_count(t, 5) == 1) &&
              (ht_count(t, 15) == 2) &&
              (ht_count(t, 25) == 0) &&
              (ht_size(t) == 2) &&
              (ht_longest_chain(t) == 2);
    ht_destroy(t);
    record_test("keys 5 and 15 collide in bucket 5; absent 25 has count 0", ok);
}

/* 5. Keys 1 to 1000 each added and counted once */
static void test_one_to_thousand_counts(void) {
    ht_t *t = ht_create(100);
    bool ok = (t != NULL);

    for (int k = 1; ok && k <= 1000; k++) {
        if (ht_add(t, k) != 0) {
            ok = false;
        }
    }
    for (int k = 1; ok && k <= 1000; k++) {
        if (ht_count(t, k) != 1) {
            ok = false;
        }
    }
    ok = ok && (ht_size(t) == 1000) && (ht_count(t, 0) == 0) && (ht_count(t, 1001) == 0);
    ht_destroy(t);
    record_test("1 to 1000 each added and counted once (size 1000)", ok);
}

/* 6. Table 2 Row 1: keys 1..1000 with 10 buckets -> longest chain 100 */
static void test_table2_row1(void) {
    ht_t *t = ht_create(10);
    bool ok = (t != NULL);
    for (int k = 1; ok && k <= 1000; k++) {
        if (ht_add(t, k) != 0) {
            ok = false;
        }
    }
    ok = ok && (ht_size(t) == 1000) && (ht_longest_chain(t) == 100);
    ht_destroy(t);
    record_test("Table 2 Row 1: 1..1000 in 10 buckets -> longest chain 100", ok);
}

/* 7. Table 2 Row 2: keys 1..1000 with 1000 buckets -> longest chain 1 */
static void test_table2_row2(void) {
    ht_t *t = ht_create(1000);
    bool ok = (t != NULL);
    for (int k = 1; ok && k <= 1000; k++) {
        if (ht_add(t, k) != 0) {
            ok = false;
        }
    }
    ok = ok && (ht_size(t) == 1000) && (ht_longest_chain(t) == 1);
    ht_destroy(t);
    record_test("Table 2 Row 2: 1..1000 in 1000 buckets -> longest chain 1", ok);
}

/* 8. Table 2 Row 3: keys 10, 20, ..., 10000 with 1000 buckets -> longest chain 10 */
static void test_table2_row3(void) {
    ht_t *t = ht_create(1000);
    bool ok = (t != NULL);
    for (int k = 10; ok && k <= 10000; k += 10) {
        if (ht_add(t, k) != 0) {
            ok = false;
        }
    }
    ok = ok && (ht_size(t) == 1000) && (ht_longest_chain(t) == 10);
    ht_destroy(t);
    record_test("Table 2 Row 3: 10,20..10000 in 1000 buckets -> longest chain 10", ok);
}

/* 9. Table 2 Row 4: keys 10, 20, ..., 10000 with 1009 buckets -> longest chain 1 */
static void test_table2_row4(void) {
    ht_t *t = ht_create(1009);
    bool ok = (t != NULL);
    for (int k = 10; ok && k <= 10000; k += 10) {
        if (ht_add(t, k) != 0) {
            ok = false;
        }
    }
    ok = ok && (ht_size(t) == 1000) && (ht_longest_chain(t) == 1);
    ht_destroy(t);
    record_test("Table 2 Row 4: 10,20..10000 in 1009 buckets -> longest chain 1", ok);
}

/* 10. NULL arguments and negative key guards */
static void test_null_and_invalid_args(void) {
    ht_destroy(NULL); /* must not crash */
    bool ok = (ht_add(NULL, 5) == -1) &&
              (ht_count(NULL, 5) == 0) &&
              (ht_size(NULL) == 0) &&
              (ht_longest_chain(NULL) == 0);

    ht_t *t = ht_create(5);
    ok = ok && (t != NULL) && (ht_add(t, -1) == -1) && (ht_count(t, -1) == 0) && (ht_size(t) == 0);
    ht_destroy(t);

    record_test("NULL arguments safely handled (and negative keys rejected)", ok);
}

/* 11. Destroying populated tables cleanly (verified under ASan/Valgrind) */
static void test_destroy_full_table(void) {
    ht_t *t = ht_create(7);
    bool ok = (t != NULL);
    for (int k = 0; ok && k < 250; k++) {
        if (ht_add(t, k) != 0 || ht_add(t, k) != 0) {
            ok = false;
        }
    }
    ok = ok && (ht_size(t) == 250) && (ht_count(t, 123) == 2);
    ht_destroy(t);
    record_test("destroying full multi-chain table completes cleanly", ok);
}

int main(void) {
    test_zero_buckets();
    test_empty_table();
    test_duplicate_key();
    test_same_bucket_collision();
    test_one_to_thousand_counts();
    test_table2_row1();
    test_table2_row2();
    test_table2_row3();
    test_table2_row4();
    test_null_and_invalid_args();
    test_destroy_full_table();

    printf("\nSummary: %d/%d tests passed.\n", total_tests - failed_tests, total_tests);
    return failed_tests == 0 ? 0 : 1;
}
