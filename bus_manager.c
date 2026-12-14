/*
 * School Bus Manager  (pure C, runs in the terminal)
 *
 * Compile :  gcc bus_manager.c -o bus_manager
 * Run     :  ./bus_manager          (Windows: bus_manager.exe)
 *
 * Functions
 *   1) addRoute()         - add a bus route with its stops
 *   2) enrolStudent()     - enrol a student at a stop of a route
 *   3) markAttendance()   - mark who boarded the bus on a given day
 *   4) absentReport()     - list absent students + route-wise count
 *   Level up:
 *      fullestBus()       - find the fullest bus
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROUTES    10
#define MAX_STOPS     15
#define MAX_STUDENTS  200
#define MAX_DAYS      31
#define NAME_LEN      40

typedef struct {
    char name[NAME_LEN];
    char stops[MAX_STOPS][NAME_LEN];
    int  stopCount;
    int  capacity;
} Route;

typedef struct {
    char name[NAME_LEN];
    int  route;   /* index into routes[] */
    int  stop;    /* index into routes[route].stops[] */
} Student;

static Route   routes[MAX_ROUTES];
static Student students[MAX_STUDENTS];
static int routeCount   = 0;
static int studentCount = 0;

/* attendance[day][student]:  -1 = not marked, 0 = absent, 1 = boarded */
static int attendance[MAX_DAYS + 1][MAX_STUDENTS];

/* ---------- safe input helpers ---------- */

static void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\n")] = '\0';
}

static int readInt(const char *prompt, int min, int max)
{
    char line[64];
    int value;
    char extra;

    for (;;) {
        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL)
            exit(0);                       /* end of input: leave quietly */
        if (sscanf(line, "%d %c", &value, &extra) == 1 &&
            value >= min && value <= max)
            return value;
        printf("  Please enter a number from %d to %d.\n", min, max);
    }
}

/* ---------- small utilities ---------- */

static int enrolledOnRoute(int r)
{
    int i, n = 0;
    for (i = 0; i < studentCount; i++)
        if (students[i].route == r)
            n++;
    return n;
}

static void showRoutes(void)
{
    int i;
    for (i = 0; i < routeCount; i++)
        printf("  %d. %s  (%d stops, capacity %d)\n",
               i + 1, routes[i].name, routes[i].stopCount, routes[i].capacity);
}

/* ---------- 1) add bus routes and stops ---------- */

static void addRoute(void)
{
    Route *r;
    int i;

    if (routeCount >= MAX_ROUTES) {
        printf("Route limit (%d) reached.\n", MAX_ROUTES);
        return;
    }
    r = &routes[routeCount];

    readLine("Route name (e.g. Route-A): ", r->name, NAME_LEN);
    if (r->name[0] == '\0') {
        printf("Route name cannot be empty.\n");
        return;
    }
    r->capacity  = readInt("Bus capacity (seats): ", 1, 500);
    r->stopCount = readInt("Number of stops: ", 1, MAX_STOPS);

    for (i = 0; i < r->stopCount; i++) {
        char prompt[48];
        sprintf(prompt, "  Stop %d name: ", i + 1);
        readLine(prompt, r->stops[i], NAME_LEN);
        if (r->stops[i][0] == '\0')
            sprintf(r->stops[i], "Stop-%d", i + 1);
    }
    routeCount++;
    printf("Route '%s' added with %d stops.\n", r->name, r->stopCount);
}

/* ---------- 2) enrol students at their stops ---------- */

static void enrolStudent(void)
{
    Student *s;
    Route *r;
    int ri, si, i;

    if (routeCount == 0) {
        printf("Add a route first (option 1).\n");
        return;
    }
    if (studentCount >= MAX_STUDENTS) {
        printf("Student limit (%d) reached.\n", MAX_STUDENTS);
        return;
    }

    s = &students[studentCount];
    readLine("Student name: ", s->name, NAME_LEN);
    if (s->name[0] == '\0') {
        printf("Student name cannot be empty.\n");
        return;
    }

    printf("Routes:\n");
    showRoutes();
    ri = readInt("Choose route number: ", 1, routeCount) - 1;
    r = &routes[ri];

    if (enrolledOnRoute(ri) >= r->capacity) {
        printf("Bus on %s is full (%d/%d). Enrolment cancelled.\n",
               r->name, r->capacity, r->capacity);
        return;
    }

    printf("Stops on %s:\n", r->name);
    for (i = 0; i < r->stopCount; i++)
        printf("  %d. %s\n", i + 1, r->stops[i]);
    si = readInt("Choose stop number: ", 1, r->stopCount) - 1;

    s->route = ri;
    s->stop  = si;
    studentCount++;

    /* new student starts as "not marked" on every day */
    for (i = 1; i <= MAX_DAYS; i++)
        attendance[i][studentCount - 1] = -1;

    printf("Enrolled %s on %s at %s (student no. %d).\n",
           s->name, r->name, r->stops[si], studentCount);
}

