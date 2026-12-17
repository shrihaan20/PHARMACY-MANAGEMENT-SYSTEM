/*
 * ====================================================================
 * PHARMACY MANAGEMENT SYSTEM
 * Course : Programming for Problem Solving Laboratory (Course End Project)
 * Batch  : 17    SDG 3 - Good Health & Well-being
 * Dept.  : Information Technology, Vardhaman College of Engineering
 * ====================================================================
 *
 * Concepts used : structures, arrays, modular functions, strings,
 *                 binary + text file handling, input validation,
 *                 insertion sort, partial search, date/time library
 *
 * Files (created in the working folder on first run):
 *   medicines.dat   binary - every Medicine record
 *   rx_bills.dat    binary - every PrescriptionBill header
 *   rx_items.dat    binary - every BillItem (bill <-> medicine link)
 *   pharmacylog.txt text   - timestamped audit log of each action
 *
 * Build: gcc -Wall -Wextra -std=c99 -o pharmacy pharmacy.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ------------------------- Policy constants ------------------------- */
#define MAX_MEDS        100
#define MAX_BILLS       500
#define MAX_BILL_ITEMS  3000
#define MAX_QTY         30
#define GST_PERCENT     5       /* 5% GST on pharmacy bills           */
#define LOW_STOCK_WARN  10
#define CODE_LEN        8       /* up to 7 characters + '\0'          */
#define NAME_LEN        36
#define CAT_LEN         14
#define EXP_LEN         8       /* MM/YYYY + '\0'                     */
#define PAT_LEN         40
#define TS_LEN          24
#define MAX_ADMIN_TRIES 3
#define ADMIN_PASSWORD  "admin@vce"
#define MED_FILE        "medicines.dat"
#define BILL_FILE       "rx_bills.dat"
#define ITEM_FILE       "rx_items.dat"
#define LOG_FILE        "pharmacylog.txt"

typedef struct {
    char   code[CODE_LEN];
    char   name[NAME_LEN];
    char   category[CAT_LEN];   /* ANALGESIC, ANTIBIOTIC, VITAMIN, etc. */
    char   expiry[EXP_LEN];     /* MM/YYYY                              */
    double price;               /* unit price in INR (5..10000)         */
    int    stock;               /* available units / strips             */
    int    sold;                /* total units dispensed                */
    int    rxRequired;          /* 1 = Prescription required, 0 = OTC   */
} Medicine;

typedef struct {
    int    billId;
    char   patient[PAT_LEN];
    char   doctor[PAT_LEN];     /* "OTC" if no prescription needed      */
    char   status;              /* 'B' Billed, 'X' Returned/Cancelled   */
    double subtotal;
    double gst;
    double total;
    char   timestamp[TS_LEN];
} PrescriptionBill;

typedef struct {
    int    billId;
    char   medCode[CODE_LEN];
    int    qty;
    double unitPrice;
} BillItem;

static Medicine         meds[MAX_MEDS];
static PrescriptionBill bills[MAX_BILLS];
static BillItem         bitems[MAX_BILL_ITEMS];
static int nMed = 0, nBill = 0, nBItem = 0;

/* =================================================================== */
/* Input helpers - everything is read as a line with fgets             */
/* =================================================================== */
static void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nInput ended. Exiting.\n");
        exit(0);
    }
    if (strchr(buf, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

static int readInt(const char *prompt, int lo, int hi)
{
    char buf[40], *end;
    long v;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && v >= lo && v <= hi)
            return (int)v;
        printf("  Please enter a whole number between %d and %d.\n", lo, hi);
    }
}

static double readDouble(const char *prompt, double lo, double hi)
{
    char buf[48], *end;
    double v;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        v = strtod(buf, &end);
        if (end != buf && *end == '\0' && v >= lo && v <= hi)
            return v;
        printf("  Please enter a number between %.2f and %.2f.\n", lo, hi);
    }
}

