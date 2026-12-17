# Pharmacy Management System (C)

A menu-driven console **Pharmacy Management System** written in ISO C99 for the **A9501 - Programming for Problem Solving** course-end project (Batch 17, Department of Information Technology, Vardhaman College of Engineering, Hyderabad). It supports SDG 3 (Good Health & Well-being) through prescription tracking, expiry validation, and low-stock monitoring.

## Features
- **Inventory browsing:** View stock sorted via insertion sort by medicine code, price (low to high), or lowest stock.
- **Keyword search:** Case-insensitive partial search across medicine names and therapeutic categories.
- **Dispensing & 5% GST billing:** Enforces mandatory prescribing doctor names for `Rx` medicines, checks live stock, deducts dispensed units, and prints invoices with 5% GST (`GST_PERCENT`).
- **Bill returns & stock rollback:** Cancels billed invoices (`'X'`) and automatically restores dispensed quantities to stock.
- **Bill history & patient search:** View recent invoices with item summaries or search bills by partial patient name.
- **Admin panel (3-attempt lock):** Add medicines with `MM/YYYY` expiry validation (2026-2035), restock and update expiry dates, safely block removal of medicines referenced in active bills, view low-stock (`< 10` units) and sales reports, and load 8 sample medicines.
- **Safe input handling:** Reads all input via `fgets` and validates numbers with `strtol` and `strtod`.

## Data Model & Persistence
- **In-memory structures:** `Medicine` (up to 100), `PrescriptionBill` (up to 500), and `BillItem` (up to 3,000).
- **Files created on first run:**
  - `medicines.dat` - binary array of `Medicine` records
  - `rx_bills.dat` - binary array of `PrescriptionBill` headers
  - `rx_items.dat` - binary array of `BillItem` entries linking bills to medicine codes
  - `pharmacylog.txt` - append-only `|`-separated timestamped audit log

## Build & Run
Compile with strict C99 flags (zero warnings):

```bash
gcc -Wall -Wextra -std=c99 -o pharmacy pharmacy.c
```

Run the executable:
- **Windows:** `pharmacy.exe`
- **Linux / macOS:** `./pharmacy`

On an empty inventory, open **Option 7 (Pharmacy admin panel)** and run **Option 6 (Load sample medicines)** to populate 8 sample entries. Check `ADMIN_PASSWORD` in `pharmacy.c` for the default admin password.

## Testing
Passed 24 scripted test cases across three consecutive sessions (including AddressSanitizer and UndefinedBehaviorSanitizer checks).

## Team (Batch 17)
- Bogaraju Shivacharan (`26881A1249`)
- Premnath Shravani (`26881A1250`)
- Pulijala Shrihaan (`26881A1251`)

Course Facilitator: Mr. P. Dastagiri Reddy, Assistant Professor, Department of IT
