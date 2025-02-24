#ifndef SOLVER_H
#define SOLVER_H

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <unordered_set>
#include <iostream>
#include <functional>
#include <memory>

enum sbool : uint8_t {
	FALSE,
	TRUE,
	UNASSIGNED,
};

struct Watcher {
	size_t clause_index; // clause being watched
	int other_literal;

	size_t watches_index; // index in watches[lit] vector

	Watcher(const size_t index, const int literal, const size_t windex) : clause_index(index), other_literal(literal), watches_index(windex) {}
};

typedef struct { // TODO: make this just a typedef without struct?
	std::vector<int> literals;
	int index; // necessary?
	std::vector<std::shared_ptr<Watcher>> watchers;
} Clause;

struct Decision {
	int literal;
	int decision_level = 0;
	bool branch = false; // true if tried both
};


class Solver {
public:
	Solver(int, int);

	void add_variable(int);
	bool add_clause(std::unique_ptr<Clause>);
	bool solve();
	bool unit_propagation();
	bool pure_literal_elimination();
	void search();
	bool backtrack();
	sbool clause_satisfied(const Clause&);
	sbool get_assignment(int);
	sbool get_value(int);
	int search_heuristic();
	bool verify_solution();
	void delete_watch(int, Watcher&);
	void debug_print_state();

	void copy_clauses();

	void print_instance() const;
	void print_trail() const;

	int num_vars;
	int num_clauses;
	int head_index;
	int depth;

	// std::vector<bool> satisfied_clauses;

	// variables
	std::unordered_set<int> variables; // TODO: make this a vector

	std::unordered_set<int> removed_clauses;

	// clauses
	std::vector<std::unique_ptr<Clause>> clauses;

	std::vector<Clause> original_clauses;

    // watches: literal -> clauses
	std::unordered_map<int, std::vector<std::shared_ptr<Watcher>>> watches;

	// trail: stack of assignments
	std::vector<Decision> trail;

	// assignments
	std::unordered_map<int, bool> assignments;
};

#endif