static void upperCase(char *s)
{
    for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

static void lowerCopy(char *dst, const char *src)
{
    int i;
    for (i = 0; src[i]; i++) dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

static int isAlnumStr(const char *s)
{
    if (*s == '\0') return 0;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s)) return 0;
    return 1;
}

static int validName(const char *s)
{
    int letters = 0;
    for (; *s; s++) {
        if (isalpha((unsigned char)*s)) letters++;
        else if (*s != ' ' && *s != '.') return 0;
    }
    return letters > 0;
}

static int validExpiry(const char *s)
{
    int m, y;
    if (strlen(s) != 7 || s[2] != '/') return 0;
    if (!isdigit((unsigned char)s[0]) || !isdigit((unsigned char)s[1])) return 0;
    if (!isdigit((unsigned char)s[3]) || !isdigit((unsigned char)s[4]) ||
        !isdigit((unsigned char)s[5]) || !isdigit((unsigned char)s[6])) return 0;
    m = (s[0] - '0') * 10 + (s[1] - '0');
    y = atoi(s + 3);
    return (m >= 1 && m <= 12 && y >= 2026 && y <= 2035);
}

/* =================================================================== */
/* File handling                                                       */
/* =================================================================== */
static int loadFile(const char *name, void *dst, size_t sz, int maxN)
{
    FILE *fp = fopen(name, "rb");
    int n;
    if (!fp) return 0;
    n = (int)fread(dst, sz, (size_t)maxN, fp);
    fclose(fp);
    return n;
}

static void saveFile(const char *name, const void *src, size_t sz, int n)
{
    FILE *fp = fopen(name, "wb");
    if (!fp) { printf("  ERROR: could not write %s\n", name); return; }
    if (n > 0) fwrite(src, sz, (size_t)n, fp);
    fclose(fp);
}

static void saveAll(void)
{
    saveFile(MED_FILE, meds, sizeof(Medicine), nMed);
    saveFile(BILL_FILE, bills, sizeof(PrescriptionBill), nBill);
    saveFile(ITEM_FILE, bitems, sizeof(BillItem), nBItem);
}

static void getTimestamp(char *buf, size_t sz)
{
    time_t now = time(NULL);
    strftime(buf, sz, "%d-%m-%Y %H:%M:%S", localtime(&now));
}

static void logAction(const char *actor, const char *action,
                      const char *ref, const char *note)
{
    FILE *fp = fopen(LOG_FILE, "a");
    char ts[TS_LEN];
    if (!fp) return;
    getTimestamp(ts, sizeof ts);
    fprintf(fp, "%s|%s|%s|%s|%s\n", ts, actor, action, ref, note);
    fclose(fp);
}

/* =================================================================== */
/* Lookup and rule helpers                                             */
/* =================================================================== */
static int findMedicine(const char *code)
{
    int i;
    for (i = 0; i < nMed; i++)
        if (strcmp(meds[i].code, code) == 0) return i;
    return -1;
}

static int findBill(int billId)
{
    int i;
    for (i = 0; i < nBill; i++)
        if (bills[i].billId == billId) return i;
    return -1;
}

static int findBillItem(int billId, const char *code)
{
    int i;
    for (i = 0; i < nBItem; i++)
        if (bitems[i].billId == billId && strcmp(bitems[i].medCode, code) == 0)
            return i;
    return -1;
}

static int nextBillId(void)
{
    int i, maxId = 1000;
    for (i = 0; i < nBill; i++)
        if (bills[i].billId > maxId) maxId = bills[i].billId;
    return maxId + 1;
}

static int medInActiveBill(const char *code)
{
    int i, b;
    for (i = 0; i < nBItem; i++) {
        if (strcmp(bitems[i].medCode, code) != 0) continue;
        b = findBill(bitems[i].billId);
        if (b >= 0 && bills[b].status == 'B') return bills[b].billId;
    }
    return -1;
}

