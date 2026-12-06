# Swynex C Programming Internship — Task 02: Persist Inventory Records

## Objective
Extend the simulated inventory CLI workflow by storing inventory records in a local CSV file so that changes remain available after the program exits and is started again.

## Files
- `inventory_persistence.c` — C source code.
- `inventory_persistence` — compiled executable (rebuild on your machine using the command below).
- `practice-data.csv` — supplied synthetic 24-record input, retained unchanged.
- `inventory-store.csv` — persistent working inventory created from the supplied input and updated during the demonstration.
- `init-output.txt`, `add-output.txt`, `update-output.txt` — command output evidence.
- `list-before.txt`, `list-after-restart.txt` — inventory views before and after modifications; the latter is from a separate program invocation.
- `validation-results.csv` — expected/observed validation cases and evidence.
- `duplicate-output.txt`, `invalid-output.txt`, `negative-test-codes.txt` — negative-test evidence.

## Build
Requires GCC or another C11-compatible compiler:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 inventory_persistence.c -o inventory_persistence
```

## Run the demonstration
Run these commands in the project directory:

```sh
./inventory_persistence init practice-data.csv inventory-store.csv
./inventory_persistence list inventory-store.csv
./inventory_persistence add inventory-store.csv ITEM-9001 DemoWidget 2 150 12
./inventory_persistence set-stock inventory-store.csv ITEM-9001 9
./inventory_persistence list inventory-store.csv
```

The final `list` command is a new process invocation. It reloads the file from disk and demonstrates persistence. On Windows, run the executable as `inventory_persistence.exe` and use the same arguments.

## Data fields and assumptions
The stored CSV retains the supplied field order and names: `item_id,name,quantity,unit_price,stock`.
- `item_id` is a unique text key; duplicate IDs are rejected.
- `name` is a fictional item name.
- `quantity` and `stock` are non-negative whole numbers.
- `unit_price` is treated as integer cents per unit, consistent with Task 01's documented assumption. The supplied dictionary does not specify currency or unit.
- `init` copies the supplied data into a separate persistent store and refuses to overwrite an existing store.
- `add` appends a new unique record.
- `set-stock` updates only the stock field for an existing ID.
- The source practice CSV is not modified. `DemoWidget` / `ITEM-9001` is a clearly synthetic demonstration record.
- Writes go to a temporary file first and then replace the store file, reducing the chance of leaving a partially written inventory.

## Validation
See `validation-results.csv`. The checks cover initialization (24 records), adding a record, updating stock, reloading in a separate process, duplicate-ID rejection, and negative-stock rejection. Expected and observed results are recorded alongside evidence files.

## Limitations
- This is a local simulated CLI, not a database-backed or multi-user inventory system.
- CSV parsing supports simple comma-separated fields only; quoted values and commas inside names are not supported.
- The program stores at most 1,000 records per run and uses fixed-size buffers for IDs and names.
- It does not implement authentication, concurrent access locking, audit history, backups, tax, discounts, or currency conversion.
- `quantity` is retained as a record field; the stock-update command changes only `stock`. It does not automatically decrement stock when an invoice is calculated.
