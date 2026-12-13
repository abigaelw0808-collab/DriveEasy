#include "menus.h"
#include "input.h"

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
