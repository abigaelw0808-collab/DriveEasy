/*
 * DriveEasy - Vehicle Rental Agency
 * Single-file build (Programming I - Final Project)
 *
 * Generated automatically from the multi-file sources.
 * The team comment at the top of main() lists each member's part.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/* ===== Data model, constants, status codes ===== */


/* ---------------------------------------------------------------
 * DriveEasy - Vehicle Rental Agency
 * Shared data model, constants and status codes.
 *
 * NOTE ON HEADERS: <stdbool.h> is included because the given data model uses `bool`.
 * --------------------------------------------------------------- */






/* ------------------------- constants ------------------------- */
#define MAX_WORD 30        /* brand, model, names */
#define MAX_PLATE 10       /* licence plate */
#define CARD_DIGITS 16     /* card number length */
#define START_CAPACITY 4   /* first malloc size of arrays */
#define MIN_YEAR 1990
#define CURRENT_YEAR 2026
#define MIN_PRICE 10.0f
#define MAX_PRICE 1000.0f
#define MAX_RENTAL_DAYS 30
#define LATE_FEE_FACTOR 1.5f

#define VEHICLES_FILE  "vehicles.txt"
#define CUSTOMERS_FILE "customers.txt"
#define RENTALS_FILE   "rentals.txt"

/* status codes returned by functions */
#define OK               0
#define ERR_NOT_FOUND   -1
#define ERR_INVALID     -2
#define ERR_UNAVAILABLE -3
#define ERR_MEMORY      -4
#define ERR_FILE        -5
#define ERR_CANCELLED   -6   /* added by us: user answered 'n' to a
                                confirmation question */
#define ERR_NO_RENTAL   -7   /* added by us: no active rental for this
                                vehicle (used by return_vehicle) */

/* ------------------------- structures ------------------------ */

typedef struct {
    int day;
    int month;
    int year;
} Date;

typedef struct {
    int   id;                    /* unique, assigned by the program */
    char  brand[MAX_WORD];
    char  model[MAX_WORD];
    char  plate[MAX_PLATE];      /* unique */
    char  category;              /* 'E' Economy, 'S' SUV,
                                    'L' Luxury, 'V' Van */
    int   year;
    float price_per_day;         /* in EUR */
    bool  available;
} Vehicle;

typedef struct {
    int  id;                     /* unique, assigned by the program */
    char first_name[MAX_WORD];
    char last_name[MAX_WORD];
} Customer;

typedef union {
    char  card_number[CARD_DIGITS + 1];
    float cash_given;
} PaymentDetails;

typedef struct {
    char method;                 /* 'C' card, 'H' cash */
    PaymentDetails details;
} Payment;

/* A rental is a node of a singly linked list */
typedef struct Rental {
    int      id;
    int      vehicle_id;
    int      customer_id;
    Date     start;              /* nested structure */
    int      days;               /* booked number of days */
    bool     insurance;
    float    total_cost;         /* rental price + any late fee */
    Payment  payment;            /* nested structure with a union */
    bool     active;             /* true while the car is still out */
    struct Rental *next;
} Rental;

/* ---------------------------------------------------------------
 * MEMORY INVARIANT -important for add_vehicle / load_vehicles-
 * The capacity of the fleet / customer array is ALWAYS
 *     capacity = smallest power of two >= max(count, START_CAPACITY)
 * The array starts with START_CAPACITY elements, add_vehicle() doubles
 * it when it is full, and load_vehicles()/load_customers() must
 * allocate exactly that many elements.  add_vehicle() relies on this
 * invariant because its prototype does not receive a capacity value.
 * --------------------------------------------------------------- */



/* ===== Function prototypes ===== */


/* ---------------------------------------------------------------
 * Validated console input helpers.
 * Every function prints its own prompt and returns 1 on success and
 * 0 on invalid input / end of file.  The "read_*_field" functions
 * read exactly one line; the "ask_*" functions loop until the user
 * enters something valid.
 * --------------------------------------------------------------- */

/* Reads one line (without '\n') into buf. Returns 1, or 0 on EOF. */
int read_line(char *buf, int size);

/* Parses a whole string as an int / float. Returns 1 on success. */
int parse_int(const char *s, int *out);
int parse_float(const char *s, float *out);

/* Reads one line and validates it as a single word (no spaces,
 * non-empty, shorter than size). Returns 1 on success. */
int read_word(const char *prompt, char *buf, int size);

/* Reads one line and validates it as an int / float. Returns 1. */
int read_int(const char *prompt, int *out);
int read_float(const char *prompt, float *out);

/* Loops until the user enters an int in [min, max] and returns it.
 * Returns 0 (= "back / exit") if end of file is reached. */
int read_choice(const char *prompt, int min, int max);

/* Loops until the user answers y or n. Returns 1 for yes, 0 for no. */
int read_yes_no(const char *prompt);

/* Loops until the user enters one character contained in `allowed`
 * (case insensitive). Returns the upper-case character, or '\0' on
 * end of file. */
char read_char_choice(const char *prompt, const char *allowed);






/* Returns a human readable text for a status code (OK, ERR_...).
 * Uses a switch and returns a pointer to a string literal. */
const char *error_message(int code);






/* Prints the main menu with the live status line and returns the
 * validated choice (0..5). */
int show_main_menu(const Vehicle *fleet, int count);

/* Print their sub-menu and return the validated choice. */
int show_vehicle_menu(void);
int show_customer_menu(void);
int show_rental_menu(void);






/* Capacity that belongs to an element count (see the memory
 * invariant in rental_agency.h).  Exposed so that load_vehicles()
 * can allocate exactly the right amount of memory. */
int vehicle_capacity_for(int count);

/* Reads a new vehicle and appends it to the fleet.  Grows the array
 * with realloc (doubling) when it is full.
 * Returns the (possibly moved) array, or NULL if memory ran out
 * (the old array is then still valid). */
Vehicle *add_vehicle(Vehicle *fleet, int *count);

/* Linear search by ID. Returns a pointer into the fleet or NULL. */
Vehicle *find_vehicle_by_id(Vehicle *fleet, int count, int id);

/* Prints the table header used by list_vehicles(). */
void print_vehicle_header(void);

/* Prints one table row for a single vehicle. */
void print_vehicle(const Vehicle *v);

/* Prints the table header and all rows (optionally only the
 * available vehicles). Prints "The fleet is empty." if count == 0. */
void list_vehicles(const Vehicle *fleet, int count, bool only_available);

/* Changes the daily price of the vehicle with the given ID.
 * Returns OK, ERR_NOT_FOUND or ERR_INVALID. */
