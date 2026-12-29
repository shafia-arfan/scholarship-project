
#ifndef APPLICATION_MANAGER_H
#define APPLICATION_MANAGER_H

#include "db_connection.h"

// Scholarship application functions

void displayScholarships(sql::Connection* con);

void applyForScholarship(sql::Connection* con);

void displayApplications(sql::Connection* con);

void displayPendingApplications(sql::Connection* con);

void displayApplicationHistory(sql::Connection* con);

#endif
