#include "solver.h"


Solver::Solver(int vars, int clauses) : num_vars(vars), num_clauses(clauses) {}

void Solver::add_variable(int literal) {
	variables.insert(abs(literal));
}

void Solver::add_clause(Clause c) {
	if (c.literals.size() == 0) {
		return;
	} else if (c.literals.size() == 1) {
		unit_queue.push(c.literals[0]);
	} else {
		clauses.push_back(c);
		for (int lit : c.literals) {
			add_variable(lit);
		}
		int lit1 = c.literals[0];
		int lit2 = c.literals[1];
		Watcher w1(clauses.size() - 1, lit2);
		Watcher w2(clauses.size() - 1, lit1);
		watches[lit1].push_back(w1);
		watches[lit2].push_back(w2);
	}
}

bool Solver::solve() {
	while (true) {
		// check if satisfied/unsat
		for (const Clause &c : clauses) {
			sbool val = clause_satisfied(c);
			if (val == TRUE) {
				return true;
			} else if (val == FALSE) {
				return false;
			}
		}

		// optional with watched literals?
		if (pure_literal_elimination()) {
			continue;
		}

		if (unit_propagation()) {
			continue;
		}

		// search
		// heuristic
		
	}

	return false;
}

sbool Solver::clause_satisfied(Clause c) {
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


sbool Solver::get_value(int literal) {
	int var = literal < 0 ? -literal : literal;
	if (assignments.find(var) != assignments.end()) {
		return assignments[var] ? TRUE : FALSE;
	}
	return UNASSIGNED;
}

// return true if unit clause found and propagated
bool Solver::unit_propagation() {
	
	return false;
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
        for (int lit : clause.literals) {
            std::cout << lit << " ";
        }
        std::cout << "0\n";
    }
}
