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

struct Watcher {
	size_t clause_index; // clause being watched
	int literal;
	std::shared_ptr<Watcher> other;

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

	int add_variable(const int);
	bool add_clause(Clause&);
	bool solve();
	bool unit_propagation();
	bool pure_literal_elimination();
	void search();
	bool backtrack();
	bool clause_satisfied(const Clause&);
	bool get_value(int);
	int search_heuristic();
	bool verify_solution();
	void delete_watch(int, Watcher&);
	void debug_print_state(int);
	void log_decision_path(const std::string &filename);

	std::unordered_map<int, char> get_final_assignments();

	void eliminate_pure_literals();

	bool check_restart();
	void restart();

	int conflicts = 0;
	int base_conflict_limit = 1000;
	int last_restart_conflict = 0;
	double growth_factor = 10;
	int restart_index = 0;
	int excessive_restart_threshold = 5000;
	std::uniform_int_distribution<int> noise;

	void print_instance() const;
	void print_trail() const;

	int num_vars;
	int num_clauses;
	int head_index = 0;
	int depth = 0;
	int iteration = 0;

	std::vector<char> values;
	std::vector<char> assigned;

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


	void bump_activity(int);
	void decay_activities();
	// std::unordered_map<int, double> vsids_scores;
	std::vector<double> vsids_scores;
	double decay_factor = 0.95;
	double bump_amount = 1.0;


	std::default_random_engine rng;
};

#endif
