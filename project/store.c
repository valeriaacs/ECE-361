#include <stdlib.h> /* malloc, free */
#include <string.h> /* memset */
#include "store.h"  /* store_t opaque struct, record_t, store_visit_fn */

/* Binary Search Tree (BST) node storing one logged shipment record */
typedef struct bst_node {
    record_t rec;           /* Logged sensor reading, state, and packed status word */
    struct bst_node *left;  /* Subtree with strictly smaller timestamps (<) */
    struct bst_node *right; /* Subtree with strictly larger timestamps (>) */
} bst_node_t;

/* Complete definition of the primary BST store (opaque outside store.c) */
struct store {
    bst_node_t *root; /* Root node of the BST (NULL when empty) */
    size_t count;     /* Total number of unique timestamp records in the tree */
};

/* Total-order comparator on primary key K1 (reading.timestamp) */
int record_compare(const record_t *a, const record_t *b) {
    if (a->reading.timestamp < b->reading.timestamp) {
        return -1; /* a comes before b chronologically */
    }
    if (a->reading.timestamp > b->reading.timestamp) {
        return 1;  /* a comes after b chronologically */
    }
    return 0;      /* Exact same timestamp (duplicate key K1) */
}

/* Allocates and initializes a leaf BST node holding a copy of `rec` */
static bst_node_t *node_create(const record_t *rec) {
    bst_node_t *node = malloc(sizeof(*node));
    if (node == NULL) {
        return NULL; /* Allocation failure */
    }
    node->rec = *rec;
    node->left = NULL;
    node->right = NULL;
    return node;
}

/* Allocates and initializes an empty BST store */
store_t *store_create(void) {
    store_t *s = malloc(sizeof(*s));
    if (s == NULL) {
        return NULL;
    }
    s->root = NULL;
    s->count = 0;
    return s;
}

/* Inserts `rec` into the BST ordered by timestamp; overwrites if timestamp already exists */
bool store_insert(store_t *s, const record_t *rec) {
    /* Guard against NULL store or record pointers */
    if (s == NULL || rec == NULL) {
        return false;
    }

    /* Special case: empty tree -> new node becomes the root */
    if (s->root == NULL) {
        bst_node_t *node = node_create(rec);
        if (node == NULL) {
            return false;
        }
        s->root = node;
        s->count = 1;
        return true;
    }

    /* Iteratively walk down the tree until finding a matching key or an empty child slot */
    bst_node_t *curr = s->root;
    while (1) {
        int cmp = record_compare(rec, &curr->rec);
        if (cmp == 0) {
            /* K1: timestamps are unique; overwrite existing record if matched */
            curr->rec = *rec; /* Note: s->count is NOT incremented on overwrite */
            return true;
        } else if (cmp < 0) {
            /* New timestamp is earlier -> go left */
            if (curr->left == NULL) {
                bst_node_t *node = node_create(rec);
                if (node == NULL) {
                    return false;
                }
                curr->left = node;
                s->count++;
                return true;
            }
            curr = curr->left;
        } else {
            /* New timestamp is later -> go right */
            if (curr->right == NULL) {
                bst_node_t *node = node_create(rec);
                if (node == NULL) {
                    return false;
                }
                curr->right = node;
                s->count++;
                return true;
            }
            curr = curr->right;
        }
    }
}

/* Searches the BST for `timestamp`; returns read-only pointer to record or NULL if absent */
const record_t *store_find(const store_t *s, time_t timestamp) {
    if (s == NULL || s->root == NULL) {
        return NULL;
    }

    /* Build a dummy target record carrying the search key for record_compare() */
    record_t target;
    memset(&target, 0, sizeof(target));
    target.reading.timestamp = timestamp;

    /* Standard iterative BST search: O(h) time (O(log n) balanced, O(n) monotonic chain) */
    const bst_node_t *curr = s->root;
    while (curr != NULL) {
        int cmp = record_compare(&target, &curr->rec);
        if (cmp == 0) {
            return &curr->rec; /* Found exact timestamp match */
        } else if (cmp < 0) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return NULL; /* Reached NULL leaf without finding timestamp */
}

/* Recursive in-order traversal (Left -> Node -> Right): visits records in sorted ascending time order */
static void walk_inorder(const bst_node_t *node, store_visit_fn visit, void *ctx) {
    if (node == NULL) {
        return;
    }
    walk_inorder(node->left, visit, ctx);
    visit(&node->rec, ctx);
    walk_inorder(node->right, visit, ctx);
}

/* Traverses all records in chronological order, invoking `visit(&rec, ctx)` on each */
void store_walk(const store_t *s, store_visit_fn visit, void *ctx) {
    if (s == NULL || visit == NULL) {
        return;
    }
    walk_inorder(s->root, visit, ctx);
}

/* Returns the number of stored records in O(1) time */
size_t store_count(const store_t *s) {
    return (s != NULL) ? s->count : 0;
}

/* Recursively computes subtree height in nodes (empty tree = 0, single root = 1) */
static size_t node_height(const bst_node_t *node) {
    if (node == NULL) {
        return 0;
    }
    size_t lh = node_height(node->left);
    size_t rh = node_height(node->right);
    return 1 + ((lh > rh) ? lh : rh);
}

/* Returns BST height in O(n) time (equals store_count when timestamps arrive monotonically) */
size_t store_height(const store_t *s) {
    return (s != NULL) ? node_height(s->root) : 0;
}

/* Post-order recursive helper (Left -> Right -> Free) so children are freed before parent */
static void destroy_nodes(bst_node_t *node) {
    if (node == NULL) {
        return;
    }
    destroy_nodes(node->left);
    destroy_nodes(node->right);
    free(node);
}

/* Frees every node in the BST and then the store control struct itself */
void store_destroy(store_t *s) {
    if (s == NULL) {
        return;
    }
    destroy_nodes(s->root);
    free(s);
}