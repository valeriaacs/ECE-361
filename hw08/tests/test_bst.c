#include "../bst.h"

#include <stdbool.h>
#include <stdio.h>

static int failures = 0;

static void report(const char *name, bool passed) {
    if (passed) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

/* 1. The input that crashed TutorialsPoint's search(): searching an empty tree */
static void test_empty_tree_search_crash(void) {
    bst_t *t = bst_create();
    size_t visits = 999;

    bool found = bst_contains(t, 42, &visits);
    bool ok = (t != NULL) && !found && (visits == 0) &&
              (bst_size(t) == 0) && (bst_height(t) == 0);

    bst_destroy(t);
    report("empty tree search (crash input)", ok);
}

/* 2. The original's seven keys: { 27, 14, 35, 10, 19, 31, 42 } */
static void test_original_seven_keys(void) {
    bst_t *t = bst_create();
    int keys[7] = { 27, 14, 35, 10, 19, 31, 42 };
    bool insert_ok = true;

    for (size_t i = 0; i < 7; i++) {
        if (bst_insert(t, keys[i]) != 0) {
            insert_ok = false;
        }
    }

    size_t v31 = 0;
    bool found31 = bst_contains(t, 31, &v31);

    size_t v15 = 0;
    bool found15 = bst_contains(t, 15, &v15);

    bool ok = insert_ok &&
              (bst_size(t) == 7) &&
              (bst_height(t) == 3) &&
              found31 && (v31 == 3) &&
              !found15 && (v15 == 3);

    bst_destroy(t);
    report("original seven keys (size 7, height 3, 31 in 3 visits, 15 not found in 3)", ok);
}

/* 3. Duplicate key is kept to the right (size becomes 2, height becomes 2) */
static void test_duplicate_kept(void) {
    bst_t *t = bst_create();
    int r1 = bst_insert(t, 10);
    int r2 = bst_insert(t, 10);

    size_t visits = 0;
    bool found = bst_contains(t, 10, &visits);

    bool ok = (r1 == 0) && (r2 == 0) &&
              (bst_size(t) == 2) &&
              (bst_height(t) == 2) &&
              found && (visits == 1);

    bst_destroy(t);
    report("duplicate key kept (size 2, height 2)", ok);
}

/* 4. Keys inserted in increasing order degenerate into a chain (height == size) */
static void test_increasing_order_height(void) {
    bst_t *t = bst_create();
    const int n = 6;
    bool insert_ok = true;

    for (int i = 1; i <= n; i++) {
        if (bst_insert(t, i * 10) != 0) {
            insert_ok = false;
        }
    }

    size_t visits = 0;
    bool found_last = bst_contains(t, 60, &visits);

    bool ok = insert_ok &&
              (bst_size(t) == (size_t)n) &&
              (bst_height(t) == (size_t)n) &&
              found_last && (visits == (size_t)n);

    bst_destroy(t);
    report("increasing insertion order gives height equal to count", ok);
}

/* 5. Destroying a full tree and NULL safety across the ADT */
static void test_destroy_and_null_safety(void) {
    bst_t *t = bst_create();
    int keys[5] = { 50, 25, 75, 10, 30 };
    for (size_t i = 0; i < 5; i++) {
        bst_insert(t, keys[i]);
    }
    bst_destroy(t);
    bst_destroy(NULL);

    size_t visits = 123;
    bool ok = (bst_insert(NULL, 5) == -1) &&
              !bst_contains(NULL, 5, &visits) &&
              (visits == 0) &&
              (bst_size(NULL) == 0) &&
              (bst_height(NULL) == 0);

    report("destroy full tree and NULL safety", ok);
}

int main(void) {
    test_empty_tree_search_crash();
    test_original_seven_keys();
    test_duplicate_kept();
    test_increasing_order_height();
    test_destroy_and_null_safety();

    return (failures == 0) ? 0 : 1;
}