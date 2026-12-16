#include "../include/Search.h"

// by using KMP Algorithm
void findAll(const MyString &text, const MyString &pat, DynamicArray<size_t> &out)
{
    size_t t = text.length();
    size_t p = pat.length();

    if (p == 0 || p > t)
        return;

    DynamicArray<size_t> fail;

    fail.push_back(0);

    size_t j = 0;

    // case for failure --> fail
    for (size_t i = 1; i < p; i++)
    {
        while (j > 0 && pat[i] != pat[j])
            j = fail[j - 1];
        if (pat[i] == pat[j])
            j++;
        fail.push_back(j);
    }

    // case for match --> out
    j = 0;
    for (size_t i = 0; i < t; i++)
    {
        while (j > 0 && text[i] != pat[j])
            j = fail[j - 1];
        if (text[i] == pat[j])
            j++;
        if (j == p)
        {
            out.push_back(i - p + 1);
            j = fail[j - 1]; 
        }
    }
}

DynamicArray<Match> findInDocument(const Document &doc, const MyString &pat)
{
    DynamicArray<Match> all;
    for (size_t i = 0; i < doc.lines(); i++)
    {
        DynamicArray<size_t> cols;
        findAll(doc.getLine(i), pat, cols);
        for (size_t j = 0; j < cols.size(); j++)
            all.push_back(Match(i, cols[j]));
    }
    return all;
}

DynamicArray<size_t> nonOverlapping(const DynamicArray<size_t> &cols, size_t patLen)
{
    DynamicArray<size_t> keep;
    size_t lastEnd = 0;
    for (size_t i = 0; i < cols.size(); i++)
    {
        if (keep.size() == 0 || cols[i] >= lastEnd)
        {
            keep.push_back(cols[i]);
            lastEnd = cols[i] + patLen;
        }
    }
    return keep;
}
