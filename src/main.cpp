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
	std::unordered_map<int, char> values;
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./sat_solver <cnf file>\n";
        return 1;
    }

    std::string path = argv[1];
	std::string filename = path.substr(path.find_last_of("/\\") + 1);

    Timer watch;
    watch.start();

	Result r;

    try {
        std::unique_ptr<Solver> solver = DimacsParser::parseCNFFile(path);
    	if (!solver) {
    		watch.stop();
    		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"UNSAT\"}\n";
			return 0;
    	}
        // solver->print_instance();
		r.sat = solver->solve();
    	watch.stop();
    	std::cout << "Number of conflicts: " << solver->conflicts << std::endl;
    	std::cout << "Number of restarts: " << solver->restart_index << std::endl;
    	r.values = solver->get_final_assignments();
    	if (r.sat && !solver->verify_solution()) {
    		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"SAT\", \"Solution\": \"";
    		bool first = true;
    		for (const auto& pair : r.values) {
    			if (!first) std::cout << " ";
    			std::cout << pair.first << " " << (pair.second ? "true" : "false");
    			first = false;
    		}
    		std::cout << "\"}\n";
    		std::cout << "Solution verification failed" << std::endl;
    		return 1;
    	} else if (r.sat) {
    		std::cout << "Solution verified" << std::endl;
    	}
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

	if (r.sat) {
		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"SAT\", \"Solution\": \"";
		bool first = true;
		for (const auto& pair : r.values) {
			if (!first) std::cout << " ";
			std::cout << pair.first << " " << (pair.second ? "true" : "false");
			first = false;
		}
		std::cout << "\"}\n";
	} else {
		std::cout << std::fixed << std::setprecision(2) << "{\"Instance\": \"" << filename << "\", \"Time\": " << watch.getTime() << ", \"Result\": \"UNSAT\"}\n";
	}


    return 0;
}
