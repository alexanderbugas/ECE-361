# HW8: a binary search tree ADT, ported from TutorialsPoint

*Drafted by Claude at the user's request, for the user to rewrite.*

## How to build and test

Run these from `hw08/`:

```bash
make                    # builds treestats and tests/test_bst with gcc -std=c11 -Wall -Wextra -g
make test               # runs the unit tests
make memcheck           # the same tests, rebuilt with -fsanitize=address,undefined
make clean              # removes everything make built
./treestats < FILE      # inserts the integers in FILE, in order; prints n and height
```

- `BinarySearchTree.c` is the original, kept for reference. Nothing builds it,
  and it is in `.gitignore`.

## Part 2: the crash

`bst_contains` was first a faithful port of the original's `search`, loop
and all. Under `make memcheck`, the first line of the report was:

```
bst.c:93:19: runtime error: member access within null pointer of type 'struct node'
```

- **Line 93** was `while (current->key != key)`, the original's
  `while(current->data != data)`.
- **The test:** `test_empty` in `tests/test_bst.c` searches for 5 in a tree
  with no keys. `current` starts as `t->root`, which is NULL, and the loop
  reads `current->key` before anything checks it.
- **Why the original never noticed:** its `main` always inserts seven keys
  before it searches, so `search` never ran on an empty tree.
- Without the sanitizers, `make test` printed 25 PASS lines and then
  `Segmentation fault`.

**The fix:** `bst_contains` now returns false, with 0 visits, when the tree
has no root, before the loop compares anything.

## Part 3: what order does to a tree

`treestats.c` reads integers until the end of the input, inserts them in that
order, and prints one line: `n 7, height 3`, `empty tree`, or
`not a number after 4 values` (exit status 1). At the user's request, Claude
wrote both the pseudocode and the code in one step; the user did not write
any of `treestats.c`. `insert_all` reads and inserts, `main` prints and
frees the tree.

The keys 1 to 1023, in increasing order:

```
$ seq 1 1023 | ./treestats
n 1023, height 1023
```

The same keys, shuffled:

```
$ seq 1 1023 | sort -R | ./treestats
n 1023, height 21
```

- `sort -R` gives a new order each run, so the shuffled height changes a
  little from run to run.


////////////////////////////[What insertion order does] //////////////////////////

Insertion order: increasing
-This insertion order creates a new branch for every leaf. A search takes as many visits as there are entries.

Number of visits a search can take for increasing:
-Sorted takes the most visits as it is equal to the amount of entries.

----------------------------------------------------------------------------------

Insertion order: decreasing
-This insertion order mimics the the characteristics of an increasing insertion order but with mirrored entries. 

Number of visits a search can take for decreasing:
-Sorted takes the most visits as it is equal to the amount of entries.

-----------------------------------------------------------------------------------

Insertion order: middle first
-This insertion order splits the weight of the branches equally and makes

Number of visits a search can take for middle first:
This tree grows logarithmically; where n is entries, for every doubling of n we have one more visit.

///////////////////////////////////////////////////////////////////////////////////

## Core concepts (the ones that took the most discussion)

*Drafted by Claude for Shine review. Each part says what the code does and
where the user and Claude went back and forth on it.*

### `struct bst` and `bst_t`: the opaque type

- `bst.h` has `typedef struct bst bst_t;`. `bst_t` is just another name for
  `struct bst`.
- `bst.c` completes it under the tag: `struct bst { ... };`, with no
  second typedef.
- Other files (`test_bst.c`, `treestats.c`) see only the typedef. They can
  hold a `bst_t *` but cannot look inside it or take its `sizeof`.
- The user's first `bst.c` had `typedef struct bst { key, left, right } bst_t;`:
  the typedef repeated, and the tree and a node were the same struct.

### Two structs: the tree and the node

- `struct node`: `key`, `left`, `right`. One per key, made by `malloc` in
  `bst_insert`.
- `struct bst`: only `root`. One per tree, made by `malloc` in
  `bst_create`. An empty tree is `root == NULL`.
- **Parent and child are not fields.** A node is the parent of whatever its
  `left` and `right` point to. The root is the one node nothing points to;
  `t->root` holds it.

### `bst_insert`: `current` and `parent`

