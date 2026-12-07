/*
 * Project C-071 : Community Tool Lending Library
 *
 * Functions:
 *   1) Add tools (ladder, drill, ...)
 *   2) Lend a tool to a neighbour with a return date
 *   3) Return a tool
 *   4) List overdue tools
 * Level up:
 *   5) Show which tool is borrowed the most
 *
 * Data is saved to "tools.dat" so it survives between runs.
 */

#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_TOOLS 100
#define NAME_LEN  50
#define DATA_FILE "tools.dat"

typedef struct {
    int  id;
    char name[NAME_LEN];
    int  isLent;                 /* 1 = lent out, 0 = available */
    char borrower[NAME_LEN];     /* neighbour's name */
    int  dueDate;                /* stored as YYYYMMDD so dates compare easily */
    int  timesBorrowed;          /* for the "level up" feature */
} Tool;

Tool tools[MAX_TOOLS];
int  toolCount = 0;

/* ---------- helpers ---------- */

void clearInput(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin)) {
        buf[strcspn(buf, "\n")] = '\0';
    }
}

int todayAsInt(void) {
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    return (lt->tm_year + 1900) * 10000 + (lt->tm_mon + 1) * 100 + lt->tm_mday;
}

void printDate(int d) {
    printf("%02d-%02d-%04d", d % 100, (d / 100) % 100, d / 10000);
}

int validDate(int d, int m, int y) {
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 2000 || m < 1 || m > 12 || d < 1) return 0;
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) days[1] = 29;
    return d <= days[m - 1];
}

int findTool(int id) {
    for (int i = 0; i < toolCount; i++)
        if (tools[i].id == id) return i;
    return -1;
}

/* ---------- file handling ---------- */

void saveData(void) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (!fp) { printf("Warning: could not save data.\n"); return; }
    fwrite(&toolCount, sizeof(int), 1, fp);
    fwrite(tools, sizeof(Tool), toolCount, fp);
    fclose(fp);
}

void loadData(void) {
    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) return;
    if (fread(&toolCount, sizeof(int), 1, fp) != 1 || toolCount > MAX_TOOLS) {
        toolCount = 0;
    } else {
        fread(tools, sizeof(Tool), toolCount, fp);
    }
    fclose(fp);
}

/* ---------- main features ---------- */

/* 1) Add a tool */
void addTool(void) {
    if (toolCount >= MAX_TOOLS) {
        printf("Library is full!\n");
        return;
    }
    Tool t;
    memset(&t, 0, sizeof(t));
    t.id = (toolCount == 0) ? 1 : tools[toolCount - 1].id + 1;
    readLine("Enter tool name (e.g. Ladder, Drill): ", t.name, NAME_LEN);
    if (strlen(t.name) == 0) {
        printf("Name cannot be empty.\n");
        return;
    }
    tools[toolCount++] = t;
    saveData();
    printf("Tool added with ID %d.\n", t.id);
}

/* helper: show all tools */
void listTools(void) {
    if (toolCount == 0) {
        printf("No tools yet.\n");
        return;
    }
    printf("\n%-4s %-20s %-10s %-15s %-12s %s\n",
           "ID", "Tool", "Status", "Borrower", "Due date", "Times lent");
    printf("------------------------------------------------------------------------\n");
    for (int i = 0; i < toolCount; i++) {
        printf("%-4d %-20s %-10s ", tools[i].id, tools[i].name,
               tools[i].isLent ? "Lent" : "Available");
        if (tools[i].isLent) {
            printf("%-15s ", tools[i].borrower);
            printDate(tools[i].dueDate);
        } else {
            printf("%-15s %-10s", "-", "-");
        }
        printf("   %d\n", tools[i].timesBorrowed);
    }
}

