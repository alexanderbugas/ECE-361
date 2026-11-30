# AI usage: HW9

*Written by Claude.*

## Tools

- **Claude (Claude Code, in VS Code).** Used throughout, at the user's
  request, one part at a time at the user's direction.

## What it was used for

- **`ht.h`:** Claude wrote it from Part 1, with the handout's prototypes and
  names unchanged, and takes / assumes / returns comments laid out as in
  `hw08/bst.h`.
- **`ht.c` skeleton:** Claude wrote the includes, `struct node` (key, count,
  next), `struct ht` (nbuckets, buckets), and six stub functions.
- **`README.md` skeleton:** Claude listed every rule from the handout, with
  checklists for the files and the required tests, and empty notes for each
  function.
- **The textbook code.** The user pasted a separate-chaining table from the
  textbook. Claude explained which parts fit this ADT, which must change
  (`safe_malloc` and `safe_calloc` exit instead of returning NULL or -1),
  and which to drop (`Entry`, `ht_remove`, `main`).
- **`ht_create`:** the user wrote it from the textbook's version. Claude's
  review found no check for 0 buckets, no check of `malloc`/`calloc`, and a
  leak if `calloc` failed; the user fixed all three. Later the user's
  `t->size = 0` came before the NULL check; Claude pointed it out and the
  user moved it.
- **`ht_destroy`:** Claude pointed to the textbook's `ht_destroy`. The user
  adapted it; Claude's review found `int i` (a sign-compare warning) and a
  leftover `free(n->entry)`, which the user fixed. Claude added the side
  comments to `ht_create` and `ht_destroy` at the user's request.
- **`ht_add`:** Claude wrote pseudocode for the four remaining functions.
  The user approved the `ht_add` pseudocode, and Claude wrote the code.
- **`ht_count`, `ht_size`, `ht_longest_chain`:** the user wrote them.
  Claude reviewed them. For `ht_size`, the user chose to keep a `size`
  counter; Claude explained the three changes it needs (the field, setting
  it to 0, `size++` on new keys only).
- **`Makefile`:** Claude wrote it, modeled on the HW8 Makefile.
- **`tests/test_ht.c`:** Claude proposed a plan, the user approved it and
  chose to add the Shine example (12 5 22 5) as an extra test, and Claude
  wrote it, in the layout of `hw08/tests/test_bst.c`.
- **Explanations.** How the textbook code maps to the ADT; what Table 2 row 3
  is, why it gives 10, and why 1009 buckets give 1. The two sentences in
  `README.md` are the user's.
- **Checking.** Claude planted bugs in scratch copies of `ht.c`. A destroy
  that frees no nodes passes `make test` and is caught only by
  `make memcheck`. Adding new keys at the back instead of the front passes
  every test: the interface cannot see chain order. `size++` on repeated
  keys is caught. Claude also showed that `ht_create(SIZE_MAX)` returns NULL
  through the `calloc`-fails path in a plain build, but stops under the
  sanitizers unless `ASAN_OPTIONS=allocator_may_return_null=1` is set.
- **`README.md` and this file.** Drafted by Claude for the user to rewrite.
  The function notes for `ht_count`, `ht_size` and `ht_longest_chain` are
  Claude's drafts.

## What it got wrong

- The approved test plan said destroying full tables was already covered by
  the other tests. When writing the file, Claude added a separate
  `test_destroy_full` anyway, because the handout lists it. That was a
  change to the approved plan, and Claude reported it afterward rather
  than asking first.
- The Shine test's comment says bucket 2 is `22 -> 12`, but no check in the
  test confirms that order; Claude only pointed this out later, when
  looking for false positives.
- The two `check(1, ...)` lines for destroy always print PASS. They show only
  that nothing crashed; whether every node is freed is checked by
  `make memcheck`, not by `make test`.
