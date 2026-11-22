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

static bst_t *build_original_tree(void) {
    bst_t *t = bst_create();
    int keys[7] = { 27, 14, 35, 10, 19, 31, 42 };
    for (size_t i = 0; i < 7; i++) {
        bst_insert(t, keys[i]);
    }
    return t;
}

static void test_null_and_missing(void) {
    bst_t *t = bst_create();
    bool ok = (bst_remove(NULL, 10) == -1) &&
              (bst_remove(t, 10) == -1) &&
              (bst_size(t) == 0);

    bst_insert(t, 20);
    ok = ok && (bst_remove(t, 99) == -1) &&
         (bst_size(t) == 1) &&
         (bst_height(t) == 1);

    bst_destroy(t);
    report("remove on NULL, empty tree, and missing key", ok);
}

static void test_sequence_10_14_27(void) {
    bst_t *t = build_original_tree();

    /* Step 1: Remove 10 (leaf node) */
    int r10 = bst_remove(t, 10);
    bool ok10 = (r10 == 0) &&
                !bst_contains(t, 10, NULL) &&
                (bst_size(t) == 6) &&
                (bst_height(t) == 3);

    /* Step 2: Remove 14 (one child: 19) */
    int r14 = bst_remove(t, 14);
    bool ok14 = (r14 == 0) &&
                !bst_contains(t, 14, NULL) &&
                bst_contains(t, 19, NULL) &&
                (bst_size(t) == 5) &&
                (bst_height(t) == 3);

    /* Step 3: Remove 27 (root, two children: replaced by 31) */
    int r27 = bst_remove(t, 27);
    size_t v31 = 0;
    bool found31 = bst_contains(t, 31, &v31);
    bool ok27 = (r27 == 0) &&
                !bst_contains(t, 27, NULL) &&
                found31 && (v31 == 1) && /* 31 is now the root! */
                bst_contains(t, 35, NULL) &&
                bst_contains(t, 42, NULL) &&
                bst_contains(t, 19, NULL) &&
                (bst_size(t) == 4) &&
                (bst_height(t) == 3);

    bst_destroy(t);
    report("original seven keys: remove 10, then 14, then 27", ok10 && ok14 && ok27);
}

static void test_deep_successor_and_duplicates(void) {
    bst_t *t = bst_create();
    /* Build tree where removing 20 requires finding successor 22 (which has right child 24) */
    int keys[] = { 20, 10, 30, 25, 22, 24, 20 };
    for (size_t i = 0; i < 7; i++) {
        bst_insert(t, keys[i]);
    }

    /* First remove(20) removes root (two children), successor is 22; duplicate 20 remains */
    int r1 = bst_remove(t, 20);
    bool ok1 = (r1 == 0) &&
               (bst_size(t) == 6) &&
               bst_contains(t, 20, NULL) && /* duplicate 20 still in tree */
               bst_contains(t, 22, NULL) &&
               bst_contains(t, 24, NULL);

    /* Second remove(20) removes the duplicate 20 */
    int r2 = bst_remove(t, 20);
    bool ok2 = (r2 == 0) &&
               (bst_size(t) == 5) &&
               !bst_contains(t, 20, NULL);

    bst_destroy(t);
    report("deep in-order successor with right child and duplicate key removal", ok1 && ok2);
}

int main(void) {
    test_null_and_missing();
    test_sequence_10_14_27();
    test_deep_successor_and_duplicates();

    return (failures == 0) ? 0 : 1;
}