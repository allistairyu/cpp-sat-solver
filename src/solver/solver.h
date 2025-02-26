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
	bool add_clause(std::unique_ptr<Clause>);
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

	void remap_assignments();
	void copy_clauses();

	void print_instance() const;
	void print_trail() const;

	int num_vars;
	int num_clauses;
	int head_index = 0;
	int depth = 0;
	int iteration = 0;

	// std::bitset<20000> values; // TODO: eventually map everything to bitset of size num_vars
	// std::bitset<20000> assigned;
	std::vector<char> values;
	std::vector<char> assigned;

	std::unordered_map<int, bool> final_assignments;

	// variables
	// std::unordered_set<int> unique_variables;
	std::unordered_map<int, int> unique_variables;
	std::vector<int> unique_variables_reverse;
	std::vector<int> variables;

	// clauses
	std::vector<std::unique_ptr<Clause>> clauses;

	std::vector<Clause> original_clauses;

    // watches: literal -> clauses
	// std::unordered_map<int, std::vector<std::shared_ptr<Watcher>>> watches; // TODO: eventually make this a vector
	WatchMap watches;

	// trail: stack of assignments
	std::vector<Decision> trail;
};

#endif
