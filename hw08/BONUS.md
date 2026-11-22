# Homework 8 Bonus: `bst_remove` Trace

## Initial Tree (`27, 14, 35, 10, 19, 31, 42`)
```text
        27           -------------- 1
       /  \
     14    35        -------------- 2
    / \    / \
  10  19  31  42     -------------- 3

Total nodes: 7
Height: 3

## CASE 0 (leaf node): After removin 10 
        27          
       /  \
     14    35        
      \    / \
      19  31  42     

Total nodes: 6
Height: 3
Explanation: 10 has no left or right children, so its parent (14) simply sets `leftChild = NULL` and node 10 is freed.

## CASE 1 (right child only): After removing 14 
        27
       /  \
     19    35
           / \
          31  42

Total nodes: 5
Height: 3
Explanation: 14 has no left child and one right child (19), so 19 takes 14 place as `27->leftChild` and node 14 is freed.         

## CASE 2 (both left and right subtrees present): After removing 27
        31
       /  \
     19    35
             \
              42

Total nodes: 4
Height: 3
Explanation: 27 has two children (19 and 35), so it is replaced by the smallest key in its right subtree (31, the leftmost node of 35). 31 is copied into the root node, `35->leftChild` is set to `NULL`, and that single 31 node is freed.       