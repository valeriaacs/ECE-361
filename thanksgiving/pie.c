/* ============================================================================
 * File:        pie.c
 * Course:      ECE 361 - Fall 2026
 * Problem:     Who Gets the Last Slice of Pie? 
 * Structure:   A Binary Search Tree with Flexible Array Member
 * Description: Reads guest names in seating order from standard input, builds
 *              a perfectly balanced binary search tree augmented with subtree
 *              counts, and eliminates every k-th guest in O(log n) time per
 *              step until one guest remains to receive the last slice.
 * ============================================================================ */

#include "pie.h"

#include <ctype.h>   
#include <errno.h>  
#include <stdbool.h> 
#include <stdlib.h>  
#include <string.h>  

#define MAX_NAME_LEN 40          /* maximum allowed characters per guest name */
#define LINE_BUF_SIZE 256        /* stack buffer for reading one input line */
#define MAX_K 2000000000ULL      /* upper limit for step count k (2 billion) */

/*
 * parse_k:
 * Strictly validates that `s` consists solely of ASCII decimal digits
 * representing an integer in the range [1, 2000000000].
 * Rejects empty strings, signs (+/-), spaces, non-digits, 0, and overflow.
 */
static bool parse_k(const char *s, uint64_t *out_k) {
    /* Reject NULL or empty argument string */
    if (!s || s[0] == '\0') {
        return false;
    }

    uint64_t val = 0; /* accumulator for parsed 64-bit unsigned value */

    /* Walk every character until the NUL terminator */
    for (size_t i = 0; s[i] != '\0'; i++) {
        /* Cast to unsigned char before isdigit() to avoid UB on negative chars */
        if (!isdigit((unsigned char)s[i])) {
            return false;
        }

        /* Shift accumulated digits left by one base-10 place and add digit */
        val = val * 10ULL + (uint64_t)(s[i] - '0');

        /* Fail immediately if k exceeds the 2,000,000,000 specification limit */
        if (val > MAX_K) {
            return false;
        }
    }

    /* k must be at least 1 */
    if (val < 1ULL) {
        return false;
    }

    *out_k = val; /* store validated step count for caller */
    return true;
}

/*
 * clean_line:
 * Strips trailing '\n' (Unix) and '\r' (Windows CRLF) line endings from `buf`.
 * Truncates to MAX_NAME_LEN if longer, and writes final length to `out_len`.
 * Returns true if the resulting name is non-empty, or false for blank lines.
 */
static bool clean_line(char *buf, size_t *out_len) {
    size_t len = strlen(buf); /* initial length including any trailing \r or \n */

    /* Trim all trailing newline and carriage-return characters */
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }

    /* Skip empty lines */
    if (len == 0) {
        return false;
    }

    /* Enforce the 40-character maximum guest name length */
    if (len > MAX_NAME_LEN) {
        buf[MAX_NAME_LEN] = '\0';
        len = MAX_NAME_LEN;
    }

    /* Return exact string length if requested by caller */
    if (out_len) {
        *out_len = len;
    }
    return true;
}

/*
 * read_next_guest:
 * Reads lines from `in` until a non-empty guest name is found or EOF occurs.
 * Returns true on success with cleaned name in `buf` and length in `out_len`.
 */
static bool read_next_guest(FILE *in, char *buf, size_t cap, size_t *out_len) {
    while (fgets(buf, (int)cap, in) != NULL) {
        if (clean_line(buf, out_len)) {
            return true; /* found next valid guest */
        }
    }
    return false; /* reached EOF without finding another guest */
}

/*
 * pie_count_guests:
 * First pass over `in`: counts all non-empty guest lines so we know the exact
 * tree size N before allocating nodes, then rewinds `in` back to the start.
 */
size_t pie_count_guests(FILE *in) {
    char buf[LINE_BUF_SIZE]; /* temporary line buffer on the stack */
    size_t count = 0;        /* running total of non-empty guest lines */

    /* Scan every line in the file */
    while (fgets(buf, (int)sizeof(buf), in) != NULL) {
        if (clean_line(buf, NULL)) {
            count++; /* count only non-empty lines */
        }
    }

    rewind(in); /* reset file position indicator to byte 0 for Pass 2 */
    return count;
}

