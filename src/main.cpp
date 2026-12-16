#include <iostream>
#include <sstream>
#include <string>
#include <cctype>
#include <cstdlib>
#include <limits>

#include "../include/Buffer.h"
#include "../include/Cursor.h"
#include "../include/History.h"
#include "../include/Search.h"
#include "../include/FileIO.h"
#include "../include/Terminal.h"

using namespace std;

void clearScreen()
{
#ifdef _WIN32
    // Runs on Windows (32-bit and 64-bit CMD / PowerShell)
    std::system("cls");
#else
    // Runs on Linux, macOS, and other Unix-like terminals
    std::system("clear");
#endif
}

class Editor
{
    Document doc;
    Cursor cursor;
    History history;
    string currentFile;
    bool modified;
    bool running;

    bool readNum(istringstream &iss, size_t &out)
    {
        long v;
        if (!(iss >> v) || v < 1)
            return false;
        out = (size_t)v;
        return true;
    }

    string readRest(istringstream &iss)
    {
        string rest;
        getline(iss, rest);
        if (!rest.empty() && rest[0] == ' ')
            rest.erase(0, 1);
        return rest;
    }

    bool requireNonEmpty()
    {
        if (doc.isEmpty())
        {
            cout << "Error: document is empty (use 'insline' to add a line).\n";
            return false;
        }
        return true;
    }

    void usage(const string &u) { cout << "Usage: " << u << "\n"; }

    void record(const Command &c)
    {
        history.record(c);
        modified = true;
    }

    void afterEdit(size_t row, size_t col)
    {
        cursor.setPosition(doc, row, col);
        Terminal::showStatus(doc, cursor);
    }

    // ---------- file operations ----------
    void newDoc()
    {
        if (modified && !Terminal::confirm("You have unsaved changes. Continue?"))
            return;

        doc.clear();
        history.clear();
        cursor.reset();
        currentFile = "";
        modified = false;
        cout << "New empty document.\n";
    }

    void openFrom(const string &name)
    {
        if (name.empty())
        {
            usage("open <filename>");
            return;
        }
        if (!canRead(name))
        {
            cout << "Error: cannot open '" << name << "' (file not found?).\n";
            return;
        }
        if (modified && !Terminal::confirm("You have unsaved changes. Continue?"))
            return;
        loadFile(doc, name);
        history.clear();
        cursor.reset();
        currentFile = name;
        modified = false;
        cout << "Opened '" << name << "' (" << doc.lines() << " lines, " << doc.chars() << " chars).\n";
    }

    void saveTo(const string &name)
    {
        if (!saveFile(doc, name))
        {
            cout << "Error: cannot write to '" << name << "'.\n";
            return;
        }
        currentFile = name;
        modified = false;
        cout << "Saved to '" << name << "'.\n";
    }

    // ---------- search and replace ----------
    void find(const string &pat)
    {
        if (pat.empty())
        {
            cout << "Error: search string cannot be empty.\n";
            return;
        }
        if (!requireNonEmpty())
            return;
        DynamicArray<Match> m = findInDocument(doc, MyString(pat));
        if (m.size() == 0)
        {
            cout << "'" << pat << "' not found.\n";
            return;
        }
        cout << "Found " << m.size() << " occurrence(s):\n";
        for (size_t i = 0; i < m.size(); i++)
            cout << "  Line " << (m[i].line + 1) << ", Col " << (m[i].col + 1) << "\n";
    }

    // delete old text and insert new text at (line,col); both records share group g
    void replaceAt(size_t line, size_t col, const MyString &oldS, const MyString &newS, unsigned g)
    {
        MyString removed = doc.eraseText(line, col, col + oldS.length());
        record(Command(Command::DELETE_TEXT, line, col, removed, g));
        if (!newS.isEmpty())
        {
            doc.insertText(line, col, newS);
            record(Command(Command::INSERT_TEXT, line, col, newS, g));
        }
    }

    void replaceNth(const string &a, const string &b, size_t n)
    {
        if (a.empty())
        {
            cout << "Error: search string cannot be empty.\n";
            return;
        }
        if (!requireNonEmpty())
            return;
        MyString oldS(a), newS(b);
        DynamicArray<Match> m = findInDocument(doc, oldS);
        if (m.size() == 0)
        {
            cout << "'" << a << "' not found.\n";
            return;
        }
        if (n > m.size())
        {
            cout << "Error: only " << m.size() << " occurrence(s) found.\n";
            return;
        }
        size_t line = m[n - 1].line, col = m[n - 1].col;
        replaceAt(line, col, oldS, newS, history.newGroup());
        cout << "Replaced occurrence " << n << " (Line " << (line + 1) << ", Col " << (col + 1) << ").\n";
        afterEdit(line, col + newS.length());
    }

