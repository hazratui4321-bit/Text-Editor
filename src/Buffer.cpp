#include "../include/Buffer.h"

using namespace std;

MyString::MyString(const char *cstr)
{
    for (size_t i = 0; cstr[i] != '\0'; i++)
        chars.push_back(cstr[i]);
}

MyString::MyString(const string &s)
{
    for (size_t i = 0; i < s.size(); i++)
        chars.push_back(s[i]);
}

size_t MyString::length() const { 
    return chars.size(); 
}

bool MyString::isEmpty() const { 
    return chars.size() == 0; 
}

char &MyString::operator[](size_t i) { 
    return chars[i]; 
}
const char &MyString::operator[](size_t i) const { 
    return chars[i];
}

void MyString::append(char c) { 
    chars.push_back(c); 
}

void MyString::append(const MyString &o)
{
    for (size_t i = 0; i < o.length(); i++)
        chars.push_back(o[i]);
}

void MyString::insertAt(size_t pos, const MyString &o)
{
    if (pos > length())
        throw out_of_range("Column out of range");
    if (o.isEmpty())
        return;
    DynamicArray<char> result;
    for (size_t i = 0; i < pos; i++)
        result.push_back(chars[i]);
    for (size_t i = 0; i < o.length(); i++)
        result.push_back(o[i]);
    for (size_t i = pos; i < length(); i++)
        result.push_back(chars[i]);
    chars = result;
}

void MyString::eraseRange(size_t from, size_t to) { 
    chars.eraseRange(from, to); 
}

MyString MyString::substr(size_t from, size_t len) const
{
    if (from > length() || from + len > length())
        throw out_of_range("Substring out of range");
    MyString r;
    for (size_t i = from; i < from + len; i++)
        r.append(chars[i]);
    return r;
}

string MyString::toStdString() const
{
    string s;
    for (size_t i = 0; i < length(); i++)
        s += chars[i];
    return s;
}

Document::Document() : head(nullptr), tail(nullptr), lineCount(0), charCount(0) {}

Document::~Document() { 
    clear(); 
}

LineNode *Document::nodeAt(size_t index) const
{
    if (index >= lineCount)
        throw out_of_range("Line number out of range");
    LineNode *p;
    if (index < lineCount / 2)
    {
        p = head;
        for (size_t i = 0; i < index; i++)
            p = p->next;
    }
    else
    {
        p = tail;
        for (size_t i = lineCount - 1; i > index; i--)
            p = p->prev;
    }
    return p;
}

const MyString &Document::getLine(size_t index) const { return nodeAt(index)->text; }

void Document::insertLine(size_t index, const MyString &text)
{
    if (index > lineCount)
        throw out_of_range("Line number out of range");
    LineNode *n = new LineNode(text);
    if (index == lineCount) 
    {
        n->prev = tail;
        if (tail)
            tail->next = n;
        else
            head = n;
        tail = n;
    }
    else 
    {
        LineNode *at = nodeAt(index);
        n->next = at;
        n->prev = at->prev;
        if (at->prev)
            at->prev->next = n;
        else
            head = n;
        at->prev = n;
    }
    lineCount++;
    charCount += text.length();
}

MyString Document::deleteLine(size_t index)
{
    LineNode *n = nodeAt(index);
    if (n->prev)
        n->prev->next = n->next;
    else
        head = n->next;
    if (n->next)
        n->next->prev = n->prev;
    else
        tail = n->prev;
    MyString removed = n->text;
    charCount -= removed.length();
    lineCount--;
    delete n;
    return removed;
}

void Document::insertText(size_t index, size_t col, const MyString &t)
{
    LineNode *n = nodeAt(index);
    if (col > n->text.length())
        throw out_of_range("Column out of range");
    n->text.insertAt(col, t);
    charCount += t.length();
}

MyString Document::eraseText(size_t index, size_t from, size_t to)
{
    LineNode *n = nodeAt(index);
    if (from > to || to > n->text.length())
        throw out_of_range("Column out of range");
    MyString removed = n->text.substr(from, to - from);
    n->text.eraseRange(from, to);
    charCount -= removed.length();
    return removed;
}

void Document::clear()
{
    LineNode *p = head;
    while (p)
    {
        LineNode *nx = p->next;
        delete p;
        p = nx;
    }
    head = tail = nullptr;
    lineCount = charCount = 0;
}
