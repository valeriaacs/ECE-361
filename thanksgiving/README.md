### Thanksgiving Contest: Who gets the last slice of pie?
Valeria Yanez Garcia

*Design Choice and Trade-offs*
I chose an order-statistic binary search tree—a structure we focused on in class—built recursively in-order so it stays balanced up to 1,000,000 guests, paired with a flexible array member (`char name[]`) to pack each guest's name tightly into a single allocation. This optimizes for execution speed (O(log n) elimination per guest even for large `k`) while giving up the smaller per-node memory footprint of a singly or doubly linked circular list (since each tree node stores two child pointers and a subtree count).

*How It Works*
- **Two-Pass Balanced Construction (`pie_count_guests`, `pie_build_tree`):** Counts the non-empty guest lines in `stdin`, rewinds the stream, and recursively builds a perfectly balanced binary search tree in-order (`Left -> Root -> Right`) with one `malloc` per guest and zero auxiliary guest arrays.
- **Order-Statistic Elimination (`pie_remove_kth`):** Each node maintains a `size` field tracking how many seated guests remain in its subtree. Using `pos = (pos + (k - 1)) % rem` to skip full laps around the table, each elimination walks down the tree in O(log n) steps, frees the departing guest immediately, and updates subtree counts.

*How to Build and Test*
From the repository root directory:

```bash
gcc -std=c11 -O2 -o pie thanksgiving/*.c
./pie 2 < family.txt