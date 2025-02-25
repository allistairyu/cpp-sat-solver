#include "dimacs_parser.h"
#include <fstream>
#include <sstream>
#include <iostream>

std::unique_ptr<Solver> DimacsParser::parseCNFFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Error: Cannot open DIMACS file: " + filename);
    }

    std::string line;
	std::unique_ptr<Solver> solver;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::vector<std::string> tokens;
        std::string token;

        while (iss >> token) tokens.push_back(token);

        if (tokens.empty() || tokens[0] == "c") continue;

        if (tokens[0] == "p") {
            if (tokens.size() < 4 || tokens[1] != "cnf") {
                throw std::runtime_error("Error: Invalid problem line format");
            }
            int numVars = std::stoi(tokens[2]);
            int numClauses = std::stoi(tokens[3]);
			solver = std::make_unique<Solver>(numVars, numClauses);
            continue;
        }

        if (!solver) {
            throw std::runtime_error("Error: DIMACS file does not have a problem line");
        }

        std::vector<int> clause_literals;
        std::unordered_set<int> seen;
        for (size_t i = 0; i < tokens.size(); ++i) {
            int literal = std::stoi(tokens[i]);
            if (literal == 0) break;
            if (!seen.insert(literal).second) {
                continue;
            }
            clause_literals.push_back(literal);
        }
		auto c = std::make_unique<Clause>();
		c->literals = clause_literals;
        c->index = solver->clauses.size();

        if (!solver->add_clause(std::move(c))) {
            return nullptr;
        }
    }

    file.close();
    return solver;
}
