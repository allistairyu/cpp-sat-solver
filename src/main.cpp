#include "solver/dimacs_parser.h"
#include "solver/timer.h"
#include "solver/solver.h"
#include <iostream>
#include <unordered_map>
#include <algorithm>
#include <vector>
#include <iomanip>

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
    	if (!solver) {
    		watch.stop();
    		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"UNSAT\"}\n";
			return 0;
    	}
        solver->print_instance();
		r.sat = solver->solve();
		r.assignments = solver->assignments;
    	if (r.sat && !solver->verify_solution()) {
    		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"SAT\", \"Solution\": \"";
    		bool first = true;
    		for (auto &[variable, value] : r.assignments) {
    			if (!first) std::cout << " ";
    			std::cout << variable << " " << (value ? "true" : "false");
    			first = false;
    		}
    		std::cout << "\"}\n";
    		std::cout << "Solution verification failed" << std::endl;
    		return 1;
    	} else if (r.sat) {
    		std::cout << "Solution verified" << std::endl;
    	}
        delete solver;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
	watch.stop();

	if (r.sat) {
		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"SAT\", \"Solution\": \"";
		bool first = true;
		for (auto &[variable, value] : r.assignments) {
			if (!first) std::cout << " ";
			std::cout << variable << " " << (value ? "true" : "false");
			first = false;
		}
		std::cout << "\"}\n";
	} else {
		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"UNSAT\"}\n";
	}


    return 0;
}
