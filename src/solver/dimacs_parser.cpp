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

    std::unordered_map<int, int> sign_count;

    std::vector<std::vector<int>> all_clauses;

    std::vector<int> variables;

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
            assert(var != 0);
            if (original_to_new_var.find(var) == original_to_new_var.end()) {
                original_to_new_var[var] = cur_variable;
                new_to_original_var[cur_variable] = var;
                variables.push_back(cur_variable);
                cur_variable++;
            }
            int new_literal = original_to_new_var[var];
            if (literal < 0) {
                new_literal = -new_literal;
            }

            sign_count[new_literal]++;

            original_literals.push_back(literal);
            clause_literals.push_back(new_literal);
        }

        all_clauses.push_back(original_literals);
    }

    file.close();

    std::unordered_set<int> pure_literals;
    for (int new_var = 1; new_var < cur_variable; new_var++) {
        // assert(sign_count[var] || sign_count[-var]);
        // int new_var = original_to_new_var[var];
        assert(new_var > 0);
        if (sign_count[new_var] == 0 || sign_count[-new_var] == 0) {
            pure_literals.insert(new_var);
            solver->assigned[new_var] = 1;
            solver->values[new_var] = sign_count[new_var] > 0;
            Decision d;
            d.literal = (sign_count[new_var] > 0) ? new_var : -new_var;
            d.branch = PROPAGATED;
            solver->trail.push_back(d);
        }
    }

    for (const auto& original_literals : all_clauses) {
        bool contains_pure_literal = false;
        for (int lit : original_literals) {
            int new_var = original_to_new_var[abs(lit)];
            if (pure_literals.count(new_var)) {
                contains_pure_literal = true;
                break;
            }
        }

        std::vector<int> clause_literals;
        std::unordered_set<int> clause_seen;
        for (int lit : original_literals) {
            int new_var = original_to_new_var[abs(lit)];
            int new_lit = lit > 0 ? new_var : -new_var;
            if (!clause_seen.insert(new_lit).second) {
                continue;
            }
            clause_literals.push_back(new_lit);
        }

        Clause temp_clause;
        temp_clause.literals = clause_literals;
        solver->original_clauses.push_back(original_literals);

        if (contains_pure_literal) {
            continue;
        }

        // empty clause
        if (!solver->add_clause(temp_clause)) {
            return nullptr;
        }

    }

    solver->original_to_new_var = original_to_new_var;
    solver->new_to_original_var = new_to_original_var;
    solver->num_vars = cur_variable - 1;
    solver->variables = variables;

    return solver;
}