    void replaceAll(const string &a, const string &b)
    {
        if (a.empty())
        {
            cout << "Error: search string cannot be empty.\n";
            return;
        }
        if (!requireNonEmpty())
            return;
        MyString oldS(a), newS(b);
        unsigned g = history.newGroup();
        size_t total = 0, lastLine = 0, lastCol = 0;
        for (size_t i = 0; i < doc.lines(); i++)
        {
            DynamicArray<size_t> cols;
            findAll(doc.getLine(i), oldS, cols);
            DynamicArray<size_t> keep = nonOverlapping(cols, oldS.length());
            // apply right to left so earlier columns stay valid
            for (size_t j = keep.size(); j > 0; j--)
            {
                replaceAt(i, keep[j - 1], oldS, newS, g);
                total++;
                lastLine = i;
                lastCol = keep[j - 1] + newS.length();
            }
        }
        if (total == 0)
        {
            cout << "'" << a << "' not found.\n";
            return;
        }
        cout << "Replaced " << total << " occurrence(s).\n";
        afterEdit(lastLine, lastCol);
    }

    // ---------- undo ----------
    void undo()
    {
        size_t line = 0, col = 0;
        size_t steps = history.undo(doc, line, col);
        if (steps == 0)
        {
            cout << "Nothing to undo.\n";
            return;
        }
        modified = true;
        cout << "Undo done (" << steps << " step(s) reverted).\n";
        afterEdit(line, col);
    }

    void showHeader()
    {
        cout << "\n============================================\n";
        cout << " File: " << (currentFile.empty() ? "(unnamed)" : currentFile) << "\n";
        cout << "============================================\n";
    }

    void printHelp()
    {
        cout << "Line and column numbers start at 1.\n"
                "  new | open <file> | save | saveas <file> | exit\n"
                "  show | info\n"
                "  insline <line> <text>        insert a new line before <line> (use lines+1 to append)\n"
                "  ins <line> <col> <text>      insert text before column <col>\n"
                "  delchar <line> <col>         delete one character\n"
                "  delword <line> <col>         delete the word containing that column\n"
                "  delrange <line> <c1> <c2>    delete columns c1..c2 (inclusive)\n"
                "  delline <line> | dellines <l1> <l2>\n"
                "  find <text>\n"
                "  replace <old> <new> <n>      replace the n-th occurrence (single-word old/new)\n"
                "  replaceall <old> <new>\n"
                "  goto <line> <col> | cursor up|down|left|right|home|end\n"
                "  undo | help\n";
    }

