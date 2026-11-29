#include "dimacs_parser.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

// read the whole file into memory in one go
std::string read_file(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Error: Cannot open DIMACS file: " + filename);
    }
    file.seekg(0, std::ios::end);
    std::string buf(static_cast<size_t>(file.tellg()), '\0');
    file.seekg(0, std::ios::beg);
    file.read(&buf[0], buf.size());
    return buf;
}

inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

inline void skip_line(const char*& p, const char* end) {
    while (p < end && *p != '\n') p++;
}

// parse a (possibly negative) integer; p must point at a digit or sign
inline int parse_int(const char*& p, const char* end) {
    bool neg = false;
    if (*p == '-') { neg = true; p++; }
    else if (*p == '+') { p++; }
    if (p >= end || *p < '0' || *p > '9') {
        throw std::runtime_error("Error: Unexpected character in DIMACS file");
    }
    int v = 0;
    while (p < end && *p >= '0' && *p <= '9') {
        v = v * 10 + (*p - '0');
        p++;
    }
    return neg ? -v : v;
}

} // namespace

std::unique_ptr<Solver> DimacsParser::parseCNFFile(const std::string& filename) {
    const std::string buf = read_file(filename);
    const char* p = buf.data();
    const char* end = p + buf.size();

    std::unique_ptr<Solver> solver;
    int cur_variable = 1;

    // renumbering tables indexed by variable (grown if the header undercounts)
    std::vector<int> original_to_new_var(1, 0);
    std::vector<int> new_to_original_var(1, 0);
    // sign_count[2*v] = positive occurrences of new var v, [2*v+1] = negative
    std::vector<int> sign_count(2, 0);
    // seen_stamp[2*v(+1)] == current clause number if that original literal was
    // already seen in this clause; replaces a per-clause unordered_set
    std::vector<int> seen_stamp(2, -1);

    // all clauses, flattened: original (deduplicated) literals + start offsets
    std::vector<int> lits;
    std::vector<size_t> starts;
    // tautology[k]: clause k contains both x and -x, so it is always satisfied
    std::vector<char> tautology;

    auto ensure_var = [&](int var) {
        if (var >= static_cast<int>(original_to_new_var.size())) {
            original_to_new_var.resize(var + 1, 0);
            seen_stamp.resize(2 * (static_cast<size_t>(var) + 1), -1);
        }
    };

    bool in_clause = false;
    bool taut_current = false;
    int clause_no = 0;

    while (p < end) {
        const char c = *p;
        if (is_space(c)) { p++; continue; }
        if (c == 'c') { skip_line(p, end); continue; }
        if (c == '%') break; // SATLIB end marker; the trailing "0" is not a clause
        if (c == 'p') {
            p++;
            while (p < end && (*p == ' ' || *p == '\t')) p++;
            if (end - p < 3 || std::string(p, 3) != "cnf") {
                throw std::runtime_error("Error: Invalid problem line format");
            }
            p += 3;
            while (p < end && (*p == ' ' || *p == '\t')) p++;
            const int numVars = parse_int(p, end);
            while (p < end && (*p == ' ' || *p == '\t')) p++;
            const int numClauses = parse_int(p, end);
            solver = std::make_unique<Solver>(numVars, numClauses);
            ensure_var(numVars);
            lits.reserve(static_cast<size_t>(numClauses) * 3);
            starts.reserve(static_cast<size_t>(numClauses) + 1);
            skip_line(p, end);
            continue;
        }

        if (!solver) {
            throw std::runtime_error("Error: DIMACS file does not have a problem line");
        }

        const int literal = parse_int(p, end);
        if (!in_clause) {
            starts.push_back(lits.size());
            in_clause = true;
        }
        if (literal == 0) {
            tautology.push_back(taut_current);
            taut_current = false;
            in_clause = false;
            clause_no++;
            continue;
        }

        const int var = literal < 0 ? -literal : literal;
        ensure_var(var);
        const size_t key = 2 * static_cast<size_t>(var) + (literal < 0);
        if (seen_stamp[key] == clause_no) continue; // duplicate literal in clause
        seen_stamp[key] = clause_no;
        if (seen_stamp[key ^ 1] == clause_no) {
            taut_current = true;
        }

        if (original_to_new_var[var] == 0) {
            original_to_new_var[var] = cur_variable;
            new_to_original_var.push_back(var);
            sign_count.push_back(0);
            sign_count.push_back(0);
            cur_variable++;
        }
        sign_count[2 * original_to_new_var[var] + (literal < 0)]++;
        lits.push_back(literal);
    }
    if (in_clause) { // last clause had no terminating 0
        tautology.push_back(taut_current);
        clause_no++;
    }
    starts.push_back(lits.size());

    if (!solver) {
        throw std::runtime_error("Error: DIMACS file does not have a problem line");
    }

    // pure literal elimination
    std::vector<char> pure(cur_variable, 0);
    for (int new_var = 1; new_var < cur_variable; new_var++) {
        const int pos = sign_count[2 * new_var];
        const int neg = sign_count[2 * new_var + 1];
        if (pos == 0 || neg == 0) {
            pure[new_var] = 1;
            solver->assigned[new_var] = 1;
            solver->values[new_var] = pos > 0;
            Decision d;
            d.literal = (pos > 0) ? new_var : -new_var;
            d.branch = PROPAGATED;
            solver->trail.push_back(d);
        }
    }

    solver->original_clauses.reserve(clause_no);
    for (int k = 0; k < clause_no; k++) {
        const int* first = lits.data() + starts[k];
        const int* last = lits.data() + starts[k + 1];
        solver->original_clauses.emplace_back(first, last);
        if (tautology[k]) {
            continue; // always satisfied; no need to give it to the solver
        }

        bool contains_pure_literal = false;
        Clause temp_clause;
        temp_clause.literals.reserve(last - first);
        for (const int* q = first; q != last; q++) {
            const int new_var = original_to_new_var[*q < 0 ? -*q : *q];
            if (pure[new_var]) {
                contains_pure_literal = true;
                break;
            }
            temp_clause.literals.push_back(*q > 0 ? new_var : -new_var);
        }
        if (contains_pure_literal) {
            continue;
        }

        // empty clause or conflicting units
        if (!solver->add_clause(temp_clause)) {
            return nullptr;
        }
    }

    for (int new_var = 1; new_var < cur_variable; new_var++) {
        const int orig = new_to_original_var[new_var];
        solver->original_to_new_var[orig] = new_var;
        solver->new_to_original_var[new_var] = orig;
    }
    solver->num_vars = cur_variable - 1;

    return solver;
}