/* =================================================================== */
/* Pharmacist / Counter features                                       */
/* =================================================================== */
static void printMedRow(const Medicine *m)
{
    printf("  %-7s %-24.24s %-11s %-7s %-3s Rs.%-7.2f %4d\n",
           m->code, m->name, m->category, m->expiry,
           m->rxRequired ? "RX" : "OTC", m->price, m->stock);
}

static void viewInventory(void)
{
    int order[MAX_MEDS], i, j, key, by;
    if (nMed == 0) {
        printf("  Pharmacy inventory is empty.\n");
        printf("  (Admin panel, option 6, loads sample medicines.)\n");
        return;
    }

    by = readInt("Sort by (1 = code, 2 = price low-high, 3 = lowest stock): ", 1, 3);
    for (i = 0; i < nMed; i++) order[i] = i;

    for (i = 1; i < nMed; i++) {
        key = order[i];
        for (j = i - 1; j >= 0; j--) {
            int swap = 0;
            if (by == 1)
                swap = strcmp(meds[order[j]].code, meds[key].code) > 0;
            else if (by == 2)
                swap = meds[order[j]].price > meds[key].price;
            else
                swap = meds[order[j]].stock > meds[key].stock;
            if (!swap) break;
            order[j + 1] = order[j];
        }
        order[j + 1] = key;
    }

    printf("\n  %-7s %-24s %-11s %-7s %-3s %-10s %s\n",
           "Code", "Medicine Name", "Category", "Expiry", "Rx", "Price", "Stock");
    printf("  ------------------------------------------------------------------------\n");
    for (i = 0; i < nMed; i++) printMedRow(&meds[order[i]]);
    printf("  ------------------------------------------------------------------------\n");
    printf("  %d medicine(s) in inventory.\n", nMed);
}

static void searchMedicines(void)
{
    char key[NAME_LEN], lkey[NAME_LEN], lname[NAME_LEN], lcat[CAT_LEN];
    int i, hits = 0;

    if (nMed == 0) { printf("  Inventory is empty.\n"); return; }
    readLine("Search keyword (medicine name or category): ", key, sizeof key);
    if (key[0] == '\0') { printf("  Nothing entered.\n"); return; }
    lowerCopy(lkey, key);

    for (i = 0; i < nMed; i++) {
        lowerCopy(lname, meds[i].name);
        lowerCopy(lcat, meds[i].category);
        if (strstr(lname, lkey) || strstr(lcat, lkey)) {
            if (!hits) {
                printf("\n  %-7s %-24s %-11s %-7s %-3s %-10s %s\n",
                       "Code", "Medicine Name", "Category", "Expiry", "Rx", "Price", "Stock");
                printf("  ------------------------------------------------------------------------\n");
            }
            printMedRow(&meds[i]);
            hits++;
        }
    }
    if (!hits) printf("  No medicines match \"%s\".\n", key);
}