int update_price(Vehicle *fleet, int count, int id);

/* Removes a vehicle after a y/n confirmation.  Not allowed while the
 * vehicle is rented.  Returns OK, ERR_NOT_FOUND, ERR_UNAVAILABLE or
 * ERR_CANCELLED; *count is decreased on success. */
int remove_vehicle(Vehicle *fleet, int *count, int id);

/* Swaps the contents of two vehicles (used by sort_by_price). */
void swap_vehicles(Vehicle *a, Vehicle *b);

/* Sorts the fleet by daily price, cheapest first (insertion sort). */
void sort_by_price(Vehicle *fleet, int count);

/* switch on the category character: "Economy", "SUV", "Luxury",
 * "Van" or "Unknown". */
const char *category_name(char category);

/* switch on the category character: insurance price per day. */
float insurance_per_day(char category);

/* Runs the vehicle sub-menu in a loop until the user chooses 0.
 * Takes a pointer to the fleet pointer because add_vehicle() may
 * move the array with realloc. */
void vehicle_management(Vehicle **fleet, int *count);






/* Reads a new customer and appends it to the array (realloc when
 * full). Returns the (possibly moved) array or NULL on memory
 * failure; the old array stays valid in that case. */
Customer *add_customer(Customer *list, int *count);

/* Linear search by ID. Returns a pointer or NULL. */
Customer *find_customer_by_id(Customer *list, int count, int id);

/* Prints one table row (ID, first name, last name). */
void print_customer(const Customer *c);

void print_customer_header(void);
void list_customers(const Customer *list, int count);
void customer_management(Customer **list, int *count);






/* Builds a Date from its parts and returns it BY VALUE.  Added
 * to cover the "struct returned by value" return type from the
 * project spec (page 10). */
Date make_date(int day, int month, int year);

/* price_per_day * days + insurance_per_day(category) * days */
float calculate_rental_cost(const Vehicle *v, int days, bool insurance);

/* (actual - booked) * price_per_day * LATE_FEE_FACTOR, or 0.0. */
float calculate_late_fee(const Vehicle *v, int booked, int actual);

/* Asks for the payment method, fills the matching union member and
 * returns OK or an error code. */
int process_payment(Payment *p, float amount_due);

/* mallocs a node, copies data, inserts it at the front.
 * Returns the new head, or NULL on memory failure. */
Rental *add_rental(Rental *head, Rental data);

/* Returns the active rental for a vehicle, or NULL. */
Rental *find_active_rental(Rental *head, int vehicle_id);

/* Prints all active rentals with the payment method and its detail. */
void print_active_rentals(const Rental *head,
                          const Vehicle *fleet, int vc,
                          const Customer *cust, int cc);

/* Frees every node of the list (saves next before free). */
void free_rentals(Rental *head);

void rental_management(Vehicle *fleet, int vc,
                       Customer *cust, int cc,
                       Rental **head);







/* Writes the three text files. Returns OK or ERR_FILE. */
int save_all(const Vehicle *fleet, int vc,
             const Customer *cust, int cc,
             const Rental *head);

/* Loads the fleet. Returns a NEW array (capacity
 * vehicle_capacity_for(count), see rental_agency.h) or NULL if the
 * file is missing / memory ran out. *count is set to the number of
 * records read successfully. */
Vehicle *load_vehicles(const char *filename, int *count);

/* Same for the customers. */
Customer *load_customers(const char *filename, int *count);

/* Rebuilds the linked list of rentals. Returns its head (may be NULL). */
Rental *load_rentals(const char *filename);


/* ===== main ===== */









int main(void)
{
    /* --------------------------------------------
     * Team members:
     * 1. Efe Dagli, Student ID: 100011973
     *    Responsible for: Vehicle management (V1-V7)
     * 2. Abigael Kieru, Student ID: 100012082
     *    Responsible for: Customer management (C1-C3),
     *    saving and loading
     * 3. Vasyl Khomenko, Student ID: 100011724
     *    Responsible for: Renting, returning and payment
     * -------------------------------------------- */

    Vehicle  *fleet        = NULL;
    int       vehicle_count = 0;
    Customer *customers    = NULL;
    int       customer_count = 0;
    Rental   *rentals      = NULL;

    int choice;

    /* -------- load on start -------- */
    fleet = load_vehicles(VEHICLES_FILE, &vehicle_count);
    if (fleet == NULL) {
        printf("No saved vehicles found - starting with an empty fleet.\n");
        fleet = calloc((size_t)START_CAPACITY, sizeof(Vehicle));
        if (fleet == NULL) {
            printf("Error: could not allocate memory.\n");
            return 1;
        }
        vehicle_count = 0;
    }

    customers = load_customers(CUSTOMERS_FILE, &customer_count);
    if (customers == NULL) {
        printf("No saved customers found - starting with an empty list.\n");
        customers = calloc((size_t)START_CAPACITY, sizeof(Customer));
        if (customers == NULL) {
            free(fleet);
            printf("Error: could not allocate memory.\n");
            return 1;
        }
        customer_count = 0;
    }

    rentals = load_rentals(RENTALS_FILE);
    if (rentals == NULL)
        printf("No saved rentals found - starting with an empty list.\n");

    /* -------- main loop -------- */
    do {
        choice = show_main_menu(fleet, vehicle_count);

        switch (choice) {
            case 1:
                vehicle_management(&fleet, &vehicle_count);
                break;

            case 2:
                customer_management(&customers, &customer_count);
                break;

            case 3:
                rental_management(fleet, vehicle_count,
                                  customers, customer_count,
                                  &rentals);
                break;

            case 4:
                if (save_all(fleet, vehicle_count,
                             customers, customer_count,
                             rentals) == OK)
                    printf("All data saved.\n");
                else
                    printf("Error: could not save data.\n");
                break;

            case 5: {
                Vehicle  *nv;
                Customer *nc;
                Rental   *nr;
                int       nvc = 0, ncc = 0;

                nv = load_vehicles(VEHICLES_FILE, &nvc);
                if (nv == NULL) {
                    printf("Could not load vehicles - keeping current fleet.\n");
                } else {
                    free(fleet); fleet = nv; vehicle_count = nvc;
                }

                nc = load_customers(CUSTOMERS_FILE, &ncc);
                if (nc == NULL) {
                    printf("Could not load customers - keeping current list.\n");
                } else {
                    free(customers); customers = nc; customer_count = ncc;
                }

                nr = load_rentals(RENTALS_FILE);
                if (nr == NULL) {
                    printf("Could not load rentals - keeping current list.\n");
                } else {
                    free_rentals(rentals); rentals = nr;
                }

                printf("Data loaded.\n");
                break;
            }

            case 0:
                if (read_yes_no("Save changes before exit? (y/n): ")) {
                    if (save_all(fleet, vehicle_count,
                                 customers, customer_count,
                                 rentals) == OK)
                        printf("All data saved.\n");
                    else
                        printf("Error: could not save data.\n");
                }
                break;

            default:
                printf("Invalid choice.\n");
                break;
        }
    } while (choice != 0);

    free_rentals(rentals);
    free(customers);
    free(fleet);

    printf("Goodbye.\n");
    return 0;
}

