#include "src/Algorithms.h"
#include "parser.h"
#include "src/FB2iAlgorithm.h"
#include "src/AgingAlgorithm.h"
#include "recommendation_engine.cpp"

int main() {
    parse();

    vector<Process> processList;
    for (const auto& tuple : processesWithIO) {
        Process p;
        p.name = get<0>(tuple);
        p.arrivalTime = get<1>(tuple);
        p.serviceTime = get<2>(tuple);
        
        // Convert I/O bursts from parser format to Process format
        for (const auto& ioPair : get<3>(tuple)) {
            IOBurst io;
            io.startTime = ioPair.first;
            io.duration = ioPair.second;
            p.ioBursts.push_back(io);
        }
        
        processList.push_back(p);
    }

    vector<Algorithm*> algorithms;
    for (const auto& algo : ::algorithms) {
        switch (algo.first) {
        case '1':
            algorithms.push_back(new FCFSAlgorithm(processList, last_instant));
            break;
        case '2':
            algorithms.push_back(new RRAlgorithm(processList, last_instant, algo.second));
            break;
        case '3':
            algorithms.push_back(new SPNAlgorithm(processList, last_instant));
            break;
        case '4':
            algorithms.push_back(new SRTAlgorithm(processList, last_instant));
            break;
        case '5':
            algorithms.push_back(new HRRNAlgorithm(processList, last_instant));
            break;
        case '6':
            algorithms.push_back(new FB1Algorithm(processList, last_instant));
            break;
        case '7':
            algorithms.push_back(new FB2iAlgorithm(processList, last_instant));
            break;
        case '8':
            algorithms.push_back(new AgingAlgorithm(processList, last_instant));
            break;
        default:
            cerr << "Unknown algorithm ID: " << algo.first << endl;
            break;
        }
    }

    // Execute algorithms and display results based on operation mode
    for (auto* algorithm : algorithms) {
        algorithm->execute();
        
        if (operation == "trace") {
            // Trace mode: show algorithm name and timeline
            cout << algorithm->getName();
            // Pad algorithm name
            for (int i = algorithm->getName().length(); i < 6; i++)
                cout << " ";
            algorithm->displayTimeline();
            cout << "\n";
        }
        else if (operation == "stats") {
            // Stats mode: show statistics table
            algorithm->displayStats();
            cout << "\n";
        }
    }

    // Only run analysis and recommendations if operation is "ANALYSIS"
    if (operation == "ANALYSIS") {
        // Collect metrics from all algorithms
        std::vector<AlgorithmMetrics> metrics;
        for (auto* algorithm : algorithms) {
            metrics.push_back(collectMetrics(algorithm));
        }

        // Get user-defined weights from parser
        UserWeights userWeights = {0.25, 0.25, 0.25, 0.25}; // default equal weights
        
        // Override with parsed weights if available
        if (weights.count("avgTurnaroundTime"))
            userWeights.avgTurnaroundTimeWeight = weights["avgTurnaroundTime"];
        if (weights.count("avgResponseTime"))
            userWeights.avgResponseTimeWeight = weights["avgResponseTime"];
        if (weights.count("fairness"))
            userWeights.fairnessWeight = weights["fairness"];
        if (weights.count("throughput"))
            userWeights.throughputWeight = weights["throughput"];

        // Rank and recommend algorithms
        rankAlgorithms(metrics, userWeights);
    }
    
    // Clean up memory
    for (auto* algorithm : algorithms) {
        delete algorithm;
    }

    return 0;
}

// Added a placeholder definition for updateContextSwitches
void updateContextSwitches(int processIndex, int previousProcess) {
    // Placeholder implementation
    if (processIndex != previousProcess) {
        // Increment context switches or perform necessary actions
    }
}