static void dispenseAndBill(void)
{
    PrescriptionBill b;
    char buf[64], ref[16];
    int added = 0, i;
    double sub = 0.0;

    if (nMed == 0) { printf("  Inventory is empty. Load sample medicines first.\n"); return; }
    if (nBill >= MAX_BILLS) { printf("  Bill table is full.\n"); return; }

    memset(&b, 0, sizeof b);
    b.billId = nextBillId();
    b.status = 'B';
    strcpy(b.doctor, "OTC");
    getTimestamp(b.timestamp, sizeof b.timestamp);

    for (;;) {
        readLine("Patient name: ", buf, sizeof buf);
        if (strlen(buf) < PAT_LEN && validName(buf)) break;
        printf("  Name can have letters, spaces and '.' only (max %d chars).\n", PAT_LEN - 1);
    }
    strcpy(b.patient, buf);

    for (;;) {
        int m, qty, bi;
        readLine("Medicine code to dispense (or BILL to finish): ", buf, sizeof buf);
        upperCase(buf);
        if (strcmp(buf, "BILL") == 0) {
            if (added == 0) {
                printf("  Billing cancelled (no medicines selected).\n");
                return;
            }
            break;
        }
        m = findMedicine(buf);
        if (m < 0) { printf("  Medicine %s not found.\n", buf); continue; }
        if (meds[m].stock <= 0) {
            printf("  %s (%s) is out of stock.\n", meds[m].code, meds[m].name);
            continue;
        }
        if (meds[m].rxRequired && strcmp(b.doctor, "OTC") == 0) {
            for (;;) {
                readLine("Prescribing Doctor name (Rx required): ", buf, sizeof buf);
                if (strlen(buf) < PAT_LEN && validName(buf)) break;
                printf("  Doctor name must have letters/spaces/'.' (max %d chars).\n", PAT_LEN - 1);
            }
            strcpy(b.doctor, buf);
        }
        qty = readInt("Quantity (1-30): ", 1, MAX_QTY);
        if (qty > meds[m].stock) {
            printf("  Only %d unit(s) of %s left in stock.\n", meds[m].stock, meds[m].code);
            continue;
        }
        if (nBItem >= MAX_BILL_ITEMS) { printf("  Bill item table is full.\n"); break; }

        bi = findBillItem(b.billId, meds[m].code);
        if (bi >= 0) {
            if (bitems[bi].qty + qty > MAX_QTY) {
                printf("  Max %d units per medicine per bill.\n", MAX_QTY);
                continue;
            }
            bitems[bi].qty += qty;
        } else {
            bitems[nBItem].billId    = b.billId;
            strcpy(bitems[nBItem].medCode, meds[m].code);
            bitems[nBItem].qty       = qty;
            bitems[nBItem].unitPrice = meds[m].price;
            nBItem++;
        }
        meds[m].stock -= qty;
        meds[m].sold  += qty;
        added++;
        printf("  Added %d x %s (Rs.%.2f each).\n", qty, meds[m].name, meds[m].price);
    }

    for (i = 0; i < nBItem; i++)
        if (bitems[i].billId == b.billId)
            sub += bitems[i].qty * bitems[i].unitPrice;

    b.subtotal = sub;
    b.gst      = (sub * GST_PERCENT) / 100.0;
    b.total    = b.subtotal + b.gst;
    bills[nBill++] = b;
    saveAll();

    snprintf(ref, sizeof ref, "#%d", b.billId);
    logAction(b.patient, "DISPENSE", ref, b.doctor);

    printf("\n  ================== PHARMACY INVOICE ==================\n");
    printf("  Bill ID : #%d          Date: %s\n", b.billId, b.timestamp);
    printf("  Patient : %-20s Doctor: %s\n", b.patient, b.doctor);
    printf("  ------------------------------------------------------\n");
    printf("  Subtotal: Rs.%.2f | GST (%d%%): Rs.%.2f | Total: Rs.%.2f\n",
           b.subtotal, GST_PERCENT, b.gst, b.total);
    printf("  ======================================================\n");
}

static void returnBill(void)
{
    int id, bIdx, i, m;
    char ref[16];

    id = readInt("Bill ID to return/cancel: ", 1001, 999999);
    bIdx = findBill(id);
    if (bIdx < 0) { printf("  Bill #%d not found.\n", id); return; }
    if (bills[bIdx].status == 'X') {
        printf("  Bill #%d is already returned/cancelled.\n", id);
        return;
    }

    for (i = 0; i < nBItem; i++) {
        if (bitems[i].billId == id) {
            m = findMedicine(bitems[i].medCode);
            if (m >= 0) {
                meds[m].stock += bitems[i].qty;
                if (meds[m].sold >= bitems[i].qty)
                    meds[m].sold -= bitems[i].qty;
            }
        }
    }
    bills[bIdx].status = 'X';
    saveAll();
    snprintf(ref, sizeof ref, "#%d", id);
    logAction(bills[bIdx].patient, "RETURN", ref, "Medicines returned, stock restored");
    printf("  Bill #%d returned and medicine stock restored.\n", id);
}