/*
 * alloc_node:
 * Allocates a single heap block containing the tree node header plus exact
 * storage (`len + 1` bytes) for the guest's NUL-terminated name via the
 * flexible array member `char name[]`. One malloc per guest.
 */
static pie_node_t *alloc_node(const char *name, size_t len) {
    /* Allocate struct header + exact string bytes + 1 byte for '\0' */
    pie_node_t *node = malloc(sizeof(pie_node_t) + len + 1);
    if (!node) {
        return NULL; /* out of memory */
    }

    node->left = NULL;                  /* initially no left child */
    node->right = NULL;                 /* initially no right child */
    node->size = 1;                     /* subtree starts with 1 guest (itself) */
    memcpy(node->name, name, len + 1);  /* copy name and trailing '\0' */
    return node;
}

/*
 * pie_build_tree:
 * Recursively constructs a perfectly balanced order-statistic BST of `n`
 * guests in seating order using an in-order traversal (Left -> Root -> Right).
 * Because in-order traversal visits nodes in exact seating order, reading the
 * next guest from `in` at the Root step places every guest at its exact rank
 * without storing guests in an auxiliary array. Height is guaranteed <= 20
 * for N <= 1,000,000.
 */
pie_node_t *pie_build_tree(FILE *in, size_t n) {
    /* Base case: empty subtree has 0 nodes */
    if (n == 0) {
        return NULL;
    }

    /* Split remaining `n - 1` nodes evenly between left and right subtrees */
    size_t left_n = n / 2;
    size_t right_n = n - 1 - left_n;

    /* 1. Recursively build the left subtree (earliest guests in this range) */
    pie_node_t *left = pie_build_tree(in, left_n);
    if (left_n > 0 && !left) {
        return NULL; /* propagate allocation or read failure */
    }

    /* 2. Read the middle guest from `in` and allocate the subtree root node */
    char buf[LINE_BUF_SIZE];
    size_t len = 0;
    if (!read_next_guest(in, buf, sizeof(buf), &len)) {
        pie_destroy_tree(left); /* clean up already-allocated left subtree */
        return NULL;
    }

    pie_node_t *root = alloc_node(buf, len);
    if (!root) {
        pie_destroy_tree(left); /* clean up left subtree on malloc failure */
        return NULL;
    }

    /* 3. Recursively build the right subtree (later guests in this range) */
    pie_node_t *right = pie_build_tree(in, right_n);
    if (right_n > 0 && !right) {
        pie_destroy_tree(left); /* clean up left subtree */
        free(root);             /* free current root node */
        return NULL;
    }

    /* Link children and record exact count of active guests in this subtree */
    root->left = left;
    root->right = right;
    root->size = (uint32_t)n;
    return root;
}

/*
 * detach_min:
 * Unlinks and returns (via `min_out`) the leftmost (in-order first) node in
 * `root`'s subtree without freeing it, decrementing `size` along the path.
 * Used when deleting a node that has two children so we can swap pointers
 * instead of copying variable-length flexible array member strings.
 */
static pie_node_t *detach_min(pie_node_t *root, pie_node_t **min_out) {
    /* If there is no left child, `root` itself is the minimum node */
    if (!root->left) {
        *min_out = root;     /* hand detached node back to caller */
        return root->right;  /* promote right child into `root`'s slot */
    }

    /* Recurse left, update left child pointer, and decrement subtree count */
    root->left = detach_min(root->left, min_out);
    root->size--;
    return root;
}

/*
 * pie_remove_kth:
 * Finds, unlinks, and frees the 0-based `idx`-th active guest in `root` in
 * O(log n) steps by comparing `idx` against the left subtree's guest count.
 * Copies the removed guest's name into `out_name` and updates `size` on the
 * way back up the tree. Returns the new root of this subtree.
 */
