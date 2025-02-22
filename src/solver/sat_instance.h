#ifndef SAT_INSTANCE_H
#define SAT_INSTANCE_H

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <unordered_set>
#include <iostream>

enum VarAssignment {
	UNASSIGNED,
	TRUE,
	FALSE
};

class SATInstance {
public:
    int numVars;
    int numClauses;
	int satClauses;
    std::vector<std::vector<int>> clauses;
    std::unordered_map<int, VarAssignment> variables;
	std::unordered_map<int, std::vector<int>> variable_to_clauses;
	std::unordered_set<int> satisfied_clause_indices;

    SATInstance(int vars, int clauses);
    void addVariable(int literal);
    void addClause(const std::vector<int>& clause);
    void printInstance();
};

#endif
