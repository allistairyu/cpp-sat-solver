#include "solver.h"
#include <cassert>
#include <fstream>

void Solver::bump_activity(int var) {
	vsids_scores[var] += bump_amount;
}

void Solver::decay_activities() {
	for (auto& [var, score] : vsids_scores) {
		score *= decay_factor;
	}
}

bool Solver::check_restart() {
	// int restart_threshold = pow(growth_factor, restart_index) * base_conflict_limit + noise(rng);
	int restart_threshold = base_conflict_limit * (1 << restart_index);
	if (conflicts >= restart_threshold) {
		restart_index++;
		conflicts = 0;
		return true;
	}
	return false;
}

void Solver::restart() {
	std::shuffle(std::begin(variables), std::end(variables), rng);
	values = initial_values;
	assigned = initial_assigned;
	trail = initial_trail;
	head_index = trail.size() - 1;
}

// void Solver::eliminate_pure_literals() {
// 	std::vector<char> pure_literals(num_vars + 1); // 0 unseen, 1 pos, 2 neg, 3 both
//
// 	for (int i = 0; i < clauses.size(); i++) {
// 		const auto& clause = clauses[i];
// 		for (int literal : clause.literals) {
// 			pure_literals[abs(literal)] |= (literal < 0) + 1;
// 		}
// 	}
//
// 	std::vector<Clause> new_clauses;
// 	for (int i = 0; i < clauses.size(); i++) {
// 		const auto& clause = clauses[i];
// 		for (int literal : clause.literals) {
// 			if (pure_literals[abs(literal)] == 3) {
// 				break;
// 			}
// 			new_clauses.push_back(clause);
// 		}
// 	}
// 	clauses = new_clauses;
// }

Solver::Solver(const int vars, const int clauses) :
	num_vars(vars), num_clauses(clauses),
	head_index(0), depth(0), watches(2 * (vars + 1)),
	assigned(vars + 1), values(vars + 1),
	rng(42), noise(-20, 20), initial_assigned(vars + 1),
	initial_values(vars + 1)
{
}

// add clause
// return false if conflicting assignment or empty clause
bool Solver::add_clause(Clause& c) {
	if (c.literals.empty()) { // empty clause
		return false;
	} else if (c.literals.size() == 1) {
		const int literal = c.literals.front();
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
		// log_decision_path("solver_log.txt");
	} else {
		const int lit1 = c.literals[0];
		const int lit2 = c.literals[1];
		const auto w1 = std::make_shared<Watcher>(clauses.size(), watches[lit1].size()); // TODO: just make these weak...
		const auto w2 = std::make_shared<Watcher>(clauses.size(), watches[lit2].size());
		w1->other = w2;
		w2->other = w1;
		w1->literal =  lit1;
		w2->literal = lit2;
		watches[lit1].push_back(w1);
		watches[lit2].push_back(w2);
		c.watchers.push_back(w1);
		c.watchers.push_back(w2);
		clauses.emplace_back(std::move(c));
		// clauses.push_back(std::move(c));

	}
	return true;
}