/* ===== Function definitions ===== */

/* ---- from input.c ---- */






#define LINE_BUF 256   /* internal buffer for one console line */

/* Reads one line from stdin without the trailing newline.
 * A line that is longer than the buffer is truncated and the rest of
 * it is discarded, so the next read starts on a fresh line. */
int read_line(char *buf, int size)
{
    size_t len;
    int c;

    if (buf == NULL || size <= 0) return 0;

    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return 0;                       /* end of file / read error */
    }

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /* line was longer than the buffer: throw the rest away */
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    return 1;
}

/* Parses the whole string as a decimal integer.
 * Returns 1 and stores the value in *out on success, 0 otherwise. */
int parse_int(const char *s, int *out)
{
    char *end;
    long v;

    if (s == NULL || out == NULL || *s == '\0') return 0;

    v = strtol(s, &end, 10);
    if (end == s) return 0;                 /* no digits at all */

    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return 0;             /* trailing garbage */

    /* range check without <limits.h> */
    if (v < -2147483647L - 1L || v > 2147483647L) return 0;

    *out = (int)v;
    return 1;
}

/* Parses the whole string as a float. */
int parse_float(const char *s, float *out)
{
    char *end;
    float v;

    if (s == NULL || out == NULL || *s == '\0') return 0;

    v = strtof(s, &end);
    if (end == s) return 0;

    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return 0;

    *out = v;
    return 1;
}

/* Reads one line and validates it as a single word. */
int read_word(const char *prompt, char *buf, int size)
{
    char line[LINE_BUF];
    int i, j;

    printf("%s", prompt);
    if (!read_line(line, LINE_BUF)) return 0;

    i = 0;
    while (line[i] == ' ' || line[i] == '\t') i++;   /* skip leading blanks */
    if (line[i] == '\0') return 0;                   /* empty */

    if ((int)strlen(&line[i]) >= size) return 0;     /* too long */

    for (j = i; line[j] != '\0'; j++)                /* no inner spaces */
        if (line[j] == ' ' || line[j] == '\t') return 0;

    strcpy(buf, &line[i]);
    return 1;
}

int read_int(const char *prompt, int *out)
{
    char line[LINE_BUF];

    printf("%s", prompt);
    if (!read_line(line, LINE_BUF)) return 0;
    return parse_int(line, out);
}

int read_float(const char *prompt, float *out)
{
    char line[LINE_BUF];

    printf("%s", prompt);
    if (!read_line(line, LINE_BUF)) return 0;
    return parse_float(line, out);
}

int read_choice(const char *prompt, int min, int max)
{
    char line[LINE_BUF];
    int v;

    for (;;) {
        printf("%s", prompt);
        if (!read_line(line, LINE_BUF)) return 0;    /* EOF -> go back */

        if (parse_int(line, &v) && v >= min && v <= max) return v;

        printf("Invalid choice. Please enter a number between %d and %d.\n",
               min, max);
    }
}

int read_yes_no(const char *prompt)
{
    char line[LINE_BUF];

    for (;;) {
        printf("%s", prompt);
        if (!read_line(line, LINE_BUF)) return 0;

        if ((line[0] == 'y' || line[0] == 'Y') && line[1] == '\0') return 1;
        if ((line[0] == 'n' || line[0] == 'N') && line[1] == '\0') return 0;

        printf("Please answer y or n.\n");
    }
}

char read_char_choice(const char *prompt, const char *allowed)
{
    char line[LINE_BUF];
    char c;

    for (;;) {
        printf("%s", prompt);
        if (!read_line(line, LINE_BUF)) return '\0';

        c = line[0];
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');

        if (c != '\0' && line[1] == '\0' && strchr(allowed, c) != NULL)
            return c;

        printf("Invalid choice. Allowed values: %s\n", allowed);
    }
}


/* ---- from errors.c ---- */


/* Translates a status code into a readable message. */
const char *error_message(int code)
{
    switch (code) {
        case OK:              return "success";
        case ERR_NOT_FOUND:   return "record not found";
        case ERR_INVALID:     return "invalid input";
        case ERR_UNAVAILABLE: return "vehicle is currently rented";
        case ERR_MEMORY:      return "out of memory";
        case ERR_FILE:        return "file error";
        case ERR_CANCELLED:   return "operation cancelled";
        case ERR_NO_RENTAL:   return "no active rental for this vehicle";
        default:              return "unknown error";
    }
}

/* ---- from vehicles.c ---- */





/* ================================================================
 *  local helpers
 * ================================================================ */

/* Returns true when a fleet of `count` vehicles is exactly at its
 * allocated capacity.
 * ASSUMPTION: the capacity is always
 *     vehicle_capacity_for(count) = smallest power of two
 *                                   >= max(count, START_CAPACITY)
 * That is the case because the array starts with START_CAPACITY
 * elements and is doubled here, and because load_vehicles() uses
 * vehicle_capacity_for() as well. */
static bool capacity_is_full(int count)
{
    return count >= START_CAPACITY && (count & (count - 1)) == 0;
}

/* Converts a string to upper case (used for plate and category). */
static void to_upper(char *s)
{
    int i;
    for (i = 0; s[i] != '\0'; i++)
        if (s[i] >= 'a' && s[i] <= 'z')
            s[i] = (char)(s[i] - 'a' + 'A');
}

/* Returns true if the plate is already used by another vehicle.
 * Plates are stored in upper case, so a plain strcmp is enough. */
static bool plate_exists(const Vehicle *fleet, int count, const char *plate)
{
    int i;
    for (i = 0; i < count; i++)
        if (strcmp(fleet[i].plate, plate) == 0) return true;
    return false;
}

/* Returns (largest existing ID) + 1, or 1 for an empty fleet. */
static int next_vehicle_id(const Vehicle *fleet, int count)
{
    int i, max = 0;
    for (i = 0; i < count; i++)
        if (fleet[i].id > max) max = fleet[i].id;
    return max + 1;
}

/* ================================================================
 *  public functions
 * ================================================================ */

