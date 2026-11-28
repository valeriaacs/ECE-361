# HW09: A Hash Table that Counts
Valeria Yanez Garcia

*Overview*
This project implements a separate-chaining hash table in C (`ht.h` and `ht.c`) that maps non-negative integer keys to occurrence counts.

- **`ht_create(size_t nbuckets)`:** Allocates and initializes an empty hash table with `nbuckets` chains on the heap, returning a pointer owned by the caller (who must free it with `ht_destroy`) or `NULL` if `nbuckets` is `0` or allocation fails. It uses `calloc` so every bucket head starts as `NULL` instead of garbage pointers, and calls `free(t)` before returning `NULL` if `calloc` fails so nothing leaks on partial allocation failure.
- **`ht_destroy(ht_t *t)`:** Releases all heap memory owned by the table—each linked-list node, the bucket pointer array, and finally the `ht_t` header struct—and returns nothing, safely ignoring `NULL`. Inside each bucket chain, it saves `curr->next` before calling `free(curr)` and frees `t->buckets` before `t` so it never reads freed memory (avoiding a use-after-free).
- **`ht_add(ht_t *t, int key)`:** Records one occurrence of `key` in bucket `key % nbuckets`, returning `0` on success or `-1` if `t` is `NULL`, `key < 0`, or `malloc` fails (leaving the table unchanged). It scans the target chain first to increment `curr->count` if `key` already exists—only allocating a new node at the front of the chain and incrementing `t->size` when `key` is new so `t->size` tracks distinct keys without duplicating nodes.
- **`ht_count(const ht_t *t, int key)`:** Looks up how many times `key` was added to the table, returning its `count` or `0` if `key` was never added, `key < 0`, or `t` is `NULL`. It computes `key % nbuckets` to jump directly to the single bucket chain where `key` can live and walks only that chain, avoiding a full-table scan while guarding `t == NULL` up front so it never dereferences a null pointer.
- **`ht_size(const ht_t *t)`:** Returns the number of distinct keys currently stored in the table, or `0` if `t` is `NULL` or empty. It returns the maintained t->size counter directly in a single step—after checking t == NULL to prevent a segmentation fault—rather than looping through and recounting every node across all chains.
- **`ht_longest_chain(const ht_t *t)`:** Scans every bucket chain and returns the maximum number of nodes in any single chain, or `0` if `t` is `NULL` or empty. It counts nodes per chain (not the sum of their `count` fields) because chain length measures collision depth and lookup time, checking `t == NULL` first so it never dereferences a null table pointer.

*How to Build and Test*
From inside the `hw09/` directory, build and run the test suite with strict C11 compiler warnings (`-Wall -Wextra -Werror`) and AddressSanitizer/UndefinedBehaviorSanitizer enabled:

```bash
make test

```

*Table 2 - Test: Why row 3 gives 10 and not 1, and why 1009 buckets fix it*
### Explanation
In row 3, every key is a multiple of 10 and `nbuckets` is 1000 (which is also divisible by 10), so `key % 1000` can only ever produce multiples of 10 (`0, 10, 20, ..., 990`), forcing all 1,000 keys into just 100 buckets of 10 keys each while leaving the other 900 buckets empty. Changing `nbuckets` to the prime number 1009 removes any shared factor with 10, allowing the remainders to wrap around across 1,000 distinct buckets with zero collisions (longest chain 1).