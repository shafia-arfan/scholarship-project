
#ifndef DB_CONNECTION_H
#define DB_CONNECTION_H

#include <cppconn/connection.h>

// Function to connect with MySQL database
sql::Connection* connectDatabase();

#endif
