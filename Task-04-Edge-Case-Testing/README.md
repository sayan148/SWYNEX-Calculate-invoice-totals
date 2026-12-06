# Swynex C Programming Internship — Task 04
## Project: Inventory Billing CLI (Simulated) — Test Edge Cases

### Objective
Test the existing Task 03 menu-driven inventory CLI against normal, boundary, invalid, and missing-input conditions. This task focuses on testing; it does not introduce a new production feature.

### Supplied input
- `practice-data.csv`: the 24-record synthetic practice dataset supplied for the earlier tasks.
- `inventory_menu.c`: the Task 03 C program under test.

### Test approach
`test_edge_cases.py` compiles the C program with GCC and runs it in a fresh temporary directory for each test. Each case receives scripted terminal input. Temporary folders isolate changes so one test cannot contaminate another. The test runner records expected behavior, pass/fail status, and observed output in `edge-case-results.csv` and `edge-case-test-log.txt`.

### Edge cases covered
1. Normal inventory listing and exit
2. Invalid menu choice
3. Alphabetic menu choice
4. Blank menu choice
5. Duplicate item ID
6. Negative quantity
7. Alphabetic unit price
8. Zero quantity, price, and stock boundary
9. Updating an unknown item ID
10. Negative stock update
11. Integer input beyond signed 64-bit range
12. Overlong menu input
13. Empty supplied CSV

### Observed result
- GCC compilation: successful with `-std=c11 -Wall -Wextra -Wpedantic`.
- Edge-case tests: **13/13 passed**.
- The empty-file case correctly exits with an error rather than treating an empty file as valid inventory.

### Assumptions and decisions
- Zero is permitted for quantity, unit price (in cents), and stock because the existing program validates non-negative integers.
- Negative values and non-numeric text are invalid.
- Item IDs must be unique.
- A missing item ID cannot be updated.
- Integer inputs must fit in a signed 64-bit `long long`.
- Test data remains synthetic; each test runs against an isolated temporary copy.
- The test runner uses Python 3 only as a test harness; the application being tested remains C.

### Limitations
- These are black-box functional tests, not a formal proof of correctness.
- The tests cover the documented cases above, not every possible operating-system or filesystem failure.
- The CSV parser is intentionally simple and does not support quoted commas inside fields.
- The program is a local, single-user simulation; concurrent writes and database transactions are outside scope.

### Reproduce
From this folder, run:

```bash
python3 test_edge_cases.py
```

Compile the application manually:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 inventory_menu.c -o inventory_menu
```

Run it in a directory containing `practice-data.csv`:

```bash
./inventory_menu
```
