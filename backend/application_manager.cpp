
#include "application_manager.h"

#include <iostream>
#include <iomanip>
#include <limits>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>

using namespace std;

// Function 1: Display available scholarships
void displayScholarships(sql::Connection* con)
{
    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT scholarship_id, title, amount, seats, "
            "min_cgpa, min_semester, deadline "
            "FROM scholarships ORDER BY scholarship_id"
        );

        cout << "\n========== AVAILABLE SCHOLARSHIPS ==========\n";

        cout << left
             << setw(8) << "ID"
             << setw(30) << "Title"
             << setw(12) << "Amount"
             << setw(10) << "Seats"
             << setw(10) << "Min CGPA"
             << setw(12) << "Semester"
             << setw(15) << "Deadline" << endl;

        cout << string(97, '-') << endl;

        while (res->next())
        {
            cout << left
                 << setw(8) << res->getInt("scholarship_id")
                 << setw(30) << res->getString("title")
                 << setw(12) << res->getDouble("amount")
                 << setw(10) << res->getInt("seats")
                 << setw(10) << res->getDouble("min_cgpa")
                 << setw(12) << res->getInt("min_semester")
                 << setw(15) << res->getString("deadline")
                 << endl;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Error displaying scholarships: "
             << e.what() << endl;
    }
}

// Function 2: Apply for a scholarship
void applyForScholarship(sql::Connection* con)
{
    try
    {
        int studentID, scholarshipID;

        cout << "\nEnter Student ID: ";
        cin >> studentID;

        cout << "Enter Scholarship ID: ";
        cin >> scholarshipID;

        sql::PreparedStatement* pstmt =
            con->prepareStatement(
                "INSERT INTO applications "
                "(student_id, scholarship_id, applied_on) "
                "VALUES (?, ?, CURDATE())"
            );

        pstmt->setInt(1, studentID);
        pstmt->setInt(2, scholarshipID);

        pstmt->executeUpdate();

        delete pstmt;

        cout << "\nApplication submitted successfully!\n";
        cout << "Your application status is Pending.\n";
    }
    catch (sql::SQLException &e)
    {
        cout << "\nApplication could not be submitted.\n";
        cout << "Reason: " << e.what() << endl;
        cout << "Check student ID, scholarship ID, eligibility "
             << "and whether you have already applied.\n";
    }
}

// Function 3: Display all applications
void displayApplications(sql::Connection* con)
{
    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT a.application_id, s.name, sc.title, "
            "a.applied_on, a.status "
            "FROM applications a "
            "JOIN students s ON a.student_id = s.student_id "
            "JOIN scholarships sc "
            "ON a.scholarship_id = sc.scholarship_id "
            "ORDER BY a.applied_on, a.application_id"
        );

        cout << "\n========== ALL APPLICATIONS ==========\n";

        cout << left
             << setw(10) << "App ID"
             << setw(25) << "Student"
             << setw(30) << "Scholarship"
             << setw(15) << "Applied On"
             << setw(12) << "Status" << endl;

        cout << string(92, '-') << endl;

        while (res->next())
        {
            cout << left
                 << setw(10) << res->getInt("application_id")
                 << setw(25) << res->getString("name")
                 << setw(30) << res->getString("title")
                 << setw(15) << res->getString("applied_on")
                 << setw(12) << res->getString("status")
                 << endl;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Error displaying applications: "
             << e.what() << endl;
    }
}

// Function 4: Display pending applications using database view
void displayPendingApplications(sql::Connection* con)
{
    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT application_id, applied_on, name, title "
            "FROM v_pending_queue "
            "ORDER BY applied_on, application_id"
        );

        cout << "\n========== PENDING APPLICATION QUEUE ==========\n";

        cout << left
             << setw(10) << "App ID"
             << setw(15) << "Applied On"
             << setw(25) << "Student"
             << setw(35) << "Scholarship" << endl;

        cout << string(85, '-') << endl;

        while (res->next())
        {
            cout << left
                 << setw(10) << res->getInt("application_id")
                 << setw(15) << res->getString("applied_on")
                 << setw(25) << res->getString("name")
                 << setw(35) << res->getString("title")
                 << endl;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Error displaying pending applications: "
             << e.what() << endl;
    }
}

// Function 5: Display application status history
void displayApplicationHistory(sql::Connection* con)
{
    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT h.history_id, h.application_id, "
            "h.old_status, h.new_status, h.changed_at "
            "FROM application_history h "
            "ORDER BY h.changed_at DESC"
        );

        cout << "\n========== APPLICATION HISTORY ==========\n";

        cout << left
             << setw(12) << "History ID"
             << setw(15) << "App ID"
             << setw(18) << "Old Status"
             << setw(18) << "New Status"
             << setw(22) << "Changed At" << endl;

        cout << string(85, '-') << endl;

        while (res->next())
        {
            cout << left
                 << setw(12) << res->getInt("history_id")
                 << setw(15) << res->getInt("application_id")
                 << setw(18) << res->getString("old_status")
                 << setw(18) << res->getString("new_status")
                 << setw(22) << res->getString("changed_at")
                 << endl;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Error displaying application history: "
             << e.what() << endl;
    }
}
