#ifndef DIMACS_PARSER_H
#define DIMACS_PARSER_H

#include "solver.h"
#include <string>
#include <vector>
#include <memory>

class DimacsParser {
public:
    static Solver* parseCNFFile(const std::string& filename);
};

#endif