/* 2) Lend a tool to a neighbour */
void lendTool(void) {
    int id, d, m, y;
    listTools();
    if (toolCount == 0) return;

    printf("Enter tool ID to lend: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();

    int idx = findTool(id);
    if (idx == -1) { printf("Tool not found.\n"); return; }
    if (tools[idx].isLent) {
        printf("Sorry, %s is already lent to %s.\n", tools[idx].name, tools[idx].borrower);
        return;
    }

    readLine("Neighbour's name: ", tools[idx].borrower, NAME_LEN);
    if (strlen(tools[idx].borrower) == 0) { printf("Name cannot be empty.\n"); return; }

    printf("Return date (DD MM YYYY): ");
    if (scanf("%d %d %d", &d, &m, &y) != 3 || !validDate(d, m, y)) {
        clearInput();
        printf("Invalid date.\n");
        return;
    }
    clearInput();

    int due = y * 10000 + m * 100 + d;
    if (due < todayAsInt()) {
        printf("Return date cannot be in the past.\n");
        return;
    }

    tools[idx].dueDate = due;
    tools[idx].isLent = 1;
    tools[idx].timesBorrowed++;
    saveData();
    printf("%s lent to %s. Due back on ", tools[idx].name, tools[idx].borrower);
    printDate(due);
    printf(".\n");
}

/* 3) Return a tool */
void returnTool(void) {
    int id;
    printf("Enter tool ID being returned: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();

    int idx = findTool(id);
    if (idx == -1) { printf("Tool not found.\n"); return; }
    if (!tools[idx].isLent) { printf("That tool is not lent out.\n"); return; }

    if (tools[idx].dueDate < todayAsInt())
        printf("Note: this tool was returned late.\n");

    printf("%s returned by %s. Thank you!\n", tools[idx].name, tools[idx].borrower);
    tools[idx].isLent = 0;
    tools[idx].borrower[0] = '\0';
    tools[idx].dueDate = 0;
    saveData();
}

/* 4) List overdue tools */
void listOverdue(void) {
    int today = todayAsInt();
    int found = 0;

    printf("\nOverdue tools (today: ");
    printDate(today);
    printf("):\n");

    for (int i = 0; i < toolCount; i++) {
        if (tools[i].isLent && tools[i].dueDate < today) {
            printf("  ID %d | %-15s | borrowed by %-15s | was due ",
                   tools[i].id, tools[i].name, tools[i].borrower);
            printDate(tools[i].dueDate);
            printf("\n");
            found = 1;
        }
    }
    if (!found) printf("  None. Everything is on time!\n");
}

/* 5) Level up: most borrowed tool */
void mostBorrowed(void) {
    if (toolCount == 0) { printf("No tools yet.\n"); return; }

    int max = 0;
    for (int i = 0; i < toolCount; i++)
        if (tools[i].timesBorrowed > max) max = tools[i].timesBorrowed;

    if (max == 0) { printf("No tool has been borrowed yet.\n"); return; }

    printf("\nMost borrowed tool(s) (%d times):\n", max);
    for (int i = 0; i < toolCount; i++)
        if (tools[i].timesBorrowed == max)
            printf("  %s (ID %d)\n", tools[i].name, tools[i].id);
}

/* ---------- menu ---------- */

int main(void) {
    int choice;
    loadData();

    do {
        printf("\n===== Community Tool Library =====\n");
        printf("1. Add a tool\n");
        printf("2. Lend a tool to a neighbour\n");
        printf("3. Return a tool\n");
        printf("4. List overdue tools\n");
        printf("5. Show most borrowed tool\n");
        printf("6. Show all tools\n");
        printf("0. Exit\n");
        printf("Choose: ");

        if (scanf("%d", &choice) != 1) {
            clearInput();
            choice = -1;
        } else {
            clearInput();
        }

        switch (choice) {
            case 1: addTool();      break;
            case 2: lendTool();     break;
            case 3: returnTool();   break;
            case 4: listOverdue();  break;
            case 5: mostBorrowed(); break;
            case 6: listTools();    break;
            case 0: printf("Goodbye!\n"); break;
            default: printf("Invalid choice, try again.\n");
        }
    } while (choice != 0);

    return 0;
}