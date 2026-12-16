// Search.h : string search (Knuth-Morris-Pratt)
#ifndef SEARCH_H
#define SEARCH_H

#include "Buffer.h"

struct Match
{
    size_t line; // 0-based
    size_t col;  // 0-based
    Match() : line(0), col(0) {}
    Match(size_t l, size_t c) : line(l), col(c) {}
};

// Appends every start column of pat inside text (overlapping matches included).
// Time O(n + m), extra space O(m).
void findAll(const MyString &text, const MyString &pat, DynamicArray<size_t> &out);

// All matches in the whole document, in document order.
DynamicArray<Match> findInDocument(const Document &doc, const MyString &pat);

// From the sorted columns of one line, keeps only the matches that do not overlap.
DynamicArray<size_t> nonOverlapping(const DynamicArray<size_t> &cols, size_t patLen);

#endif
