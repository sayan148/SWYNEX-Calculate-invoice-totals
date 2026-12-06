#!/usr/bin/env python3
"""Black-box edge-case tests for the Swynex Inventory Billing CLI."""
import csv, pathlib, subprocess, tempfile, shutil, sys

ROOT = pathlib.Path(__file__).resolve().parent
base = ROOT
SOURCE = ROOT / "inventory_menu.c"
PRACTICE = ROOT / "practice-data.csv"
CASES = []

def run_case(name, inputs, check, expected, setup=None):
    with tempfile.TemporaryDirectory(prefix="swynex-edge-") as td:
        work = pathlib.Path(td)
        shutil.copy(PRACTICE, work / "practice-data.csv")
        if setup:
            setup(work)
        exe = work / "inventory_menu"
        build = subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Wpedantic",
             "-g", str(SOURCE), "-o", str(exe)],
            capture_output=True, text=True
        )
        if build.returncode:
            observed = "COMPILE ERROR: " + build.stderr
            ok = False
        else:
            proc = subprocess.run([str(exe)], input=inputs, text=True,
                                  capture_output=True, cwd=work, timeout=5)
            output = proc.stdout + proc.stderr
            ok = check(output, proc.returncode, work)
            observed = output.replace("\r", "").strip()
        CASES.append((name, expected, "PASS" if ok else "FAIL", observed[:900]))

def contains(s):
    return lambda out, code, work: s in out

run_case("Normal list and exit", "1\n5\n",
         lambda o,c,w: c == 0 and "Total records: 24" in o and "Inventory saved. Goodbye." in o,
         "Displays 24 supplied records and exits after saving.")
run_case("Invalid menu choice", "9\n5\n",
         lambda o,c,w: c == 0 and "Validation error: choose a menu option from 1 to 5." in o,
         "Rejects menu choice 9 and continues.")
run_case("Alphabetic menu choice", "hello\n5\n",
         lambda o,c,w: c == 0 and "Validation error: choose a menu option from 1 to 5." in o,
         "Rejects non-numeric menu text.")
run_case("Blank menu choice", "\n5\n",
         lambda o,c,w: c == 0 and "Validation error: choose a menu option from 1 to 5." in o,
         "Rejects blank menu input.")
run_case("Duplicate item ID", "2\nITEM-0001\n5\n",
         lambda o,c,w: c == 0 and "Validation error: duplicate item ID." in o,
         "Rejects an existing item ID.")
run_case("Negative quantity", "2\nEDGE-NEG\nNegativeCase\n-1\n5\n",
         lambda o,c,w: c == 0 and "Validation error: enter a non-negative whole number." in o,
         "Rejects negative quantity.")
run_case("Alphabetic unit price", "2\nEDGE-ALPHA\nAlphaCase\n1\nabc\n5\n",
         lambda o,c,w: c == 0 and "Validation error: enter a non-negative whole number." in o,
         "Rejects non-numeric unit price.")
run_case("Zero values boundary", "2\nEDGE-ZERO\nZeroCase\n0\n0\n0\n4\n5\n",
         lambda o,c,w: c == 0 and "Item added. Save using option 4." in o and
         "Saved 25 records to inventory-store.csv." in o and
         "EDGE-ZERO,ZeroCase,0,0,0" in (w/"inventory-store.csv").read_text(),
         "Accepts zero quantity, zero price, and zero stock.")
run_case("Unknown item ID update", "3\nDOES-NOT-EXIST\n5\n",
         lambda o,c,w: c == 0 and "Validation error: item ID not found." in o,
         "Rejects stock update for an unknown item.")
run_case("Negative stock update", "3\nITEM-0001\n-7\n5\n",
         lambda o,c,w: c == 0 and "Validation error: enter a non-negative whole number." in o,
         "Rejects negative stock and leaves saved record unchanged.")
run_case("Integer overflow input", "2\nEDGE-OVER\nOverflowCase\n999999999999999999999999999\n5\n",
         lambda o,c,w: c == 0 and "Validation error: enter a non-negative whole number." in o,
         "Rejects integer values outside signed 64-bit range.")
run_case("Overlong menu input", "x"*80 + "\n5\n",
         lambda o,c,w: c == 0 and "Validation error: menu choice is too long." in o,
         "Rejects menu input longer than the input buffer.")
run_case("Empty practice file", "5\n",
         lambda o,c,w: c == 1 and "ERROR: cannot load inventory-store.csv or practice-data.csv" in o,
         "Fails safely when supplied CSV is empty.",
         setup=lambda w: (w/"practice-data.csv").write_text(""))

report = base/"edge-case-results.csv"
with report.open("w", newline="") as f:
    writer=csv.writer(f); writer.writerow(["test_case","expected_result","observed_status","observed_evidence"])
    writer.writerows(CASES)
summary = f"Edge-case test summary: {sum(x[2]=='PASS' for x in CASES)}/{len(CASES)} passed.\n"
for name, expected, status, observed in CASES:
    summary += f"\n[{status}] {name}\nExpected: {expected}\nObserved:\n{observed}\n"
(base/"edge-case-test-log.txt").write_text(summary)
print(summary)
sys.exit(0 if all(x[2]=="PASS" for x in CASES) else 1)