/* Smallest power of two >= max(count, START_CAPACITY). */
int vehicle_capacity_for(int count)
{
    int cap = START_CAPACITY;
    while (cap < count) cap *= 2;
    return cap;
}

/* Reads a new vehicle and appends it to the fleet. */
Vehicle *add_vehicle(Vehicle *fleet, int *count)
{
    Vehicle v = {0};
    char    plate[MAX_PLATE];
    char    category;
    int     year;
    float   price;
    Vehicle *tmp;
    int     new_capacity;

    if (count == NULL) return fleet;

    /* The fleet may still be unallocated if no file could be loaded. */
    if (fleet == NULL) {
        fleet = calloc((size_t)START_CAPACITY, sizeof(Vehicle));
        if (fleet == NULL) {
            printf("Error: out of memory.\n");
            return NULL;
        }
    }

    /* ---- read and validate every field ------------------------- */
    if (!read_word("Brand: ", v.brand, MAX_WORD)) {
        printf("Invalid brand (1..%d characters, no spaces). "
               "Vehicle not added.\n", MAX_WORD - 1);
        return fleet;
    }

    if (!read_word("Model: ", v.model, MAX_WORD)) {
        printf("Invalid model (1..%d characters, no spaces). "
               "Vehicle not added.\n", MAX_WORD - 1);
        return fleet;
    }

    if (!read_word("Licence plate: ", plate, MAX_PLATE)) {
        printf("Invalid plate (1..%d characters, no spaces). "
               "Vehicle not added.\n", MAX_PLATE - 1);
        return fleet;
    }
    to_upper(plate);
    if (plate_exists(fleet, *count, plate)) {
        printf("Error: plate %s is already used by another vehicle. "
               "Vehicle not added.\n", plate);
        return fleet;
    }

    category = read_char_choice("Category (E = Economy, S = SUV, "
                                "L = Luxury, V = Van): ", "ESLV");
    if (category == '\0') {
        printf("Invalid category. Vehicle not added.\n");
        return fleet;
    }

    if (!read_int("Year: ", &year)) {
        printf("Invalid year. Vehicle not added.\n");
        return fleet;
    }
    if (year < MIN_YEAR || year > CURRENT_YEAR) {
        printf("Invalid year (must be between %d and %d). "
               "Vehicle not added.\n", MIN_YEAR, CURRENT_YEAR);
        return fleet;
    }

    if (!read_float("Daily price in EUR: ", &price)) {
        printf("Invalid price. Vehicle not added.\n");
        return fleet;
    }
    if (price < MIN_PRICE || price > MAX_PRICE) {
        printf("Invalid price (must be between %.2f and %.2f EUR). "
               "Vehicle not added.\n", MIN_PRICE, MAX_PRICE);
        return fleet;
    }

    /* ---- build the record -------------------------------------- */
    v.id            = next_vehicle_id(fleet, *count);
    v.category      = category;
    v.year          = year;
    v.price_per_day = price;
    v.available     = true;
    strcpy(v.plate, plate);

    /* ---- grow the array if it is full -------------------------- */
    if (capacity_is_full(*count)) {
        new_capacity = vehicle_capacity_for(*count + 1);
        tmp = realloc(fleet, (size_t)new_capacity * sizeof(Vehicle));
        if (tmp == NULL) {
            /* old array is still valid and unchanged */
            printf("Error: out of memory. Vehicle not added.\n");
            return NULL;
        }
        fleet = tmp;
    }

    fleet[*count] = v;
    (*count)++;

    printf("Vehicle #%d (%s %s, %s) added.\n",
           v.id, v.brand, v.model, v.plate);
    return fleet;
}

/* Linear search by ID. */
Vehicle *find_vehicle_by_id(Vehicle *fleet, int count, int id)
{
    int i;
    if (fleet == NULL) return NULL;
    for (i = 0; i < count; i++)
        if (fleet[i].id == id) return &fleet[i];
    return NULL;
}

/* Prints the column header of the vehicle table. */
void print_vehicle_header(void)
{
    printf("%-4s %-12s %-12s %-10s %-9s %-6s %9s  %s\n",
           "ID", "Brand", "Model", "Plate", "Category",
           "Year", "EUR/day", "Status");
    printf("---------------------------------------------------"
           "------------------------------\n");
}

/* Prints one table row. */
void print_vehicle(const Vehicle *v)
{
    if (v == NULL) return;
    printf("%-4d %-12s %-12s %-10s %-9s %-6d %9.2f  %s\n",
           v->id, v->brand, v->model, v->plate,
           category_name(v->category), v->year, v->price_per_day,
           v->available ? "available" : "rented");
}

/* Prints the table -optionally filtered-. */
void list_vehicles(const Vehicle *fleet, int count, bool only_available)
{
    int i;
    bool printed_any = false;

    if (fleet == NULL || count == 0) {
        printf("The fleet is empty.\n");
        return;
    }

    print_vehicle_header();
    for (i = 0; i < count; i++) {
        if (only_available && !fleet[i].available) continue;
        print_vehicle(&fleet[i]);
        printed_any = true;
    }

    if (!printed_any)
        printf("There are no available vehicles at the moment.\n");
}

/* Changes the daily price of one vehicle. */
int update_price(Vehicle *fleet, int count, int id)
{
    Vehicle *v = find_vehicle_by_id(fleet, count, id);
    float price;

    if (v == NULL) return ERR_NOT_FOUND;

    printf("Current price of %s %s: %.2f EUR/day\n",
           v->brand, v->model, v->price_per_day);

    if (!read_float("New daily price: ", &price)) return ERR_INVALID;
    if (price < MIN_PRICE || price > MAX_PRICE) return ERR_INVALID;

    v->price_per_day = price;
    return OK;
}

/* Removes a vehicle after confirmation. */
int remove_vehicle(Vehicle *fleet, int *count, int id)
{
    int i, index = -1;

    if (fleet == NULL || count == NULL || *count <= 0) return ERR_NOT_FOUND;

    for (i = 0; i < *count; i++) {
        if (fleet[i].id == id) { index = i; break; }
    }
    if (index < 0)          return ERR_NOT_FOUND;
    if (!fleet[index].available) return ERR_UNAVAILABLE;

    printf("%s %s (%s) will be removed.\n",
           fleet[index].brand, fleet[index].model, fleet[index].plate);
    if (!read_yes_no("Are you sure? (y/n): ")) return ERR_CANCELLED;

    /* shift all following elements one position to the left */
    for (i = index; i < *count - 1; i++)
        fleet[i] = fleet[i + 1];

    (*count)--;
    return OK;
}

