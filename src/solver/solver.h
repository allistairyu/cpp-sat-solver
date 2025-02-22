#ifndef SOLVER_H
#define SOLVER_H

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <unordered_set>
#include <iostream>
#include "solver/sat_instance.h"

struct Watcher {

};

typedef struct {
	std::vector<int> literals;
} Clause;


class Solver {
public:
	Solver(SATInstance);

	bool solve();

	// clauses
	std::vector<Clause> clauses;

    // watches: literal -> clauses
	std::unordered_map<int, Clause> watches;

	// trail: vector of assignments
	std::vector<int> trail;

	// assignments
	std::unordered_map<int, bool> assignments;
};

#endif
