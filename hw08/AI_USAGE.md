# AI usage: HW8

*Written by Claude.*

## Tools

- **Claude (Claude Code, in VS Code).** Used throughout, at the user's
  request.

## What it was used for

- **The opaque type.** The user asked whether the struct in `bst.c` must be
  named `bst_t`. Claude explained the struct tag and, at the user's request,
  replaced the user's `typedef struct bst {...} bst_t;` with `struct node`
  and `struct bst` in `bst.c`.
- **`BinarySearchTree.c`:** Claude added the original from Canvas to
  `hw08/`, unchanged, and later to `.gitignore` at the user's request.
- **`bst.h`:** the user wrote the prototypes and comments. At the user's
  request, Claude rewrote the comments with takes / assumes / returns lines,
  which moved the height text out of `bst_size`'s comment. Some "assumes"
  lines are Claude's wording.
- **`bst_create`:** Claude wrote pseudocode; the user wrote the code.
- **`bst_destroy`:** the user's first version freed only the root. Claude
  explained why and wrote pseudocode. The user chose to use only the
  functions declared in `bst.h`, so Claude explained a loop that rotates
  and frees, answered questions on parent, child and the rotation, and gave
  the final code in the chat; the user put it in `bst.c`.
- **`bst_insert`:** the user's pseudocode was the recursive textbook form,
  which does not fit `bst_insert(bst_t *, int)`; Claude explained why and
  wrote a loop version from the original's `insert`. The user wrote the
  top of the function; Claude wrote the loop and added a missing `return 0`
  in the user's empty-tree branch.
- **`bst_contains`, `bst_size`, `bst_height`:** Claude wrote them at the
  user's request ("finish up writing the rest"). `bst_contains` was first a
  faithful port of `search`, crash included.
- **`tests/test_bst.c` and `Makefile`:** Claude wrote them, modeled on HW7,
  ran `make memcheck` until the empty-tree test crashed, put the first
  report line in `README.md`, and only then fixed `bst_contains`. At the
  user's request, Claude added side comments and put the tests in the
  handout's order.
- **`treestats.c`:** Claude wrote the pseudocode and the code in one step,
  at the user's request, and ran both 1-to-1023 runs.
- **Explanations.** What `make memcheck` is; what insertion order does to
  the height and to the number of visits, with the math (n, log₂(n + 1)) and
  measured shuffled heights. These are in `README.md`.
- **Checking.** Claude ran `treestats` on edge-case inputs and planted 18
  bugs, one at a time, in scratch copies of `bst.c`. The tests caught 17,
  three of them (leaks in `bst_destroy`) only under `make memcheck`. They
  miss one: equal keys sent left. The user decided not to add tests.
- **`README.md` and this file.** Drafted by Claude for the user to rewrite.
  The two sentences on insertion order are the user's.

## What it got wrong

- To explain `node->left = child->right`, Claude wrote
  `t->root->left = t->root->left->right` "with only the names your code
  already has". It read like code to paste in. Without `child` saved first,
  it loses the left child and makes two nodes point at each other; the user
  used it and Claude's review found the damage. Claude then showed the two
  correct orders side by side.
- The first time the tests crashed, every PASS line was lost: output to a
  pipe is buffered, and the crash discarded the buffer. Claude added
  `setvbuf(stdout, NULL, _IONBF, 0)` to the tests.
- Claude's first side comments in `test_bst.c` ran into the long `check`
  lines; Claude moved them to a second column.
- Asked to ignore everything that is not a deliverable, Claude wrote an
  allow list (`hw08/*` plus `!` lines), a style the repository had never
  used. The user had only meant that the built programs are not
  deliverables; Claude replaced it with three named lines.
- The README first said Claude wrote `treestats.c` "from pseudocode", which
  could read as the user's pseudocode. Claude wrote both; the line now says so.
