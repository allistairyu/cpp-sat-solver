#include "solver/sat_instance.h"
#include "solver/dimacs_parser.h"
#include "solver/timer.h"
#include "solver/solver.h"
#include <iostream>
#include <unordered_map>
#include <algorithm>
#include <vector>

struct Result {
	bool sat;
	std::unordered_map<int, bool> assignments;
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./sat_solver <cnf file>\n";
        return 1;
    }

    std::string filename = argv[1];

    Timer watch;
    watch.start();

	Result r;

    try {
        SATInstance* instance = DimacsParser::parseCNFFile(filename);
        instance->printInstance();
		Solver s(*instance);
		r.sat = s.solve();
		r.assignments = s.assignments;
        delete instance;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
	

    watch.stop();
    std::cout << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"--\"}\n";

    return 0;
}

Result solve(SATInstance &sat, std::unordered_map<int, bool> &assignments) {
	// if all clauses satisfied then return true
	if (sat.satClauses == sat.numClauses) {
		return {true, assignments};
	}
	// if there is an empty clause then return false
	for (const std::vector<int> clause : sat.clauses) {
		if (clause.empty()) {
			Result res;
			res.sat = false;
			return res;
		}
	}

	// check for pure literals
	// TODO: add unassigned_variables vs assigned_variables in sat_instance.h?
	for (const auto & [ var, value] : sat.variables) {
		// check all clauses for this variable
		if (value == UNASSIGNED) {
			int assignment = 0;
			bool skip_variable = false;
			
			int i = 0;
			while (i < sat.variable_to_clauses[var].size()) {
				// check if clause has already been satisfied by previous pure
				// literal elimination
				int clause_index = sat.variable_to_clauses[var][i];
				if (sat.satisfied_clause_indices.find(clause_index) != sat.satisfied_clause_indices.end()) {
					std::swap(sat.variable_to_clauses[var][i], sat.variable_to_clauses[var].back());
					sat.variable_to_clauses[var].pop_back();
					continue;
				}

				int clause_assignment = 0;
				for (int literal : sat.clauses[clause_index]) {
					if (var == literal) {
						clause_assignment = literal;
						break;
					}
					if (-var == literal) {
						clause_assignment = literal;
						break;
					}
				}

				if (!assignment) {
					assignment = clause_assignment;
				} else {
					if (assignment != clause_assignment) {
						skip_variable = true;
						break;
					}
				}
				i++;
			}
			if (!skip_variable) {
				// found pure literal

				// set assignment in model
				assignments[var] = assignment > 0;

				// mark clauses as satisfied
				for (const int &clause_index : sat.variable_to_clauses[var]) {
					sat.satisfied_clause_indices.insert(clause_index);
					sat.satClauses++;
				}

				return solve(sat, assignments);
			}
		}
	}

	// unit propagation
	for (std::vector<int> clause : sat.clauses) {
		if (clause.size() == 1) {

		}
	}
}
