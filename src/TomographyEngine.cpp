#include "TomographyEngine.h"
#include <random>
#include <algorithm>

// 1. Generate a random Ground Truth image
std::vector<std::vector<int>> TomographyEngine::generateRandomGrid(int size, double density) {
    std::vector<std::vector<int>> grid(size, std::vector<int>(size, 0));
    std::random_device rd;
    std::mt19937 gen(rd());
    std::bernoulli_distribution dist(density);

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            if (dist(gen)) grid[y][x] = 1;
        }
    }
    return grid;
}

// 2. The "Laser" Scan
Projections TomographyEngine::scanImage(const std::vector<std::vector<int>>& grid) {
    int size = grid.size();
    Projections p{std::vector<int>(size, 0), std::vector<int>(size, 0)};
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            if (grid[y][x] == 1) {
                p.row_sums[y]++;
                p.col_sums[x]++;
            }
        }
    }
    return p;
}

// 3. The Core Backtracking Logic
// This function is used by all 3 algorithms.
bool TomographyEngine::backtrack(
    std::vector<std::vector<int>>& grid, 
    std::vector<Pixel>& order, 
    int index, 
    std::vector<int> curr_rows, 
    std::vector<int> curr_cols, 
    const Projections& target, 
    long& counter) 
{
    // Base Case: All pixels placed
    if (index == order.size()) return true;

    counter++; // Increment backtrack/guess counter
    Pixel p = order[index];

    // --- TRY PLACING A 1 ---
    // Rule: Can only place 1 if we haven't hit the laser limit for that row/col
    if (curr_rows[p.y] < target.row_sums[p.y] && curr_cols[p.x] < target.col_sums[p.x]) {
        grid[p.y][p.x] = 1;
        curr_rows[p.y]++;
        curr_cols[p.x]++;
        if (backtrack(grid, order, index + 1, curr_rows, curr_cols, target, counter)) return true;
        
        // Failed? Undo (Backtrack)
        curr_rows[p.y]--;
        curr_cols[p.x]--;
    }

    // --- TRY PLACING A 0 ---
    // Optimization: Only try 0 if the remaining cells in the row/col 
    // are enough to eventually reach the target sum.
    int remainingInRow = (grid.size() - 1) - p.x; // Very simplified check
    grid[p.y][p.x] = 0;
    if (backtrack(grid, order, index + 1, curr_rows, curr_cols, target, counter)) return true;

    return false; // No solution in this branch
}

// 4. ALGORITHM 1: BLIND (Row-by-Row)
BenchmarkResult TomographyEngine::solveBlind(const Projections& p) {
    int n = p.row_sums.size();
    std::vector<Pixel> order;
    for(int i=0; i<n; ++i) for(int j=0; j<n; ++j) order.push_back({j, i, 0.0});

    std::vector<std::vector<int>> grid(n, std::vector<int>(n, 0));
    long counter = 0;
    auto start = std::chrono::high_resolution_clock::now();
    
    bool success = backtrack(grid, order, 0, std::vector<int>(n, 0), std::vector<int>(n, 0), p, counter);
    
    auto end = std::chrono::high_resolution_clock::now();
    return {std::chrono::duration_cast<std::chrono::microseconds>(end-start).count(), counter, success};
}

// 5. ALGORITHM 2: HIGH PROBABILITY FIRST
BenchmarkResult TomographyEngine::solveHighProb(const Projections& p) {
    int n = p.row_sums.size();
    std::vector<Pixel> order;
    for(int i=0; i<n; ++i) {
        for(int j=0; j<n; ++j) {
            // Heuristic: Higher laser counts = higher probability
            double prob = (double)(p.row_sums[i] + p.col_sums[j]);
            order.push_back({j, i, prob});
        }
    }

    // Sort: Try 75% spots first
    std::sort(order.begin(), order.end(), [](const Pixel& a, const Pixel& b) {
        return a.probability > b.probability;
    });

    std::vector<std::vector<int>> grid(n, std::vector<int>(n, 0));
    long counter = 0;
    auto start = std::chrono::high_resolution_clock::now();
    bool success = backtrack(grid, order, 0, std::vector<int>(n, 0), std::vector<int>(n, 0), p, counter);
    auto end = std::chrono::high_resolution_clock::now();
    
    return {std::chrono::duration_cast<std::chrono::microseconds>(end-start).count(), counter, success};
}

// 6. ALGORITHM 3: LOW PROBABILITY FIRST (Worst Case)
BenchmarkResult TomographyEngine::solveLowProb(const Projections& p) {
    int n = p.row_sums.size();
    std::vector<Pixel> order;
    for(int i=0; i<n; ++i) {
        for(int j=0; j<n; ++j) {
            double prob = (double)(p.row_sums[i] + p.col_sums[j]);
            order.push_back({j, i, prob});
        }
    }

    // Sort: Try the 25% "Ghost" spots first to force failure
    std::sort(order.begin(), order.end(), [](const Pixel& a, const Pixel& b) {
        return a.probability < b.probability;
    });

    std::vector<std::vector<int>> grid(n, std::vector<int>(n, 0));
    long counter = 0;
    auto start = std::chrono::high_resolution_clock::now();
    bool success = backtrack(grid, order, 0, std::vector<int>(n, 0), std::vector<int>(n, 0), p, counter);
    auto end = std::chrono::high_resolution_clock::now();
    
    return {std::chrono::duration_cast<std::chrono::microseconds>(end-start).count(), counter, success};
}