# Inventory Billing CLI (Simulated)

## Purpose
A small C command-line program that reads the supplied synthetic inventory CSV, validates quantities against stock, calculates line totals and an invoice total using integer cents, and writes a readable invoice report.

## Files
- `inventory_billing.c` — C source.
- `inventory_billing` — compiled executable for this environment (rebuild from source on another machine).
- `practice-data.csv` — unchanged supplied 24-row practice input.
- `mock-input.json` — supplied mock input retained as a reference; the CLI reads CSV, not JSON.
- `data-dictionary.csv` — supplied field dictionary.
- `invoice-output.txt` — sample output generated from the supplied practice data.
- `validation-results.csv` — completed copy of the supplied validation template.
- `normal-test.csv`, `empty-input.csv`, `constraint-input.csv` — small, clearly synthetic test fixtures.
- `normal-output.txt`, `constraint-output.txt` — test output evidence. Empty-input evidence is the captured error and exit code in `validation-results.csv`.

## Build and run
Requires a C compiler such as GCC.

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 inventory_billing.c -o inventory_billing
./inventory_billing practice-data.csv invoice-output.txt
```

Optional arguments are input CSV path and output report path. If omitted, the program uses `practice-data.csv` and `invoice-output.txt` in the current directory.

## Input fields and assumptions
The CSV header must be exactly:
`item_id,name,quantity,unit_price,stock`

- `item_id`: text identifier.
- `name`: fictional item name.
- `quantity`: non-negative whole number; invoiceable quantity must be greater than zero.
- `unit_price`: interpreted as integer cents per unit because the task explicitly requires integer-cent arithmetic. The supplied dictionary says “Unit price” but does not define a currency or unit; this cents interpretation is an explicit project assumption.
- `stock`: non-negative whole number.

Each accepted line is `quantity × unit_price_cents`. All arithmetic is integer-based; no floating-point calculations are used. Rows with quantity greater than stock are rejected and excluded from the invoice total. Zero quantity is rejected. No tax, discount, shipping, or currency conversion is applied. Input data is synthetic, and the original supplied CSV is retained unchanged.

## Demonstration result
The supplied practice file has 24 records. The program accepts 17 rows and rejects 7 rows where requested quantity exceeds available stock. The accepted invoice total is **23,361 cents** (displayed as 233.61 generic currency units; no currency is specified by the supplied data).

## Validation
Three test cases are recorded in `validation-results.csv`:
1. Normal case: expected and observed total 850 cents.
2. Empty/header-only input: expected and observed error, exit code 2.
3. Constraint violation: one over-stock row rejected; valid control row produces 250 cents.

The practice-data demonstration is additionally recorded in `invoice-output.txt`. Tests were run locally after compiling with GCC using `-Wall -Wextra -Wpedantic`; compilation completed without warnings.

## Limitations
- CSV parser expects the documented five-column header and simple comma-separated fields; quoted fields containing commas are not supported.
- `name` and `item_id` must fit the fixed buffers in the source.
- The program is a simulated CLI, not a production inventory or payment system.
- The program does not modify stock, persist transactions, calculate tax/discounts, or handle multiple currencies.
