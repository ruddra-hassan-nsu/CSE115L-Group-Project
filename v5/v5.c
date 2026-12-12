#include <stdio.h>
#include <string.h>

#define RATE_PER_PAGE 3.50
#define MAX_PAGES 1000
#define MAX_COPIES 100
#define MAX_JOBS 100
#define NAME_LENGTH 32
#define DATA_FILE "print_jobs.txt"

/* global variables */
int g_last_job_id = 0, g_completed_jobs = 0, g_job_count = 0;
double g_total_revenue = 0.0;

/* parallel arrays: index i describes the same job in every array */
int g_job_ids[MAX_JOBS];
char g_customer_names[MAX_JOBS][NAME_LENGTH + 1];
int g_pages[MAX_JOBS];
int g_copies[MAX_JOBS];
int g_is_duplex[MAX_JOBS];
int g_is_urgent[MAX_JOBS];

/* prototypes */
void show_banner(void);
void show_menu(void);
int validate_range(int min, int max);

int get_pages_per_copy(int pages, int is_duplex);
int get_total_pages(int pages_per_copy, int copies);
double get_estimated_cost(int total_pages);
void display_job_token(int job_id, const char name[], int pages, int copies,
                       int is_duplex, int is_urgent, int pages_per_copy,
                       int total_pages, double estimated_cost,
                       int queue_position);

void find_job_by_id(int job_id, int *position, int *found);
int insert_job(int job_id, const char name[], int pages, int copies,
               int is_duplex, int is_urgent);
void remove_job_at(int position);
void process_next_job(void);
void search_job_by_id(void);
void delete_print_job(void);
void save_to_file(void);
void load_from_file(void);

void read_customer_name(char name[]);
void read_job_details(int *pages, int *copies, int *is_duplex, int *is_urgent);
void accept_print_job(void);
void update_print_job(void);

void display_table_header(void);
void display_job_row(int index);
void display_queue(void);
void search_by_customer(void);
void count_waiting_jobs(int *urgent, int *regular);
void count_jobs_by_mode(int table[2][2]);
void display_report(void);

int main(void) {
    int choice;

    load_from_file();
    show_banner();
    do {
        show_menu();
        choice = validate_range(0, 8);

        switch (choice) {
            case 1:
                accept_print_job();
                break;
            case 2:
                display_queue();
                break;
            case 3:
                process_next_job();
                break;
            case 4:
                search_job_by_id();
                break;
            case 5:
                search_by_customer();
                break;
            case 6:
                update_print_job();
                break;
            case 7:
                delete_print_job();
                break;
            case 8:
                display_report();
                break;
        }
    } while (choice != 0);

    save_to_file();
    printf("\n  Data saved to %s. Goodbye.\n", DATA_FILE);
    return 0;
}

void show_banner(void) {
    printf("+================================================+\n");
    printf("\tCampus Print & Copy Hub System\n");
    printf("\tCSE115.6L - Team 5\n");
    printf("\tNorth South University\n");
    printf("+================================================+\n");
}

void show_menu(void) {
    printf("\n+------------------------------------------------+\n");
    printf("\tMENU\n");
    printf("+------------------------------------------------+\n");
    printf("  [1] Accept new print job\n");
    printf("  [2] Display current queue\n");
    printf("  [3] Process & complete next print job\n");
    printf("  [4] Search job by ID\n");
    printf("  [5] Search job by customer name\n");
    printf("  [6] Update a print job\n");
    printf("  [7] Delete a print job\n");
    printf("  [8] Generate daily revenue & task report\n");
    printf("  [0] Save & exit\n");
    printf("+------------------------------------------------+\n");
    printf("  Choose an option >> ");
}

int validate_range(int min, int max) {
    int n, c;

    while (scanf("%d", &n) != 1 || n < min || n > max) {
        while ((c = getchar()) != '\n' && c != EOF)
            ;
        printf("  Invalid input. Enter a number from %d to %d. >> ", min, max);
    }

    return n;
}

