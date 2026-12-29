
#ifndef DSA_H
#define DSA_H

#include "student.h"

// 1. Linear Search
int linearSearch(Student students[], int size, int searchID);

// 2. Merge Sort
void mergeSort(Student students[], int left, int right);

// 3. Queue (FIFO)
class ApplicationQueue
{
private:
    int applications[100];
    int front;
    int rear;

public:
    ApplicationQueue();

    void enqueue(int applicationID);
    void dequeue();
    void display();
};

// 4. Stack (LIFO)
class ApplicationStack
{
private:
    int applications[100];
    int top;

public:
    ApplicationStack();

    void push(int applicationID);
    void pop();
    void display();
};

// 5. Hash Table
class StudentHashTable
{
private:
    int table[100];

public:
    StudentHashTable();

    int hashFunction(int studentID);
    void insert(int studentID);
    bool search(int studentID);
    void display();
};

#endif
