# Pharmacy Management System (C)

A menu-driven console **Pharmacy Management System** written in C for the **Programming for Problem Solving Laboratory** course-end project (I B.Tech I Semester, Regulation VCE-R25, Batch No. 17, Department of Information Technology, Vardhaman College of Engineering, Hyderabad). It supports SDG 3 (Good Health and Well-being) by blocking expired medicine sales and tracking low stock.

## Features
- **Add, restock, and delete medicines:** Validates positive unique IDs, non-empty names, non-negative quantities, positive prices, and expiry months (`1–12`) and years (`>= 2000`).
- **Alphabetical stock view:** Copies the in-memory array and sorts medicines alphabetically by name (case-insensitive bubble sort) before display.
- **Case-insensitive search:** Matches partial medicine names using `strstr` and lowercase copies.
- **Billing with 5% GST:** Supports up to 20 items per bill, combines duplicate medicine IDs onto one line, blocks expired or out-of-stock items, deducts stock, and applies 5% GST (`GST_RATE`).
- **Reports:** Lists medicines below `LOW_STOCK` (`10`), medicines expired or expiring within 3 months using the system date (`time.h`), and cumulative bills from `sales.txt`.
- **Safe input handling:** Uses `fgets` with `sscanf` (`getInt`, `getFloat`, `getString`) so invalid input doesn't crash the loop.

## Data Model & Storage
- **In-memory array:** Up to `200` `struct Medicine` entries (`id`, `name`, `quantity`, `price`, `expMonth`, `expYear`).
- **Files created at runtime (`|`-separated plain text):**
  - `medicines.txt` — medicine inventory records
  - `sales.txt` — appended bill summaries (`billNo|MM/YYYY|items|total`)

## Build & Run
Compile with GCC (zero warnings with `-Wall -Wextra`):

```bash
gcc -Wall -Wextra -o pharmacy pharmacy.c
```

Run the executable:
- **Windows:** `pharmacy.exe`
- **Linux / macOS:** `./pharmacy`

## Author
- Pulijala Shrihaan (`26881A1251`), Batch No. 17, Department of Information Technology, Vardhaman College of Engineering, Hyderabad

Course Facilitator: Dr. Sameera Khan, Assistant Professor, Department of Information Technology