    void handleCommand(const string &input)
    {
        istringstream iss(input);
        string cmd;
        if (!(iss >> cmd))
            return;

        if (cmd == "help")
            printHelp();
        else if (cmd == "new")
            newDoc();
        else if (cmd == "open")
        {
            string f;
            iss >> f;
            openFrom(f);
        }
        else if (cmd == "save")
        {
            if (currentFile.empty())
                cout << "No filename yet. Use: saveas <filename>\n";
            else
                saveTo(currentFile);
        }
        else if (cmd == "saveas")
        {
            string f;
            iss >> f;
            if (f.empty())
                usage("saveas <filename>");
            else
                saveTo(f);
        }
        else if (cmd == "exit" || cmd == "quit")
        {
            if (!modified || Terminal::confirm("You have unsaved changes. Continue?"))
                running = false;
        }
        else if (cmd == "show")
        {
            showHeader();
            Terminal::showDocument(doc, cursor);
        }
        else if (cmd == "info")
            Terminal::showInfo(doc, cursor);
        else if (cmd == "goto")
        {
            size_t l, c;
            if (!readNum(iss, l) || !readNum(iss, c))
            {
                usage("goto <line> <col>");
                return;
            }
            if (!requireNonEmpty())
                return;
            cursor.moveTo(doc, l - 1, c - 1);
            Terminal::showStatus(doc, cursor);
        }
        else if (cmd == "cursor")
        {
            string dir;
            iss >> dir;
            if (!requireNonEmpty())
                return;
            if (dir == "up")
                cursor.up(doc);
            else if (dir == "down")
                cursor.down(doc);
            else if (dir == "left")
                cursor.left(doc);
            else if (dir == "right")
                cursor.right(doc);
            else if (dir == "home")
                cursor.home(doc);
            else if (dir == "end")
                cursor.end(doc);
            else
            {
                usage("cursor up|down|left|right|home|end");
                return;
            }
            Terminal::showStatus(doc, cursor);
        }
        else if (cmd == "insline")
        {
            size_t l;
            if (!readNum(iss, l))
            {
                usage("insline <line> <text>");
                return;
            }
            string text = readRest(iss);
            doc.insertLine(l - 1, MyString(text));
            record(Command(Command::INSERT_LINE, l - 1, 0, MyString(text)));
            cout << "Line inserted.\n";
            afterEdit(l - 1, text.size());
        }
        else if (cmd == "ins")
        {
            size_t l, c;
            if (!readNum(iss, l) || !readNum(iss, c))
            {
                usage("ins <line> <col> <text>");
                return;
            }
            string text = readRest(iss);
            if (text.empty())
            {
                cout << "Error: nothing to insert.\n";
                return;
            }
            if (!requireNonEmpty())
                return;
            doc.insertText(l - 1, c - 1, MyString(text));
            record(Command(Command::INSERT_TEXT, l - 1, c - 1, MyString(text)));
            cout << "Text inserted.\n";
            afterEdit(l - 1, c - 1 + text.size());
        }
        else if (cmd == "delchar")
        {
            size_t l, c;
            if (!readNum(iss, l) || !readNum(iss, c))
            {
                usage("delchar <line> <col>");
                return;
            }
            if (!requireNonEmpty())
                return;
            MyString r = doc.eraseText(l - 1, c - 1, c);
            record(Command(Command::DELETE_TEXT, l - 1, c - 1, r));
            cout << "Character deleted.\n";
            afterEdit(l - 1, c - 1);
        }
        else if (cmd == "delword")
        {
            size_t l, c;
            if (!readNum(iss, l) || !readNum(iss, c))
            {
                usage("delword <line> <col>");
                return;
            }
            if (!requireNonEmpty())
                return;
            const MyString &s = doc.getLine(l - 1);
            size_t pos = c - 1;
            if (pos >= s.length() || isspace((unsigned char)s[pos]))
            {
                cout << "Error: no word at that position.\n";
                return;
            }
            size_t start = pos, end = pos;
            while (start > 0 && !isspace((unsigned char)s[start - 1]))
                start--;
            while (end < s.length() && !isspace((unsigned char)s[end]))
                end++;
            MyString r = doc.eraseText(l - 1, start, end);
            record(Command(Command::DELETE_TEXT, l - 1, start, r));
            cout << "Word '" << r.toStdString() << "' deleted.\n";
            afterEdit(l - 1, start);
        }
        else if (cmd == "delrange")
        {
            size_t l, c1, c2;
            if (!readNum(iss, l) || !readNum(iss, c1) || !readNum(iss, c2))
            {
                usage("delrange <line> <col1> <col2>");
                return;
            }
            if (!requireNonEmpty())
                return;
            if (c1 > c2)
            {
                cout << "Error: start column is greater than end column.\n";
                return;
            }
            MyString r = doc.eraseText(l - 1, c1 - 1, c2);
            record(Command(Command::DELETE_TEXT, l - 1, c1 - 1, r));
            cout << "Range deleted.\n";
            afterEdit(l - 1, c1 - 1);
        }
        else if (cmd == "delline")
        {
            size_t l;
            if (!readNum(iss, l))
            {
                usage("delline <line>");
                return;
            }
            if (!requireNonEmpty())
                return;
            MyString r = doc.deleteLine(l - 1);
            record(Command(Command::DELETE_LINE, l - 1, 0, r));
            cout << "Line deleted.\n";
            afterEdit(l - 1, 0);
        }
        else if (cmd == "dellines")
        {
            size_t l1, l2;
            if (!readNum(iss, l1) || !readNum(iss, l2))
            {
                usage("dellines <from> <to>");
                return;
            }
            if (!requireNonEmpty())
                return;
            if (l1 > l2 || l2 > doc.lines())
            {
                cout << "Error: invalid line range.\n";
                return;
            }
            unsigned g = history.newGroup();
            for (size_t i = l1; i <= l2; i++)
            {
                MyString r = doc.deleteLine(l1 - 1); // later lines shift up each time
                record(Command(Command::DELETE_LINE, l1 - 1, 0, r, g));
            }
            cout << "Deleted " << (l2 - l1 + 1) << " line(s).\n";
            afterEdit(l1 - 1, 0);
        }
        else if (cmd == "find")
            find(readRest(iss));
        else if (cmd == "replace")
        {
            string a, b;
            size_t n;
            if (!(iss >> a >> b) || !readNum(iss, n))
            {
                usage("replace <old> <new> <occurrence#>");
                return;
            }
            replaceNth(a, b, n);
        }
        else if (cmd == "replaceall")
        {
            string a, b;
            if (!(iss >> a >> b))
            {
                usage("replaceall <old> <new>");
                return;
            }
            replaceAll(a, b);
        }
        else if (cmd == "undo")
            undo();
        else
            cout << "Unknown command '" << cmd << "'. Type 'help'.\n";
    }

    void handle(const string &input)
    {
        try
        {
            handleCommand(input);
        }
        catch (const exception &e)
        {
            cout << "Error: " << e.what() << "\n";
        }
    }

