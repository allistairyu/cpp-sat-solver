#include "solver.h"
#include <cassert>

Solver::Solver(const int vars, const int clauses) : num_vars(vars), num_clauses(clauses), head_index(0), depth(0) {}

void Solver::add_variable(const int literal) {
	variables.insert(abs(literal));
}

// add clause
// return false if conflicting assignment or empty clause
bool Solver::add_clause(std::unique_ptr<Clause> c) {
	if (c->literals.empty()) {
		return false;
	} else if (c->literals.size() == 1) {
		if (assignments.find(abs(c->literals[0])) != assignments.end()) {
			if (assignments[abs(c->literals[0])] != c->literals[0] > 0) {
				// TODO: UNSAT
				return false;
			}
			return true;
		}
		assignments[abs(c->literals[0])] = c->literals[0] > 0;
		Decision d;
		d.literal = c->literals[0];
		d.branch = true;
		// trail.push_back(c->literals[0]);
		trail.push_back(d);
	} else {
		clauses.push_back(std::move(c));

		auto&[literals, index, ws] = *clauses.back();
		for (const int lit : literals) {
			add_variable(lit);
		}
		const int lit1 = literals[0];
		const int lit2 = literals[1];
		const auto w1 = std::make_shared<Watcher>(clauses.size() - 1, lit2, watches[lit1].size());
		const auto w2 = std::make_shared<Watcher>(clauses.size() - 1, lit1, watches[lit2].size());
		watches[lit1].push_back(w1);
		watches[lit2].push_back(w2);
		clauses.back()->watchers.push_back(w1);
		clauses.back()->watchers.push_back(w2);
	}
	return true;
}

bool Solver::solve() {
	while (true) {
		// debug_print_state();
		if (unit_propagation()) {
			// conflict; need to backtrack
			if (depth == 0) {
				return false;
			}
			if (!backtrack()) {
				return false;
			}
		} else {
			// check sat
			int num_sat = 0;
			for (int i = 0; i < clauses.size(); i++) {
				if (removed_clauses.find(i) == removed_clauses.end()) {
					const auto& clause = clauses.at(i);
					if (clause_satisfied(*clause) == TRUE) {
						num_sat++;
					} else {
						break;
					}
				}
			}
			if (num_sat == clauses.size() - removed_clauses.size()) {
				return true;
			}

			// search with heuristic
			if (const int lit = search_heuristic(); !lit) {
				if (!backtrack()) {
					return false;
				}
			} else {
				assignments[abs(lit)] = lit > 0;
				Decision d;
				d.literal = lit;
				d.decision_level = depth;
				trail.push_back(d);
				depth++;
			}

		}
	}
}

bool Solver::backtrack() {
	// backtrack until we can flip decision
	while (!trail.empty()) {
		Decision& d = trail.back();
		head_index--;
		if (!d.branch) {
			// flip decision
			d.branch = true;
			d.literal = -d.literal;
			assignments[abs(d.literal)] = d.literal > 0;
			break;
		} else {
			assignments.erase(abs(d.literal));
			trail.pop_back();
			depth--;
		}
	}
	return !trail.empty();
}

int Solver::search_heuristic() {
	for (const int& var : variables) {
		if (assignments.find(var) == assignments.end()) {
			return var;
		}
	}
	return 0; // error...
}

sbool Solver::clause_satisfied(const Clause &c) {
	assert(removed_clauses.find(c.index) == removed_clauses.end());
	bool unsat = true;

	if (sbool val1 = get_value(c.watchers[0]->other_literal); val1 == TRUE) {
		return TRUE;
	} else if (sbool val2 = get_value(c.watchers[1]->other_literal); val2 == TRUE) {
		return TRUE;
	} else {
		for (const int lit : c.literals) {
			if (const sbool val = get_value(lit); val == TRUE) {
				return TRUE;
			} else if (val == UNASSIGNED) {
				unsat = false;
			}
		}
		return unsat ? FALSE : UNASSIGNED;
	}
}


sbool Solver::get_assignment(const int literal) {
	int var = literal < 0 ? -literal : literal;
	if (assignments.find(var) != assignments.end()) {
		return assignments[var] ? TRUE : FALSE;
	}
	return UNASSIGNED;
}


sbool Solver::get_value(const int literal) {
	const int var = literal < 0 ? -literal : literal;
	if (assignments.find(var) != assignments.end()) {
		return assignments[var] == (literal > 0) ? TRUE : FALSE;
	}
	return UNASSIGNED;
}