static void viewRecentBills(void)
{
    int i, j, any = 0;
    printf("\n  %-7s %-20s %-14s %-8s %-9s %s\n",
           "BillID", "Patient", "Doctor", "Status", "Total", "Items");
    printf("  ------------------------------------------------------------------------\n");
    for (i = 0; i < nBill; i++) {
        any = 1;
        printf("  #%-6d %-20.20s %-14.14s %-8s Rs.%-6.2f ",
               bills[i].billId, bills[i].patient, bills[i].doctor,
               bills[i].status == 'B' ? "Billed" : "Returned", bills[i].total);
        for (j = 0; j < nBItem; j++)
            if (bitems[j].billId == bills[i].billId)
                printf("%s(x%d) ", bitems[j].medCode, bitems[j].qty);
        printf("\n");
    }
    if (!any) printf("  (no bills generated yet)\n");
    printf("  ------------------------------------------------------------------------\n");
}

static void searchPatientBills(void)
{
    char key[PAT_LEN], lkey[PAT_LEN], lpat[PAT_LEN];
    int i, hits = 0;

    readLine("Patient name or part of name: ", key, sizeof key);
    if (key[0] == '\0') { printf("  Nothing entered.\n"); return; }
    lowerCopy(lkey, key);

    for (i = 0; i < nBill; i++) {
        lowerCopy(lpat, bills[i].patient);
        if (strstr(lpat, lkey)) {
            if (!hits)
                printf("\n  %-7s %-20s %-14s %-8s %-9s %s\n",
                       "BillID", "Patient", "Doctor", "Status", "Total", "Timestamp");
            printf("  #%-6d %-20.20s %-14.14s %-8s Rs.%-6.2f %s\n",
                   bills[i].billId, bills[i].patient, bills[i].doctor,
                   bills[i].status == 'B' ? "Billed" : "Returned",
                   bills[i].total, bills[i].timestamp);
            hits++;
        }
    }
    if (!hits) printf("  No matching patient bills found.\n");
}

/* =================================================================== */
/* Admin features                                                      */
/* =================================================================== */
static void addMedicine(void)
{
    Medicine m;
    char buf[64];

    if (nMed >= MAX_MEDS) { printf("  Medicine inventory is full.\n"); return; }
    memset(&m, 0, sizeof m);

    for (;;) {
        readLine("Medicine code (3-7 letters/digits): ", buf, sizeof buf);
        upperCase(buf);
        if (strlen(buf) < 3 || strlen(buf) >= CODE_LEN || !isAlnumStr(buf)) {
            printf("  Code must be 3 to %d letters or digits.\n", CODE_LEN - 1);
            continue;
        }
        if (findMedicine(buf) >= 0) { printf("  That code already exists.\n"); continue; }
        break;
    }
    strcpy(m.code, buf);

    for (;;) {
        readLine("Medicine name: ", buf, sizeof buf);
        if (buf[0] != '\0' && strlen(buf) < NAME_LEN && strchr(buf, '|') == NULL) break;
        printf("  Name cannot be empty, contain '|', or exceed %d chars.\n", NAME_LEN - 1);
    }
    strcpy(m.name, buf);

    for (;;) {
        readLine("Category (ANALGESIC/ANTIBIOTIC/VITAMIN/CARDIAC): ", buf, sizeof buf);
        upperCase(buf);
        if (buf[0] != '\0' && strlen(buf) < CAT_LEN && isAlnumStr(buf)) break;
        printf("  Category must be 1 to %d letters/digits.\n", CAT_LEN - 1);
    }
    strcpy(m.category, buf);

    for (;;) {
        readLine("Expiry date (MM/YYYY): ", buf, sizeof buf);
        if (validExpiry(buf)) break;
        printf("  Enter valid expiry as MM/YYYY (2026-2035).\n");
    }
    strcpy(m.expiry, buf);

    m.price      = readDouble("Unit price in INR (5 - 10000): ", 5.0, 10000.0);
    m.stock      = readInt("Initial stock units (1-1000): ", 1, 1000);
    m.rxRequired = readInt("Prescription required? (1 = Yes/Rx, 0 = No/OTC): ", 0, 1);

    meds[nMed++] = m;
    saveAll();
    logAction("ADMIN", "ADDMED", m.code, m.name);
    printf("  Medicine %s (%s) added.\n", m.code, m.name);
}

