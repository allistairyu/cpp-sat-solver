#include "solver.h"
#include <cassert>
#include <fstream>

Solver::Solver(const int vars, const int clauses) : num_vars(vars), num_clauses(clauses), head_index(0), depth(0) {
	unique_variables.clear();
}

// remove duplicate literals from clause and add variables
void Solver::add_variable(int literal) {
	if (unique_variables.find(abs(literal)) == unique_variables.end()) {
		unique_variables.insert(abs(literal));
		variables.push_back(abs(literal));
	}
}

// add clause
// return false if conflicting assignment or empty clause
bool Solver::add_clause(std::unique_ptr<Clause> c) {
	if (c->literals.empty()) { // empty clause
		return false;
	} else if (c->literals.size() == 1) {
		const int literal = c->literals.front();
		if (assigned[abs(literal)]) {
			if (values[abs(literal)] != literal > 0) {
				return false;
			}
		}
		assigned[abs(literal)] = true;
		values[abs(literal)] = literal > 0;
		Decision d;
		d.literal = literal;
		d.branch = PROPAGATED;
		trail.push_back(d);
		log_decision_path("solver_log.txt");
	} else {

		clauses.push_back(std::move(c));

		auto&[literals, index, ws] = *clauses.back();
		for (const int lit : literals) {
			// std::cout << lit << std::endl;
			add_variable(lit);
		}

		const int lit1 = literals[0];
		const int lit2 = literals[1];
		const auto w1 = std::make_shared<Watcher>(clauses.size() - 1, watches[lit1].size()); // TODO: just make these weak...
		const auto w2 = std::make_shared<Watcher>(clauses.size() - 1, watches[lit2].size());
		w1->other = w2;
		w2->other = w1;
		w1->literal =  lit1;
		w2->literal = lit2;
		watches[lit1].push_back(w1);
		watches[lit2].push_back(w2);
		clauses.back()->watchers.push_back(w1);
		clauses.back()->watchers.push_back(w2);
	}
	return true;
}

bool Solver::solve() {
	copy_clauses();
	while (true) {
		iteration++;
		debug_print_state(iteration);
		// unit_propagation();
		if (unit_propagation()) {
			// conflict; need to backtrack
			// std::cout << "CONFLICT DETECTED\n" << std::endl;
			if (!backtrack()) {
				return false;
			}
		} else {
			// there should be no UNSAT clauses here!
			// check sat
			int num_sat = 0;
			for (int i = 0; i < clauses.size(); i++) {
				const auto& clause = clauses.at(i);
				const sbool sat = clause_satisfied(*clause);
				assert(sat != FALSE);
				if (clause_satisfied(*clause) == TRUE) {
					num_sat++;
				} else {
					break;
				}
			}
			if (num_sat == clauses.size()) {
				return true;
			}
			const int lit = search_heuristic();
			assert(lit);
			assigned[abs(lit)] = true;
			values[abs(lit)] = lit > 0;
			Decision d;
			d.literal = lit;
			d.decision_level = depth;
			trail.push_back(d);
			depth++;
			log_decision_path("solver_log.txt");
		}
	}
}

bool Solver::backtrack() {
	// backtrack until we can flip decision
	while (!trail.empty()) {
		Decision& d = trail.back();
		// head_index--;
		if (!d.branch) {
			// flip decision
			d.branch = FLIPPED;
			d.literal = -d.literal;
			values[abs(d.literal)] = d.literal > 0;
			break;
		} else {
			assigned[abs(d.literal)] = false;
			values[abs(d.literal)] = false;
			trail.pop_back();
			depth--;
		}
	}
	log_decision_path("solver_log.txt");

	head_index = trail.size() - 1;
	return !trail.empty();
}

int Solver::search_heuristic() {
	for (const int& var : variables) {
		if (!assigned[var]) {
			return var;
		}
	}
	return 0; // no more unassigned variables
}

