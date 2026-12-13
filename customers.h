#ifndef CUSTOMERS_H
#define CUSTOMERS_H

#include "rental_agency.h"

//Reads a new customer and appends it to the array (realloc when full).//
//Returns the (possibly moved) array or NULL on memory failure //
//the old array stays valid in that case.//
Customer *add_customer(Customer *list, int *count);

//Linear search by ID. Returns a pointer or NULL. //
Customer *find_customer_by_id(Customer *list, int count, int id);

//Prints one table row (ID, first name, last name). //
void print_customer(const Customer *c);

//Prints the column heading for displaying customer records //
void print_customer_header(void);

//Displays all registered customers //
void list_customers(const Customer *list, int count);

//Provides the main interface for managing the customer records //
void customer_management(Customer **list, int *count);

#endif // CUSTOMERS_H //