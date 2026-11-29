#ifndef SOLVER_H
#define SOLVER_H

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <unordered_set>
#include <iostream>
#include <functional>
#include <memory>
#include <bitset>
#include <cassert>
#include <random>
#include <cmath>

struct Watcher {
	size_t clause_index; // clause being watched
	int literal;
	Watcher* other = nullptr; // non-owning: partner is owned by the clause (a shared_ptr here formed a cycle and leaked)

	size_t watches_index; // index in watches[lit] vector

	Watcher(const size_t index, const size_t windex) : clause_index(index), watches_index(windex) {}
};

struct WatchMap {
	WatchMap(int size) : watches(size) {}
	std::vector<std::vector<std::shared_ptr<Watcher>>> watches;

	std::vector<std::shared_ptr<Watcher>>& operator[](int literal) {
		assert(literal != 0);
		int index = (literal > 0) ? literal * 2 - 1 : literal * -2;
		assert(index >= 0 && index < watches.size());
		return watches[index];
	}
};

struct Clause {
	std::vector<int> literals;
	int index;
	std::vector<std::shared_ptr<Watcher>> watchers;
	Clause() : index(-1) {}
};

enum DecisionType : uint8_t {
	INITIAL, // have tried one assignment
	FLIPPED, // have tried both assignments
	PROPAGATED // result of propagation
};

struct Decision {
	int literal = 0;
	int decision_level = 0;
	DecisionType branch = INITIAL;
};


class Solver {
public:
	Solver(int, int);
	~Solver();

	bool add_clause(Clause&);
	bool solve();
	bool unit_propagation();
	bool backtrack();
	bool clause_satisfied(const Clause&);
	bool get_value(int);
	int search_heuristic();
	bool verify_solution();
	void delete_watch(int, Watcher&);
	void debug_print_state(int);
	std::unordered_map<int, char> get_final_assignments();
	bool check_restart();
	void restart();
	void print_trail() const;

	int conflicts = 0;
	int base_conflict_limit = 1000;
	double growth_factor = 10;
	int restart_index = 0;

	int num_vars;
	int original_num_vars; // variable count from the 'p cnf' header
	int num_clauses;
	int head_index = 0;
	int depth = 0;
	int iteration = 0;

	std::vector<char> values;
	std::vector<char> assigned;
	std::vector<char> saved_phase; // last value each variable held (phase saving)

	// initial state for restarts
	std::vector<char> initial_values;
	std::vector<char> initial_assigned;
	std::vector<Decision> initial_trail;

	// variables
	std::unordered_map<int, int> original_to_new_var;
	std::unordered_map<int, int> new_to_original_var;

	std::vector<int> variables;

	// clauses
	std::vector<Clause>clauses;
	std::vector<std::vector<int>> original_clauses;

    // watches: literal -> clauses
	WatchMap watches;

	// trail: stack of assignments
	std::vector<Decision> trail;

	// VSIDS heuristic
	void bump_activity(int);
	void decay_activities();
	std::vector<double> vsids_scores;
	double decay_factor = 0.95;
	double bump_amount = 1.0;

	// rng for shuffling variables if restarts are enabled
	std::default_random_engine rng;
};

#endif
