# HW08: Binary Search Tree ADT - A program that crashes
Valeria Yanez Garcia

*Overview*
This project ports TutorialsPoint's `BinarySearchTree.c` into a reusable, opaque binary search tree Abstract Data Type (`bst_t`) with no global variables, full dynamic memory management (`bst_destroy`), node visit tracking (`bst_contains`), and safe handling of empty and `NULL` trees. It also includes a unit test suite (`test_bst.c`), a command-line tree statistics tool (`treestats.c`) for measuring how insertion order affects tree height, and an optional `bst_remove` implementation.
In `btst.h`
- `bst_t *bst_create(void)`: Allocates and returns a new empty binary search tree on the heap, or `NULL` if allocation fails.
- `void bst_destroy(bst_t *t)`: Recursively frees every node in the tree and the `bst_t` struct itself (does nothing if `t` is `NULL`).
- `int bst_insert(bst_t *t, int key)`: Inserts `key` into the tree (smaller keys go left; equal or larger keys go right). Returns `0` on success, or `-1` if `t` is `NULL` or memory allocation fails.
- `bool bst_contains(const bst_t *t, int key, size_t *visits)`: Searches for `key` without printing and sets `*visits` (if non-`NULL`) to the number of nodes compared. Returns `true` if found, `false` otherwise (`false` and `0` visits if `t` is `NULL`).
- `size_t bst_size(const bst_t *t)`: Returns the total number of keys in the tree (`0` if `t` is `NULL` or empty).
- `size_t bst_height(const bst_t *t)`: Returns the number of nodes on the longest path from the root down (`0` if `t` is `NULL` or empty, `1` for a single-node tree).
- `int bst_remove(bst_t *t, int key)` *(Bonus)*: Removes the first copy of `key` reached by search, frees that single node, and returns `0` (or `-1` if `t` is `NULL` or `key` is not found).

*How to Build and Test*
- Build `treestats` and `test_bst`: `make`
- Run unit tests: `make test`
- Run unit tests with AddressSanitizer and UndefinedBehaviorSanitizer: `make memcheck`
- Run bonus `bst_remove` tests with sanitizers: `make bonus`
- Remove compiled binaries: `make clean`

*Memory behavior: Crash report*
### Part 2:
ERROR: AddressSanitizer: SEGV on unknown address 
### Explanation
Creating an empty tree with `bst_create` and calling `bst_contains(t, 42, &visits)` before inserting any keys (`test_empty_tree_search_crash`) triggers the crash in `tests/test_bst.c`
In TutorialsPoint's main always inserted seven elements into the global `root` before calling `search()`, so `root` was never `NULL` when derefencing `current->data`. 
### Part 3: 
Output for `seq 1 1013 | .\treestats:`
n 1023, height 1023
Output for `seq 1 1013 | sort -R | .\treestats:`
n 1023, height 24
### Explanation
Inserting elements in a sorted order creates a single, straight sequence with a height of 1023, while a shuffled order keeps the tree balanced with a height of 24. Because a search follows one path from the root down, searching a sorted tree can take up to 1023 visits in the worst case, whereas a shuffled tree only takes around 24 visits.