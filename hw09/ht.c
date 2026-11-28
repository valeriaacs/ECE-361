#include "ht.h"
#include <stdint.h>
#include <stdlib.h>

/* Linked-list node representing one unique key and its insertion count */
struct node {
    int key;
    size_t count;
    struct node *next;
};

/* Complete definition of the opaque hash table ADT */
struct ht {
    size_t nbuckets;       /* number of chains in buckets array */
    size_t size;           /* count of distinct keys currently stored */
    struct node **buckets; /* heap array of chain head pointers */
};

/*
 * Allocates and initializes a new empty hash table with nbuckets chains.
 * Returns NULL if nbuckets is 0 or any allocation fails (without leaking).
 */
ht_t *ht_create(size_t nbuckets) {
    if (nbuckets == 0) {
        return NULL; /* zero buckets cannot hold keys */
    }
    if (nbuckets > SIZE_MAX / sizeof(struct node *)) {
        return NULL; /* guard against multiplication overflow */
    }

    ht_t *t = malloc(sizeof *t); /* allocate table header struct */
    if (t == NULL) {
        return NULL;
    }

    /* allocate bucket array and zero-initialize all chain heads to NULL */
    t->buckets = calloc(nbuckets, sizeof *t->buckets);
    if (t->buckets == NULL) {
        free(t); /* clean up header struct before returning on failure */
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

/*
 * Walks every bucket chain to free all nodes, then frees the bucket array
 * and the table struct itself. Safely ignores NULL.
 */
void ht_destroy(ht_t *t) {
    if (t == NULL) {
        return;
    }

    for (size_t i = 0; i < t->nbuckets; i++) {
        struct node *curr = t->buckets[i];
        while (curr != NULL) {
            struct node *next = curr->next; /* save next pointer before freeing curr */
            free(curr);
            curr = next;
        }
    }

    free(t->buckets); /* free the array of bucket pointers */
    free(t);          /* free the table struct last */
}

/*
 * Adds one occurrence of key to bucket (key % nbuckets).
 * Increments count if key already exists; otherwise inserts a new node
 * with count 1 at the front of the chain and increments distinct size.
 */
int ht_add(ht_t *t, int key) {
    if (t == NULL || key < 0) {
        return -1; /* reject NULL table or negative keys */
    }

    size_t idx = (size_t)key % t->nbuckets; /* compute target bucket index */

    /* search existing chain for key */
    for (struct node *curr = t->buckets[idx]; curr != NULL; curr = curr->next) {
        if (curr->key == key) {
            curr->count++; /* key already present: bump frequency only */
            return 0;
        }
    }

    /* key not found: allocate a new node for the front of the chain */
    struct node *node = malloc(sizeof *node);
    if (node == NULL) {
        return -1; /* leave table unchanged if allocation fails */
    }

    node->key = key;
    node->count = 1;
    node->next = t->buckets[idx]; /* link new node ahead of old chain head */
    t->buckets[idx] = node;       /* update bucket head to the new node */
    t->size++;                    /* increment distinct key count */
    return 0;
}

/*
 * Returns how many times key was added to the table, or 0 if absent / t is NULL.
 */
size_t ht_count(const ht_t *t, int key) {
    if (t == NULL || key < 0) {
        return 0;
    }

    size_t idx = (size_t)key % t->nbuckets; /* compute target bucket index */
    for (const struct node *curr = t->buckets[idx]; curr != NULL; curr = curr->next) {
        if (curr->key == key) {
            return curr->count; /* found key: return stored frequency */
        }
    }
    return 0; /* key not found in chain */
}

/*
 * Returns the number of distinct keys stored in the table (0 if t is NULL).
 */
size_t ht_size(const ht_t *t) {
    if (t == NULL) {
        return 0;
    }
    return t->size;
}

/*
 * Scans all buckets and returns the node count of the longest chain.
 */
size_t ht_longest_chain(const ht_t *t) {
    if (t == NULL || t->size == 0) {
        return 0; /* empty or NULL table has longest chain 0 */
    }

    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t len = 0;
        /* count nodes along bucket i's chain */
        for (const struct node *curr = t->buckets[i]; curr != NULL; curr = curr->next) {
            len++;
        }
        if (len > longest) {
            longest = len; /* update maximum chain length seen so far */
        }
    }
    return longest;
}