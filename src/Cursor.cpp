#include "../include/Cursor.h"

using namespace std;

Cursor::Cursor() : row(0), col(0) {}

void Cursor::reset() { row = col = 0; }

void Cursor::clamp(const Document &d)
{
    if (d.isEmpty())
    {
        row = col = 0;
        return;
    }
    if (row >= d.lines())
        row = d.lines() - 1;
    size_t len = d.getLine(row).length();
    if (col > len)
        col = len;
}

void Cursor::setPosition(const Document &d, size_t r, size_t c)
{
    row = r;
    col = c;
    clamp(d);
}

void Cursor::moveTo(const Document &d, size_t r, size_t c)
{
    if (r >= d.lines())
        throw out_of_range("Line number out of range");
    if (c > d.getLine(r).length())
        throw out_of_range("Column out of range");
    row = r;
    col = c;
}

void Cursor::up(const Document &d)
{
    clamp(d);
    if (row > 0)
    {
        row--;
        clamp(d);
    }
}

void Cursor::down(const Document &d)
{
    clamp(d);
    if (row + 1 < d.lines())
    {
        row++;
        clamp(d);
    }
}

void Cursor::left(const Document &d)
{
    clamp(d);
    if (col > 0)
        col--;
    else if (row > 0)
    {
        row--;
        col = d.getLine(row).length();
    }
}

void Cursor::right(const Document &d)
{
    clamp(d);
    if (d.isEmpty())
        return;
    size_t len = d.getLine(row).length();
    if (col < len)
        col++;
    else if (row + 1 < d.lines())
    {
        row++;
        col = 0;
    }
}

void Cursor::home(const Document &d)
{
    clamp(d);
    col = 0;
}

void Cursor::end(const Document &d)
{
    clamp(d);
    if (!d.isEmpty())
        col = d.getLine(row).length();
}
