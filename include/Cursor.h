#ifndef CURSOR_H
#define CURSOR_H

#include "Buffer.h"

class Cursor
{
    size_t row;
    size_t col;

public:
    Cursor();

    size_t line() const { return row; }
    size_t column() const { return col; }

    void reset();  
    void clamp(const Document &d);                             
    void setPosition(const Document &d, size_t r, size_t c);  
    void moveTo(const Document &d, size_t r, size_t c);       

    void up(const Document &d);
    void down(const Document &d);
    void left(const Document &d);
    void right(const Document &d);
    void home(const Document &d);
    void end(const Document &d);
};

#endif