int get_pages_per_copy(int pages, int is_duplex) {
    if (is_duplex)
        return (pages + 1) / 2;
    return pages;
}

int get_total_pages(int pages_per_copy, int copies) {
    return pages_per_copy * copies;
}

double get_estimated_cost(int total_pages) {
    return total_pages * RATE_PER_PAGE;
}

void display_job_token(int job_id, const char name[], int pages, int copies,
                       int is_duplex, int is_urgent, int pages_per_copy,
                       int total_pages, double estimated_cost,
                       int queue_position) {
    printf("\n+================================================+\n");
    printf("\tJob Token\n");
    printf("+================================================+\n");
    printf("  Job ID\t\t: %d\n", job_id);
    printf("  Customer name\t\t: %s\n", name);
    printf("  Document pages\t: %d\n", pages);
    printf("  Number of copies\t: %d\n", copies);
    printf("  Duplex flag\t\t: %d\n", is_duplex);
    printf("  Urgent flag\t\t: %d\n", is_urgent);
    printf("+------------------------------------------------+\n");
    printf("  Pages per copy\t: %d\n", pages_per_copy);
    printf("  Total pages\t\t: %d\n", total_pages);
    printf("  Estimated cost\t: BDT %.2f\n", estimated_cost);
    printf("  Position in queue\t: %d\n", queue_position);
    printf("+================================================+\n");
}

/* ---------- Member 1: queue engine, lookup and persistence ---------- */

void find_job_by_id(int job_id, int *position, int *found) {
    int i;

    *position = -1;
    *found = 0;

    for (i = 0; i < g_job_count; i++) {
        if (g_job_ids[i] == job_id) {
            *position = i;
            *found = 1;
            return;
        }
    }
}

int insert_job(int job_id, const char name[], int pages, int copies,
               int is_duplex, int is_urgent) {
    int position = g_job_count;
    int i;

    if (g_job_count >= MAX_JOBS)
        return -1;

    if (is_urgent) {
        position = 0;

        while (position < g_job_count && g_is_urgent[position])
            position++;
    }

    for (i = g_job_count; i > position; i--) {
        g_job_ids[i] = g_job_ids[i - 1];
        strcpy(g_customer_names[i], g_customer_names[i - 1]);
        g_pages[i] = g_pages[i - 1];
        g_copies[i] = g_copies[i - 1];
        g_is_duplex[i] = g_is_duplex[i - 1];
        g_is_urgent[i] = g_is_urgent[i - 1];
    }

    g_job_ids[position] = job_id;
    strcpy(g_customer_names[position], name);
    g_pages[position] = pages;
    g_copies[position] = copies;
    g_is_duplex[position] = is_duplex;
    g_is_urgent[position] = is_urgent;
    g_job_count++;

    return position;
}

void remove_job_at(int position) {
    int i;

    for (i = position; i < g_job_count - 1; i++) {
        g_job_ids[i] = g_job_ids[i + 1];
        strcpy(g_customer_names[i], g_customer_names[i + 1]);
        g_pages[i] = g_pages[i + 1];
        g_copies[i] = g_copies[i + 1];
        g_is_duplex[i] = g_is_duplex[i + 1];
        g_is_urgent[i] = g_is_urgent[i + 1];
    }

    g_job_count--;
}

void process_next_job(void) {
    int pages_per_copy, total_pages;
    double cost;

    if (g_job_count == 0) {
        printf("\n  The queue is empty.\n");
        return;
    }

    pages_per_copy = get_pages_per_copy(g_pages[0], g_is_duplex[0]);
    total_pages = get_total_pages(pages_per_copy, g_copies[0]);
    cost = get_estimated_cost(total_pages);

    g_total_revenue += cost;
    g_completed_jobs++;
    printf("\n  Completed job %d (%s, %s). BDT %.2f collected.\n", 
        g_job_ids[0], g_customer_names[0], 
        g_is_urgent[0] ? "urgent" : "regular", cost);
    remove_job_at(0);
}

