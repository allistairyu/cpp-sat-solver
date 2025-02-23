#ifndef SOLVER_H
#define SOLVER_H

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <unordered_set>
#include <iostream>
#include <functional>

enum sbool : uint8_t {
	UNASSIGNED,
	TRUE,
	FALSE
};

struct Watcher {
	size_t clause_index; // clause being watched
	int other_literal;

	Watcher(int index, int literal) : clause_index(index), other_literal(literal) {}
};

typedef struct { // TODO: make this just a typedef without struct?
	std::vector<int> literals;
	int index; // necessary?
} Clause;


class Solver {
public:
	Solver() {}
	Solver(int, int);

	void add_variable(int);
	void add_clause(std::unique_ptr<Clause>);
	bool solve();
	bool unit_propagation();
	bool pure_literal_elimination();
	void search();
	sbool clause_satisfied(const Clause&);
	sbool get_assignment(int);
	sbool get_value(int);
	int search_heuristic();
	bool verify_solution();
	void print_instance();

	int num_vars;
	int num_clauses;

	// variables
	std::unordered_set<int> variables; // TODO: make this a vector

	// clauses
	std::vector<std::unique_ptr<Clause>> clauses;

    // watches: literal -> clauses
	std::unordered_map<int, std::vector<Watcher>> watches;

	// trail: stack of assignments
	std::vector<int> trail;

	int head_index;

	// assignments
	std::unordered_map<int, bool> assignments;
};

#endif
