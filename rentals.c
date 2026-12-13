#include "rentals.h"
#include "vehicles.h"
#include "customers.h"
#include "menus.h"
#include "input.h"
#include "errors.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
