
#include <iostream>
#include <limits>
#include <cppconn/statement.h>
#include <cppconn/resultset.h>

#include "db_connection.h"
#include "student.h"
#include "student_manager.h"
#include "application_manager.h"
#include "dsa.h"

using namespace std;

// Load student records from MySQL into a C++ array
int loadStudents(sql::Connection* con, Student students[])
{
    int count = 0;

    try
    {
        sql::Statement* stmt = con->createStatement();

        sql::ResultSet* res = stmt->executeQuery(
            "SELECT student_id, name, email, department, "
            "semester, cgpa, family_income "
            "FROM students ORDER BY student_id"
        );

        while (res->next() && count < 100)
        {
            students[count].id = res->getInt("student_id");
            students[count].name = res->getString("name");
            students[count].email = res->getString("email");
            students[count].department = res->getString("department");
            students[count].semester = res->getInt("semester");
            students[count].cgpa = res->getDouble("cgpa");
            students[count].familyIncome =
                res->getDouble("family_income");

            count++;
        }

        delete res;
        delete stmt;
    }
    catch (sql::SQLException &e)
    {
        cout << "Error loading students: " << e.what() << endl;
    }

    return count;
}

// DSA menu
void dsaMenu(sql::Connection* con)
{
    int choice;

    do
    {
        cout << "\n========== DSA MENU ==========\n";
        cout << "1. Linear Search for Student\n";
        cout << "2. Merge Sort Student Merit List\n";
        cout << "3. Display Pending Application Queue\n";
        cout << "4. Stack Operations\n";
        cout << "5. Hash Table Operations\n";
        cout << "0. Back to Main Menu\n";

        cout << "\nEnter choice: ";
        cin >> choice;

        if (choice == 1)
        {
            Student students[100];
            int count = loadStudents(con, students);

            int id;
            cout << "Enter Student ID: ";
            cin >> id;

            int position = linearSearch(students, count, id);

            if (position != -1)
            {
                cout << "\nStudent Found!\n";
                cout << "Name: " << students[position].name << endl;
                cout << "CGPA: " << students[position].cgpa << endl;
            }
            else
            {
                cout << "Student not found!\n";
            }
        }

        else if (choice == 2)
        {
            Student students[100];
            int count = loadStudents(con, students);

            if (count == 0)
            {
                cout << "No student records found.\n";
            }
            else
            {
                mergeSort(students, 0, count - 1);

                cout << "\n========== MERIT LIST ==========\n";

                for (int i = 0; i < count; i++)
                {
                    cout << "Rank: " << i + 1
                         << " | ID: " << students[i].id
                         << " | Name: " << students[i].name
                         << " | CGPA: " << students[i].cgpa
                         << endl;
                }
            }
        }

        else if (choice == 3)
        {
            ApplicationQueue queue;

            try
            {
                sql::Statement* stmt = con->createStatement();

                sql::ResultSet* res = stmt->executeQuery(
                    "SELECT application_id "
                    "FROM v_pending_queue "
                    "ORDER BY applied_on, application_id"
                );

                while (res->next())
                {
                    queue.enqueue(res->getInt("application_id"));
                }

                delete res;
                delete stmt;

                cout << "\nPending applications in FIFO order:\n";
                queue.display();
            }
            catch (sql::SQLException &e)
            {
                cout << "Queue error: " << e.what() << endl;
            }
        }

        else if (choice == 4)
        {
            ApplicationStack stack;
            int stackChoice;
            int id;

            do
            {
                cout << "\n========== STACK MENU ==========\n";
                cout << "1. Push Application ID\n";
                cout << "2. Pop Application ID\n";
                cout << "3. Display Stack\n";
                cout << "0. Back\n";

                cout << "Enter choice: ";
                cin >> stackChoice;

                if (stackChoice == 1)
                {
                    cout << "Enter Application ID: ";
                    cin >> id;
                    stack.push(id);
                }
                else if (stackChoice == 2)
                {
                    stack.pop();
                }
                else if (stackChoice == 3)
                {
                    stack.display();
                }

            } while (stackChoice != 0);
        }

        else if (choice == 5)
        {
            Student students[100];
            int count = loadStudents(con, students);

            StudentHashTable hashTable;

            for (int i = 0; i < count; i++)
            {
                hashTable.insert(students[i].id);
            }

            int id;

            cout << "\nEnter Student ID to search: ";
            cin >> id;

            if (hashTable.search(id))
            {
                cout << "Student ID found in Hash Table!\n";
            }
            else
            {
                cout << "Student ID not found!\n";
            }

            hashTable.display();
        }

        else if (choice != 0)
        {
            cout << "Invalid choice. Try again.\n";
        }

    } while (choice != 0);
}

// Main function
int main()
{
    sql::Connection* con = connectDatabase();

    if (con == nullptr)
    {
        cout << "\nProgram cannot continue without database connection.\n";
        return 1;
    }

    int choice;

    do
    {
        cout << "\n========================================\n";
        cout << " SCHOLARSHIP MANAGEMENT SYSTEM\n";
        cout << "========================================\n";

        cout << "\n1. Add Student\n";
        cout << "2. Display All Students\n";
        cout << "3. Search Student\n";
        cout << "4. Display Merit List (Database)\n";
        cout << "5. Display Scholarships\n";
        cout << "6. Apply for Scholarship\n";
        cout << "7. Display All Applications\n";
        cout << "8. Display Pending Applications\n";
        cout << "9. Display Application History\n";
        cout << "10. DSA Operations\n";
        cout << "0. Exit\n";

        cout << "\nEnter your choice: ";
        cin >> choice;

        switch (choice)
        {
            case 1:
                addStudent(con);
                break;

            case 2:
                displayStudents(con);
                break;

            case 3:
                searchStudent(con);
                break;

            case 4:
                displayMeritList(con);
                break;

            case 5:
                displayScholarships(con);
                break;

            case 6:
                applyForScholarship(con);
                break;

            case 7:
                displayApplications(con);
                break;

            case 8:
                displayPendingApplications(con);
                break;

            case 9:
                displayApplicationHistory(con);
                break;

            case 10:
                dsaMenu(con);
                break;

            case 0:
                cout << "\nThank you for using Scholarship Management System!\n";
                break;

            default:
                cout << "\nInvalid choice. Please try again.\n";
        }

    } while (choice != 0);

    delete con;

    return 0;
}
