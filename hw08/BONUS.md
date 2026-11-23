# HW08 Bonus: BST Removal

## Original tree

The original seven keys are:

27, 14, 35, 10, 19, 31, 42

```text
        27
       /  \
     14    35
    / \   / \
   10 19 31 42
```

## After removing 10

10 is a leaf node because it has no children. It is removed directly.

```text
        27
       /  \
     14    35
      \   / \
      19 31 42
```

## After removing 14

14 has one child, 19. The node 14 is removed and replaced by its child.

```text
        27
       /  \
      19   35
          / \
         31 42
```

## After removing 27

27 has two children. Its in-order successor is 31, the smallest key in its right subtree.

The value 31 replaces 27, and the original node containing 31 is removed.

```text
        31
       /  \
      19   35
             \
              42
```

## Explanation

The removal operation handles three cases: leaf nodes, nodes with one child, and nodes with two children.

For a node with two children, the smallest key in its right subtree replaces the removed key. This maintains the binary search tree ordering property.
