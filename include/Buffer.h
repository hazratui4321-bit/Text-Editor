#ifndef BUFFER_H
#define BUFFER_H

#include <stdexcept>
#include <string>

using namespace std;

template <class T>
class DynamicArray
{
    T *data;
    size_t count;
    size_t capacity;

    void grow(size_t minCap)
    {
        size_t newCap = (capacity == 0) ? 4 : capacity * 2;

        if (newCap < minCap)
            newCap = minCap;

        T *newData = new T[newCap];

        for (size_t i = 0; i < count; i++)
            newData[i] = data[i];

        delete[] data;
        data = newData;
        capacity = newCap;
    }

public:
    DynamicArray() : data(nullptr), count(0), capacity(0) {}

    DynamicArray(const DynamicArray &other) : data(other.capacity > 0 ? new T[other.capacity] : nullptr), count(other.count), capacity(other.capacity)
    {
        for (size_t i = 0; i < count; i++)
            data[i] = other.data[i];
    }

    DynamicArray &operator=(const DynamicArray &other)
    {
        if (this != &other)
        {
            T *new_data = (other.capacity > 0) ? new T[other.capacity] : nullptr;
            for (size_t i = 0; i < other.count; i++)
                new_data[i] = other.data[i];
            delete[] data;
            data = new_data;
            count = other.count;
            capacity = other.capacity;
        }
        return *this;
    }

    ~DynamicArray() { 
        delete[] data;
    }

    size_t size() const { 
        return count; 
    }

    void push_back(const T &v)
    {
        if (count == capacity)
            grow(count + 1);
        data[count++] = v;
    }

    void pop_back()
    {
        if (count == 0)
            throw std::out_of_range("pop from empty array");
        data[--count] = T(); 
    }

    T &operator[](size_t i)
    {
        if (i >= count)
            throw std::out_of_range("Index out of range");
        return data[i];
    }
    const T &operator[](size_t i) const
    {
        if (i >= count)
            throw std::out_of_range("Index out of range");
        return data[i];
    }

    void eraseRange(size_t from, size_t to)
    {
        if (from > to || to > count)
            throw std::out_of_range("Invalid erase range");
        size_t removed = to - from;
        for (size_t i = to; i < count; i++)
            data[i - removed] = data[i];
        count -= removed;
    }

    void clear() { count = 0; }
};

class MyString
{
    DynamicArray<char> chars;

public:
    MyString() = default; // Default Constructor
    MyString(const char *cstr); // if given a char array to copy
    MyString(const string &s); // if given a string to copy

    size_t length() const;
    bool isEmpty() const;

    char &operator[](size_t i);
    const char &operator[](size_t i) const;

    void append(char c);
    void append(const MyString &other);
    void insertAt(size_t pos, const MyString &other);   
    void eraseRange(size_t from, size_t to);        
    MyString substr(size_t from, size_t len) const;
    std::string toStdString() const;
};

struct LineNode
{
    MyString text;
    LineNode *prev;
    LineNode *next;

    LineNode() : text(), prev(nullptr), next(nullptr) {}
    explicit LineNode(const MyString &t) : text(t), prev(nullptr), next(nullptr) {}
    LineNode(const LineNode &) = delete;
    LineNode &operator=(const LineNode &) = delete;
};

class Document
{
    LineNode *head;
    LineNode *tail;
    size_t lineCount;
    size_t charCount; 

    LineNode *nodeAt(size_t index) const; 

public:
    Document(); // constructor
    ~Document(); // destructor 
    Document(const Document &) = delete; // don't need
    Document &operator=(const Document &) = delete; // don't need

    size_t lines() const { 
        return lineCount; 
    }
    size_t chars() const { 
        return charCount; 
    }
    bool isEmpty() const { 
        return lineCount == 0; 
    }

    const MyString &getLine(size_t index) const;

    void insertLine(size_t index, const MyString &text); 
    MyString deleteLine(size_t index);                   

    void insertText(size_t index, size_t col, const MyString &t);
    MyString eraseText(size_t index, size_t from, size_t to); 

    void clear();
};

#endif
