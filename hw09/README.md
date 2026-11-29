# HW9: A Counting Hash Table

`ht` is a hash table that counts how often each `int` key was added, using separate chaining:
each bucket is a linked list of the keys that land in it. A key's bucket is `key % nbuckets`. A key
already in its chain gets its count raised by 1; a new key gets a new node with count 1 at the
front of the chain. There are no globals, and the structs are complete only in `ht.c`.

| File | What it does |
|---|---|
| `ht.h` / `ht.c` | the `ht` ADT: create, destroy, add, count, size, longest chain |
| `tests/test_ht.c` | unit tests for `ht` |

## Build

From the `hw09/` directory:

```sh
make
```

This builds `ht.o` and the unit tests, `tests/test_ht`, with `-std=c11 -Wall -Wextra -g`, without
sanitizers. There is no main program; the ADT is used through the tests.

## Test

```sh
make test
```

This builds the unit tests if needed, then runs `./tests/test_ht`. It prints `PASS` or `FAIL` for
each test and exits with a nonzero status if any test fails. The tests cover:

- 0 buckets gives `NULL`
- an empty table: size 0, longest chain 0, a key counted 0
- one key added three times: count 3, size 1
- two keys in the same bucket (5 and 15 with 10 buckets) both counted 1, and 25, never added,
  counted 0
- 1 to 1000, each counted once
- the four rows of Table 2 (longest chain)
- `NULL` arguments to every function
- destroying full tables

## Memory check

```sh
make memcheck
```

This removes all build files, rebuilds everything with `-fsanitize=address,undefined`, and runs
`make test`. AddressSanitizer reports invalid memory use, UndefinedBehaviorSanitizer reports
undefined behavior such as following a NULL pointer, and on Linux LeakSanitizer reports leaks at
exit. Any of these makes the run fail. Afterwards it removes the sanitized build files again, so a
later plain `make` doesn't mix sanitized and plain object files.

## Clean

```sh
make clean
```

This removes `ht.o`, `tests/test_ht.o`, and `tests/test_ht`.

## Table 2: Why 1009 buckets

| Keys added | Buckets | Longest chain |
|---|---|---|
| 1, 2, 3, …, 1000 | 10 | 100 |
| 1, 2, 3, …, 1000 | 1000 | 1 |
| 10, 20, 30, …, 10000 | 1000 | 10 |
| 10, 20, 30, …, 10000 | 1009 | 1 |

Why row 3 gives 10 and not 1, and why 1009 buckets fix it:
Because the keys are multiples of 10 only 100 of the 1000 buckets can be used due to `key % 1000`. 1009 fixes this because it is prime, so all 1000 keys end up in different buckets.