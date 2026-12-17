/*
 * Pharmacy Management System
 * Programming for Problem Solving Laboratory - Course End Project
 * Batch 17 : P. Shrihaan (26881A1251)
 *
 * A menu driven program to manage the medicine stock of a small
 * pharmacy. Stock is stored in medicines.txt and every bill is
 * recorded in sales.txt, so nothing is lost when the program closes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX 200             /* maximum medicines we can store    */
#define LOW_STOCK 10        /* below this quantity we give a warning */
#define GST_RATE 5.0        /* GST percentage on the final bill  */
#define STOCK_FILE "medicines.txt"
#define SALES_FILE "sales.txt"

struct Medicine {
    int id;
    char name[30];
    int quantity;
    float price;            /* price of one unit (strip / bottle) */
    int expMonth;
    int expYear;
};

struct Medicine meds[MAX];
int count = 0;              /* how many medicines are stored now */
int curMonth, curYear;      /* today's month and year            */

/* ---------- small helper functions for safe input ---------- */

int getInt(const char *msg)
{
    char line[50];
    int value;
    while (1) {
        printf("%s", msg);
        if (fgets(line, sizeof(line), stdin) == NULL)
            exit(0);                /* end of input */
        if (sscanf(line, "%d", &value) == 1)
            return value;
        printf("  Invalid input, please enter a number.\n");
    }
}

float getFloat(const char *msg)
{
    char line[50];
    float value;
    while (1) {
        printf("%s", msg);
        if (fgets(line, sizeof(line), stdin) == NULL)
            exit(0);
        if (sscanf(line, "%f", &value) == 1)
            return value;
        printf("  Invalid input, please enter a number.\n");
    }
}

void getString(const char *msg, char *dest, int size)
{
    printf("%s", msg);
    if (fgets(dest, size, stdin) == NULL)
        exit(0);
    dest[strcspn(dest, "\n")] = '\0';   /* remove the newline */
}

/* makes a lowercase copy so that searching is not case sensitive */
void toLower(const char *src, char *dest)
{
    int i;
    for (i = 0; src[i] != '\0'; i++)
        dest[i] = tolower((unsigned char)src[i]);
    dest[i] = '\0';
}

/* ---------- file handling ---------- */

void loadData()
{
    FILE *fp = fopen(STOCK_FILE, "r");
    if (fp == NULL)
        return;                     /* first run, no file yet */

    count = 0;
    while (count < MAX &&
           fscanf(fp, "%d|%29[^|]|%d|%f|%d|%d\n",
                  &meds[count].id, meds[count].name,
                  &meds[count].quantity, &meds[count].price,
                  &meds[count].expMonth, &meds[count].expYear) == 6) {
        count++;
    }
    fclose(fp);
}

void saveData()
{
    int i;
    FILE *fp = fopen(STOCK_FILE, "w");
    if (fp == NULL) {
        printf("Error: could not save data!\n");
        return;
    }
    for (i = 0; i < count; i++) {
        fprintf(fp, "%d|%s|%d|%.2f|%d|%d\n",
                meds[i].id, meds[i].name, meds[i].quantity,
                meds[i].price, meds[i].expMonth, meds[i].expYear);
    }
    fclose(fp);
}

/* returns index of medicine with the given id, or -1 if not found */
int findById(int id)
{
    int i;
    for (i = 0; i < count; i++)
        if (meds[i].id == id)
            return i;
    return -1;
}

/* 1 if medicine has expired, otherwise 0 */
int isExpired(struct Medicine *m)
{
    if (m->expYear < curYear)
        return 1;
    if (m->expYear == curYear && m->expMonth < curMonth)
        return 1;
    return 0;
}

/* months left before expiry (negative if already expired) */
int monthsLeft(struct Medicine *m)
{
    return (m->expYear - curYear) * 12 + (m->expMonth - curMonth);
}

void printHeader()
{
    printf("\n%-5s %-24s %-8s %-10s %-9s %s\n",
           "ID", "Name", "Qty", "Price(Rs)", "Expiry", "Status");
    printf("--------------------------------------------------------------------\n");
}

void printMedicine(struct Medicine *m)
{
    char status[30];

    if (isExpired(m))
        strcpy(status, "EXPIRED");
    else if (monthsLeft(m) <= 3)
        strcpy(status, "Expiring soon");
    else if (m->quantity < LOW_STOCK)
        strcpy(status, "Low stock");
    else
        strcpy(status, "OK");

    printf("%-5d %-24s %-8d %-10.2f %02d/%-6d %s\n",
           m->id, m->name, m->quantity, m->price,
           m->expMonth, m->expYear, status);
}

/* ---------- main features ---------- */

