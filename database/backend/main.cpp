
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>

#include "mysql_driver.h"
#include "mysql_connection.h"
#include "cppconn/driver.h"
#include "cppconn/exception.h"
#include "cppconn/prepared_statement.h"
#include "cppconn/resultset.h"
#include "cppconn/statement.h"

using namespace std;

// ================= STUDENT STRUCTURE =================

struct Student {
    int id;
    string name;
    string email;
    string department;
    int semester;
    double cgpa;
    double familyIncome;
};

// ================= HASH TABLE =================

class StudentHashTable {
private:
    static const int SIZE = 101;
    Student table[SIZE];
    bool occupied[SIZE];

    int hashFunction(int id) {
        return id % SIZE;
    }

public:
    StudentHashTable() {
        for (int i = 0; i < SIZE; i++)
            occupied[i] = false;
    }

    void insertStudent(Student s) {
        int index = hashFunction(s.id);

        while (occupied[index]) {
            if (table[index].id == s.id) {
                table[index] = s;
                return;
            }

            index = (index + 1) % SIZE;
        }

        table[index] = s;
        occupied[index] = true;
    }

    bool searchStudent(int id, Student &found) {
        int index = hashFunction(id);
        int start = index;

        while (occupied[index]) {
            if (table[index].id == id) {
                found = table[index];
                return true;
            }

            index = (index + 1) % SIZE;

            if (index == start)
                break;
        }

        return false;
    }
};

// ================= MERGE SORT =================

void mergeStudents(vector<Student> &s,
                   int left, int mid, int right) {

    vector<Student> first, second;

    for (int i = left; i <= mid; i++)
        first.push_back(s[i]);

    for (int i = mid + 1; i <= right; i++)
        second.push_back(s[i]);

    int i = 0, j = 0, k = left;

    while (i < (int)first.size() &&
           j < (int)second.size()) {

        if (first[i].cgpa >= second[j].cgpa)
            s[k++] = first[i++];
        else
            s[k++] = second[j++];
    }

    while (i < (int)first.size())
        s[k++] = first[i++];

    while (j < (int)second.size())
        s[k++] = second[j++];
}

void mergeSort(vector<Student> &s,
               int left, int right) {

    if (left < right) {
        int mid = (left + right) / 2;

        mergeSort(s, left, mid);
        mergeSort(s, mid + 1, right);

        mergeStudents(s, left, mid, right);
    }
}

// ================= QUEUE =================

class ApplicationQueue {
private:
    int items[200];
    int frontIndex, rearIndex;

public:
    ApplicationQueue() {
        frontIndex = 0;
        rearIndex = -1;
    }

    bool enqueue(int id) {
        if (rearIndex == 199)
            return false;

        items[++rearIndex] = id;
        return true;
    }

    bool dequeue(int &id) {
        if (frontIndex > rearIndex)
            return false;

        id = items[frontIndex++];
        return true;
    }
};

// ================= STACK =================

class HistoryStack {
private:
    string items[200];
    int topIndex;

public:
    HistoryStack() {
        topIndex = -1;
    }

    bool push(string value) {
        if (topIndex == 199)
            return false;

        items[++topIndex] = value;
        return true;
    }

    bool pop(string &value) {
        if (topIndex == -1)
            return false;

        value = items[topIndex--];
        return true;
    }
};

// ================= DATABASE CONNECTION =================

sql::Connection* connectDatabase() {

    sql::mysql::MySQL_Driver *driver =
        sql::mysql::get_mysql_driver_instance();

    sql::Connection *con =
        driver->connect(
            "tcp://127.0.0.1:3306",
            "root",
            "my@password"
        );

    con->setSchema("scholarship_db");

    return con;
}

// ================= ADD STUDENT =================

void addStudent(sql::Connection *con) {

    Student s;

    cout << "Student ID: ";
    cin >> s.id;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Name: ";
    getline(cin, s.name);

    cout << "Email: ";
    getline(cin, s.email);

    cout << "Department: ";
    getline(cin, s.department);

    cout << "Semester: ";
    cin >> s.semester;

    cout << "CGPA: ";
    cin >> s.cgpa;

    cout << "Family Income: ";
    cin >> s.familyIncome;

    if (s.semester < 1 || s.semester > 8 ||
        s.cgpa < 0 || s.cgpa > 4 ||
        s.familyIncome < 0) {

        cout << "Invalid student information.\n";
        return;
    }

    sql::PreparedStatement *stmt =
        con->prepareStatement(
            "INSERT INTO students "
            "(student_id, name, email, department, "
            "semester, cgpa, family_income) "
            "VALUES (?, ?, ?, ?, ?, ?, ?)"
        );

    stmt->setInt(1, s.id);
    stmt->setString(2, s.name);
    stmt->setString(3, s.email);
    stmt->setString(4, s.department);
    stmt->setInt(5, s.semester);
    stmt->setDouble(6, s.cgpa);
    stmt->setDouble(7, s.familyIncome);

    stmt->executeUpdate();

    delete stmt;

    cout << "Student added successfully.\n";
}

