
#include "db_connection.h"

#include <mysql_driver.h>
#include <mysql_connection.h>

#include <iostream>
#include <string>

using namespace std;

sql::Connection* connectDatabase()
{
    try
    {
        sql::mysql::MySQL_Driver* driver;
        sql::Connection* con;

        driver = sql::mysql::get_mysql_driver_instance();

        con = driver->connect(
            "tcp://127.0.0.1:3306",
            "root",
            "my@password"
        );

        con->setSchema("scholarship_db");

        cout << "Database connected successfully!" << endl;

        return con;
    }
    catch (sql::SQLException &e)
    {
        cout << "Database connection failed!" << endl;
        cout << "Error: " << e.what() << endl;

        return nullptr;
    }
}
