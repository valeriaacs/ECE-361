#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

typedef struct bst bst_t; /* opaque */

/*
Allocates and initializes a new empty binary search tree on the heap.
Takes: nothing
Returns: pointer to the new bst_t (or NULL on allocation failure)
Assumes: caller will later pass the returned pointer to bst_destroy() to free memory
*/
bst_t *bst_create(void);

/*
Frees all nodes in the binary search tree and the bst_t struct itself.
Takes: pointer to a bst_t (does nothing if t is NULL)
Returns: nothing
Assumes: t is either NULL or a valid pointer returned by bst_create()
*/
void bst_destroy(bst_t *t);

/*
Inserts key into the binary search tree (smaller keys go left; equal or larger keys go right).
Takes: pointer to a bst_t and integer key to insert
Returns: 0 on success, or -1 if t is NULL or memory allocation fails (leaving the tree unchanged)
Assumes: t points to a valid bst_t (or is NULL, in which case it fails safely)
*/
int bst_insert(bst_t *t, int key);

/*
Searches the binary search tree for key and optionally records how many nodes were compared.
Takes: const pointer to a bst_t, integer key to search for, and optional pointer visits (may be NULL)
Returns: true if key is found in the tree, false otherwise (and sets *visits to 0 if t is NULL and visits is non-NULL)
Assumes: if visits is non-NULL, it points to a valid size_t
*/
bool bst_contains(const bst_t *t, int key, size_t *visits);

/*
Returns the total number of keys stored in the binary search tree.
Takes: const pointer to a bst_t
Returns: number of keys in the tree (or 0 if t is NULL or empty)
Assumes: t is either NULL or a valid pointer returned by bst_create()
*/
size_t bst_size(const bst_t *t);

/*
Returns the height of the binary search tree (number of nodes on the longest path from the root down).
Takes: const pointer to a bst_t
Returns: height of the tree (0 if t is NULL or empty, 1 for a single-node tree)
Assumes: t is either NULL or a valid pointer returned by bst_create()
*/
size_t bst_height(const bst_t *t);

/*BONUS PROBLEM*/
/*
Removes one copy of key (the first one reached by search) and frees that single node.
Takes: pointer to a bst_t and integer key to remove
Returns: 0 on success, or -1 if t is NULL or key is not in the tree (leaving the tree unchanged)
Assumes: t points to a valid bst_t (or is NULL, in which case it fails safely)
*/
int bst_remove(bst_t *t, int key);

#endif /* BST_H */