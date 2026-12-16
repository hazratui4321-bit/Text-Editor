#include "../include/FileIO.h"
#include <fstream>

using namespace std;

bool canRead(const string &name)
{
    ifstream in(name.c_str());
    return (bool)in;
}

bool loadFile(Document &doc, const string &name)
{
    ifstream in(name.c_str());
    if (!in)
        return false;
    doc.clear();
    string ln;
    while (getline(in, ln))
    {
        if (!ln.empty() && ln[ln.size() - 1] == '\r')
            ln.erase(ln.size() - 1);
        doc.insertLine(doc.lines(), MyString(ln));
    }
    return true;
}

bool saveFile(const Document &doc, const string &name)
{
    ofstream out(name.c_str());
    if (!out)
        return false;
    for (size_t i = 0; i < doc.lines(); i++)
        out << doc.getLine(i).toStdString() << "\n";
    out.close();
    return !out.fail();
}