// ================= GET STUDENTS =================

vector<Student> getStudents(sql::Connection *con) {

    vector<Student> students;

    sql::Statement *stmt = con->createStatement();

    sql::ResultSet *res = stmt->executeQuery(
        "SELECT student_id, name, email, department, "
        "semester, cgpa, family_income FROM students"
    );

    while (res->next()) {

        Student s;

        s.id = res->getInt("student_id");
        s.name = res->getString("name");
        s.email = res->getString("email");
        s.department = res->getString("department");
        s.semester = res->getInt("semester");
        s.cgpa = res->getDouble("cgpa");
        s.familyIncome = res->getDouble("family_income");

        students.push_back(s);
    }

    delete res;
    delete stmt;

    return students;
}

// ================= DISPLAY STUDENTS =================

void displayStudents(sql::Connection *con) {

    vector<Student> students = getStudents(con);

    for (int i = 0; i < (int)students.size(); i++) {

        cout << "\nID: " << students[i].id;
        cout << "\nName: " << students[i].name;
        cout << "\nDepartment: " << students[i].department;
        cout << "\nSemester: " << students[i].semester;
        cout << "\nCGPA: " << students[i].cgpa;
        cout << "\nFamily Income: " << students[i].familyIncome;
        cout << "\n-------------------------\n";
    }
}

// ================= HASH SEARCH =================

void searchStudent(sql::Connection *con) {

    int id;

    cout << "Enter Student ID: ";
    cin >> id;

    vector<Student> students = getStudents(con);

    StudentHashTable hashTable;

    for (int i = 0; i < (int)students.size(); i++)
        hashTable.insertStudent(students[i]);

    Student found;

    if (hashTable.searchStudent(id, found)) {

        cout << "\nStudent Found!";
        cout << "\nName: " << found.name;
        cout << "\nDepartment: " << found.department;
        cout << "\nCGPA: " << found.cgpa << "\n";

    } else {

        cout << "Student not found.\n";
    }
}

// ================= MERIT LIST =================

void displayMeritList(sql::Connection *con) {

    vector<Student> students = getStudents(con);

    if (students.empty()) {
        cout << "No students available.\n";
        return;
    }

    mergeSort(students, 0, (int)students.size() - 1);

    cout << "\n===== MERIT LIST =====\n";

    for (int i = 0; i < (int)students.size(); i++) {

        cout << i + 1 << ". "
             << students[i].name
             << " | CGPA: "
             << students[i].cgpa << "\n";
    }
}

// ================= DISPLAY SCHOLARSHIPS =================

void displayScholarships(sql::Connection *con) {

    sql::Statement *stmt = con->createStatement();

    sql::ResultSet *res = stmt->executeQuery(
        "SELECT scholarship_id, title, amount, "
        "min_cgpa, deadline FROM scholarships"
    );

    cout << "\n===== SCHOLARSHIPS =====\n";

    while (res->next()) {

        cout << "\nID: " << res->getInt("scholarship_id");
        cout << "\nTitle: " << res->getString("title");
        cout << "\nAmount: " << res->getDouble("amount");
        cout << "\nMinimum CGPA: " << res->getDouble("min_cgpa");
        cout << "\nDeadline: " << res->getString("deadline");
        cout << "\n-------------------------\n";
    }

    delete res;
    delete stmt;
}

// ================= APPLY FOR SCHOLARSHIP =================

void applyScholarship(sql::Connection *con) {

    int studentId, scholarshipId;

    cout << "Student ID: ";
    cin >> studentId;

    cout << "Scholarship ID: ";
    cin >> scholarshipId;

    sql::PreparedStatement *stmt =
        con->prepareStatement(
            "INSERT INTO applications "
            "(student_id, scholarship_id, applied_on) "
            "VALUES (?, ?, CURDATE())"
        );

    stmt->setInt(1, studentId);
    stmt->setInt(2, scholarshipId);

    stmt->executeUpdate();

    delete stmt;

    cout << "Application submitted successfully.\n";
    cout << "Database trigger checks eligibility automatically.\n";
}

