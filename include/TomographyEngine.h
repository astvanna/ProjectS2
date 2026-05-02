#ifndef TOMOGRAPHYENGINE_H
#define TOMOGRAPHYENGINE_H

#include <vector>
#include <chrono>

// Holds the "Laser" counts for the X and Y axes
struct Projections {
    std::vector<int> row_sums;
    std::vector<int> col_sums;
};

// Represents a single coordinate and its calculated probability
struct Pixel {
    int x;
    int y;
    double probability;
};

// Data returned after a benchmark run
struct BenchmarkResult {
    long long time_us; // Execution time in microseconds
    long backtracks;   // Number of times the algorithm guessed wrong
    bool solved;       // Whether a valid solution was found
};

class TomographyEngine {
public:
    // --- Utilities ---
    
    // Creates a random black and white grid
    static std::vector<std::vector<int>> generateRandomGrid(int size, double density);
    
    // Acts as the laser system to create the row/column counts
    static Projections scanImage(const std::vector<std::vector<int>>& grid);

    // --- The 3 Algorithms for your Comparison ---
    
    // 1. Systematic row-by-row search
    BenchmarkResult solveBlind(const Projections& p);
    
    // 2. Starts with high-probability pixels (Smart)
    BenchmarkResult solveHighProb(const Projections& p);
    
    // 3. Starts with low-probability pixels (Stress test)
    BenchmarkResult solveLowProb(const Projections& p);

private:
    // The recursive backtracking function shared by all 3 algorithms
    bool backtrack(
        std::vector<std::vector<int>>& grid, 
        std::vector<Pixel>& order, 
        int index, 
        std::vector<int> curr_rows, 
        std::vector<int> curr_cols, 
        const Projections& target, 
        long& counter
    );
};

#endif // TOMOGRAPHYENGINE_H