#ifndef PIE_H
#define PIE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct pie_node {
    struct pie_node *left;
    struct pie_node *right;
    uint32_t size; /* number of active guests in this subtree */
    char name[];   /* flexible array member: NUL-terminated guest name */
} pie_node_t;

/* Count non-empty guest lines in stream (rewinds stream afterward). */
size_t pie_count_guests(FILE *in);

/* Build a perfectly balanced order-statistic BST of `n` guests from `in`. */
pie_node_t *pie_build_tree(FILE *in, size_t n);

/* Remove and free the 0-based `idx`-th active guest, writing its name into `out_name`. */
pie_node_t *pie_remove_kth(pie_node_t *root, size_t idx, char *out_name, size_t out_cap);

/* Free all remaining nodes in the tree. */
void pie_destroy_tree(pie_node_t *root);

#endif /* PIE_H */