/* ---------- 3) mark who boarded each day ---------- */

static void markAttendance(void)
{
    int day, i;
    char ans[16];

    if (studentCount == 0) {
        printf("No students enrolled yet (option 2).\n");
        return;
    }
    day = readInt("Day of month (1-31): ", 1, MAX_DAYS);

    printf("Enter y if the student boarded, n if absent.\n");
    for (i = 0; i < studentCount; i++) {
        Student *s = &students[i];
        for (;;) {
            printf("  %-20s %-12s %-15s boarded? (y/n): ",
                   s->name, routes[s->route].name,
                   routes[s->route].stops[s->stop]);
            if (fgets(ans, sizeof ans, stdin) == NULL)
                exit(0);
            if (ans[0] == 'y' || ans[0] == 'Y') {
                attendance[day][i] = 1;
                break;
            }
            if (ans[0] == 'n' || ans[0] == 'N') {
                attendance[day][i] = 0;
                break;
            }
            printf("    Type y or n.\n");
        }
    }
    printf("Attendance saved for day %d.\n", day);
}

/* ---------- 4) absent list + route-wise count ---------- */

static void absentReport(void)
{
    int day, i, r, marked = 0, absentTotal = 0;

    if (studentCount == 0) {
        printf("No students enrolled yet.\n");
        return;
    }
    day = readInt("Day of month (1-31): ", 1, MAX_DAYS);

    for (i = 0; i < studentCount; i++)
        if (attendance[day][i] != -1)
            marked = 1;
    if (!marked) {
        printf("Attendance for day %d has not been marked yet (option 3).\n", day);
        return;
    }

    printf("\n--- Students absent from the bus on day %d ---\n", day);
    for (i = 0; i < studentCount; i++) {
        if (attendance[day][i] == 0) {
            Student *s = &students[i];
            printf("  %-20s %-12s stop: %s\n", s->name,
                   routes[s->route].name, routes[s->route].stops[s->stop]);
            absentTotal++;
        }
    }
    if (absentTotal == 0)
        printf("  Nobody is absent.\n");

    printf("\n--- Route-wise count for day %d ---\n", day);
    printf("  %-14s %9s %8s %7s\n", "Route", "Enrolled", "Boarded", "Absent");
    for (r = 0; r < routeCount; r++) {
        int enrolled = 0, boarded = 0, absent = 0;
        for (i = 0; i < studentCount; i++) {
            if (students[i].route != r)
                continue;
            enrolled++;
            if (attendance[day][i] == 1) boarded++;
            if (attendance[day][i] == 0) absent++;
        }
        printf("  %-14s %9d %8d %7d\n", routes[r].name, enrolled, boarded, absent);
    }
    printf("  Total absent: %d\n", absentTotal);
}

/* ---------- Level up: the fullest bus ---------- */

static void fullestBus(void)
{
    int r, best = -1, bestCount = -1;

    if (routeCount == 0) {
        printf("No routes added yet.\n");
        return;
    }

    printf("\n--- Bus occupancy (enrolled students) ---\n");
    for (r = 0; r < routeCount; r++) {
        int n = enrolledOnRoute(r);
        printf("  %-14s %3d / %-3d seats  (%.0f%% full)\n",
               routes[r].name, n, routes[r].capacity,
               100.0 * n / routes[r].capacity);
        if (n > bestCount) {
            bestCount = n;
            best = r;
        }
    }

    if (bestCount == 0) {
        printf("\nNo students are enrolled on any bus yet.\n");
        return;
    }

    printf("\nFullest bus: %s with %d student(s) (%.0f%% of %d seats).\n",
           routes[best].name, bestCount,
           100.0 * bestCount / routes[best].capacity, routes[best].capacity);

    /* mention any other bus with the same head-count */
    for (r = 0; r < routeCount; r++)
        if (r != best && enrolledOnRoute(r) == bestCount)
            printf("  (Tie: %s also has %d student(s).)\n", routes[r].name, bestCount);
}

/* ---------- main menu ---------- */

int main(void)
{
    int choice;

    printf("=====================================\n");
    printf("        SCHOOL BUS MANAGER\n");
    printf("=====================================\n");

    do {
        printf("\n1. Add bus route and stops\n");
        printf("2. Enrol student at a stop\n");
        printf("3. Mark attendance (who boarded)\n");
        printf("4. Absent list and route-wise count\n");
        printf("5. Find the fullest bus\n");
        printf("0. Exit\n");
        choice = readInt("Choose an option: ", 0, 5);

        switch (choice) {
            case 1: addRoute();       break;
            case 2: enrolStudent();   break;
            case 3: markAttendance(); break;
            case 4: absentReport();   break;
            case 5: fullestBus();     break;
            case 0: printf("Goodbye!\n"); break;
        }
    } while (choice != 0);

    return 0;
}
