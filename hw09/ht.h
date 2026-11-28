#ifndef HT_H
#define HT_H

#include <stddef.h>

typedef struct ht ht_t; /* opaque */

/*
 * Allocates and initializes a new empty hash table with nbuckets chains.
 * Takes:   nbuckets (number of buckets).
 * Returns: pointer to the new table (caller owns it and must call ht_destroy),
 *          or NULL if nbuckets == 0 or memory allocation fails.
 * Assumes: nbuckets > 0 for a valid table (returns NULL if 0).
 */
ht_t *ht_create(size_t nbuckets);

/*
 * Frees all chain nodes, the bucket pointer array, and the table struct itself.
 * Takes:   t (pointer to table, or NULL).
 * Returns: nothing.
 * Assumes: t was returned by ht_create and is not used after this call (NULL is a no-op).
 */
void ht_destroy(ht_t *t);

/*
 * Records one occurrence of key in the table (inserting a new node with count 1
 * at the front of bucket (key % nbuckets), or incrementing an existing node's count).
 * Takes:   t (pointer to table), key (integer key to insert).
 * Returns: 0 on success, or -1 if t is NULL, key < 0, or memory allocation fails
 *          (leaving the table unchanged on failure).
 * Assumes: t is a valid table from ht_create (or NULL) and key >= 0.
 */
int ht_add(ht_t *t, int key);

/*
 * Queries how many times key has been added to the table.
 * Takes:   t (pointer to table, or NULL), key (integer key to look up).
 * Returns: count for key, or 0 if key was never added, key < 0, or t is NULL.
 * Assumes: t is a valid table from ht_create (or NULL) and key >= 0.
 */
size_t ht_count(const ht_t *t, int key);

/*
 * Queries the number of distinct keys currently stored in the table.
 * Takes:   t (pointer to table, or NULL).
 * Returns: count of unique keys, or 0 if t is NULL or empty.
 * Assumes: t is a valid table from ht_create (or NULL).
 */
size_t ht_size(const ht_t *t);

/*
 * Computes the maximum number of nodes across all bucket chains.
 * Takes:   t (pointer to table, or NULL).
 * Returns: length of the longest chain, or 0 if t is NULL or empty.
 * Assumes: t is a valid table from ht_create (or NULL).
 */
size_t ht_longest_chain(const ht_t *t);

#endif /* HT_H */