void search_job_by_id(void) {
    int job_id, position, found;

    if (g_last_job_id == 0) {
        printf("\n  No job has been accepted yet.\n");
        return;
    }

    printf("\n  Enter job ID >> ");
    job_id = validate_range(1, g_last_job_id);
    find_job_by_id(job_id, &position, &found);

    if (!found) {
        printf("\n  Job %d is not in the queue.\n", job_id);
        return;
    }

    printf("\n");
    display_table_header();
    display_job_row(position);
}

void delete_print_job(void) {
    int job_id, position, found;

    if (g_job_count == 0) {
        printf("\n  The queue is empty.\n");
        return;
    }

    printf("\n  Enter job ID to delete >> ");
    job_id = validate_range(1, g_last_job_id);
    find_job_by_id(job_id, &position, &found);

    if (!found) {
        printf("\n  Job %d is not in the queue.\n", job_id);
        return;
    }

    remove_job_at(position);
    printf("\n  Job %d has been deleted.\n", job_id);
}

void save_to_file(void) {
    FILE *file = fopen(DATA_FILE, "w");
    int i;

    if (file == NULL) {
        printf("\n  The data file could not be opened for writing.\n");
        return;
    }

    fprintf(file, "%d %d %.2f\n", g_last_job_id, g_completed_jobs,
        g_total_revenue);
    for (i = 0; i < g_job_count; i++) {
        fprintf(file, "%d %s %d %d %d %d\n", g_job_ids[i],
            g_customer_names[i], g_pages[i], g_copies[i], g_is_duplex[i],
            g_is_urgent[i]);
    }
    fclose(file);
}

void load_from_file(void) {
    FILE *file = fopen(DATA_FILE, "r");

    g_job_count = 0;
    if (file == NULL)
        NULL;

    if (fscanf(file, "%d%d%lf", &g_last_job_id, &g_completed_jobs,
        &g_total_revenue) == 3) {
        while (g_job_count < MAX_JOBS &&
            fscanf(file, "%d%32s%d%d%d%d", &g_job_ids[g_job_count],
                g_customer_names[g_job_count], &g_pages[g_job_count],
                &g_copies[g_job_count], &g_is_duplex[g_job_count],
                &g_is_urgent[g_job_count]) == 6)
            g_job_count++;
    }
    fclose(file);
}

/* ---------- Member 2: job entry and modification ---------- */

void read_customer_name(char name[]) {
    /* TODO: Read one word of at most NAME_LENGTH characters into name. */
}

void read_job_details(int *pages, int *copies, int *is_duplex, int *is_urgent) {
    /* TODO: Read and validate pages, copies, print mode and priority through the pointers. */
}

void accept_print_job(void) {
    /* TODO: Read a job, insert it into the queue, and display its token. */
}

void update_print_job(void) {
    /* TODO: Ask for an ID, read new details, and keep the queue order correct. */
}

/* ---------- Member 3: display, search and reporting ---------- */

void display_table_header(void) {
    /* TODO: Print the column headings of the queue table. */
}

void display_job_row(int index) {
    /* TODO: Print one table row for the job at the given index. */
}

void display_queue(void) {
    /* TODO: Print the whole queue as a table, or a message when it is empty. */
}

void search_by_customer(void) {
    /* TODO: Read a name fragment and display every job whose name contains it. */
}

void count_waiting_jobs(int *urgent, int *regular) {
    /* TODO: Store the number of waiting urgent and regular jobs through the pointers. */
}

void count_jobs_by_mode(int table[2][2]) {
    /* TODO: Fill table[mode][priority] with the number of waiting jobs. */
}

void display_report(void) {
    /* TODO: Print the daily report, including the two-dimensional count table. */
}
