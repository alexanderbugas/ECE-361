# HW9: a hash table that counts keys, with separate chaining

*Drafted by Claude at the user's request, for the user to rewrite.*

## How to build and test

Run these from `hw09/`:

```bash
make                    # builds tests/test_ht with gcc -std=c11 -Wall -Wextra -g
make test               # runs the unit tests; fails if any test fails
make memcheck           # the same tests, rebuilt with -fsanitize=address,undefined
make clean              # removes everything make built
```

## Restrictions from the handout

### Files (push by Sun, Nov 29, 11:59pm, in hw09/)
- [ ] `ht.h`
- [ ] `ht.c`
- [ ] `tests/test_ht.c`
- [ ] `Makefile`: `make`, `make test`, `make memcheck`, `make clean`, as in HW8
- [ ] `README.md`: build and test, and the two sentences on Table 2
- [ ] `AI_USAGE.md`

### ht.h
- Exactly the interface from Part 1, with the handout's names and types.
- `typedef struct ht ht_t;` is opaque.
- A comment on each function: what it takes, what it returns, what it assumes.

### ht.c
- `struct ht` and the node struct are complete here and nowhere else.
- Nothing is global.
- Separate chaining: each bucket is a linked list of the keys that land in it.
- A key's bucket is `key % nbuckets`.
- Keys are never negative.
- Suggested starting point: Karumanchi's chaining code (14, problem 1), turned
  into this ADT.

### What each function must do (Table 1)
| Function           | Rule |
| ------------------ | ---- |
| `ht_create`        | a new, empty table with `nbuckets` buckets, all empty; NULL if `nbuckets` is 0 or memory runs out, and nothing leaked |
| `ht_destroy`       | frees every node, the bucket array, and the table; NULL does nothing |
| `ht_add`           | counts one more of `key`; a key already in its chain: count goes up by 1; a new key: a new node with count 1, at the **front** of the chain; returns 0, or -1 if `t` is NULL or memory runs out, and then the table is unchanged |
| `ht_count`         | how many times `key` was added; 0 if never, or if `t` is NULL |
| `ht_size`          | the number of **different** keys; 0 for NULL |
| `ht_longest_chain` | the number of nodes in the longest chain; 0 for an empty table or NULL |

### tests/test_ht.c must test, at least
- [ ] 0 buckets gives NULL
- [ ] an empty table
- [ ] one key added three times: count 3, size 1
- [ ] two keys in the same bucket, 5 and 15 with 10 buckets, both counted right;
      25, never added, counted 0
- [ ] 1 to 1000, each counted once
- [ ] the four rows of Table 2
- [ ] NULL arguments
- [ ] destroying full tables
- [ ] PASS or FAIL per test, and a nonzero exit status on failure

### Table 2: the longest chain
| Keys added           | Buckets | Longest chain |
| -------------------- | ------- | ------------- |
| 1, 2, 3, ..., 1000   | 10      | 100           |
| 1, 2, 3, ..., 1000   | 1000    | 1             |
| 10, 20, 30, ..., 10000 | 1000  | 10            |
| 10, 20, 30, ..., 10000 | 1009  | 1             |

## Part 1: the ht ADT

### The structs
- `struct node`: `key`, `count`, `next`. Claude chose these fields.
- `struct ht`: `nbuckets` and `buckets`, an array of chain heads. Claude chose
  these fields.
- `struct ht` also keeps `size`, the number of different keys. The user chose
  this.

### Function notes
- **`ht_create`**: returns NULL for 0 buckets. It mallocs the table, then
  callocs the bucket array so every chain head starts NULL. If the calloc
  fails, it frees the table first, so nothing leaks. The user wrote it from
  the textbook's `ht_create`, with the checks Claude pointed out.
- **`ht_destroy`**: does nothing for NULL. For each bucket, it walks the chain
  and saves `next` before freeing each node, then frees the bucket array and
  the table. The user adapted it from the textbook's `ht_destroy`.
- **`ht_add`**: returns -1 for NULL. It finds the bucket with `key % nbuckets`
  and walks that chain; if the key is there, its count goes up by 1. If not,
  it mallocs a new node with count 1 and puts it at the front of the chain.
  The search comes before the malloc, so a failed malloc leaves the table
  unchanged. Claude wrote the pseudocode and the code, from the textbook's
  `ht_put` and `chain_find`; the user approved it.
- **`ht_count`**: returns 0 for NULL. It finds the bucket with
  `key % nbuckets`, the same way `ht_add` does, and walks only that chain.
  It returns the node's count if it finds the key, and 0 if it reaches the
  end of the chain. The user wrote it, from the textbook's `ht_get` and
  `chain_find`.
- **`ht_size`**: returns 0 for NULL, otherwise the `size` field.
  `ht_create` sets it to 0, and `ht_add` adds 1 only when it makes a new
  node, so a repeated key does not count again. The user wrote it, with the
  field changes Claude pointed out.
- **`ht_longest_chain`**: returns 0 for NULL. For each bucket, it counts the
  nodes in the chain and keeps the largest count. An empty table gives 0,
  because every chain is empty. The user wrote it, using the same loops as
  `ht_destroy`.

## Part 2: tests

Claude wrote `tests/test_ht.c` from a plan the user approved, in the layout
of `hw08/tests/test_bst.c`. `check(cond, name)` prints PASS or FAIL; `main`
prints a summary and returns 1 if any test failed. Each test creates and
destroys its own tables, so `make memcheck` finds any leak.

| Test | What it checks |
| --- | --- |
| `test_zero_buckets` | `ht_create(0)` is NULL |
| `test_empty` | 10 buckets, nothing added: size 0, longest chain 0, count of 5 is 0 |
| `test_one_key_three_times` | 7 added three times: count 3, size 1, longest chain 1 |
| `test_same_bucket` | 5 and 15 with 10 buckets: each count 1, size 2, longest chain 2; 25 counted 0 |
| `test_one_to_thousand` | 1 to 1000 in 1000 buckets: each counted once, size 1000 |
| `test_table2` | the four rows of Table 2, one `check_table2_row` call each |
| `test_null` | NULL to every function: -1 from `ht_add`, 0 from the rest, `ht_destroy(NULL)` does nothing |
| `test_destroy_full` | 1000 keys, the even ones twice, in 7 buckets, then destroyed |
| `test_shine_example` | extra, the user's choice: 12 5 22 5 with 10 buckets; count of 5 is 2, size 3, longest chain 2, 32 counted 0 |

`make test` prints 35 PASS lines and `35 passed, 0 failed`. `make memcheck`
prints the same, with no sanitizer reports.

## Why row 3 gives 10, and why 1009 buckets fix it

Row 3 gives a longest chain of 10 because of the way the buckets are sorted with modulo division that assigns the key to a bucket. When the operation is done
on the list of keys, only buckets that end in 0 are used because of the pattern of the keys. Using 1009 makes it so that the number of buckets does not share a dividing 
factor with the number 10 (the number all keys except for 0 ends in)

## Decisions
- The user decided to keep the handout's parameter names (`t`, `key`,
  `nbuckets`) in `ht.h`.
- Claude wrote `ht.h` with side comments laid out as in `hw08/bst.h`.
- Claude wrote `ht.c` as skeletons: the two structs and six stub functions
  marked TODO.
- The user chose to keep a `size` counter in `struct ht` for `ht_size`.
- Claude wrote the Makefile, modeled on the HW8 Makefile.
- The user wrote `ht_count`, `ht_size` and `ht_longest_chain`, and fixed
  `ht_create` and `ht_destroy` after Claude's review.
- The user chose to add the Shine example as an extra test.