pie_node_t *pie_remove_kth(pie_node_t *root, size_t idx, char *out_name, size_t out_cap) {
    if (!root) {
        return NULL;
    }

    /* Number of seated guests strictly to the left of `root` */
    size_t left_size = root->left ? (size_t)root->left->size : 0;

    /* Case 1: Target guest is in the left subtree */
    if (idx < left_size) {
        root->left = pie_remove_kth(root->left, idx, out_name, out_cap);
        root->size--; /* one guest left this subtree */
        return root;
    }

    /* Case 2: Target guest is in the right subtree; adjust rank by skipping
     * all `left_size` left guests plus `root` itself (+ 1) */
    if (idx > left_size) {
        root->right = pie_remove_kth(root->right, idx - left_size - 1, out_name, out_cap);
        root->size--; /* one guest left this subtree */
        return root;
    }

    /* Case 3 (`idx == left_size`): `root` is the exact guest leaving for the couch */
    if (out_name && out_cap > 0) {
        snprintf(out_name, out_cap, "%s", root->name);
    }

    /* Subcase 3a: No left child -> promote right child and free `root` */
    if (!root->left) {
        pie_node_t *right = root->right;
        free(root);
        return right;
    }

    /* Subcase 3b: No right child -> promote left child and free `root` */
    if (!root->right) {
        pie_node_t *left = root->left;
        free(root);
        return left;
    }

    /* Subcase 3c: Two children -> detach in-order successor from right subtree
     * and relink it in `root`'s position (safe with flexible array members) */
    pie_node_t *succ = NULL;
    pie_node_t *new_right = detach_min(root->right, &succ);
    succ->left = root->left;       /* adopt `root`'s left subtree */
    succ->right = new_right;       /* adopt updated right subtree */
    succ->size = root->size - 1;   /* subtree lost 1 guest (`root`) */
    free(root);                    /* release removed guest's memory */
    return succ;
}

/*
 * pie_destroy_tree:
 * Post-order traversal freeing all remaining nodes in `root`.
 */
void pie_destroy_tree(pie_node_t *root) {
    if (!root) {
        return;
    }
    pie_destroy_tree(root->left);  /* free left subtree first */
    pie_destroy_tree(root->right); /* free right subtree second */
    free(root);                    /* free parent node last */
}

/*
 * main:
 * Validates command-line argument `k`, builds the balanced order-statistic BST
 * from standard input, simulates the pie-passing elimination loop using
 * modular arithmetic to skip full laps, and prints results.
 */
int main(int argc, char **argv) {
    uint64_t k = 0;

    /* Require exactly one argument `k` consisting of digits in [1, 2000000000] */
    if (argc != 2 || !parse_k(argv[1], &k)) {
        fprintf(stderr, "usage: ./pie k (k >= 1)\n");
        return 1;
    }

    /* Use a 1 MiB full stdout buffer to speed up printing up to 1,000,000 lines */
    setvbuf(stdout, NULL, _IOFBF, 1 << 20);

    /* Pass 1: count non-empty guest lines in stdin and rewind */
    size_t n = pie_count_guests(stdin);
    if (n == 0) {
        printf("no guests: more pie for the cook\n");
        return 0;
    }

    /* Pass 2: construct balanced BST of all `n` guests */
    pie_node_t *root = pie_build_tree(stdin, n);
    if (!root) {
        fprintf(stderr, "error: failed to allocate guest tree\n");
        return 1;
    }

    char name[MAX_NAME_LEN + 1]; /* holds name of the guest currently leaving */
    size_t pos = 0;              /* 0-based index of the guest holding the pie */
    size_t rem = n;              /* number of guests still seated at the table */

    /* Eliminate guests one by one until only 1 guest remains */
    while (rem > 1) {
        /* Advance `k - 1` steps clockwise, wrapping around `rem` seated guests;
         * modulo skips whole laps in O(1) time even when k = 2,000,000,000 */
        pos = (size_t)(((uint64_t)pos + (k - 1ULL)) % (uint64_t)rem);

        /* Remove and free the `pos`-th seated guest in O(log rem) steps;
         * the next guest clockwise shifts into index `pos` automatically */
        root = pie_remove_kth(root, pos, name, sizeof(name));
        printf("couch: %s\n", name);
        rem--;
    }

    /* Extract and free the sole surviving guest (index 0) */
    root = pie_remove_kth(root, 0, name, sizeof(name));
    printf("last slice: %s\n", name);

    /* Clean up (root is already NULL here, kept for defensive completeness) */
    pie_destroy_tree(root);
    return 0;
}