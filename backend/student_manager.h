
#ifndef STUDENT_MANAGER_H
#define STUDENT_MANAGER_H

#include "student.h"
#include "db_connection.h"

// Student management functions
void addStudent(sql::Connection* con);

void displayStudents(sql::Connection* con);

void searchStudent(sql::Connection* con);

void displayMeritList(sql::Connection* con);

#endif
