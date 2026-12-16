// History.h : undo support
//   Stack<T>   own LIFO container (array-backed, bounded: oldest entry dropped when full)
//   Command    one undoable record
//   History    owns the undo stack and knows how to reverse a Command
#ifndef HISTORY_H
#define HISTORY_H

#include "Buffer.h"

// ------------------------------------------------------------
// Stack<T>
// ------------------------------------------------------------
template <class T>
class Stack
{
    DynamicArray<T> items;
    size_t maxSize;

public:
    explicit Stack(size_t cap = 100) : items(), maxSize(cap) {}

    void push(const T &v)
    {
        if (items.size() == maxSize)
            items.eraseRange(0, 1); // drop the oldest
        items.push_back(v);
    }
    void pop() { items.pop_back(); }
    T &top()
    {
        if (items.size() == 0)
            throw std::out_of_range("Stack is empty");
        return items[items.size() - 1];
    }
    bool empty() const { return items.size() == 0; }
    size_t size() const { return items.size(); }
    void clear() { items.clear(); }
};

// ------------------------------------------------------------
// Command: stores what is needed to reverse one edit
//   INSERT_TEXT : text was inserted at (line,col)  -> undo erases it
//   DELETE_TEXT : text was deleted at (line,col)   -> undo re-inserts it
//   INSERT_LINE : a line was inserted at line      -> undo deletes it
//   DELETE_LINE : a line was deleted from line     -> undo re-inserts it
// A replace = DELETE_TEXT + INSERT_TEXT sharing a groupId; replace-all and
// delete-several-lines share one groupId so a single undo reverts them all.
// ------------------------------------------------------------
struct Command
{
    enum Type
    {
        INSERT_TEXT,
        DELETE_TEXT,
        INSERT_LINE,
        DELETE_LINE
    } type;
    size_t line;
    size_t col;
    MyString text;
    unsigned groupId; // 0 = standalone

    Command() : type(INSERT_TEXT), line(0), col(0), text(), groupId(0) {}
    Command(Type t, size_t l, size_t c, const MyString &tx, unsigned g = 0)
        : type(t), line(l), col(c), text(tx), groupId(g) {}
};

// ------------------------------------------------------------
// History
// ------------------------------------------------------------
class History
{
    Stack<Command> undoStack;
    unsigned nextGroup;

public:
    explicit History(size_t cap = 100);

    unsigned newGroup();                 // id shared by the records of one multi-step operation
    void record(const Command &c);
    bool canUndo() const;
    void clear();

    // Reverts the latest operation (a whole group if it has one).
    // Returns the number of records reverted (0 = nothing to undo) and
    // reports the position of the last record reverted in line/col.
    size_t undo(Document &doc, size_t &line, size_t &col);
};

#endif