bool Solver::solve() {
	initial_values = values;
	initial_assigned = assigned;
	initial_trail = trail;
	// eliminate_pure_literals();
	// if (!verify_nonzero_variables()) {
	// 	std::cout << "variable of zero found" << std::endl;
	// 	return false;
	// }
	while (true) {
		iteration++;
		// debug_print_state(iteration);
		// unit_propagation();
		if (unit_propagation()) {
			// conflict; need to backtrack
			// std::cout << "CONFLICT DETECTED\n" << std::endl;
			if (!backtrack()) {
				return false;
			}
			conflicts++;
			// if (check_restart()) {
			// 	restart();
			// 	restart_index++;
			// }
		} else {
			// there should be no UNSAT clauses here!
			// check sat
			int num_sat = 0;
			for (int i = 0; i < clauses.size(); i++) {
				const auto& clause = clauses[i];
				const bool sat = clause_satisfied(clause);
				// assert(sat != FALSE);
				if (sat) {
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
			// log_decision_path("solver_log.txt");
		}
	}
}

bool Solver::backtrack() {
	// backtrack until we can flip decision
	while (!trail.empty()) {
		Decision& d = trail.back();
		// head_index--;
		if (d.branch == INITIAL) {
			// flip decision
			d.branch = FLIPPED;
			d.literal = -d.literal;
			values[abs(d.literal)] = d.literal > 0;
			break;
		} else {
			bump_activity(abs(d.literal));
			assigned[abs(d.literal)] = false;
			values[abs(d.literal)] = false;
			trail.pop_back();
			depth--;
		}
	}
	// log_decision_path("solver_log.txt");

	head_index = trail.size() - 1;
	return !trail.empty();
}

int Solver::search_heuristic() {
	// for (const int var : variables) {
	// for (int var = 1; var <= num_vars; var++) {
	// 	if (!assigned[var]) {
	// 		return var;
	// 	}
	// }
	// return 0; // no more unassigned variables

	int best_var = -1;
	double best_score = -1.0;

	// for (int var : variables) {
	for (int var = 1; var <= num_vars; var++) {
		if (!assigned[var] && vsids_scores[var] > best_score) {
			best_var = var;
			best_score = vsids_scores[var];
		}
	}

	return best_var;
}

bool Solver::clause_satisfied(const Clause &c) {
	return get_value(c.watchers[0]->literal) || get_value(c.watchers[1]->literal);
}

// bool Solver::verify_nonzero_variables() {
// 	for (int var : variables) {
// 		if (var == 0) {
// 			return false;
// 		}
// 	}
// 	return true;
// }

std::unordered_map<int, char> Solver::get_final_assignments() {
	std::unordered_map<int, char> final_assignments;
	// for (const int var : variables) {
	for (int var = 1; var <= num_vars; var++) {
		int original_var = new_to_original_var[var];
		assert(original_var > 0);

		final_assignments[original_var] = values[var];
	}
	return final_assignments;
}

bool Solver::get_value(const int literal) {
	const int var = literal < 0 ? -literal : literal;
	if (assigned[var]) {
		return values[var] == (literal > 0);
	}
	return false;
}

// processes new decisions
// return true if unit propagation creates conflict
bool Solver::unit_propagation() {
	while (head_index < trail.size()) {
		const Decision d = trail[head_index++];
		const int literal = d.literal;

		size_t i = 0;
		while (i < watches[-literal].size()) {
			Watcher& w = *watches[-literal][i];
			if (get_value(w.other->literal)) {
				i++;
				continue; // clause already satisfied--don't need to do anything
			}

			// clause not satisfied; need to reassign watched literal
			// std::cout << "reassigning literal " << literal << std::endl;
			bool reassigned = false;
			assert(w.clause_index < clauses.size() && "Clause index out of range"); // assert clause_index is valid
			const auto& clause = clauses[w.clause_index];

			for (int j = 0; j < clause.literals.size(); j++) {
				const bool val = get_value(clause.literals[j]);
				if ((!assigned[abs(clause.literals[j])] || val) && clause.literals[j] != w.other->literal && clause.literals[j] != -literal) {
					reassigned = true;
					auto w_ptr = watches[-literal][i];
					delete_watch(-literal, *w_ptr);

					w_ptr->watches_index = watches[clause.literals[j]].size();
					w_ptr->literal = clause.literals[j];
					watches[clause.literals[j]].push_back(w_ptr);
					break;
				}
			}
			if (reassigned) {
				// popped literal_watches[i], don't need to increment i
				continue;
			}

			// no more literals to watch: unit clause
			if (assigned[abs(w.other->literal)] && !get_value(w.other->literal)) {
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
			for (int literal : clause.literals) {
				bump_activity(abs(literal));
			}
			// log_decision_path("solver_log.txt");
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
        for (const int lit : clause.literals) {
            std::cout << lit << " ";
        }
        std::cout << "0\n";
    }
}

bool Solver::verify_solution() {
	auto final_assignments = get_final_assignments();
	for (const auto& literals : original_clauses) {
		bool sat = false;
		for (const int& literal : literals) {
			if ((literal > 0) == final_assignments[literal]) {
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
	// std::vector<std::shared_ptr<Watcher>>& watch_list = watches[literal];

	if (watches[literal].empty()) return;

	size_t last_index = watches[literal].size() - 1;
	if (w.watches_index >= watches[literal].size()) {
		std::cerr << "Error: w.watches_index out of bounds before deletion: "
				  << w.watches_index << " >= " << watches[literal].size() << std::endl;
		return;
	}

	if (w.watches_index != last_index) {
		std::swap(watches[literal][w.watches_index], watches[literal][last_index]);
		assert(w.watches_index < watches[literal].size());
		watches[literal][w.watches_index]->watches_index = w.watches_index;
	}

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
// void Solver::debug_print_state(int iteration) {
// #ifdef DEBUG_MODE
// 	std::cout << "========================" << iteration << std::endl;
//     std::cout << "Current Solver State:\n";
//
//     std::cout << "\nAssignments:\n";
//     for (int var = 1; var <= num_vars; var++) {
//     	if (assigned[var]) {
//     		std::cout << "x" << var << " = " << (values[var] ? "TRUE" : "FALSE") << "\n";
//     	}
//     }
//
//     std::cout << "\nTrail (Decision Order):\n";
//     for (size_t i = 0; i < trail.size(); i++) {
//         std::cout << "Level " << trail[i].decision_level << ": literal " << trail[i].literal;
//     	if (trail[i].branch == FLIPPED) {
//     		std::cout << " (branch flipped)" << "\n";
//     	} else if (trail[i].branch == PROPAGATED)
//     	std::cout << " (propagated)" << "\n";
//
//     }
//
//     std::cout << "\nClauses:\n";
//     for (size_t i = 0; i < clauses.size(); i++) {
//         const Clause* cl = clauses[i].get();
//         std::cout << "Clause " << i << ": (";
//         for (size_t j = 0; j < cl->literals.size(); j++) {
//             int lit = cl->literals[j];
//             int var = abs(lit);
//             bool val = get_value(var);
//             char assignChar = val ? 'T' : 'F';
//             std::cout << lit << "[" << assignChar << "]";
//             if (j < cl->literals.size() - 1)
//                 std::cout << " ∨ ";
//         }
//         std::cout << ") ";
//     	bool sat = clause_satisfied(*cl);
//     	std::cout << (sat ? "SAT" : "UNSAT");
//         std::cout << "\n";
//     }
// 	std::cout << "========================" << iteration << std::endl;
// #endif
// }
//
// void Solver::log_decision_path(const std::string &filename) {
// #ifdef DEBUG_MODE
//     std::ofstream log_file(filename, std::ios::app);
//     if (!log_file) {
//         std::cerr << "Error: Could not open log file." << std::endl;
//         return;
//     }
//
//     log_file << "================ DECISION PATH LOG ================" << iteration << "\n";
//
//     log_file << "\nAssignments:\n";
//     for (int var = 1; var <= num_vars; var++) {
//         if (assigned[var]) {
//             log_file << "x" << var << " = " << (values[var] ? "TRUE" : "FALSE") << "\n";
//         }
//     }
//
//     log_file << "\nTrail (Decision Path):\n";
//     for (size_t i = 0; i < trail.size(); i++) {
//         log_file << "Level " << trail[i].decision_level << ": literal " << trail[i].literal;
//         if (trail[i].branch == FLIPPED) {
//             log_file << " (branch flipped)";
//         } else if (trail[i].branch == PROPAGATED) {
//             log_file << " (propagated)";
//         }
//         log_file << "\n";
//     }
//
//     log_file << "\nClauses and Watched Literals:\n";
//     for (size_t i = 0; i < clauses.size(); i++) {
//         const Clause* cl = clauses[i].get();
//         log_file << "Clause " << i << ": (";
//         for (size_t j = 0; j < cl->literals.size(); j++) {
//             int lit = cl->literals[j];
//             int var = abs(lit);
//             bool val = get_value(var);
//             char assignChar = val ? 'T' : 'F';
//             log_file << lit << "[" << assignChar << "]";
//             if (j < cl->literals.size() - 1)
//                 log_file << " ∨ ";
//         }
//         log_file << ") ";
//
//         bool sat = clause_satisfied(*cl);
//         log_file << (sat? "SAT" : "UNSAT");
//         log_file << "\n";
//     }
//
//     log_file << "=================================================" << iteration << "\n\n";
//     log_file.close();
// #endif
// }


Solver::~Solver() {
	for (auto& clause : clauses) {
		clause.watchers.clear();
	}
	clauses.clear();
}

