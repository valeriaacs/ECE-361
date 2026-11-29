#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>
#include <stdio.h>
#include "aux.h"
#include "fsm.h"
#include "store.h"

/**
 * report_generate() - Queries the primary BST store and auxiliary hash table
 * (S4) to print the shipment summary report (Q6) to `out`.
 */
void report_generate(FILE *out,
                     const store_t *store,
                     const aux_t *aux,
                     state_t final_state,
                     int total_excursion_ticks);

#endif /* REPORT_H */