static void restockMedicine(void)
{
    char code[32], exp[16];
    int m, addS;

    readLine("Medicine code to restock: ", code, sizeof code);
    upperCase(code);
    m = findMedicine(code);
    if (m < 0) { printf("  Medicine %s not found.\n", code); return; }

    printf("  Current: %s | Stock: %d | Expiry: %s\n",
           meds[m].name, meds[m].stock, meds[m].expiry);
    addS = readInt("Additional stock to add (1-1000): ", 1, 1000);
    for (;;) {
        readLine("Updated expiry (MM/YYYY): ", exp, sizeof exp);
        if (validExpiry(exp)) break;
        printf("  Enter valid expiry as MM/YYYY (2026-2035).\n");
    }

    meds[m].stock += addS;
    strcpy(meds[m].expiry, exp);
    saveAll();
    logAction("ADMIN", "RESTOCK", meds[m].code, "Stock and expiry updated");
    printf("  Updated %s: Stock %d, Expiry %s.\n",
           meds[m].code, meds[m].stock, meds[m].expiry);
}

static void removeMedicine(void)
{
    char code[32];
    int m, i, act;

    readLine("Medicine code to remove: ", code, sizeof code);
    upperCase(code);
    m = findMedicine(code);
    if (m < 0) { printf("  No such medicine.\n"); return; }

    act = medInActiveBill(code);
    if (act >= 0) {
        printf("  Cannot remove: %s is referenced in active Bill #%d.\n", code, act);
        return;
    }

    for (i = m; i < nMed - 1; i++) meds[i] = meds[i + 1];
    nMed--;
    saveAll();
    logAction("ADMIN", "DELMED", code, "Medicine removed");
    printf("  Medicine %s removed.\n", code);
}

static void lowStockAndSalesReport(void)
{
    int i, billed = 0, ret = 0, lowCnt = 0;
    double rev = 0.0, gstTot = 0.0;

    for (i = 0; i < nBill; i++) {
        if (bills[i].status == 'B') {
            billed++;
            rev    += bills[i].total;
            gstTot += bills[i].gst;
        } else {
            ret++;
        }
    }

    printf("\n  ========= PHARMACY HEALTH & STOCK REPORT (SDG 3) =========\n");
    printf("  Medicines Listed : %d\n", nMed);
    printf("  Billed Invoices  : %d | Returned: %d\n", billed, ret);
    printf("  Total Revenue    : Rs.%.2f (incl. GST Rs.%.2f)\n", rev, gstTot);
    printf("  ----------------------------------------------------------\n");
    printf("  Low-Stock Alerts (< %d units):\n", LOW_STOCK_WARN);
    for (i = 0; i < nMed; i++) {
        if (meds[i].stock < LOW_STOCK_WARN) {
            printf("    %-7s %-24.24s Stock: %d (Exp: %s)\n",
                   meds[i].code, meds[i].name, meds[i].stock, meds[i].expiry);
            lowCnt++;
        }
    }
    if (!lowCnt) printf("    All medicines adequately stocked.\n");
    printf("  ==========================================================\n");
    logAction("ADMIN", "REPORT", "-", "Low-stock and sales report viewed");
}

static void addSampleMed(const char *code, const char *name, const char *cat,
                         const char *exp, double price, int stock, int rx)
{
    Medicine m;
    memset(&m, 0, sizeof m);
    strcpy(m.code, code);
    strcpy(m.name, name);
    strcpy(m.category, cat);
    strcpy(m.expiry, exp);
    m.price = price; m.stock = stock; m.rxRequired = rx;
    meds[nMed++] = m;
}

