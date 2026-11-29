#include "solver.h"
#include <cassert>
#include <fstream>

Solver::Solver(const int vars, const int clauses) :
	num_vars(vars), original_num_vars(vars), num_clauses(clauses),
	head_index(0), depth(0), watches(2 * (vars + 1)),
	assigned(vars + 1), values(vars + 1), saved_phase(vars + 1, 1),
	rng(42), initial_assigned(vars + 1),
	initial_values(vars + 1), vsids_scores(vars + 1)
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
		const auto w1 = std::make_shared<Watcher>(clauses.size(), watches[lit1].size());
		const auto w2 = std::make_shared<Watcher>(clauses.size(), watches[lit2].size());
		w1->other = w2.get();
		w2->other = w1.get();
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

// main solve function
bool Solver::solve() {
	initial_values = values;
	initial_assigned = assigned;
	initial_trail = trail;

	while (true) {
		iteration++;
		// debug_print_state(iteration);
		if (unit_propagation()) {
			// conflict; need to backtrack
			if (!backtrack()) {
				return false;
			}
			conflicts++;
			if (conflicts % 100 == 0) {
				decay_activities();
			}
			// if (check_restart()) {
			// 	restart();
			// 	restart_index++;
			// }
		} else {
			// propagation finished without conflict; with watched literals, having no
			// unassigned variable left means every clause is satisfied
			const int lit = search_heuristic();
			if (lit <= 0) {
				return true;
			}
			// phase saving: reuse the variable's last value instead of always trying true
			const int var = lit;
			const int dec = saved_phase[var] ? var : -var;
			assigned[var] = true;
			values[var] = dec > 0;
			Decision d;
			d.literal = dec;
			d.decision_level = depth;
			trail.push_back(d);
			depth++;
			// log_decision_path("solver_log.txt");
		}
	}
}

// backtrack as much as needed
bool Solver::backtrack() {
	// backtrack until we can flip decision
	while (!trail.empty()) {
		Decision& d = trail.back();
		if (d.branch == INITIAL) {
			// flip decision
			d.branch = FLIPPED;
			d.literal = -d.literal;
			values[abs(d.literal)] = d.literal > 0;
			break;
		} else {
			saved_phase[abs(d.literal)] = d.literal > 0;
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

// find highest-scoring variable in VSIDS score table
int Solver::search_heuristic() {
	int best_var = -1;
	double best_score = -1.0;

	for (int var = 1; var <= num_vars; var++) {
		if (!assigned[var] && vsids_scores[var] > best_score) {
			best_var = var;
			best_score = vsids_scores[var];
		}
	}

	return best_var;
}

// check if clause satisfied using watched literals
bool Solver::clause_satisfied(const Clause &c) {
	return get_value(c.watchers[0]->literal) || get_value(c.watchers[1]->literal);
}

// translate assignments back to original variables
std::unordered_map<int, char> Solver::get_final_assignments() {
	std::unordered_map<int, char> final_assignments;
	// variables that appear in no clause can take any value; report them as false
	for (int var = 1; var <= original_num_vars; var++) {
		final_assignments[var] = false;
	}
	for (int var = 1; var <= num_vars; var++) {
		int original_var = new_to_original_var[var];
		assert(original_var > 0);

		final_assignments[original_var] = values[var];
	}
	return final_assignments;
}

// evaluate a literal's value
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
			bool reassigned = false;
			assert(w.clause_index < clauses.size() && "Clause index out of range"); // assert clause_index is valid
			auto& clause = clauses[w.clause_index];
			auto& lits = clause.literals;

			// the two watched literals always sit at lits[0] and lits[1],
			// so the search for a replacement starts at index 2
			const int pos = (lits[0] == -literal) ? 0 : 1;
			assert(lits[pos] == -literal && lits[1 - pos] == w.other->literal);
			for (size_t j = 2; j < lits.size(); j++) {
				const int cand = lits[j];
				if (!assigned[abs(cand)] || get_value(cand)) {
					reassigned = true;
					// move (not copy) the shared_ptr out to skip refcount updates;
					// delete_watch then pops the empty slot
					std::shared_ptr<Watcher> w_ptr = std::move(watches[-literal][i]);
					delete_watch(-literal, *w_ptr);

					w_ptr->watches_index = watches[cand].size();
					w_ptr->literal = cand;
					watches[cand].push_back(std::move(w_ptr));
					std::swap(lits[pos], lits[j]);
					break;
				}
			}
			if (reassigned) {
				// popped literal_watches[i], don't need to increment i
				continue;
			}

			// no more literals to watch: unit clause
			if (assigned[abs(w.other->literal)] && !get_value(w.other->literal)) {
				// conflict: bump the variables of the falsified clause
				for (const int lit : clause.literals) {
					bump_activity(abs(lit));
				}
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
			// log_decision_path("solver_log.txt");
		}
	}
	return false;
}

// increase VSIDS score
void Solver::bump_activity(int var) {
	vsids_scores[var] += bump_amount;
	if (vsids_scores[var] > 1e100) {
		// rescale everything to avoid overflow; relative order is unchanged
		for (double &score : vsids_scores) {
			score *= 1e-100;
		}
		bump_amount *= 1e-100;
	}
}

// decay current scores: instead of shrinking every score (O(n)),
// grow future bumps, which has the same effect on relative order
void Solver::decay_activities() {
	bump_amount /= decay_factor;
}

// check if restart threshold met
bool Solver::check_restart() {
	int restart_threshold = pow(growth_factor, restart_index) * base_conflict_limit;
	if (conflicts >= restart_threshold) {
		restart_index++;
		conflicts = 0;
		return true;
	}
	return false;
}

// reset all progress
void Solver::restart() {
	values = initial_values;
	assigned = initial_assigned;
	trail = initial_trail;
	head_index = 0; // re-propagate every initial unit, not just the last one
	depth = 0;
}

// verify that final assignments solve the original clauses
bool Solver::verify_solution() {
	auto final_assignments = get_final_assignments();
	for (const auto& literals : original_clauses) {
		bool sat = false;
		for (const int& literal : literals) {
			const auto it = final_assignments.find(abs(literal));
			if (it != final_assignments.end() && (literal > 0) == static_cast<bool>(it->second)) {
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

// remove watcher from its current list
// TODO: implement lazy deletes
void Solver::delete_watch(const int literal, Watcher &w) {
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

Solver::~Solver() {
	for (auto& clause : clauses) {
		clause.watchers.clear();
	}
	clauses.clear();
}