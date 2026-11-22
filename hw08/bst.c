#include "bst.h"

#include <stdlib.h>

/*
Node structure adapted directly from TutorialsPoint's `struct node` in BinarySearchTree.c,
keeping the original field names (`data`, `leftChild`, `rightChild`).
*/
struct node {
    int data;
    struct node *leftChild;
    struct node *rightChild;
};

/*
Opaque binary search tree handle replacing TutorialsPoint's global `struct node *root`.
Stores the root pointer and cached node count so bst_size() runs in O(1).
*/
struct bst {
    struct node *root;
    size_t size;
};

/*
Recursively frees all nodes in post-order (children before parent).
Origin: new helper for bst_destroy() (TutorialsPoint's BinarySearchTree.c had no free logic).
*/
static void destroy_nodes(struct node *n) {
    if (n == NULL) {
        return;
    }
    destroy_nodes(n->leftChild);
    destroy_nodes(n->rightChild);
    free(n);
}

/*
Recursively computes the height of a subtree (number of nodes on longest path from n down; empty = 0, single node = 1).
Origin: new helper for bst_height() (not present in TutorialsPoint's BinarySearchTree.c).
*/
static size_t node_height(const struct node *n) {
    if (n == NULL) {
        return 0;
    }
    size_t left_h = node_height(n->leftChild);
    size_t right_h = node_height(n->rightChild);
    return 1 + (left_h > right_h ? left_h : right_h);
}

/*
Allocates and initializes a new empty binary search tree on the heap.
Origin: new ADT constructor replacing the global `struct node *root = NULL;` in BinarySearchTree.c.
*/
bst_t *bst_create(void) {
    bst_t *t = malloc(sizeof(*t));
    if (t == NULL) {
        return NULL;
    }
    t->root = NULL;
    t->size = 0;
    return t;
}

/*
Frees every node in the tree and then frees the bst_t struct itself.
Origin: new ADT destructor (TutorialsPoint's BinarySearchTree.c never freed allocated nodes).
*/
void bst_destroy(bst_t *t) {
    if (t == NULL) {
        return;
    }
    destroy_nodes(t->root);
    free(t);
}

/*
Inserts key into the binary search tree: smaller keys go left, all others (equal or larger) go right.
Origin: adapted from `void insert(int data)` in TutorialsPoint's BinarySearchTree.c,
keeping `tempNode`, `current`, and `parent`, while removing global `root` and reporting allocation errors.
*/
int bst_insert(bst_t *t, int key) {
    if (t == NULL) {
        return -1;
    }

    struct node *tempNode = malloc(sizeof(*tempNode));
    if (tempNode == NULL) {
        return -1;
    }
    tempNode->data = key;
    tempNode->leftChild = NULL;
    tempNode->rightChild = NULL;

    /* If tree is empty */
    if (t->root == NULL) {
        t->root = tempNode;
        t->size = 1;
        return 0;
    }

    struct node *current = t->root;
    struct node *parent = NULL;

    while (1) {
        parent = current;

        /* Go to left of the tree */
        if (key < parent->data) {
            current = current->leftChild;

            /* Insert to the left */
            if (current == NULL) {
                parent->leftChild = tempNode;
                t->size++;
                return 0;
            }
        } else {
            /* Go to right of the tree (equal or larger keys) */
            current = current->rightChild;

            /* Insert to the right */
            if (current == NULL) {
                parent->rightChild = tempNode;
                t->size++;
                return 0;
            }
        }
    }
}

/*
Searches the tree for key and writes the number of nodes compared to *visits (if non-NULL).
Origin: adapted from `struct node* search(int data)` in TutorialsPoint's BinarySearchTree.c,
keeping `current` while removing printf calls and fixing the empty-tree NULL dereference crash.
*/
bool bst_contains(const bst_t *t, int key, size_t *visits) {
    if (visits != NULL) {
        *visits = 0;
    }
    if (t == NULL || t->root == NULL) {
        return false;
    }

    const struct node *current = t->root;
    while (current != NULL) {
        if (visits != NULL) {
            (*visits)++;
        }
        if (key == current->data) {
            return true;
        } else if (key < current->data) {
            current = current->leftChild;
        } else {
            current = current->rightChild;
        }
    }

    return false;
}

/*
Returns the total number of keys currently stored in the tree.
Origin: new ADT accessor (not present in TutorialsPoint's BinarySearchTree.c).
*/
size_t bst_size(const bst_t *t) {
    if (t == NULL) {
        return 0;
    }
    return t->size;
}

/*
Returns the height of the tree (0 if t is NULL or empty, 1 for a single-node tree).
Origin: new ADT accessor (not present in TutorialsPoint's BinarySearchTree.c).
*/
size_t bst_height(const bst_t *t) {
    if (t == NULL) {
        return 0;
    }
    return node_height(t->root);
}

/*BONUS PROBLEM*/
/*
Removes one copy of key (the first reached by search) and frees exactly one node.
New ADT operation
*/
int bst_remove(bst_t *t, int key) {
    if (t == NULL || t->root == NULL) {
        return -1;
    }

    struct node *parent = NULL;
    struct node *current = t->root;

    /* Find the first node matching key */
    while (current != NULL && current->data != key) {
        parent = current;
        if (key < current->data) {
            current = current->leftChild;
        } else {
            current = current->rightChild;
        }
    }

    /* Key not found: tree remains unchanged */
    if (current == NULL) {
        return -1;
    }

    /* Case 3: Node has two children */
    if (current->leftChild != NULL && current->rightChild != NULL) {
        struct node *succ_parent = current;
        struct node *succ = current->rightChild;

        /* Find smallest key in right subtree (leftmost descendant) */
        while (succ->leftChild != NULL) {
            succ_parent = succ;
            succ = succ->leftChild;
        }

        /* Replace current's value with successor's value */
        current->data = succ->data;

        /* Unlink successor (which has no leftChild) so we free succ instead */
        if (succ_parent == current) {
            succ_parent->rightChild = succ->rightChild;
        } else {
            succ_parent->leftChild = succ->rightChild;
        }

        free(succ);
        t->size--;
        return 0;
    }

    /* Cases 1 & 2: Node has 0 or 1 child */
    struct node *child = (current->leftChild != NULL) ? current->leftChild : current->rightChild;

    if (parent == NULL) {
        t->root = child;
    } else if (parent->leftChild == current) {
        parent->leftChild = child;
    } else {
        parent->rightChild = child;
    }

    free(current);
    t->size--;
    return 0;
}