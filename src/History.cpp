#include "../include/History.h"

History::History(size_t cap) : undoStack(cap), nextGroup(1) {}

unsigned History::newGroup() { return nextGroup++; }

void History::record(const Command &c) { undoStack.push(c); }

bool History::canUndo() const { return !undoStack.empty(); }

void History::clear() { undoStack.clear(); }

size_t History::undo(Document &doc, size_t &line, size_t &col)
{
    if (undoStack.empty())
        return 0;

    unsigned g = undoStack.top().groupId;
    size_t steps = 0;
    do
    {
        Command c = undoStack.top();
        undoStack.pop();
        switch (c.type)
        {
        case Command::INSERT_TEXT:
            doc.eraseText(c.line, c.col, c.col + c.text.length());
            break;
        case Command::DELETE_TEXT:
            doc.insertText(c.line, c.col, c.text);
            break;
        case Command::INSERT_LINE:
            doc.deleteLine(c.line);
            break;
        case Command::DELETE_LINE:
            doc.insertLine(c.line, c.text);
            break;
        }
        line = c.line;
        col = c.col;
        steps++;
    } while (g != 0 && !undoStack.empty() && undoStack.top().groupId == g);
    return steps;
}