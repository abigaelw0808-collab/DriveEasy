#include "vehicles.h"
#include "menus.h"
#include "input.h"
#include "errors.h"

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