/* Swaps two vehicles -required by the sorting requirement-. */
void swap_vehicles(Vehicle *a, Vehicle *b)
{
    Vehicle tmp = *a;
    *a = *b;
    *b = tmp;
}

/* Insertion sort, cheapest vehicle first. */
void sort_by_price(Vehicle *fleet, int count)
{
    int i, j;

    if (fleet == NULL) return;

    for (i = 1; i < count; i++) {
        j = i;
        while (j > 0 && fleet[j - 1].price_per_day > fleet[j].price_per_day) {
            swap_vehicles(&fleet[j - 1], &fleet[j]);
            j--;
        }
    }
}

/* switch: category character -> readable name. */
const char *category_name(char category)
{
    switch (category) {
        case 'E': return "Economy";
        case 'S': return "SUV";
        case 'L': return "Luxury";
        case 'V': return "Van";
        default:  return "Unknown";
    }
}

/* switch: category character -> insurance price per day. */
float insurance_per_day(char category)
{
    switch (category) {
        case 'E': return 5.0f;
        case 'S': return 8.0f;
        case 'L': return 15.0f;
        case 'V': return 10.0f;
        default:  return 0.0f;
    }
}

/* ----------------------------------------------------------------
 *  Vehicle sub-menu
 * ---------------------------------------------------------------- */

/* Prints the vehicle sub-menu and returns the validated choice. */
int show_vehicle_menu(void)
{
    printf("\n--- VEHICLE MANAGEMENT ---\n");
    printf("1. Add a vehicle\n");
    printf("2. List all vehicles\n");
    printf("3. List available vehicles\n");
    printf("4. Find vehicle by ID\n");
    printf("5. Update daily price\n");
    printf("6. Remove a vehicle\n");
    printf("7. Sort fleet by daily price\n");
    printf("0. Back to main menu\n");
    return read_choice("Your choice: ", 0, 7);
}

/* Runs the vehicle sub-menu until the user chooses 0. */
void vehicle_management(Vehicle **fleet, int *count)
{
    int choice;
    int id;
    int rc;
    Vehicle *v;
    Vehicle *tmp;

    if (fleet == NULL || count == NULL) return;

    do {
        choice = show_vehicle_menu();

        switch (choice) {
            case 1:
                tmp = add_vehicle(*fleet, count);
                if (tmp == NULL)
                    printf("Error: %s.\n", error_message(ERR_MEMORY));
                else
                    *fleet = tmp;
                break;

            case 2:
                list_vehicles(*fleet, *count, false);
                break;

            case 3:
                list_vehicles(*fleet, *count, true);
                break;

            case 4:
                if (!read_int("Vehicle ID: ", &id)) {
                    printf("Error: %s.\n", error_message(ERR_INVALID));
                    break;
                }
                v = find_vehicle_by_id(*fleet, *count, id);
                if (v == NULL) {
                    printf("Error: %s (ID %d).\n",
                           error_message(ERR_NOT_FOUND), id);
                } else {
                    print_vehicle_header();
                    print_vehicle(v);
                }
                break;

            case 5:
                if (!read_int("Vehicle ID: ", &id)) {
                    printf("Error: %s.\n", error_message(ERR_INVALID));
                    break;
                }
                rc = update_price(*fleet, *count, id);
                if (rc != OK)
                    printf("Error: %s.\n", error_message(rc));
                else
                    printf("Daily price updated.\n");
                break;

            case 6:
                if (!read_int("Vehicle ID: ", &id)) {
                    printf("Error: %s.\n", error_message(ERR_INVALID));
                    break;
                }
                rc = remove_vehicle(*fleet, count, id);
                if (rc != OK)
                    printf("Error: %s.\n", error_message(rc));
                else
                    printf("Vehicle removed.\n");
                break;

            case 7:
                sort_by_price(*fleet, *count);
                printf("Fleet sorted by daily price (cheapest first).\n");
                list_vehicles(*fleet, *count, false);
                break;

            case 0:
                break;              /* back to main menu */

            default:
                printf("Invalid choice.\n");
                break;
        }
    } while (choice != 0);
}


/* ---- from customers.c ---- */









/* Same power-of-two invariant as the fleet (see rental_agency.h). */
static int customer_capacity_for(int count)
{
    int cap = START_CAPACITY;
    while (cap < count) cap *= 2;
    return cap;
}

/* count is exactly at a power-of-two boundary >= START_CAPACITY */
static bool customer_capacity_is_full(int count)
{
    return count >= START_CAPACITY && (count & (count - 1)) == 0;
}

static int next_customer_id(const Customer *list, int count)
{
    int i, max = 0;
    for (i = 0; i < count; i++)
        if (list[i].id > max) max = list[i].id;
    return max + 1;
}

/* Reads a new customer and appends it, growing the array if needed.
 * Returns the (possibly moved) array, or NULL on memory failure
 * (the old array is still valid in that case). */
Customer *add_customer(Customer *list, int *count)
{
    Customer  c = {0};
    Customer *tmp;
    int       new_cap;

    if (count == NULL) return list;

    if (list == NULL) {
        list = calloc((size_t)START_CAPACITY, sizeof(Customer));
        if (list == NULL) {
            printf("Error: out of memory.\n");
            return NULL;
        }
    }

    if (!read_word("First name: ", c.first_name, MAX_WORD)) {
        printf("Invalid first name. Customer not added.\n");
        return list;
    }
    if (!read_word("Last name: ", c.last_name, MAX_WORD)) {
        printf("Invalid last name. Customer not added.\n");
        return list;
    }

    c.id = next_customer_id(list, *count);

    if (customer_capacity_is_full(*count)) {
        new_cap = customer_capacity_for(*count + 1);
        tmp = realloc(list, (size_t)new_cap * sizeof(Customer));
        if (tmp == NULL) {
            printf("Error: out of memory. Customer not added.\n");
            return NULL;
        }
        list = tmp;
    }

    list[*count] = c;
    (*count)++;

    printf("Customer #%d (%s %s) registered.\n",
           c.id, c.first_name, c.last_name);
    return list;
}

Customer *find_customer_by_id(Customer *list, int count, int id)
{
    int i;
    if (list == NULL) return NULL;
    for (i = 0; i < count; i++)
        if (list[i].id == id) return &list[i];
    return NULL;
}

void print_customer_header(void)
{
    printf("%-4s %-20s %-20s\n", "ID", "First name", "Last name");
    printf("---------------------------------------------\n");
}

void print_customer(const Customer *c)
{
    if (c == NULL) return;
    printf("%-4d %-20s %-20s\n", c->id, c->first_name, c->last_name);
}

