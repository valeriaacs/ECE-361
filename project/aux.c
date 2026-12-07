#include <stdlib.h> /* malloc, calloc, free */
#include "aux.h"    /* aux_t opaque struct, aux_entry_t, state_t, record_t */

/* Singly linked list node used for separate chaining inside each hash bucket */
typedef struct aux_node {
    aux_entry_t entry;      /* Aggregate stats for one state (count, transitions, min/max temp) */
    struct aux_node *next;  /* Pointer to the next collided node in the same bucket */
} aux_node_t;

/* Complete definition of the S4 hash table (opaque outside aux.c) */
struct aux {
    aux_node_t **buckets;   /* Dynamic array of bucket head pointers */
    size_t bucket_count;    /* Total number of buckets in the array */
    bool has_prev;          /* True after at least one tick has been recorded */
    state_t prev_state;     /* State recorded on the immediately preceding tick */
};

/* Maps an enum state_t key to a bucket index in [0, bucket_count - 1] */
static size_t hash_state(state_t key, size_t bucket_count) {
    /* Knuth multiplicative hash on enum state_t; odd multiplier preserves parity and spreads keys */
    return ((size_t)key * 2654435761u) % bucket_count;
}

/* Allocates and initializes an empty hash table with `bucket_count` buckets */
aux_t *aux_create(size_t bucket_count) {
    /* Reject a zero-sized table to avoid divide-by-zero in modulo */
    if (bucket_count == 0) {
        return NULL;
    }

    /* Allocate the top-level hash table control struct */
    aux_t *table = malloc(sizeof(*table));
    if (table == NULL) {
        return NULL;
    }

    /* Allocate bucket array and zero-initialize all head pointers to NULL */
    table->buckets = calloc(bucket_count, sizeof(*table->buckets));
    if (table->buckets == NULL) {
        free(table); /* Clean up control struct if bucket allocation fails */
        return NULL;
    }

    /* Initialize metadata and transition-tracking state */
    table->bucket_count = bucket_count;
    table->has_prev = false;
    table->prev_state = STATE_SEALED;
    return table;
}

/* Updates aggregate statistics for `key` using `rec`, inserting a new node if unseen */
bool aux_record(aux_t *table, state_t key, const record_t *rec) {
    /* Guard against NULL table or record pointers */
    if (table == NULL || rec == NULL) {
        return false;
    }

    /* Compute bucket index and start at the head of that bucket's chain */
    size_t idx = hash_state(key, table->bucket_count);
    aux_node_t *curr = table->buckets[idx];

    /* Walk the bucket chain to see if this state already has an entry */
    while (curr != NULL) {
        if (curr->entry.key == key) {
            /* Existing state found: increment total tick count in this state */
            curr->entry.count++;
            /* Increment transitions only on the first tick ever or when entering from a different state */
            if (!table->has_prev || table->prev_state != key) {
                curr->entry.transitions++;
            }
            /* Update minimum temperature observed in this state */
            if (rec->reading.temp_c < curr->entry.min_temp_c) {
                curr->entry.min_temp_c = rec->reading.temp_c;
            }
            /* Update maximum temperature observed in this state */
            if (rec->reading.temp_c > curr->entry.max_temp_c) {
                curr->entry.max_temp_c = rec->reading.temp_c;
            }
            /* Remember this state as the previous tick's state for next call */
            table->has_prev = true;
            table->prev_state = key;
            return true;
        }
        curr = curr->next; /* Advance to next node in collision chain */
    }

    /* State not in table yet: allocate a new node for it */
    aux_node_t *node = malloc(sizeof(*node));
    if (node == NULL) {
        return false; /* Out of memory; table remains unchanged */
    }

    /* Initialize aggregate fields from this first observation of `key` */
    node->entry.key = key;
    node->entry.count = 1;
    node->entry.transitions = 1;
    node->entry.min_temp_c = rec->reading.temp_c;
    node->entry.max_temp_c = rec->reading.temp_c;

    /* Insert new node at the head of the bucket's linked list in O(1) time */
    node->next = table->buckets[idx];
    table->buckets[idx] = node;

    /* Record this state as the previous state for transition detection */
    table->has_prev = true;
    table->prev_state = key;
    return true;
}

/* Looks up the aggregate entry for `key`; returns pointer to entry or NULL if absent */
const aux_entry_t *aux_lookup(const aux_t *table, state_t key) {
    /* Guard against NULL table */
    if (table == NULL) {
        return NULL;
    }

    /* Hash `key` to its bucket and scan the chain for an exact match */
    size_t idx = hash_state(key, table->bucket_count);
    const aux_node_t *curr = table->buckets[idx];
    while (curr != NULL) {
        if (curr->entry.key == key) {
            return &curr->entry; /* Return read-only pointer to stored entry */
        }
        curr = curr->next;
    }
    return NULL; /* Key not found in bucket chain */
}

/* Visits every stored entry across all buckets, calling `visit(entry, ctx)` */
void aux_walk(const aux_t *table, aux_visit_fn visit, void *ctx) {
    /* Guard against NULL table or callback */
    if (table == NULL || visit == NULL) {
        return;
    }

    /* Iterate through every bucket slot */
    for (size_t i = 0; i < table->bucket_count; i++) {
        const aux_node_t *curr = table->buckets[i];
        /* Walk the linked list in bucket `i` */
        while (curr != NULL) {
            visit(&curr->entry, ctx);
            curr = curr->next;
        }
    }
}

/* Counts how many buckets currently hold at least one node */
size_t aux_used_buckets(const aux_t *table) {
    if (table == NULL) {
        return 0;
    }

    size_t used = 0;
    /* Check each bucket head; non-NULL means at least one state hashed here */
    for (size_t i = 0; i < table->bucket_count; i++) {
        if (table->buckets[i] != NULL) {
            used++;
        }
    }
    return used;
}

/* Sums `entry.count` across all nodes in the table (total recorded ticks) */
size_t aux_total_count(const aux_t *table) {
    if (table == NULL) {
        return 0;
    }

    size_t total = 0;
    /* Traverse all buckets and add up each state's tick count */
    for (size_t i = 0; i < table->bucket_count; i++) {
        const aux_node_t *curr = table->buckets[i];
        while (curr != NULL) {
            total += curr->entry.count;
            curr = curr->next;
        }
    }
    return total;
}

/* Frees every linked-list node, the bucket array, and the table struct itself */
void aux_destroy(aux_t *table) {
    /* Safe no-op on NULL */
    if (table == NULL) {
        return;
    }

    /* Free every node in every bucket's collision chain */
    for (size_t i = 0; i < table->bucket_count; i++) {
        aux_node_t *curr = table->buckets[i];
        while (curr != NULL) {
            aux_node_t *next = curr->next; /* Save next pointer BEFORE freeing curr to avoid use-after-free */
            free(curr);
            curr = next;
        }
    }
    free(table->buckets); /* Free the array of bucket pointers */
    free(table);          /* Free the table control struct */
}