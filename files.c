#include "files.h"
#include "vehicles.h"
#include "errors.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//calculates the amount of memory capacity required to store a given mumber of records//
static int capacity_for(int count) {
    int capacity = START_CAPACITY;
    while (capacity < count) capacity *= 2;
    return capacity;
}
//--------------------------------------------------------------------------------------//
//SAVING--------------------------------------------------------------------------------//
//-------------------------------------------------------------------------------------//

//saves all vehicles,customers and rental information into their respective text files//

int save_all(const Vehicle *fleet, int vc,const Customer *cust, int cc,const Rental *head)
{
    FILE *fp;
    int i;
    const Rental *r;
    int rental_count = 0;

    //-------- vehicles -------- //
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

    // -------- customers -------- //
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

    // -------- rentals -------- //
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

//-------------------------------------------------------------- //
//Loading                                                        //
//-------------------------------------------------------------- //

//loads vehicle information from a text file and stores it in a dynamically allocated array //
Vehicle *load_vehicles(const char *filename, int *count)
{
    FILE *fp;
    int   n, i, capacity;
    Vehicle *array;

    if (count == NULL) return NULL;
    *count = 0;

    fp = fopen(filename, "r");
    if (fp == NULL) return NULL;                  // missing file: not an error //

    if (fscanf(fp, "%d", &n) != 1 || n < 0) {
        fprintf(stderr, "Error: bad header in %s\n", filename);
        fclose(fp);
        return NULL;
    }

    capacity = capacity_for(n);
    array = calloc((size_t)capacity, sizeof(Vehicle));
    if (array == NULL) { fclose(fp); return NULL; }

    for (i = 0; i < n; i++) {
        char category;
        int  available;
        int  return_count = fscanf(fp, "%d %29s %29s %9s %c %d %f %d",
                         &array[i].id, array[i].brand, array[i].model,
                         array[i].plate, &category, &array[i].year,
                         &array[i].price_per_day, &available);
        if (return_count != 8) {
            fprintf(stderr,
                    "Error: bad vehicle record on line %d of %s\n",
                    i + 2, filename);
            break;
        }
        array[i].category  = category;
        array[i].available = (available != 0);
    }
    fclose(fp);
    *count = i;
    return array;
}
    //loads customer information from a text file and stores it in a dynamically allocated array //
Customer *load_customers(const char *filename, int *count)
{
    FILE *fp;
    int   n, i, capacity;
    Customer *array;

    if (count == NULL) return NULL;
    *count = 0;

    fp = fopen(filename, "r");
    if (fp == NULL) return NULL;

    if (fscanf(fp, "%d", &n) != 1 || n < 0) {
        fprintf(stderr, "Error: bad header in %s\n", filename);
        fclose(fp);
        return NULL;
    }

    capacity = capacity_for(n);
    array = calloc((size_t)capacity, sizeof(Customer));
    if (array == NULL) { fclose(fp); return NULL; }

    for (i = 0; i < n; i++) {
        if (fscanf(fp, "%d %29s %29s",
                   &array[i].id, array[i].first_name, array[i].last_name) != 3) {
            fprintf(stderr,
                    "Error: bad customer record on line %d of %s\n",
                    i + 2, filename);
            break;
        }
    }
    fclose(fp);
    *count = i;
    return array;
}

//Reads rental records from a text file and stores them in a linked list //
Rental *load_rentals(const char *filename) {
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
        int       insurance, active;
        Rental   *node;
        int       return_count = fscanf(fp, "%d %d %d %d %d %d %d %d %f %d %c",
                              &tmp.id, &tmp.vehicle_id, &tmp.customer_id,
                              &tmp.start.day, &tmp.start.month, &tmp.start.year,
                              &tmp.days, &insurance, &tmp.total_cost, &active, &method);
        if (return_count != 11) {
            fprintf(stderr,
                    "Error: bad rental record on line %d of %s\n",
                    i + 2, filename);
            break;
        }
        tmp.insurance = (insurance != 0);
        tmp.active    = (active != 0);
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
                    2 + i, filename);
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