void list_customers(const Customer *list, int count)
{
    int i;
    if (list == NULL || count == 0) {
        printf("There are no customers.\n");
        return;
    }
    print_customer_header();
    for (i = 0; i < count; i++) print_customer(&list[i]);
}

/* Runs the customer sub-menu until the user chooses 0. */
void customer_management(Customer **list, int *count)
{
    int choice;
    int id;
    Customer *tmp;
    Customer *c;

    if (list == NULL || count == NULL) return;

    do {
        choice = show_customer_menu();

        switch (choice) {
            case 1:
                tmp = add_customer(*list, count);
                if (tmp == NULL) {
                    printf("Error: %s.\n", error_message(ERR_MEMORY));
                } else {
                    *list = tmp;
                }
                break;

            case 2:
                list_customers(*list, *count);
                break;

            case 3:
                if (!read_int("Customer ID: ", &id)) {
                    printf("Error: %s.\n", error_message(ERR_INVALID));
                    break;
                }
                c = find_customer_by_id(*list, *count, id);
                if (c == NULL) {
                    printf("Error: %s (ID %d).\n",
                           error_message(ERR_NOT_FOUND), id);
                } else {
                    print_customer_header();
                    print_customer(c);
                }
                break;

            case 0:
                break;

            default:
                printf("Invalid choice.\n");
                break;
        }
    } while (choice != 0);
}

/* ---- from rentals.c ---- */











/* -------------------------------------------------------------- */
/* Pricing                                                        */
/* -------------------------------------------------------------- */

float calculate_rental_cost(const Vehicle *v, int days, bool insurance)
{
    float cost;
    if (v == NULL || days <= 0) return 0.0f;

    cost = v->price_per_day * (float)days;
    if (insurance)
        cost += insurance_per_day(v->category) * (float)days;
    return cost;
}

float calculate_late_fee(const Vehicle *v, int booked, int actual)
{
    if (v == NULL || actual <= booked) return 0.0f;
    return (float)(actual - booked) * v->price_per_day * LATE_FEE_FACTOR;
}

/* -------------------------------------------------------------- */
/* Payment                                                        */
/* -------------------------------------------------------------- */

int process_payment(Payment *p, float amount_due)
{
    char  method;
    char  card[MAX_WORD];
    float cash;
    int   i;

    if (p == NULL) return ERR_INVALID;

    method = read_char_choice("Payment method (C = Card, H = Cash): ", "CH");
    if (method == '\0') return ERR_CANCELLED;
    p->method = method;

    if (method == 'C') {
        for (;;) {
            if (!read_word("Card number (16 digits): ", card, MAX_WORD)) {
                printf("Invalid card number. Try again.\n");
                continue;
            }
            if ((int)strlen(card) != CARD_DIGITS) {
                printf("Card number must be exactly %d digits.\n",
                       CARD_DIGITS);
                continue;
            }
            for (i = 0; i < CARD_DIGITS; i++) {
                if (card[i] < '0' || card[i] > '9') break;
            }
            if (i != CARD_DIGITS) {
                printf("Card number may only contain digits.\n");
                continue;
            }
            strcpy(p->details.card_number, card);
            break;
        }
    } else {
        for (;;) {
            if (!read_float("Cash given: ", &cash)) {
                printf("Invalid amount. Try again.\n");
                continue;
            }
            if (cash < amount_due) {
                printf("Not enough cash. Due: %.2f EUR.\n", amount_due);
                continue;
            }
            p->details.cash_given = cash;
            printf("Change: %.2f EUR\n", cash - amount_due);
            break;
        }
    }
    return OK;
}

/* -------------------------------------------------------------- */
/* List operations                                                */
/* -------------------------------------------------------------- */

Rental *add_rental(Rental *head, Rental data)
{
    Rental *node = malloc(sizeof(Rental));
    if (node == NULL) return NULL;
    *node = data;
    node->next = head;
    return node;
}

Rental *find_active_rental(Rental *head, int vehicle_id)
{
    Rental *r;
    for (r = head; r != NULL; r = r->next)
        if (r->vehicle_id == vehicle_id && r->active) return r;
    return NULL;
}

static int next_rental_id(const Rental *head)
{
    const Rental *r;
    int max = 0;
    for (r = head; r != NULL; r = r->next)
        if (r->id > max) max = r->id;
    return max + 1;
}

void print_active_rentals(const Rental *head, const Vehicle *fleet, int vc,
                          const Customer *cust, int cc)
{
    const Rental *r;
    int any = 0;

    for (r = head; r != NULL; r = r->next) {
        char        vdesc[MAX_WORD * 2 + 2];
        char        cdesc[MAX_WORD * 2 + 2];
        const Vehicle  *v = NULL;
        const Customer *c = NULL;
        int i;

        if (!r->active) continue;

        for (i = 0; i < vc; i++)
            if (fleet[i].id == r->vehicle_id) { v = &fleet[i]; break; }
        for (i = 0; i < cc; i++)
            if (cust[i].id == r->customer_id) { c = &cust[i]; break; }

        if (!any) {
            printf("%-4s %-22s %-20s %-10s %-5s %-10s %s\n",
                   "ID", "Vehicle", "Customer", "Start",
                   "Days", "Total", "Payment");
            printf("-------------------------------------------------"
                   "---------------------------------\n");
            any = 1;
        }

        if (v != NULL) {
            strcpy(vdesc, v->brand);
            strcat(vdesc, " ");
            strcat(vdesc, v->model);
        } else {
            strcpy(vdesc, "(unknown)");
        }
        if (c != NULL) {
            strcpy(cdesc, c->first_name);
            strcat(cdesc, " ");
            strcat(cdesc, c->last_name);
        } else {
            strcpy(cdesc, "(unknown)");
        }

        printf("%-4d %-22s %-20s %02d.%02d.%04d %-5d %-10.2f ",
               r->id, vdesc, cdesc,
               r->start.day, r->start.month, r->start.year,
               r->days, r->total_cost);

        if (r->payment.method == 'C')
            printf("card %s\n", r->payment.details.card_number);
        else
            printf("cash %.2f EUR\n", r->payment.details.cash_given);
    }

    if (!any) printf("There are no active rentals.\n");
}

void free_rentals(Rental *head)
{
    Rental *next;
    while (head != NULL) {
        next = head->next;     /* save next before free (as required) */
        free(head);
        head = next;
    }
}

/* -------------------------------------------------------------- */
/* Business operations                                            */
/* -------------------------------------------------------------- */

