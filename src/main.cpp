#include "solver/dimacs_parser.h"
#include "solver/timer.h"
#include "solver/solver.h"
#include <iostream>
#include <unordered_map>
#include <algorithm>
#include <vector>

struct Result {
	bool sat;
	std::unordered_map<int, bool> assignments;
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./sat_solver <cnf file>\n";
        return 1;
    }

    std::string filename = argv[1];

    Timer watch;
    watch.start();

	Result r;

    try {
        Solver* solver = DimacsParser::parseCNFFile(filename);
        solver->print_instance();
		r.sat = solver->solve();
		r.assignments = solver->assignments;
        delete solver;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
	

    watch.stop();
    std::cout << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"--\"}\n";

    return 0;
}