    string ask(const string &prompt)
    {
        string s;
        Terminal::readLine(prompt, s);
        return s;
    }

public:
    Editor() : doc(), cursor(), history(100), currentFile(""), modified(false), running(true) {}

    void run()
    {

        string choice;
        bool file = false;
        while (running)
        {
            Terminal::banner();
            if (file)
            {
                handle("show");
                cout << "\n";
            }
            Terminal::menu();
            if (!Terminal::readLine("Enter your choice: ", choice))
                break;

            ostringstream command;

            if (choice == "1")
            {
                file = true;
                handle("new");
            }
            else if (choice == "2")
            {
                file = true;
                command << "open " << ask("Enter filename to open: ");
                handle(command.str());
            }
            else if (choice == "3")
                handle("save");
            else if (choice == "4")
            {
                command << "saveas " << ask("Enter filename to save: ");
                handle(command.str());
            }
            else if (choice == "5")
            {
                string l = ask("Enter line number (use current lines + 1 to append): ");
                string t = ask("Enter text for the new line: ");
                command << "insline " << l << " " << t;
                handle(command.str());
            }
            else if (choice == "6")
            {
                string l = ask("Enter line number (Enter = " + to_string(cursor.line() + 1) + "): ");
                string c = ask("Enter column number (Enter = " + to_string(cursor.column() + 1) + "): ");
                string t = ask("Enter text to insert: ");
                if (l.empty())
                    l = to_string(cursor.line() + 1);
                if (c.empty())
                    c = to_string(cursor.column() + 1);
                command << "ins " << l << " " << c << " " << t;
                handle(command.str());
            }
            else if (choice == "7")
            {
                handle("show"); 
                string l = ask("Enter line number (Enter = " + to_string(cursor.line() + 1) + "): ");
                string c = ask("Enter column number (Enter = " + to_string(cursor.column() + 1) + "): ");
                command << "delchar " << l << " " << c;
                handle(command.str());
            }
            else if (choice == "8")
            {
                string l = ask("Enter line number: ");
                string c = ask("Enter column number: ");
                command << "delword " << l << " " << c;
                handle(command.str());
            }
            else if (choice == "9")
            {
                string l = ask("Enter line number: ");
                string a = ask("Enter starting column: ");
                string b = ask("Enter ending column: ");
                command << "delrange " << l << " " << a << " " << b;
                handle(command.str());
            }
            else if (choice == "10")
            {
                command << "delline " << ask("Enter line number to delete: ");
                handle(command.str());
            }
            else if (choice == "11")
            {
                string a = ask("Enter starting line: ");
                string b = ask("Enter ending line: ");
                command << "dellines " << a << " " << b;
                handle(command.str());
            }
            else if (choice == "12")
            {
                command << "find " << ask("Enter text to search: ");
                handle(command.str());
            }
            else if (choice == "13")
            {
                string oldText, newText, occurrence;
                cout << "Enter text/phrase to find: ";
                getline(cin, oldText);
                cout << "Enter replacement text/phrase: ";
                getline(cin, newText);
                cout << "Enter occurrence number: ";
                getline(cin, occurrence);

                size_t n = 1;
                try
                {
                    n = stoul(occurrence);
                }
                catch (...)
                {
                    n = 1;
                }

                replaceNth(oldText, newText, n);
            }
            else if (choice == "14")
            {
                string oldText, newText;
                cout << "Enter text/phrase to replace: ";
                getline(cin, oldText);
                cout << "Enter replacement text/phrase: ";
                getline(cin, newText);
                replaceAll(oldText, newText);
            }
            else if (choice == "15")
                handle("info");
            else if (choice == "16")
                handle("undo");
            else if (choice == "17")
                handle("help");
            else if (choice == "18")
            {
                string m = ask("Move (u=up, d=down, l=left, r=right, h=home, e=end, g=go to line/column): ");
                if (m == "u")
                    handle("cursor up");
                else if (m == "d")
                    handle("cursor down");
                else if (m == "l")
                    handle("cursor left");
                else if (m == "r")
                    handle("cursor right");
                else if (m == "h")
                    handle("cursor home");
                else if (m == "e")
                    handle("cursor end");
                else if (m == "g")
                {
                    string l = ask("Enter line number: ");
                    string c = ask("Enter column number: ");
                    command << "goto " << l << " " << c;
                    handle(command.str());
                }
                else
                    cout << "Invalid direction.\n";
            }
            else if (choice == "0")
                handle("exit");
            else
                cout << "Invalid choice! Please select a number from 0 to 19.\n";

            std::cout << "\n-----------------------------------" << std::endl;
            std::cout << "Press [Enter] to continue...";
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            clearScreen();
        }

        Terminal::goodbye();
    }
};

int main()
{
    Editor editor;
    editor.run();
    return 0;
}