static int rent_vehicle(Vehicle *fleet, int vc,
                        Customer *cust, int cc,
                        Rental **head)
{
    int       customer_id, vehicle_id, days;
    int       sd, sm, sy;               /* start-date parts */
    Date      start = {0};
    bool      insurance;
    Vehicle  *v;
    Customer *c;
    Rental    data;
    Rental   *new_head;
    float     total;

    if (!read_int("Customer ID: ", &customer_id)) return ERR_INVALID;
    c = find_customer_by_id(cust, cc, customer_id);
    if (c == NULL) return ERR_NOT_FOUND;

    if (!read_int("Vehicle ID: ", &vehicle_id)) return ERR_INVALID;
    v = find_vehicle_by_id(fleet, vc, vehicle_id);
    if (v == NULL)         return ERR_NOT_FOUND;
    if (!v->available)     return ERR_UNAVAILABLE;

    if (!read_int("Start day (DD): ",   &sd)   ||
        !read_int("Start month (MM): ", &sm) ||
        !read_int("Start year (YYYY): ",&sy))  return ERR_INVALID;
    start = make_date(sd, sm, sy);

    /* ASSUMPTION: start date must be a plausible date in the
     * supported years. Backdated rentals are allowed down to
     * MIN_YEAR; dates beyond next year are rejected as typos. */
    if (start.day < 1 || start.day > 31 ||
        start.month < 1 || start.month > 12 ||
        start.year < MIN_YEAR || start.year > CURRENT_YEAR + 1)
        return ERR_INVALID;

    if (!read_int("Number of days (1..30): ", &days)) return ERR_INVALID;
    if (days < 1 || days > MAX_RENTAL_DAYS) return ERR_INVALID;

    insurance = read_yes_no("Insurance? (y/n): ");

    total = calculate_rental_cost(v, days, insurance);
    printf("Price breakdown:\n");
    printf("  Base price:  %.2f EUR\n", v->price_per_day * days);
    if (insurance)
        printf("  Insurance:   %.2f EUR\n",
               insurance_per_day(v->category) * days);
    printf("  -------------------------\n");
    printf("  Total:       %.2f EUR\n", total);

    data.id          = next_rental_id(*head);
    data.vehicle_id  = vehicle_id;
    data.customer_id = customer_id;
    data.start       = start;
    data.days        = days;
    data.insurance   = insurance;
    data.total_cost  = total;
    data.active      = true;
    data.next        = NULL;

    if (process_payment(&data.payment, total) != OK)
        return ERR_CANCELLED;

    new_head = add_rental(*head, data);
    if (new_head == NULL) return ERR_MEMORY;

    *head      = new_head;
    v->available = false;

    printf("Rental #%d created for %s %s.\n",
           data.id, c->first_name, c->last_name);
    return OK;
}

static int return_vehicle(Vehicle *fleet, int vc, Rental *head)
{
    int      vehicle_id, actual_days;
    Vehicle *v;
    Rental  *r;
    float    fee;
    Payment  p;

    if (!read_int("Vehicle ID to return: ", &vehicle_id)) return ERR_INVALID;
    v = find_vehicle_by_id(fleet, vc, vehicle_id);
    if (v == NULL) return ERR_NOT_FOUND;

    r = find_active_rental(head, vehicle_id);
    if (r == NULL) return ERR_NO_RENTAL;

    if (!read_int("Actual days kept: ", &actual_days)) return ERR_INVALID;
    if (actual_days < 1) return ERR_INVALID;

    fee = calculate_late_fee(v, r->days, actual_days);
    if (fee > 0.0f) {
        printf("Late fee: %.2f EUR\n", fee);
        if (process_payment(&p, fee) != OK) return ERR_CANCELLED;
        r->total_cost += fee;
    }

    r->active      = false;
    v->available   = true;

    printf("Vehicle returned. Total charged: %.2f EUR\n", r->total_cost);
    return OK;
}

/* Runs the rentals sub-menu until the user chooses 0. */
void rental_management(Vehicle *fleet, int vc,
                       Customer *cust, int cc,
                       Rental **head)
{
    int choice, rc;

    if (head == NULL) return;

    do {
        choice = show_rental_menu();

        switch (choice) {
            case 1:
                rc = rent_vehicle(fleet, vc, cust, cc, head);
                if (rc != OK) printf("Error: %s.\n", error_message(rc));
                break;

            case 2:
                rc = return_vehicle(fleet, vc, *head);
                if (rc != OK) printf("Error: %s.\n", error_message(rc));
                break;

            case 3:
                print_active_rentals(*head, fleet, vc, cust, cc);
                break;

            case 0:
                break;

            default:
                printf("Invalid choice.\n");
                break;
        }
    } while (choice != 0);
}

/* -------------------------------------------------------------- */
/* Date helpers                                                   */
/* -------------------------------------------------------------- */

/* Builds a Date from parts and returns it by value.*/
Date make_date(int day, int month, int year)
{
    Date d;
    d.day   = day;
    d.month = month;
    d.year  = year;
    return d;
}


/* ---- from files.c ---- */








/* Same power-of-two rule as vehicles / customers. */
static int capacity_for(int count)
{
    int cap = START_CAPACITY;
    while (cap < count) cap *= 2;
    return cap;
}

/* -------------------------------------------------------------- */
/* Saving                                                         */
/* -------------------------------------------------------------- */

int save_all(const Vehicle *fleet, int vc,
             const Customer *cust, int cc,
             const Rental *head)
{
    FILE *fp;
    int i;
    const Rental *r;
    int rental_count = 0;

    /* -------- vehicles -------- */
    fp = fopen(VEHICLES_FILE, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: cannot write %s\n", VEHICLES_FILE);
        return ERR_FILE;
    }
    fprintf(fp, "%d\n", vc);
    for (i = 0; i < vc; i++) {
        fprintf(fp, "%d %s %s %s %c %d %.2f %d\n",
                fleet[i].id, fleet[i].brand, fleet[i].model,
                fleet[i].plate, fleet[i].category, fleet[i].year,
                fleet[i].price_per_day, fleet[i].available ? 1 : 0);
    }
    fclose(fp);

    /* -------- customers -------- */
    fp = fopen(CUSTOMERS_FILE, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: cannot write %s\n", CUSTOMERS_FILE);
        return ERR_FILE;
    }
    fprintf(fp, "%d\n", cc);
    for (i = 0; i < cc; i++)
        fprintf(fp, "%d %s %s\n",
                cust[i].id, cust[i].first_name, cust[i].last_name);
    fclose(fp);

    /* -------- rentals -------- */
    for (r = head; r != NULL; r = r->next) rental_count++;

    fp = fopen(RENTALS_FILE, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: cannot write %s\n", RENTALS_FILE);
        return ERR_FILE;
    }
    fprintf(fp, "%d\n", rental_count);
    for (r = head; r != NULL; r = r->next) {
        fprintf(fp, "%d %d %d %d %d %d %d %d %.2f %d %c ",
                r->id, r->vehicle_id, r->customer_id,
                r->start.day, r->start.month, r->start.year,
                r->days, r->insurance ? 1 : 0,
                r->total_cost, r->active ? 1 : 0,
                r->payment.method);
        if (r->payment.method == 'C')
            fprintf(fp, "%s\n", r->payment.details.card_number);
        else
            fprintf(fp, "%.2f\n", r->payment.details.cash_given);
    }
    fclose(fp);

    printf("Saved %d vehicles, %d customers and %d rentals.\n",
           vc, cc, rental_count);
    return OK;
}