void addMedicine()
{
    struct Medicine m;

    if (count >= MAX) {
        printf("Stock is full, cannot add more medicines.\n");
        return;
    }

    m.id = getInt("Enter medicine ID: ");
    if (m.id <= 0) {
        printf("ID must be a positive number.\n");
        return;
    }
    if (findById(m.id) != -1) {
        printf("A medicine with this ID already exists!\n");
        return;
    }

    getString("Enter medicine name: ", m.name, sizeof(m.name));
    if (strlen(m.name) == 0) {
        printf("Name cannot be empty.\n");
        return;
    }
    m.quantity = getInt("Enter quantity: ");
    m.price = getFloat("Enter price per unit: ");
    m.expMonth = getInt("Expiry month (1-12): ");
    m.expYear = getInt("Expiry year (e.g. 2028): ");

    if (m.quantity < 0 || m.price <= 0 ||
        m.expMonth < 1 || m.expMonth > 12 || m.expYear < 2000) {
        printf("Invalid details entered, medicine not added.\n");
        return;
    }

    meds[count] = m;
    count++;
    saveData();
    printf("Medicine added successfully.\n");
}

/* shows all medicines, sorted by name (bubble sort on a copy) */
void viewAll()
{
    struct Medicine temp[MAX], t;
    int i, j;
    char a[30], b[30];

    if (count == 0) {
        printf("No medicines in stock.\n");
        return;
    }

    for (i = 0; i < count; i++)
        temp[i] = meds[i];

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i - 1; j++) {
            toLower(temp[j].name, a);
            toLower(temp[j + 1].name, b);
            if (strcmp(a, b) > 0) {
                t = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = t;
            }
        }
    }

    printHeader();
    for (i = 0; i < count; i++)
        printMedicine(&temp[i]);
    printf("\nTotal medicines: %d\n", count);
}

void searchMedicine()
{
    char key[30], keyLow[30], nameLow[30];
    int i, found = 0;

    getString("Enter name (or part of name) to search: ", key, sizeof(key));
    toLower(key, keyLow);

    for (i = 0; i < count; i++) {
        toLower(meds[i].name, nameLow);
        if (strstr(nameLow, keyLow) != NULL) {
            if (!found)
                printHeader();
            printMedicine(&meds[i]);
            found = 1;
        }
    }
    if (!found)
        printf("No medicine found with that name.\n");
}

void restock()
{
    int id, qty, pos;

    id = getInt("Enter medicine ID to restock: ");
    pos = findById(id);
    if (pos == -1) {
        printf("Medicine not found.\n");
        return;
    }
    qty = getInt("Enter quantity received: ");
    if (qty <= 0) {
        printf("Quantity must be more than zero.\n");
        return;
    }
    meds[pos].quantity += qty;
    saveData();
    printf("Stock updated. %s now has %d units.\n",
           meds[pos].name, meds[pos].quantity);
}

void deleteMedicine()
{
    int id, pos, i;

    id = getInt("Enter medicine ID to delete: ");
    pos = findById(id);
    if (pos == -1) {
        printf("Medicine not found.\n");
        return;
    }
    /* shift everything after it one place to the left */
    for (i = pos; i < count - 1; i++)
        meds[i] = meds[i + 1];
    count--;
    saveData();
    printf("Medicine deleted.\n");
}

/* counts lines in sales file so we know the next bill number */
int nextBillNo()
{
    FILE *fp = fopen(SALES_FILE, "r");
    char line[200];
    int n = 0;
    if (fp == NULL)
        return 1;
    while (fgets(line, sizeof(line), fp) != NULL)
        n++;
    fclose(fp);
    return n + 1;
}