// processes new decisions
// return true if unit propagation creates conflict
bool Solver::unit_propagation() {
	while (head_index < trail.size()) {
		const Decision d = trail[head_index++];
		const int literal = d.literal;

		std::vector<std::shared_ptr<Watcher>>& literal_watches = watches[literal];
		size_t i = 0;
		while (i < literal_watches.size()) {
			Watcher& w = *literal_watches[i];
			if (get_value(literal) == TRUE || get_value(w.other_literal) == TRUE) {
				i++;
				// satisfied_clauses[w.clause_index] = true;
				continue; // clause already satisfied--don't need to do anything
			}

			// clause not satisfied; need to reassign watched literal
			bool reassigned = false;
			assert(w.clause_index < clauses.size() && "Clause index out of range"); // assert clause_index is valid
			const auto& clause = clauses[w.clause_index];

			for (int j = 2; j < clause->literals.size(); j++) {
				if (get_value(clause->literals[j]) != FALSE && clause->literals[j] != w.other_literal) {
					reassigned = true;
					delete_watch(literal, w);
					w.watches_index = watches[clause->literals[j]].size();
					watches[clause->literals[j]].push_back(literal_watches[i]);
					break;
				}
			}
			if (reassigned) {
				continue;
			}

			// no more literals to watch: unit clause
			if (const sbool val = get_value(w.other_literal); val == FALSE) {
				return true;
			}

			Decision d2;
			d2.literal = w.other_literal;
			d2.decision_level = d.decision_level;
			d2.branch = true;
			trail.push_back(d2);
			assignments[abs(w.other_literal)] = w.other_literal > 0;

			// propagate unit
			// for each clause:
			// if clause contains literal, mark clause as deleted
			for (int j = 0; j < clauses.size(); j++) {
				if (removed_clauses.find(j) == removed_clauses.end()) {
					for (const int& clause_lit : clauses[j]->literals) {
						if (w.other_literal == clause_lit) {
							removed_clauses.insert(j);
							break;
						}
					}
				}
			}
			break;
		}
	}
	return false;
}

// return true if pure literal found and removed
bool Solver::pure_literal_elimination() {
	return false;
}

void Solver::search() {

}

void Solver::print_instance() const {
    std::cout << "SAT Instance: " << num_vars << " variables, " << num_clauses << " clauses\n";
    for (const auto& clause : clauses) {
        for (const int lit : clause->literals) {
            std::cout << lit << " ";
        }
        std::cout << "0\n";
    }
}

void Solver::copy_clauses() {
	for (const auto& clausePtr : clauses) {
		original_clauses.push_back(*clausePtr);
	}
}

bool Solver::verify_solution() {
	for (const auto&[literals, index, watchers] : original_clauses) {
		bool sat = false;
		for (const int& literal : literals) {
			if (get_value(literal) == TRUE) {
				sat = true;
				break;
			}
		}
		if (!sat) {
			return false;
		}
	}
	return true;
}

void Solver::delete_watch(const int literal, Watcher &w) {
	const size_t last_index = watches[literal].size() - 1;
	Watcher& last_watcher = *watches[last_index][last_index];
	last_watcher.watches_index = w.watches_index;
	std::swap(w, last_watcher); // TODO: check correctness
	watches[literal].pop_back();
}

void Solver::print_trail() const {
	std::cout << "[ ";
	for (const Decision& d : trail) {
		std::cout << d.literal << " ";
	}
	std::cout << "]\n";
}

// TODO: should be const
void Solver::debug_print_state() {
#ifdef DEBUG_MODE
	std::cout << "========================\n";
    std::cout << "Current Solver State:\n";

    // Print assignments:
    std::cout << "\nAssignments:\n";
    for (const auto &pair : assignments) {
        std::cout << "x" << pair.first << " = " << (pair.second ? "TRUE" : "FALSE") << "\n";
    }

    // Print trail:
    std::cout << "\nTrail (Decision Order):\n";
    for (size_t i = 0; i < trail.size(); i++) {
        std::cout << "Level " << trail[i].decision_level << ": literal " << trail[i].literal;
        std::cout << (trail[i].branch ? " (branch flipped)" : "") << "\n";
    }

    // Build a mapping from clause index to watchers info.
    // Each entry will be a vector of pairs: (watched literal, blocker literal)
    std::unordered_map<size_t, std::vector<std::pair<int, int>>> clause_watchers;
    for (const auto &entry : watches) {
        int lit = entry.first;
        for (const auto &watcher_ptr : entry.second) {
            clause_watchers[watcher_ptr->clause_index].push_back({lit, watcher_ptr->other_literal});
        }
    }

    // Print clauses with their literals, assignments, and watched info:
    std::cout << "\nClauses:\n";
    for (size_t i = 0; i < clauses.size(); i++) {
        // Check if clause was removed.
        if (removed_clauses.find(i) != removed_clauses.end()) {
            std::cout << "Clause " << i << " is REMOVED.\n";
            continue;
        }
        const Clause* cl = clauses[i].get();
        std::cout << "Clause " << i << ": (";
        for (size_t j = 0; j < cl->literals.size(); j++) {
            int lit = cl->literals[j];
            int var = abs(lit);
            sbool val = get_value(var);
            char assignChar = (val == TRUE) ? 'T' : (val == FALSE ? 'F' : 'U');
            std::cout << lit << "[" << assignChar << "]";
            if (j < cl->literals.size() - 1)
                std::cout << " ∨ ";
        }
        std::cout << ") ";
        // Print watchers for this clause if any.
        auto it = clause_watchers.find(i);
        if (it != clause_watchers.end()) {
            std::cout << "Watched by: ";
            for (const auto &wp : it->second) {
                // wp.first is the literal key under which the watcher is stored,
                // wp.second is the 'other' watched literal (blocker).
                std::cout << "[lit " << wp.first << " (blocker " << wp.second << ")] ";
            }
        }
    	std::cout << ((clause_satisfied(*cl) == TRUE) ? "SAT" : "UNSAT");
        std::cout << "\n";
    }
    std::cout << "========================\n";
#endif
}