/* -------------------------------------------------------------- */
/* Loading                                                        */
/* -------------------------------------------------------------- */

Vehicle *load_vehicles(const char *filename, int *count)
{
    FILE *fp;
    int   n, i, cap;
    Vehicle *arr;

    if (count == NULL) return NULL;
    *count = 0;

    fp = fopen(filename, "r");
    if (fp == NULL) return NULL;                  /* missing file: not an error */

    if (fscanf(fp, "%d", &n) != 1 || n < 0) {
        fprintf(stderr, "Error: bad header in %s\n", filename);
        fclose(fp);
        return NULL;
    }

    cap = capacity_for(n);
    arr = calloc((size_t)cap, sizeof(Vehicle));
    if (arr == NULL) { fclose(fp); return NULL; }

    for (i = 0; i < n; i++) {
        char cat;
        int  avail;
        int  rc = fscanf(fp, "%d %29s %29s %9s %c %d %f %d",
                         &arr[i].id, arr[i].brand, arr[i].model,
                         arr[i].plate, &cat, &arr[i].year,
                         &arr[i].price_per_day, &avail);
        if (rc != 8) {
            fprintf(stderr,
                    "Error: bad vehicle record on line %d of %s\n",
                    i + 2, filename);
            break;
        }
        arr[i].category  = cat;
        arr[i].available = (avail != 0);
    }
    fclose(fp);
    *count = i;
    return arr;
}

Customer *load_customers(const char *filename, int *count)
{
    FILE *fp;
    int   n, i, cap;
    Customer *arr;

    if (count == NULL) return NULL;
    *count = 0;

    fp = fopen(filename, "r");
    if (fp == NULL) return NULL;

    if (fscanf(fp, "%d", &n) != 1 || n < 0) {
        fprintf(stderr, "Error: bad header in %s\n", filename);
        fclose(fp);
        return NULL;
    }

    cap = capacity_for(n);
    arr = calloc((size_t)cap, sizeof(Customer));
    if (arr == NULL) { fclose(fp); return NULL; }

    for (i = 0; i < n; i++) {
        if (fscanf(fp, "%d %29s %29s",
                   &arr[i].id, arr[i].first_name, arr[i].last_name) != 3) {
            fprintf(stderr,
                    "Error: bad customer record on line %d of %s\n",
                    i + 2, filename);
            break;
        }
    }
    fclose(fp);
    *count = i;
    return arr;
}

Rental *load_rentals(const char *filename)
{
    FILE *fp;
    int   n, i;
    Rental *head = NULL;
    Rental  tmp;

    fp = fopen(filename, "r");
    if (fp == NULL) return NULL;

    if (fscanf(fp, "%d", &n) != 1 || n < 0) {
        fprintf(stderr, "Error: bad header in %s\n", filename);
        fclose(fp);
        return NULL;
    }

    for (i = 0; i < n; i++) {
        char      method;
        int       ins, act;
        Rental   *node;
        int       rc = fscanf(fp, "%d %d %d %d %d %d %d %d %f %d %c",
                              &tmp.id, &tmp.vehicle_id, &tmp.customer_id,
                              &tmp.start.day, &tmp.start.month, &tmp.start.year,
                              &tmp.days, &ins, &tmp.total_cost, &act, &method);
        if (rc != 11) {
            fprintf(stderr,
                    "Error: bad rental record on line %d of %s\n",
                    i + 2, filename);
            break;
        }
        tmp.insurance = (ins != 0);
        tmp.active    = (act != 0);
        tmp.payment.method = method;

        if (method == 'C') {
            char card[MAX_WORD];
            if (fscanf(fp, " %29s", card) != 1) {
                fprintf(stderr,
                        "Error: bad card number on line %d of %s\n",
                        i + 2, filename);
                break;
            }
            strncpy(tmp.payment.details.card_number, card, CARD_DIGITS);
            tmp.payment.details.card_number[CARD_DIGITS] = '\0';
        } else {
            float cash;
            if (fscanf(fp, " %f", &cash) != 1) {
                fprintf(stderr,
                        "Error: bad cash amount on line %d of %s\n",
                        i + 2, filename);
                break;
            }
            tmp.payment.details.cash_given = cash;
        }

        node = malloc(sizeof(Rental));
        if (node == NULL) break;
        *node = tmp;
        node->next = head;
        head = node;
    }
    fclose(fp);
    return head;
}

/* ---- from menus.c ---- */



/* Prints the main menu with the live status line and returns the
 * validated choice (0..5). */
int show_main_menu(const Vehicle *fleet, int count)
{
    int i;
    int available = 0;
    int rented;

    if (fleet != NULL) {
        for (i = 0; i < count; i++)
            if (fleet[i].available) available++;
    }
    rented = count - available;

    printf("\n===================================================\n");
    printf("DRIVEEASY RENTAL AGENCY v1.0\n");
    printf("===================================================\n");
    printf("Vehicles: %d | Available: %d | Rented: %d\n",
           count, available, rented);
    printf("1. Vehicle management\n");
    printf("2. Customer management\n");
    printf("3. Rentals & returns\n");
    printf("4. Save data\n");
    printf("5. Load data\n");
    printf("0. Exit\n");
    printf("----------------------------------------\n");

    return read_choice("Your choice: ", 0, 5);
}

int show_customer_menu(void)
{
    printf("\n--- CUSTOMER MANAGEMENT ---\n");
    printf("1. Register a customer\n");
    printf("2. List all customers\n");
    printf("3. Find customer by ID\n");
    printf("0. Back to main menu\n");
    return read_choice("Your choice: ", 0, 3);
}

int show_rental_menu(void)
{
    printf("\n--- RENTALS & RETURNS ---\n");
    printf("1. Rent a vehicle\n");
    printf("2. Return a vehicle\n");
    printf("3. List active rentals\n");
    printf("0. Back to main menu\n");
    return read_choice("Your choice: ", 0, 3);
}

