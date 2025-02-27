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
    int cur_variable = 1;
    std::unordered_map<int, int> original_to_new_var;
    std::unordered_map<int, int> new_to_original_var;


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

        // std::vector<int> clause_literals;
        // std::unordered_set<int> seen;
        // for (size_t i = 0; i < tokens.size(); ++i) {
        //     int literal = std::stoi(tokens[i]);
        //     if (literal == 0) break;
        //     if (!seen.insert(literal).second) {
        //         continue;
        //     }
        //     clause_literals.push_back(literal);
        // }
        std::vector<int> original_literals;
        std::vector<int> clause_literals;
        std::unordered_set<int> clause_seen;
        for (size_t i = 0; i < tokens.size(); i++) {
            int literal = std::stoi(tokens[i]);
            if (literal == 0) break;
            if (!clause_seen.insert(literal).second) {
                continue;
            }
            int var = abs(literal);
            // add as new variable if haven't seen yet
            if (original_to_new_var.find(var) == original_to_new_var.end()) {
                original_to_new_var[var] = cur_variable;
                new_to_original_var[cur_variable] = var;
                cur_variable++;
            }
            int new_literal = original_to_new_var[var];
            if (literal < 0) {
                new_literal = -new_literal;
            }
            original_literals.push_back(literal);
            clause_literals.push_back(new_literal);
        }

        Clause temp_clause;
        temp_clause.literals = clause_literals;
        solver->original_clauses.push_back(original_literals);

        if (!solver->add_clause(temp_clause)) {
            return nullptr;
        }

        if (temp_clause.literals.size() > 1) {
            solver->clauses.emplace_back(std::move(temp_clause));
        }

    }
    solver->original_to_new_var = original_to_new_var;
    solver->new_to_original_var = new_to_original_var;
    solver->num_vars = cur_variable - 1;

    file.close();
    return solver;
}
