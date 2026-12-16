// Terminal.h : all console input and output (menu, prompts, rendering)
#ifndef TERMINAL_H
#define TERMINAL_H

#include <string>
#include "Buffer.h"
#include "Cursor.h"

namespace Terminal
{
    void banner();
    void menu();
    void goodbye();

    // prints the prompt and reads one whole line; false when the input has ended
    bool readLine(const std::string &prompt, std::string &out);
    bool confirm(const std::string &question); // y/n question

    // numbered document, '>' marks the cursor line, followed by showInfo
    void showDocument(const Document &doc, const Cursor &cur);
    // lines, characters, file name, modified flag, cursor position
    void showInfo(const Document &doc, const Cursor &cur);
    // after an edit: the current line, then the counts and cursor position
    void showStatus(const Document &doc, const Cursor &cur);
}

#endif