// ================= DISPLAY APPLICATIONS =================

void displayApplications(sql::Connection *con) {

    sql::Statement *stmt = con->createStatement();

    sql::ResultSet *res = stmt->executeQuery(
        "SELECT a.application_id, s.name, sc.title, "
        "a.applied_on, a.status "
        "FROM applications a "
        "JOIN students s ON a.student_id = s.student_id "
        "JOIN scholarships sc "
        "ON a.scholarship_id = sc.scholarship_id "
        "ORDER BY a.applied_on, a.application_id"
    );

    cout << "\n===== APPLICATION RECORDS =====\n";

    while (res->next()) {

        cout << "\nApplication ID: "
             << res->getInt("application_id");

        cout << "\nStudent: "
             << res->getString("name");

        cout << "\nScholarship: "
             << res->getString("title");

        cout << "\nDate: "
             << res->getString("applied_on");

        cout << "\nStatus: "
             << res->getString("status");

        cout << "\n-------------------------\n";
    }

    delete res;
    delete stmt;
}

// ================= PENDING QUEUE =================

void displayPendingQueue(sql::Connection *con) {

    sql::Statement *stmt = con->createStatement();

    sql::ResultSet *res = stmt->executeQuery(
        "SELECT application_id FROM v_pending_queue "
        "ORDER BY applied_on, application_id"
    );

    ApplicationQueue q;

    while (res->next())
        q.enqueue(res->getInt("application_id"));

    int id;

    cout << "\n===== PENDING QUEUE (FIFO) =====\n";

    while (q.dequeue(id))
        cout << "Application ID: " << id << "\n";

    delete res;
    delete stmt;
}

// ================= APPLICATION HISTORY STACK =================

void displayHistory(sql::Connection *con) {

    sql::Statement *stmt = con->createStatement();

    sql::ResultSet *res = stmt->executeQuery(
        "SELECT history_id, application_id, old_status, "
        "new_status FROM application_history "
        "ORDER BY history_id DESC"
    );

    HistoryStack st;

    while (res->next()) {

        string oldStatus = "None";

        if (!res->isNull("old_status"))
            oldStatus = res->getString("old_status");

        string record =
            "History ID: " +
            to_string(res->getInt("history_id")) +
            " | Application ID: " +
            to_string(res->getInt("application_id")) +
            " | " + oldStatus +
            " -> " + res->getString("new_status");

        st.push(record);
    }

    string record;

    cout << "\n===== APPLICATION HISTORY (LIFO) =====\n";

    while (st.pop(record))
        cout << record << "\n";

    delete res;
    delete stmt;
}

// ================= MAIN FUNCTION =================

int main() {

    sql::Connection *con = NULL;

    try {

        con = connectDatabase();

        cout << "Database connected successfully!\n";

        int choice;

        do {

            cout << "\n==================================\n";
            cout << " SCHOLARSHIP MANAGEMENT SYSTEM\n";
            cout << "==================================\n";

            cout << "1. Add Student\n";
            cout << "2. Display Students\n";
            cout << "3. Search Student (Hash Table)\n";
            cout << "4. Merit List (Merge Sort)\n";
            cout << "5. Display Scholarships\n";
            cout << "6. Apply for Scholarship\n";
            cout << "7. Display Applications\n";
            cout << "8. Pending Queue (FIFO)\n";
            cout << "9. Application History (Stack)\n";
            cout << "0. Exit\n";

            cout << "Enter choice: ";
            cin >> choice;

            try {

                switch (choice) {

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
                        applyScholarship(con);
                        break;

                    case 7:
                        displayApplications(con);
                        break;

                    case 8:
                        displayPendingQueue(con);
                        break;

                    case 9:
                        displayHistory(con);
                        break;

                    case 0:
                        cout << "Program closed.\n";
                        break;

                    default:
                        cout << "Invalid choice.\n";
                }

            } catch (sql::SQLException &e) {

                cout << "Database Error: "
                     << e.what() << "\n";
            }

        } while (choice != 0);

        delete con;

    } catch (sql::SQLException &e) {

        cout << "Connection Error: "
             << e.what() << "\n";

        if (con != NULL)
            delete con;

        return 1;
    }

    return 0;
}
