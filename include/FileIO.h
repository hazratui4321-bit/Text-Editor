#ifndef FILEIO_H
#define FILEIO_H

#include <string>
#include "Buffer.h"

bool canRead(const std::string &name);                 
bool loadFile(Document &doc, const std::string &name);       
bool saveFile(const Document &doc, const std::string &name); 

#endif
