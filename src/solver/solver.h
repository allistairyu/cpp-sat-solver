#ifndef SOLVER_H
#define SOLVER_H

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <unordered_set>
#include <iostream>

enum sbool : uint8_t {
	UNASSIGNED,
	TRUE,
	FALSE
};

struct Watcher {
	int clause_index; // clause being watched
	int other_literal;

	Watcher(int index, int literal) : clause_index(index), other_literal(literal) {}
};

typedef struct { // TODO: make this just a typedef without struct?
	std::vector<int> literals;
} Clause;


class Solver {
public:
	Solver() {}
	Solver(int, int);

	void add_variable(int);
	void add_clause(Clause);
	bool solve();
	bool unit_propagation();
	bool pure_literal_elimination();
	void search();
	sbool clause_satisfied(Clause);
	sbool get_value(int);
	void print_instance();

	int num_vars;
	int num_clauses;

	// variables
	std::unordered_set<int> variables;

	// clauses
	std::vector<Clause> clauses;

    // watches: literal -> clauses
	std::unordered_map<int, std::vector<Watcher>> watches;

	// queue for unit propagation
	std::queue<int> unit_queue;

	// trail: vector of assignments
	std::vector<int> trail;

	// assignments
	std::unordered_map<int, bool> assignments;
};

#endif
