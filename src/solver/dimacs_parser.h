#ifndef DIMACS_PARSER_H
#define DIMACS_PARSER_H

#include "sat_instance.h"
#include <string>
#include <vector>

class DimacsParser {
public:
    static SATInstance* parseCNFFile(const std::string& filename);
};

#endif