void sellMedicine()
{
    int ids[20], qtys[20];      /* items in the current bill */
    int items = 0, id, qty, pos, i;
    float subtotal = 0, gst, total, lineTotal;
    char label[20];
    FILE *fp;

    printf("\n--- New Bill (enter ID 0 to finish) ---\n");
    while (items < 20) {
        id = getInt("Medicine ID: ");
        if (id == 0)
            break;
        pos = findById(id);
        if (pos == -1) {
            printf("  Medicine not found.\n");
            continue;
        }
        if (isExpired(&meds[pos])) {
            printf("  %s has EXPIRED, it cannot be sold!\n", meds[pos].name);
            continue;
        }
        qty = getInt("Quantity: ");
        if (qty <= 0) {
            printf("  Invalid quantity.\n");
            continue;
        }

        /* count what is already added for the same medicine in this bill */
        for (i = 0; i < items; i++)
            if (ids[i] == id)
                qty += qtys[i];
        if (qty > meds[pos].quantity) {
            printf("  Only %d units of %s available.\n",
                   meds[pos].quantity, meds[pos].name);
            continue;
        }

        /* if the medicine is already in the bill, just update quantity */
        for (i = 0; i < items; i++)
            if (ids[i] == id)
                break;
        if (i == items) {
            ids[items] = id;
            items++;
        }
        qtys[i] = qty;
        printf("  Added.\n");
    }

    if (items == 0) {
        printf("No items in the bill.\n");
        return;
    }

    printf("\n=========== PHARMACY BILL ===========\n");
    printf("Bill No: %d\n", nextBillNo());
    printf("%-22s %5s %8s %9s\n", "Item", "Qty", "Rate", "Amount");
    printf("-----------------------------------------------\n");
    for (i = 0; i < items; i++) {
        pos = findById(ids[i]);
        lineTotal = meds[pos].price * qtys[i];
        subtotal += lineTotal;
        printf("%-22s %5d %8.2f %9.2f\n",
meds[pos].name, qtys[i], meds[pos].price, lineTotal);
meds[pos].quantity -= qtys[i];      /* reduce the stock */
}
gst = subtotal * GST_RATE / 100;
total = subtotal + gst;
printf("-----------------------------------------------\n");
printf("%-30s %9.2f\n", "Subtotal", subtotal);
sprintf(label, "GST (%.0f%%)", GST_RATE);
printf("%-30s %9.2f\n", label, gst);
printf("%-30s %9.2f\n", "TOTAL", total);
printf("===============================================\n");
fp = fopen(SALES_FILE, "a");
if (fp != NULL) {
fprintf(fp, "%d|%02d/%d|%d|%.2f\n",
nextBillNo(), curMonth, curYear, items, total);
fclose(fp);
}
saveData();
/* warn if anything we just sold is now running low */
for (i = 0; i < items; i++) {
pos = findById(ids[i]);
if (meds[pos].quantity < LOW_STOCK)
printf("Warning: %s is running low (%d left).\n",
meds[pos].name, meds[pos].quantity);
}
}
void lowStockReport()
{
int i, found = 0;
printf("\nMedicines with stock below %d:\n", LOW_STOCK);
for (i = 0; i < count; i++) {
if (meds[i].quantity < LOW_STOCK) {
if (!found)
printHeader();
printMedicine(&meds[i]);
found = 1;
}
}
if (!found)
printf("All medicines have enough stock.\n");
}
void expiryReport()
{
int i, found = 0;
printf("\nExpired or expiring within 3 months:\n");
for (i = 0; i < count; i++) {
if (monthsLeft(&meds[i]) <= 3) {
if (!found)
printHeader();
printMedicine(&meds[i]);
found = 1;
}
}
if (!found)
printf("No medicines are close to expiry.\n");
}
void salesReport()
{
FILE *fp = fopen(SALES_FILE, "r");
int billNo, items, bills = 0;
char date[10];
float amount, sum = 0;
if (fp == NULL) {
printf("No sales recorded yet.\n");
return;
}
printf("\n%-8s %-10s %-7s %s\n", "Bill", "Date", "Items", "Amount(Rs)");
printf("----------------------------------------\n");
while (fscanf(fp, "%d|%9[^|]|%d|%f\n", &billNo, date, &items, &amount) == 4) {
printf("%-8d %-10s %-7d %.2f\n", billNo, date, items, amount);
sum += amount;
bills++;
}
fclose(fp);
printf("----------------------------------------\n");
printf("Total bills: %d   Total sales: Rs %.2f\n", bills, sum);
}
/* ---------- main ---------- */
int main()
{
int choice;
time_t now = time(NULL);
struct tm *t = localtime(&now);
curMonth = t->tm_mon + 1;
curYear = t->tm_year + 1900;
loadData();
printf("========================================\n");
printf("     PHARMACY MANAGEMENT SYSTEM\n");
printf("========================================\n");
do {
printf("\n1. Add new medicine\n");
printf("2. View all medicines\n");
printf("3. Search medicine\n");
printf("4. Restock medicine\n");
printf("5. Sell medicine (generate bill)\n");
printf("6. Delete medicine\n");
printf("7. Low stock report\n");
printf("8. Expiry report\n");
printf("9. Sales report\n");
printf("0. Exit\n");
choice = getInt("Enter your choice: ");
switch (choice) {
case 1: addMedicine();    break;
case 2: viewAll();        break;
case 3: searchMedicine(); break;
case 4: restock();        break;
case 5: sellMedicine();   break;
case 6: deleteMedicine(); break;
case 7: lowStockReport(); break;
case 8: expiryReport();   break;
case 9: salesReport();    break;
case 0: printf("Thank you. Goodbye!\n"); break;
default: printf("Invalid choice, try again.\n");
}
} while (choice != 0);
return 0;
}