- From the original's `insert`. `current` walks down; `parent` stays one
  step behind. When `current` becomes NULL, the new node goes on that side
  of `parent`.
- `key < parent->key` goes left; everything else goes right, so **an equal
  key goes right**.
- Empty tree: the new node becomes the root and the function returns 0 at
  once. Without that `return`, the loop would compare the node with itself
  and set `root->right = root` (Claude added it to the user's code).
- Worked example, the kind the Shine asks: insert 50 30 70 30.

  ```
          50
         /  \
       30    70
         \
          30        the second 30 is not < 30, so it goes right
  ```

  Finding 30 compares 50, then 30: **2 visits**.

### `bst_destroy`: one `free` per `malloc`, with no helper

- `free` releases exactly one block. `free(t->root)` frees the root only;
  every other node leaks and can no longer be reached.
- The user chose to write `bst.c` with only the six functions in `bst.h`,
  so there is no recursive helper over nodes. Instead, a loop:
  - root has no left child: save `root->right`, free the root, the saved
    right child becomes the root;
  - root has a left child: **rotate** it up, then loop again.
- The rotation, in this order, so nothing is overwritten before it is saved:

  ```c
  t->root = node->left;           /* the left child becomes the root */
  node->left = t->root->right;    /* its right subtree moves under node */
  t->root->right = node;          /* node goes below it, on the right */
  ```

- `free(t)` comes last, after every node.
- Example, 27 with children 14 and 35: rotate (14 becomes the root), free
  14, free 27, free 35, then `free(t)`. 4 `malloc`s, 4 `free`s.
- Where it went wrong: Claude once showed `t->root->left = t->root->left->right`
  as a way to *read* `node->left = child->right`. Used as code, without
  saving the child first, it loses that child and makes two nodes point at
  each other.

### `bst_size` and `bst_height` with no helper

- Each wraps a subtree in a local `struct bst` and calls itself:
  `struct bst left = { t->root->left };` then `bst_size(&left)`.
- `size = 1 + size(left) + size(right)`;
  `height = 1 + the larger of height(left), height(right)`; NULL or empty: 0.
- This works because they only read. `bst_destroy` cannot do it: it ends with
  `free(t)`, and the wrapper was never `malloc`ed.

### `bst_contains`: counting visits

- One visit per node compared; the root is the first.
- 31 in the seven keys: 27, 35, 31 = 3 visits. 15: 27, 14, 19, then NULL =
  3 visits (the NULL is not a node).
- **The most visits a search can take is the height.**

### The crash, the sanitizers and `make memcheck`

- The faithful port read `current->key` while `current` was NULL, in an
  empty tree. The original's `main` always inserted before searching.
- Plain `make test` said only `Segmentation fault`. `make memcheck` rebuilds
  with `-fsanitize=address,undefined`, which names the file and line.
- AddressSanitizer also reports leaks at exit, so `make memcheck` is the real
  test of `bst_destroy`: a `bst_destroy` that leaks still passes plain
  `make test`.
- `setvbuf(stdout, NULL, _IONBF, 0)` in the tests: without it, the crash
  threw away the PASS lines still waiting in the output buffer.

### Insertion order and height

| Order | Height = most visits | Doubling n |
|---|---|---|
| sorted (increasing or decreasing) | n | doubles the visits |
| best shape (middle first) | log₂(n + 1), rounded up | adds 1 visit |
| shuffled | about 2.5 × log₂ n at these sizes | adds a few visits |

- Best shape: each level holds twice the one above (1, 2, 4, ...), so a tree
  of height h holds at most 2^h − 1 keys. 1023 = 2¹⁰ − 1 fits in 10 levels.
- Increasing order sends every key right (a chain leaning right); decreasing
  sends every key left (the same chain, mirrored).
- Measured with `treestats`, five shuffles each: n 127 gave 12 to 16;
  n 1023 gave 20 to 22; n 65535 gave 37 to 43.

### Known limits (from Claude's check of the tests)

- If `bst_insert` sent equal keys **left**, every test would still pass: the
  duplicate test checks size 2 and height 2, which is the same either way.
  The user decided not to add more tests.
- `treestats` accepts a number too big for `int` (like `99999999999`)
  without an error; `scanf("%d")` does not report it.
