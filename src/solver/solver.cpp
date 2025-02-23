#include "solver.h"
#include <cassert>

Solver::Solver(int vars, int clauses) : num_vars(vars), num_clauses(clauses) {}

void Solver::add_variable(int literal) {
	variables.insert(abs(literal));
}

void Solver::add_clause(std::unique_ptr<Clause> c) {
	if (c->literals.size() == 0) {
		return;
	} else if (c->literals.size() == 1) {
		assignments[abs(c->literals[0])] = c->literals[0] > 0;
		trail.push_back(c->literals[0]);
	} else {
		clauses.push_back(std::move(c));

		Clause& clause_ref = *clauses.back();
		for (int lit : clause_ref.literals) {
			add_variable(lit);
		}
		int lit1 = clause_ref.literals[0];
		int lit2 = clause_ref.literals[1];
		Watcher w1(clauses.size() - 1, lit2);
		Watcher w2(clauses.size() - 1, lit1);
		watches[lit1].push_back(w1);
		watches[lit2].push_back(w2);
	}
}

bool Solver::solve() {
	int depth = 0;
	while (true) {
		// check if satisfied/unsat
		bool backtrack = false;
		for (const auto& clause_ptr : clauses) {
			sbool val = clause_satisfied(*clause_ptr);
			if (val == TRUE) {
				return true;
			} else if (val == FALSE) {
				if (depth > 0) {
					depth -= 1;
					// TODO: undo assignments
					backtrack = true;
					break;
				}
				return false;
			}
		}
		if (backtrack) {
			continue;
		}

		// optional with watched literals?
		if (pure_literal_elimination()) {
			continue;
		}

		if (unit_propagation()) {
			continue;
		}

		// search with heuristic
		int lit = search_heuristic();
		assignments[abs(lit)] = lit > 0;
		trail.push_back(lit);
		depth++;
	}

	return false;
}

int Solver::search_heuristic() {
	for (const int& var : variables) {
		if (variables.find(var) != variables.end()) {
			return var;
		}
	}
	return 0; // error...
}

sbool Solver::clause_satisfied(const Clause &c) {
	bool unsat = true;
	for (int lit : c.literals) {
		sbool val = get_value(lit);
		if (val == TRUE) {
			return TRUE;
		} else if (val == UNASSIGNED) {
			unsat = false;
		}
	}
	return unsat ? FALSE : UNASSIGNED;
}


sbool Solver::get_assignment(int literal) {
	int var = literal < 0 ? -literal : literal;
	if (assignments.find(var) != assignments.end()) {
		return assignments[var] ? TRUE : FALSE;
	}
	return UNASSIGNED;
}


sbool Solver::get_value(int literal) {
	int var = literal < 0 ? -literal : literal;
	if (assignments.find(var) != assignments.end()) {
		return assignments[var] == (literal > 0) ? TRUE : FALSE;
	}
	return UNASSIGNED;
}

// return true if unit clause found and propagated
bool Solver::unit_propagation() {
	bool res = false;
	while (head_index < trail.size()) {
		int literal = trail[head_index++];
		std::vector<Watcher>& literal_watches = watches[literal];

		for (int i = 0; i < literal_watches.size(); i ++) {
			Watcher w = literal_watches[i];
			if (get_value(literal) == TRUE || get_value(w.other_literal) == TRUE) {
				continue; // clause already satisfied--don't need to do anything
			}

			// clause not satisfied; need to reassign watched literal
			bool reassigned = false;
			assert(w.clause_index < clauses.size() && "Clause index out of range"); // assert clause_index is valid
			size_t clause_index = w.clause_index;

			for (int j = 2; j < clauses[clause_index]->literals.size(); j++) {
				if (get_value(clauses[clause_index]->literals[j]) != FALSE && clauses[clause_index]->literals[j] != w.other_literal) {
					reassigned = true;
					watches[clauses[clause_index]->literals[j]].push_back(w);
				}
			}
			if (reassigned) {
				continue;
			}

			// no more literals to watch: unit clause
			trail.push_back(w.other_literal);
			assignments[abs(w.other_literal)] = w.other_literal > 0;
			res = true;
		}
	}
	return res;
}

// return true if pure literal found and removed
bool Solver::pure_literal_elimination() {
	return false;
}

void Solver::search() {

}

void Solver::print_instance() {
    std::cout << "SAT Instance: " << num_vars << " variables, " << num_clauses << " clauses\n";
    for (const auto& clause : clauses) {
        for (int lit : clause->literals) {
            std::cout << lit << " ";
        }
        std::cout << "0\n";
    }
}

bool Solver::verify_solution() {
	// TODO: first need to store original formula somewhere
}