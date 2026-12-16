#include "../include/Terminal.h"
#include <iostream>
#include <iomanip>

using namespace std;

namespace Terminal
{
    void banner()
    {
        cout << "\n============================================\n"
             << "             DSA TEXT EDITOR                \n"
             << "============================================\n";
    }

    void menu()
    {
        cout << "\n============================================\n"
             << "                  MAIN MENU                 \n"
             << "============================================\n";

        cout << "\n--- FILE OPERATIONS ---\n"
             << "1.  Create New Document\n"
             << "2.  Open Existing File\n"
             << "3.  Save Document\n"
             << "4.  Save As\n";

        cout << "\n--- TEXT EDITING ---\n"
             << "5.  Insert New Line\n"
             << "6.  Insert Text\n"
             << "7.  Delete Character\n"
             << "8.  Delete Word\n"
             << "9.  Delete Text Range\n"
             << "10. Delete Line\n"
             << "11. Delete Multiple Lines\n";

        cout << "\n--- SEARCH AND REPLACE ---\n"
             << "12. Find Text\n"
             << "13. Replace Specific Occurrence\n"
             << "14. Replace All Occurrences\n";

        cout << "\n--- OTHER OPERATIONS ---\n"
             << "15. Document Information\n"
             << "16. Undo Last Operation\n"
             << "17. Help\n"
             << "18. Move Cursor\n"
             << "0.  Exit\n"
             << "============================================\n";
    }

    void goodbye()
    {
        cout << "\n============================================\n"
             << "       THANK YOU FOR USING DSA EDITOR       \n"
             << "============================================\n";
    }

    bool readLine(const string &prompt, string &out)
    {
        cout << prompt;
        return (bool)getline(cin, out);
    }

    bool confirm(const string &question)
    {
        string a;
        if (!readLine(question + " (y/n): ", a))
            return true;
        return a == "y" || a == "Y";
    }

    void showInfo(const Document &doc, const Cursor &cur)
    {
        cout << "Lines: " << doc.lines() << ", Characters: " << doc.chars();

        if (!doc.isEmpty())
            cout << " | Cursor: line " << (cur.line() + 1) << ", column " << (cur.column() + 1);

        cout << "\n";
    }

    void showDocument(const Document &doc, const Cursor &cur)
    {

        if (doc.isEmpty())
        {
            cout << "(document is empty)\n";
            return;
        }

        for (size_t i = 0; i < doc.lines(); i++)
            cout << (i == cur.line() ? '>' : ' ') << setw(3) << (i + 1) << " | " << doc.getLine(i).toStdString() << "\n";

        showInfo(doc, cur);
    }

    void showStatus(const Document &doc, const Cursor &cur)
    {
        if (!doc.isEmpty())
            cout << "Line " << (cur.line() + 1) << ": " << doc.getLine(cur.line()).toStdString() << "\n";

        cout << "Lines: " << doc.lines() << ", Characters: " << doc.chars();

        if (!doc.isEmpty())
            cout << " | Cursor: line " << (cur.line() + 1) << ", column " << (cur.column() + 1);

        cout << "\n";
    }
}
