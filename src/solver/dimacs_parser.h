#ifndef DIMACS_PARSER_H
#define DIMACS_PARSER_H

#include "solver.h"
#include <string>
#include <vector>
#include <memory>

class DimacsParser {
public:
    static std::unique_ptr<Solver> parseCNFFile(const std::string& filename);
};

#endif
