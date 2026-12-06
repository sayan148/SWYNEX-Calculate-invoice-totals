# Swynex C Programming Internship — Task 03: Implement Menu and Validation

## Objective
Implement an interactive menu for the simulated inventory billing CLI and validate user input for menu choices and inventory operations.

## Files
- `inventory_menu.c` — C11 source code with interactive menu.
- `practice-data.csv` — supplied synthetic practice inventory (24 records), retained unchanged.
- `inventory-store.csv` — local persistent working inventory used by the demonstration.
- `menu-demo-output.txt` — demonstration of listing and adding a record.
- `update-stock-output.txt` — demonstration of updating stock and saving.
- `menu-restart-output.txt` — fresh process reload proving the saved record and stock persist.
- `validation-*.txt` — negative validation evidence.
- `validation-results.csv` — expected vs observed results.

## Build
Requires GCC or another C11-compatible compiler:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 inventory_menu.c -o inventory_menu
```

## Run
Place `inventory_menu.c`, `practice-data.csv`, and `inventory-store.csv` in the same directory. If `inventory-store.csv` does not exist, the program initializes it from `practice-data.csv`.

```sh
./inventory_menu
```

On Windows, run `inventory_menu.exe` after compiling with GCC/MinGW.

## Menu
1. View inventory
2. Add inventory item
3. Update item stock
4. Save inventory
5. Exit (saves before exit)

## Demonstrated workflow
- Loaded 24 supplied practice records.
- Added synthetic record `ITEM-9002,MenuDemo,2,125,8`.
- Updated its stock to 6 and saved the file.
- Started a new program process and confirmed that 25 records loaded and `ITEM-9002` retained stock 6.

## Validation and assumptions
- Menu accepts only options 1 through 5.
- IDs and names must be non-empty; commas are not accepted because the CSV implementation uses simple unquoted fields.
- Duplicate IDs are rejected.
- Quantity, unit price (integer cents), and stock must be non-negative whole numbers; blank, negative, and non-numeric values are rejected.
- Stock updates require an existing item ID.
- The supplied CSV field order remains `item_id,name,quantity,unit_price,stock`.
- `ITEM-9002` / `MenuDemo` is synthetic demonstration data; supplied input is not overwritten.
- Changes made in memory are written when Save or Exit is selected. The program also saves on Exit.
- Save uses a temporary file followed by rename to reduce risk of partial writes.

## Limitations
- Local single-user CSV simulation; no database, authentication, concurrent-user locking, or audit trail.
- CSV fields cannot contain commas or quoted multiline values.
- Maximum 1,000 records; fixed-size input buffers are used.
- This task focuses on menu navigation and validation, not a production point-of-sale system.
