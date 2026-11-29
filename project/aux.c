#include <stdlib.h>
#include "aux.h"

typedef struct aux_node {
    aux_entry_t entry;
    struct aux_node *next;
} aux_node_t;

struct aux {
    aux_node_t **buckets;
    size_t bucket_count;
    bool has_prev;
    state_t prev_state;
};

static size_t hash_state(state_t key, size_t bucket_count) {
    /* Knuth multiplicative hash on enum state_t */
    return ((size_t)key * 2654435761u) % bucket_count;
}

aux_t *aux_create(size_t bucket_count) {
    if (bucket_count == 0) {
        return NULL;
    }

    aux_t *table = malloc(sizeof(*table));
    if (table == NULL) {
        return NULL;
    }

    table->buckets = calloc(bucket_count, sizeof(*table->buckets));
    if (table->buckets == NULL) {
        free(table);
        return NULL;
    }

    table->bucket_count = bucket_count;
    table->has_prev = false;
    table->prev_state = STATE_SEALED;
    return table;
}

bool aux_record(aux_t *table, state_t key, const record_t *rec) {
    if (table == NULL || rec == NULL) {
        return false;
    }

    size_t idx = hash_state(key, table->bucket_count);
    aux_node_t *curr = table->buckets[idx];

    while (curr != NULL) {
        if (curr->entry.key == key) {
            curr->entry.count++;
            if (!table->has_prev || table->prev_state != key) {
                curr->entry.transitions++;
            }
            if (rec->reading.temp_c < curr->entry.min_temp_c) {
                curr->entry.min_temp_c = rec->reading.temp_c;
            }
            if (rec->reading.temp_c > curr->entry.max_temp_c) {
                curr->entry.max_temp_c = rec->reading.temp_c;
            }
            table->has_prev = true;
            table->prev_state = key;
            return true;
        }
        curr = curr->next;
    }

    aux_node_t *node = malloc(sizeof(*node));
    if (node == NULL) {
        return false;
    }

    node->entry.key = key;
    node->entry.count = 1;
    node->entry.transitions = 1;
    node->entry.min_temp_c = rec->reading.temp_c;
    node->entry.max_temp_c = rec->reading.temp_c;
    node->next = table->buckets[idx];
    table->buckets[idx] = node;

    table->has_prev = true;
    table->prev_state = key;
    return true;
}

const aux_entry_t *aux_lookup(const aux_t *table, state_t key) {
    if (table == NULL) {
        return NULL;
    }

    size_t idx = hash_state(key, table->bucket_count);
    const aux_node_t *curr = table->buckets[idx];
    while (curr != NULL) {
        if (curr->entry.key == key) {
            return &curr->entry;
        }
        curr = curr->next;
    }
    return NULL;
}

void aux_walk(const aux_t *table, aux_visit_fn visit, void *ctx) {
    if (table == NULL || visit == NULL) {
        return;
    }

    for (size_t i = 0; i < table->bucket_count; i++) {
        const aux_node_t *curr = table->buckets[i];
        while (curr != NULL) {
            visit(&curr->entry, ctx);
            curr = curr->next;
        }
    }
}

size_t aux_used_buckets(const aux_t *table) {
    if (table == NULL) {
        return 0;
    }

    size_t used = 0;
    for (size_t i = 0; i < table->bucket_count; i++) {
        if (table->buckets[i] != NULL) {
            used++;
        }
    }
    return used;
}

size_t aux_total_count(const aux_t *table) {
    if (table == NULL) {
        return 0;
    }

    size_t total = 0;
    for (size_t i = 0; i < table->bucket_count; i++) {
        const aux_node_t *curr = table->buckets[i];
        while (curr != NULL) {
            total += curr->entry.count;
            curr = curr->next;
        }
    }
    return total;
}

void aux_destroy(aux_t *table) {
    if (table == NULL) {
        return;
    }

    for (size_t i = 0; i < table->bucket_count; i++) {
        aux_node_t *curr = table->buckets[i];
        while (curr != NULL) {
            aux_node_t *next = curr->next;
            free(curr);
            curr = next;
        }
    }
    free(table->buckets);
    free(table);
}