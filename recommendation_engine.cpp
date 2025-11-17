#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <numeric>
#include "Algorithm.h"

using namespace std;

// Define a structure to hold the metrics for each algorithm
struct AlgorithmMetrics {
    string name;
    double avgTurnaroundTime;
    double avgResponseTime;
    int contextSwitches;
    double fairness;
    double cpuUtilization;
    double throughput;
};

// Define a structure to hold the user-defined weights
struct UserWeights {
    double avgTurnaroundTimeWeight;
    double avgResponseTimeWeight;
    double fairnessWeight;
    double throughputWeight;
};

// Normalize a "Lower is Better" metric
double normalizeLowerIsBetter(double value, double minValue, double maxValue) {
    if (maxValue == minValue) return 1.0; // Avoid division by zero
    return (maxValue - value) / (maxValue - minValue);
}

// Normalize a "Higher is Better" metric
double normalizeHigherIsBetter(double value, double minValue, double maxValue) {
    if (maxValue == minValue) return 1.0; // Avoid division by zero
    return (value - minValue) / (maxValue - minValue);
}

// Calculate the final weighted score for an algorithm
double calculateFinalScore(const AlgorithmMetrics& metrics, const UserWeights& weights,
                           const AlgorithmMetrics& minMetrics, const AlgorithmMetrics& maxMetrics) {
    double score = 0.0;

    // Normalize and weight each metric
    score += normalizeLowerIsBetter(metrics.avgTurnaroundTime, minMetrics.avgTurnaroundTime, maxMetrics.avgTurnaroundTime) * weights.avgTurnaroundTimeWeight;
    score += normalizeLowerIsBetter(metrics.avgResponseTime, minMetrics.avgResponseTime, maxMetrics.avgResponseTime) * weights.avgResponseTimeWeight;
    score += normalizeLowerIsBetter(metrics.fairness, minMetrics.fairness, maxMetrics.fairness) * weights.fairnessWeight;
    score += normalizeHigherIsBetter(metrics.throughput, minMetrics.throughput, maxMetrics.throughput) * weights.throughputWeight;

    return score;
}

// Function to calculate standard deviation for fairness
double calculateStandardDeviation(const std::vector<double>& values) {
    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }
    variance /= values.size();
    return std::sqrt(variance);
}

// Rank algorithms based on their final scores
void rankAlgorithms(const std::vector<AlgorithmMetrics>& algorithms, const UserWeights& weights) {
    // Find the min and max values for each metric
    AlgorithmMetrics minMetrics = algorithms[0];
    AlgorithmMetrics maxMetrics = algorithms[0];

    for (const auto& algo : algorithms) {
        minMetrics.avgTurnaroundTime = std::min(minMetrics.avgTurnaroundTime, algo.avgTurnaroundTime);
        maxMetrics.avgTurnaroundTime = std::max(maxMetrics.avgTurnaroundTime, algo.avgTurnaroundTime);

        minMetrics.avgResponseTime = std::min(minMetrics.avgResponseTime, algo.avgResponseTime);
        maxMetrics.avgResponseTime = std::max(maxMetrics.avgResponseTime, algo.avgResponseTime);

        minMetrics.fairness = std::min(minMetrics.fairness, algo.fairness);
        maxMetrics.fairness = std::max(maxMetrics.fairness, algo.fairness);

        minMetrics.throughput = std::min(minMetrics.throughput, algo.throughput);
        maxMetrics.throughput = std::max(maxMetrics.throughput, algo.throughput);
    }

    // Calculate the final score for each algorithm
    std::vector<std::pair<std::string, double>> scores;
    for (const auto& algo : algorithms) {
        double finalScore = calculateFinalScore(algo, weights, minMetrics, maxMetrics);
        scores.emplace_back(algo.name, finalScore);
    }

    // Sort algorithms by their final scores in descending order
    std::sort(scores.begin(), scores.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    // Output the ranked list with contextSwitches and cpuUtilization
    std::cout << "\nRanked Algorithms:\n";
    for (size_t i = 0; i < scores.size(); ++i) {
        // Find the matching algorithm by name
        const AlgorithmMetrics* matchedAlgo = nullptr;
        for (const auto& algo : algorithms) {
            if (algo.name == scores[i].first) {
                matchedAlgo = &algo;
                break;
            }
        }
        
        if (matchedAlgo) {
            std::cout << i + 1 << ". " << scores[i].first << " - Score: " << scores[i].second
                      << ", Context Switches: " << matchedAlgo->contextSwitches
                      << ", CPU Utilization: " << matchedAlgo->cpuUtilization << "%\n";
        }
    }
}

// Renamed main function to avoid redefinition
int recommendation_main() {
    // Example algorithms and their metrics
    vector<AlgorithmMetrics> algorithms = {
        {"FCFS", 10.0, 2.0, 3, 1.5, 80.0, 10.0},
        {"SJF", 8.0, 1.5, 2, 1.2, 85.0, 12.0},
        {"RR", 12.0, 3.0, 4, 2.0, 75.0, 9.0}
    };

    // Example user-defined weights
    UserWeights weights = {0.2, 0.2, 0.1, 0.1};

    // Rank and recommend algorithms
    rankAlgorithms(algorithms, weights);

    return 0;
}

// Function to collect metrics from an Algorithm instance
AlgorithmMetrics collectMetrics(Algorithm* algo) {
    algo->calculateCpuUtilization();
    algo->calculateThroughput();
    algo->calculateContextSwitches();

    return {
        algo->getName(),
        algo->calculateAverageTurnaroundTime(),
        algo->calculateAverageResponseTime(),
        algo->getContextSwitches(),
        algo->calculateFairness(),
        algo->getCpuUtilization(),
        algo->getThroughput()
    };
}