static void loadSampleMedicines(void)
{
    if (nMed > 0) {
        printf("  Inventory already has medicines. Sample not loaded.\n");
        return;
    }
    addSampleMed("PAR500", "Paracetamol 500mg",     "ANALGESIC",  "08/2028",  25.0, 80, 0);
    addSampleMed("AMX250", "Amoxicillin 250mg",     "ANTIBIOTIC", "11/2027",  95.0,  8, 1);
    addSampleMed("AZI500", "Azithromycin 500mg",    "ANTIBIOTIC", "05/2028", 120.0, 35, 1);
    addSampleMed("VITC10", "Vitamin C Chewable",    "VITAMIN",    "03/2029",  60.0, 50, 0);
    addSampleMed("VITD60", "Vitamin D3 60K",        "VITAMIN",    "12/2028", 140.0, 25, 0);
    addSampleMed("MET500", "Metformin 500mg",       "DIABETES",   "09/2028",  45.0, 40, 1);
    addSampleMed("AML005", "Amlodipine 5mg",        "CARDIAC",    "07/2028",  55.0, 30, 1);
    addSampleMed("ORS200", "Oral Rehydration Salt", "HYDRATION",  "10/2029",  20.0, 60, 0);
    saveAll();
    logAction("ADMIN", "SAMPLE", "-", "Sample medicines loaded");
    printf("  Sample inventory loaded: %d medicines.\n", nMed);
}

static void adminMenu(void)
{
    char pw[64];
    int ch, tries, ok = 0;

    for (tries = 1; tries <= MAX_ADMIN_TRIES; tries++) {
        readLine("Admin password: ", pw, sizeof pw);
        if (strcmp(pw, ADMIN_PASSWORD) == 0) { ok = 1; break; }
        printf("  Access denied (%d of %d).\n", tries, MAX_ADMIN_TRIES);
    }
    if (!ok) {
        printf("  Too many wrong attempts. Back to main menu.\n");
        return;
    }

    do {
        printf("\n  --- PHARMACY ADMIN PANEL ---\n");
        printf("  1. Add medicine           2. Restock & update expiry\n");
        printf("  3. Remove medicine        4. Low-stock & sales report\n");
        printf("  5. View all bills         6. Load sample medicines\n");
        printf("  7. Back\n");
        ch = readInt("Option: ", 1, 7);
        switch (ch) {
            case 1: addMedicine();            break;
            case 2: restockMedicine();        break;
            case 3: removeMedicine();         break;
            case 4: lowStockAndSalesReport(); break;
            case 5: viewRecentBills();        break;
            case 6: loadSampleMedicines();    break;
        }
    } while (ch != 7);
}

/* =================================================================== */
int main(void)
{
    int ch;
    nMed   = loadFile(MED_FILE, meds, sizeof(Medicine), MAX_MEDS);
    nBill  = loadFile(BILL_FILE, bills, sizeof(PrescriptionBill), MAX_BILLS);
    nBItem = loadFile(ITEM_FILE, bitems, sizeof(BillItem), MAX_BILL_ITEMS);

    for (;;) {
        printf("\n==============================================\n");
        printf("  PHARMACY MANAGEMENT SYSTEM\n");
        printf("==============================================\n");
        printf("  1. View medicine inventory\n");
        printf("  2. Search medicines\n");
        printf("  3. Dispense & generate Rx bill\n");
        printf("  4. Return medicine / cancel bill\n");
        printf("  5. View recent bills\n");
        printf("  6. Search bills by patient\n");
        printf("  7. Pharmacy admin panel\n");
        printf("  8. Exit\n");
        printf("----------------------------------------------\n");
        ch = readInt("Your choice: ", 1, 8);
        printf("\n");
        switch (ch) {
            case 1: viewInventory();      break;
            case 2: searchMedicines();    break;
            case 3: dispenseAndBill();    break;
            case 4: returnBill();         break;
            case 5: viewRecentBills();    break;
            case 6: searchPatientBills(); break;
            case 7: adminMenu();          break;
            case 8: printf("  Thank you. Stay healthy!\n"); return 0;
        }
    }
}
