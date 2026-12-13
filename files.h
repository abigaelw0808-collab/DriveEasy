#ifndef FILES_H
#define FILES_H

#include "rental_agency.h"

// Writes the three text files. Returns OK or ERR_FILE. //
int save_all(const Vehicle *fleet, int vc,const Customer *cust, int cc,const Rental *head);

//Reads vehicle records from a text file and loads them in memory//
Vehicle *load_vehicles(const char *filename, int *count);

//Reads customers information from textfile and stores it in a dynamically allocated array //
Customer *load_customers(const char *filename, int *count);

//Reads  rental records from a text file and reconstructs the linked list of rentals //
Rental *load_rentals(const char *filename);

#endif // FILES_H /