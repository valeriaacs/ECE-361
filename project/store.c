#include <stdlib.h>
#include <string.h>
#include "store.h"

typedef struct bst_node {
    record_t rec;
    struct bst_node *left;
    struct bst_node *right;
} bst_node_t;

struct store {
    bst_node_t *root;
    size_t count;
};

int record_compare(const record_t *a, const record_t *b) {
    if (a->reading.timestamp < b->reading.timestamp) {
        return -1;
    }
    if (a->reading.timestamp > b->reading.timestamp) {
        return 1;
    }
    return 0;
}

static bst_node_t *node_create(const record_t *rec) {
    bst_node_t *node = malloc(sizeof(*node));
    if (node == NULL) {
        return NULL;
    }
    node->rec = *rec;
    node->left = NULL;
    node->right = NULL;
    return node;
}

store_t *store_create(void) {
    store_t *s = malloc(sizeof(*s));
    if (s == NULL) {
        return NULL;
    }
    s->root = NULL;
    s->count = 0;
    return s;
}

bool store_insert(store_t *s, const record_t *rec) {
    if (s == NULL || rec == NULL) {
        return false;
    }

    if (s->root == NULL) {
        bst_node_t *node = node_create(rec);
        if (node == NULL) {
            return false;
        }
        s->root = node;
        s->count = 1;
        return true;
    }

    bst_node_t *curr = s->root;
    while (1) {
        int cmp = record_compare(rec, &curr->rec);
        if (cmp == 0) {
            /* K1: timestamps are unique; overwrite existing record if matched */
            curr->rec = *rec;
            return true;
        } else if (cmp < 0) {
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

const record_t *store_find(const store_t *s, time_t timestamp) {
    if (s == NULL || s->root == NULL) {
        return NULL;
    }

    record_t target;
    memset(&target, 0, sizeof(target));
    target.reading.timestamp = timestamp;

    const bst_node_t *curr = s->root;
    while (curr != NULL) {
        int cmp = record_compare(&target, &curr->rec);
        if (cmp == 0) {
            return &curr->rec;
        } else if (cmp < 0) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return NULL;
}

static void walk_inorder(const bst_node_t *node, store_visit_fn visit, void *ctx) {
    if (node == NULL) {
        return;
    }
    walk_inorder(node->left, visit, ctx);
    visit(&node->rec, ctx);
    walk_inorder(node->right, visit, ctx);
}

void store_walk(const store_t *s, store_visit_fn visit, void *ctx) {
    if (s == NULL || visit == NULL) {
        return;
    }
    walk_inorder(s->root, visit, ctx);
}

size_t store_count(const store_t *s) {
    return (s != NULL) ? s->count : 0;
}

static size_t node_height(const bst_node_t *node) {
    if (node == NULL) {
        return 0;
    }
    size_t lh = node_height(node->left);
    size_t rh = node_height(node->right);
    return 1 + ((lh > rh) ? lh : rh);
}

size_t store_height(const store_t *s) {
    return (s != NULL) ? node_height(s->root) : 0;
}

static void destroy_nodes(bst_node_t *node) {
    if (node == NULL) {
        return;
    }
    destroy_nodes(node->left);
    destroy_nodes(node->right);
    free(node);
}

void store_destroy(store_t *s) {
    if (s == NULL) {
        return;
    }
    destroy_nodes(s->root);
    free(s);
}
