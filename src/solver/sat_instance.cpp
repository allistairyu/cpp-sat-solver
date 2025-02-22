#include "sat_instance.h"

SATInstance::SATInstance(int vars, int clauses) 
    : numVars(vars), numClauses(clauses) {}

void SATInstance::addVariable(int literal) {
    variables[abs(literal)] = UNASSIGNED;
}

void SATInstance::addClause(const std::vector<int>& clause) {
    clauses.push_back(clause);
    for (int lit : clause) {
        addVariable(lit);
		variable_to_clauses[abs(lit)].push_back(clauses.size() - 1);
    }
}

void SATInstance::printInstance() {
    std::cout << "SAT Instance: " << numVars << " variables, " << numClauses << " clauses\n";
    for (const auto& clause : clauses) {
        for (int lit : clause) {
            std::cout << lit << " ";
        }
        std::cout << "0\n";
    }
}
