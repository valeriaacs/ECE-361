#include "bst.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    bst_t *t = bst_create();
    if (t == NULL) {
        return 1;
    }

    int key;
    int rc;

    while ((rc = scanf("%d", &key)) == 1) {
        /* Reject trailing non-whitespace characters like "12abc" */
        int next = getchar();
        if (next != EOF && !isspace((unsigned char)next)) {
            printf("not a number after %zu values\n", bst_size(t));
            bst_destroy(t);
            return 1;
        }

        if (bst_insert(t, key) != 0) {
            bst_destroy(t);
            return 1;
        }
    }

    /* If scanf stopped before EOF, it encountered a non-integer token */
    if (rc != EOF) {
        printf("not a number after %zu values\n", bst_size(t));
        bst_destroy(t);
        return 1;
    }

    size_t n = bst_size(t);
    if (n == 0) {
        printf("empty tree\n");
    } else {
        printf("n %zu, height %zu\n", n, bst_height(t));
    }

    bst_destroy(t);
    return 0;
}