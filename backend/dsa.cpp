
#include "dsa.h"

#include <iostream>
using namespace std;

// ======================================
// 1. LINEAR SEARCH
// ======================================

int linearSearch(Student students[], int size, int searchID)
{
    for (int i = 0; i < size; i++)
    {
        if (students[i].id == searchID)
        {
            return i;
        }
    }

    return -1;
}

// ======================================
// 2. MERGE SORT
// Sort students by CGPA (highest first)
// ======================================

void merge(Student students[], int left, int mid, int right)
{
    int n1 = mid - left + 1;
    int n2 = right - mid;

    Student* L = new Student[n1];
    Student* R = new Student[n2];

    for (int i = 0; i < n1; i++)
        L[i] = students[left + i];

    for (int j = 0; j < n2; j++)
        R[j] = students[mid + 1 + j];

    int i = 0;
    int j = 0;
    int k = left;

    while (i < n1 && j < n2)
    {
        if (L[i].cgpa >= R[j].cgpa)
            students[k++] = L[i++];
        else
            students[k++] = R[j++];
    }

    while (i < n1)
        students[k++] = L[i++];

    while (j < n2)
        students[k++] = R[j++];

    delete[] L;
    delete[] R;
}

void mergeSort(Student students[], int left, int right)
{
    if (left < right)
    {
        int mid = left + (right - left) / 2;

        mergeSort(students, left, mid);
        mergeSort(students, mid + 1, right);

        merge(students, left, mid, right);
    }
}

// ======================================
// 3. QUEUE (FIFO)
// ======================================

ApplicationQueue::ApplicationQueue()
{
    front = 0;
    rear = -1;
}

void ApplicationQueue::enqueue(int applicationID)
{
    if (rear == 99)
    {
        cout << "Queue is full!" << endl;
        return;
    }

    applications[++rear] = applicationID;

    cout << "Application added to queue." << endl;
}

void ApplicationQueue::dequeue()
{
    if (front > rear)
    {
        cout << "Queue is empty!" << endl;
        return;
    }

    cout << "Removed application ID: "
         << applications[front] << endl;

    front++;
}

void ApplicationQueue::display()
{
    if (front > rear)
    {
        cout << "Queue is empty!" << endl;
        return;
    }

    cout << "\nApplication Queue (FIFO): ";

    for (int i = front; i <= rear; i++)
    {
        cout << applications[i] << " ";
    }

    cout << endl;
}

// ======================================
// 4. STACK (LIFO)
// ======================================

ApplicationStack::ApplicationStack()
{
    top = -1;
}

void ApplicationStack::push(int applicationID)
{
    if (top == 99)
    {
        cout << "Stack is full!" << endl;
        return;
    }

    applications[++top] = applicationID;

    cout << "Application added to stack." << endl;
}

void ApplicationStack::pop()
{
    if (top == -1)
    {
        cout << "Stack is empty!" << endl;
        return;
    }

    cout << "Removed application ID: "
         << applications[top] << endl;

    top--;
}

void ApplicationStack::display()
{
    if (top == -1)
    {
        cout << "Stack is empty!" << endl;
        return;
    }

    cout << "\nApplication Stack (LIFO): ";

    for (int i = top; i >= 0; i--)
    {
        cout << applications[i] << " ";
    }

    cout << endl;
}

// ======================================
// 5. HASH TABLE
// Collision Handling: Linear Probing
// ======================================

StudentHashTable::StudentHashTable()
{
    for (int i = 0; i < 100; i++)
    {
        table[i] = -1;
    }
}

int StudentHashTable::hashFunction(int studentID)
{
    return studentID % 100;
}

void StudentHashTable::insert(int studentID)
{
    int index = hashFunction(studentID);
    int originalIndex = index;

    while (table[index] != -1)
    {
        if (table[index] == studentID)
        {
            cout << "Student already exists!" << endl;
            return;
        }

        index = (index + 1) % 100;

        if (index == originalIndex)
        {
            cout << "Hash table is full!" << endl;
            return;
        }
    }

    table[index] = studentID;

    cout << "Student inserted into hash table." << endl;
}

bool StudentHashTable::search(int studentID)
{
    int index = hashFunction(studentID);
    int originalIndex = index;

    while (table[index] != -1)
    {
        if (table[index] == studentID)
        {
            return true;
        }

        index = (index + 1) % 100;

        if (index == originalIndex)
            break;
    }

    return false;
}

void StudentHashTable::display()
{
    cout << "\n========== HASH TABLE ==========\n";

    for (int i = 0; i < 100; i++)
    {
        if (table[i] != -1)
        {
            cout << "Index " << i
                 << " : Student ID "
                 << table[i] << endl;
        }
    }
}
