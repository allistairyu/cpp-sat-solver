import sys

def parse_dimacs(filename):
    """Reads a DIMACS CNF file and returns a list of clauses."""
    clauses = []
    with open(filename, 'r') as f:
        for line in f:
            if line.startswith('c') or line.startswith('p'):
                continue  # Skip comments and problem lines
            literals = list(map(int, line.strip().split()))
            if literals[-1] == 0:
                literals.pop()  # Remove the trailing 0
            clauses.append(literals)
    return clauses

def parse_solution(solution_str):
    """Parses a solution string into a dictionary {variable: True/False}."""
    tokens = solution_str.split()
    if len(tokens) % 2 != 0:
        raise ValueError("Invalid solution format")

    solution = {}
    for i in range(0, len(tokens), 2):
        var = int(tokens[i])
        value = tokens[i+1].lower() == "true"  # Convert "true"/"false" to boolean
        solution[var] = value
    return solution

def is_clause_satisfied(clause, solution):
    """Checks if at least one literal in the clause is satisfied."""
    for literal in clause:
        var = abs(literal)
        if var in solution:
            assigned_value = solution[var]
            if (literal > 0 and assigned_value) or (literal < 0 and not assigned_value):
                return True  # Clause is satisfied
    return False  # No literal is satisfied

def verify_solution(dimacs_file, solution_str):
    """Verifies if the given solution satisfies all clauses in the DIMACS CNF file."""
    clauses = parse_dimacs(dimacs_file)
    solution = parse_solution(solution_str)

    for clause in clauses:
        if not is_clause_satisfied(clause, solution):
            print("❌ Solution is incorrect: Some clauses are unsatisfied.")
            return False

    print("✅ Solution is correct: All clauses are satisfied.")
    return True

# Example usage
if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python verify_sat.py <dimacs_file> '<solution_string>'")
        sys.exit(1)

    dimacs_filename = sys.argv[1]
    solution_string = sys.argv[2]

    verify_solution(dimacs_filename, solution_string)
