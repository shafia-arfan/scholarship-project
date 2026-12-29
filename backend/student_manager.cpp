
#include "student_manager.h"

#include <iostream>
#include <iomanip>
#include <limits>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>

using namespace std;

// Function 1: Add a new student
void addStudent(sql::Connection* con)
{
    try
    {
        int id, semester;
        string name, email, department;
        double cgpa, familyIncome;

        cout << "\nEnter Student ID: ";
        cin >> id;

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "Enter Student Name: ";
        getline(cin, name);

        cout << "Enter Email: ";
        getline(cin, email);

        cout << "Enter Department: ";
        getline(cin, department);

        cout << "Enter Semester (1-8): ";
        cin >> semester;

        cout << "Enter CGPA (0-4): ";
        cin >> cgpa;

        cout << "Enter Family Income: ";
        cin >> familyIncome;

        sql::PreparedStatement* pstmt =
            con->prepareStatement(
                "INSERT INTO students "
                "(student_id, name, email, department, semester, cgpa, family_income) "
                "VALUES (?, ?, ?, ?, ?, ?, ?)"
            );

        pstmt->setInt(1, id);
        pstmt->setString(2, name);
        pstmt->setString(3, email);
        pstmt->setString(4, department);
        pstmt->setInt(5, semester);
        pstmt->setDouble(6, cgpa);
        pstmt->setDouble(7, familyIncome);

        pstmt->executeUpdate();

        delete pstmt;

        cout << "\nStudent added successfully!\n";
    }
    catch (sql::SQLException &e)
    {
        cout << "\nUnable to add student.\n";
        cout << "Database Error: " << e.what() << endl;
    }
}

// Function 2: Display all students
void displayStudents(sql::Connection* con)
{
    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT student_id, name, department, semester, cgpa "
            "FROM students ORDER BY student_id"
        );

        cout << "\n========== STUDENT RECORDS ==========\n";

        cout << left
             << setw(12) << "ID"
             << setw(25) << "Name"
             << setw(20) << "Department"
             << setw(12) << "Semester"
             << setw(8) << "CGPA" << endl;

        cout << string(77, '-') << endl;

        while (res->next())
        {
            cout << left
                 << setw(12) << res->getInt("student_id")
                 << setw(25) << res->getString("name")
                 << setw(20) << res->getString("department")
                 << setw(12) << res->getInt("semester")
                 << setw(8) << res->getDouble("cgpa")
                 << endl;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Error displaying students: "
             << e.what() << endl;
    }
}

// Function 3: Search student by ID
void searchStudent(sql::Connection* con)
{
    try
    {
        int id;

        cout << "\nEnter Student ID to search: ";
        cin >> id;

        sql::PreparedStatement* pstmt =
            con->prepareStatement(
                "SELECT * FROM students WHERE student_id = ?"
            );

        pstmt->setInt(1, id);

        sql::ResultSet* res = pstmt->executeQuery();

        if (res->next())
        {
            cout << "\nStudent Found!\n";
            cout << "ID: " << res->getInt("student_id") << endl;
            cout << "Name: " << res->getString("name") << endl;
            cout << "Email: " << res->getString("email") << endl;
            cout << "Department: " << res->getString("department") << endl;
            cout << "Semester: " << res->getInt("semester") << endl;
            cout << "CGPA: " << res->getDouble("cgpa") << endl;
            cout << "Family Income: "
                 << res->getDouble("family_income") << endl;
        }
        else
        {
            cout << "\nStudent not found!\n";
        }

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Search error: " << e.what() << endl;
    }
}

// Function 4: Display merit list
void displayMeritList(sql::Connection* con)
{
    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT student_id, name, department, cgpa "
            "FROM students "
            "ORDER BY cgpa DESC, student_id ASC"
        );

        cout << "\n========== STUDENT MERIT LIST ==========\n";

        cout << left
             << setw(10) << "Rank"
             << setw(12) << "ID"
             << setw(25) << "Name"
             << setw(20) << "Department"
             << setw(8) << "CGPA" << endl;

        cout << string(75, '-') << endl;

        int rank = 1;

        while (res->next())
        {
            cout << left
                 << setw(10) << rank++
                 << setw(12) << res->getInt("student_id")
                 << setw(25) << res->getString("name")
                 << setw(20) << res->getString("department")
                 << setw(8) << res->getDouble("cgpa")
                 << endl;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Merit list error: " << e.what() << endl;
    }
}