sbool Solver::clause_satisfied(const Clause &c) {
	bool unsat = true;

	if (sbool val1 = get_value(c.watchers[0]->other->literal); val1 == TRUE) {
		return TRUE;
	} else if (sbool val2 = get_value(c.watchers[1]->other->literal); val2 == TRUE) {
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

sbool Solver::get_value(const int literal) {
	const int var = literal < 0 ? -literal : literal;
	if (assigned[var]) {
		return values[var] == (literal > 0) ? TRUE : FALSE;
	}
	return UNASSIGNED;
}

// processes new decisions
// return true if unit propagation creates conflict
bool Solver::unit_propagation() {
	while (head_index < trail.size()) {
		const Decision d = trail[head_index++];
		const int literal = d.literal;

		std::vector<std::shared_ptr<Watcher>>& literal_watches = watches[-literal];
		size_t i = 0;
		while (i < literal_watches.size()) {
			Watcher& w = *literal_watches[i];
			if (get_value(w.other->literal) == TRUE) {
				i++;
				continue; // clause already satisfied--don't need to do anything
			}

			// clause not satisfied; need to reassign watched literal
			// std::cout << "reassigning literal " << literal << std::endl;
			bool reassigned = false;
			assert(w.clause_index < clauses.size() && "Clause index out of range"); // assert clause_index is valid
			const auto& clause = clauses[w.clause_index];

			for (int j = 0; j < clause->literals.size(); j++) {
				if (get_value(clause->literals[j]) != FALSE && clause->literals[j] != w.other->literal && clause->literals[j] != -literal) {
					reassigned = true;
					auto w_ptr = literal_watches[i];
					delete_watch(-literal, *w_ptr);

					w_ptr->watches_index = watches[clause->literals[j]].size();
					w_ptr->literal = clause->literals[j];
					watches[clause->literals[j]].push_back(w_ptr);
					break; // TODO: just continue
				}
			}
			if (reassigned) {
				// popped literal_watches[i], don't need to increment i
				continue;
			}

			// no more literals to watch: unit clause
			if (get_value(w.other->literal) == FALSE) {
				// TODO: anything here?
				return true;
			}

			// unit clause
			Decision d2;
			d2.literal = w.other->literal;
			d2.decision_level = d.decision_level;
			d2.branch = PROPAGATED;
			trail.push_back(d2);
			depth++;
			assigned[abs(w.other->literal)] = true;
			values[abs(w.other->literal)] = w.other->literal > 0;
			i++;
			log_decision_path("solver_log.txt");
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
	original_clauses.clear();
	for (const auto& clausePtr : clauses) {
		Clause new_clause;
		new_clause.literals = clausePtr->literals;
		original_clauses.push_back(std::move(new_clause));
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
	std::vector<std::shared_ptr<Watcher>>& watch_list = watches[literal];

	if (watch_list.empty()) return;

	size_t last_index = watch_list.size() - 1;
	if (w.watches_index >= watch_list.size()) {
		std::cerr << "Error: w.watches_index out of bounds before deletion: "
				  << w.watches_index << " >= " << watch_list.size() << std::endl;
		return;
	}

	if (w.watches_index != last_index) {
		std::swap(watch_list[w.watches_index], watch_list[last_index]);
		assert(w.watches_index < watch_list.size());
		watch_list[w.watches_index]->watches_index = w.watches_index;
	}

	watch_list.pop_back();
}

void Solver::print_trail() const {
	std::cout << "[ ";
	for (const Decision& d : trail) {
		std::cout << d.literal << " ";
	}
	std::cout << "]\n";
}

// TODO: should be const
void Solver::debug_print_state(int iteration) {
#ifdef DEBUG_MODE
	std::cout << "========================" << iteration << std::endl;
    std::cout << "Current Solver State:\n";

    // Print assignments:
    std::cout << "\nAssignments:\n";
    for (const auto &var : variables) {
    	if (assigned[var]) {
    		std::cout << "x" << var << " = " << (values[var] ? "TRUE" : "FALSE") << "\n";
    	}
    }

    // Print trail:
    std::cout << "\nTrail (Decision Order):\n";
    for (size_t i = 0; i < trail.size(); i++) {
        std::cout << "Level " << trail[i].decision_level << ": literal " << trail[i].literal;
    	if (trail[i].branch == FLIPPED) {
    		std::cout << " (branch flipped)" << "\n";
    	} else if (trail[i].branch == PROPAGATED)
    	std::cout << " (propagated)" << "\n";

    }

    // Build a mapping from clause index to watchers info.
    // Each entry will be a vector of pairs: (watched literal, blocker literal)
    std::unordered_map<size_t, std::vector<std::pair<int, int>>> clause_watchers;
    for (const auto &entry : watches) {
        int lit = entry.first;
        for (const auto &watcher_ptr : entry.second) {
            clause_watchers[watcher_ptr->clause_index].push_back({lit, watcher_ptr->other->literal});
        }
    }

    // Print clauses with their literals, assignments, and watched info:
    std::cout << "\nClauses:\n";
    for (size_t i = 0; i < clauses.size(); i++) {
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
    	sbool sat = clause_satisfied(*cl);
    	std::cout << (sat == TRUE ? "SAT" : (sat == FALSE ? "UNSAT" : "UNASSIGNED"));
        std::cout << "\n";
    }
	std::cout << "========================" << iteration << std::endl;
#endif
}

void Solver::log_decision_path(const std::string &filename) {
#ifdef DEBUG_MODE
    std::ofstream log_file(filename, std::ios::app); // Append mode
    if (!log_file) {
        std::cerr << "Error: Could not open log file." << std::endl;
        return;
    }

    log_file << "================ DECISION PATH LOG ================" << iteration << "\n";

    // Print assignments:
    log_file << "\nAssignments:\n";
    for (const auto &var : variables) {
        if (assigned[var]) {
            log_file << "x" << var << " = " << (values[var] ? "TRUE" : "FALSE") << "\n";
        }
    }

    // Print decision trail:
    log_file << "\nTrail (Decision Path):\n";
    for (size_t i = 0; i < trail.size(); i++) {
        log_file << "Level " << trail[i].decision_level << ": literal " << trail[i].literal;
        if (trail[i].branch == FLIPPED) {
            log_file << " (branch flipped)";
        } else if (trail[i].branch == PROPAGATED) {
            log_file << " (propagated)";
        }
        log_file << "\n";
    }

    // Print watched literals and clauses:
    std::unordered_map<size_t, std::vector<std::pair<int, int>>> clause_watchers;
    for (const auto &entry : watches) {
        int lit = entry.first;
        for (const auto &watcher_ptr : entry.second) {
            clause_watchers[watcher_ptr->clause_index].push_back({lit, watcher_ptr->other->literal});
        }
    }

    log_file << "\nClauses and Watched Literals:\n";
    for (size_t i = 0; i < clauses.size(); i++) {
        const Clause* cl = clauses[i].get();
        log_file << "Clause " << i << ": (";
        for (size_t j = 0; j < cl->literals.size(); j++) {
            int lit = cl->literals[j];
            int var = abs(lit);
            sbool val = get_value(var);
            char assignChar = (val == TRUE) ? 'T' : (val == FALSE ? 'F' : 'U');
            log_file << lit << "[" << assignChar << "]";
            if (j < cl->literals.size() - 1)
                log_file << " ∨ ";
        }
        log_file << ") ";

        // Print watchers for this clause if any.
        auto it = clause_watchers.find(i);
        if (it != clause_watchers.end()) {
            log_file << "Watched by: ";
            for (const auto &wp : it->second) {
                log_file << "[lit " << wp.first << " (blocker " << wp.second << ")] ";
            }
        }
        sbool sat = clause_satisfied(*cl);
        log_file << (sat == TRUE ? "SAT" : (sat == FALSE ? "UNSAT" : "UNASSIGNED"));
        log_file << "\n";
    }

    log_file << "=================================================" << iteration << "\n\n";
    log_file.close();
#endif
}


Solver::~Solver() {
	watches.clear();
	for (const auto& clause : clauses) {
		clause->watchers.clear();
	}
	clauses.clear();
}

