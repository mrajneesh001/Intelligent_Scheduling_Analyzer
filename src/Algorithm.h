#ifndef ALGORITHM_H
#define ALGORITHM_H

#include <vector>
#include <string>
#include <unordered_map>
#include <iostream>
#include <numeric>
#include <cmath>
#include <algorithm>
#include <tuple>

using namespace std;

// Define a structure for I/O bursts
struct IOBurst {
    int startTime;  // Time when I/O starts (relative to process start)
    int duration;   // Duration of I/O
};

// Define a structure for processes
struct Process {
    string name;
    int arrivalTime = 0;
    int serviceTime = 0;
    int finishTime = 0;
    int turnaroundTime = 0;
    int waitingTime = 0;
    int responseTime = 0;
    vector<IOBurst> ioBursts;  // List of I/O bursts for this process
};

// Base class for all scheduling algorithms
class Algorithm {
protected:
    string name; // Name of the algorithm
    vector<Process> processes; // List of processes
    vector<vector<char>> timeline; // Execution timeline
    double cpuUtilization = 0.0; // CPU utilization
    double throughput = 0.0; // Throughput
    int contextSwitches = 0; // Add context switches member
    unordered_map<string, int> processToIndex; // Map process name to index

public:
    Algorithm(const string& algoName, const vector<Process>& procList, int timelineLength)
        : name(algoName), processes(procList), timeline(timelineLength, vector<char>(procList.size(), ' ')) {
        // Build processToIndex map
        for (size_t i = 0; i < processes.size(); ++i) {
            processToIndex[processes[i].name] = i;
        }
    }

    virtual ~Algorithm() {}

    // Pure virtual method to execute the scheduling algorithm
    virtual void execute() = 0;

    // Utility method to calculate average turnaround time
    double calculateAverageTurnaroundTime() {
        double totalTurnaround = 0.0;
        for (const auto& process : processes) {
            totalTurnaround += process.turnaroundTime;
        }
        return totalTurnaround / processes.size();
    }

    // Utility method to calculate average response time
    double calculateAverageResponseTime() {
        double totalResponse = 0.0;
        for (const auto& process : processes) {
            totalResponse += process.responseTime;
        }
        return totalResponse / processes.size();
    }

    // Utility method to calculate fairness (standard deviation of waiting times)
    double calculateFairness() {
        vector<int> waitingTimes;
        for (const auto& process : processes) {
            waitingTimes.push_back(process.waitingTime);
        }
        double mean = accumulate(waitingTimes.begin(), waitingTimes.end(), 0.0) / waitingTimes.size();
        double variance = 0.0;
        for (int wt : waitingTimes) {
            variance += (wt - mean) * (wt - mean);
        }
        variance /= waitingTimes.size();
        return sqrt(variance);
    }

    // Calculate CPU utilization (excluding I/O time)
    void calculateCpuUtilization() {
        int busyTime = 0;
        for (const auto& row : timeline) {
            if (any_of(row.begin(), row.end(), [](char c) { return c == '*'; })) {
                busyTime++;
            }
        }
        cpuUtilization = (busyTime * 100.0) / timeline.size();
    }

    // Calculate throughput
    void calculateThroughput() {
        throughput = 0;
        for (const auto& process : processes) {
            if (process.finishTime <= timeline.size()) {
                throughput++;
            }
        }
    }

    // Display the timeline
    void displayTimeline() {
        // Find the last time unit where any process has activity
        int lastActiveTime = 0;
        for (const auto& process : processes) {
            if (process.finishTime > lastActiveTime) {
                lastActiveTime = process.finishTime;
            }
        }
        
        // Ensure we don't exceed timeline size
        if (lastActiveTime > timeline.size()) {
            lastActiveTime = timeline.size();
        }
        
        // Print time header
        for (int i = 0; i <= lastActiveTime; i++)
            cout << i % 10 << " ";
        cout << "\n";
        
        // Print dash line matching the timeline length
        for (int i = 0; i <= lastActiveTime; i++)
            cout << "--";
        cout << "\n";
        
        // Print each process row
        for (size_t i = 0; i < processes.size(); ++i) {
            cout << processes[i].name;
            // Pad process name to 6 characters
            for (int k = processes[i].name.length(); k < 6; k++)
                cout << " ";
            cout << "|";
            
            for (int j = 0; j < lastActiveTime; ++j) {
                cout << timeline[j][i] << "|";
            }
            cout << " \n";
        }
        
        // Print closing dash line matching the timeline length
        for (int i = 0; i <= lastActiveTime; i++)
            cout << "--";
        cout << "\n";
    }
    
    void displayStats() {
        // Print algorithm name
        cout << name << "\n";
        
        // Print Process names
        cout << "Process    ";
        for (const auto& p : processes)
            cout << "|  " << p.name << "  ";
        cout << "|\n";
        
        // Print Arrival times
        cout << "Arrival    ";
        for (const auto& p : processes)
            printf("|%3d  ", p.arrivalTime);
        cout << "|\n";
        
        // Print Service times
        cout << "Service    |";
        for (const auto& p : processes)
            printf("%3d  |", p.serviceTime);
        cout << " Mean|\n";
        
        // Print Finish times
        cout << "Finish     ";
        for (const auto& p : processes)
            printf("|%3d  ", p.finishTime);
        cout << "|-----|\n";
        
        // Print Turnaround times
        cout << "Turnaround |";
        double sumTurnaround = 0;
        for (const auto& p : processes) {
            printf("%3d  |", p.turnaroundTime);
            sumTurnaround += p.turnaroundTime;
        }
        double avgTurnaround = sumTurnaround / processes.size();
        if (avgTurnaround >= 10)
            printf("%2.2f|\n", avgTurnaround);
        else
            printf(" %2.2f|\n", avgTurnaround);
        
        // Print NormTurn
        cout << "NormTurn   |";
        double sumNormTurn = 0;
        for (const auto& p : processes) {
            double normTurn = (double)p.turnaroundTime / p.serviceTime;
            if (normTurn >= 10)
                printf("%2.2f|", normTurn);
            else
                printf(" %2.2f|", normTurn);
            sumNormTurn += normTurn;
        }
        double avgNormTurn = sumNormTurn / processes.size();
        if (avgNormTurn >= 10)
            printf("%2.2f|\n", avgNormTurn);
        else
            printf(" %2.2f|\n", avgNormTurn);
    }

    // Add reusable utility functions to the Algorithm base class

    // Sort processes by service time
    static bool sortByServiceTime(const Process& a, const Process& b) {
        return a.serviceTime < b.serviceTime;
    }

    // Sort processes by arrival time
    static bool sortByArrivalTime(const Process& a, const Process& b) {
        return a.arrivalTime < b.arrivalTime;
    }

    // Sort processes by descending response ratio
    static bool descendinglyByResponseRatio(const tuple<string, double, int>& a, const tuple<string, double, int>& b) {
        return get<1>(a) > get<1>(b);
    }

    // Sort processes by priority level
    static bool byPriorityLevel(const tuple<int, int, int>& a, const tuple<int, int, int>& b) {
        if (get<0>(a) == get<0>(b)) {
            return get<2>(a) > get<2>(b);
        }
        return get<0>(a) > get<0>(b);
    }

    // Calculate response ratio for a process
    static double calculateResponseRatio(int waitTime, int serviceTime) {
        return (waitTime + serviceTime) * 1.0 / serviceTime;
    }

    // Fill in waiting time for processes
    void fillInWaitTime() {
        for (auto& process : processes) {
            int processIndex = &process - &processes[0];
            int arrivalTime = process.arrivalTime;
            int waitTime = 0;
            
            // Iterate up to the end of the timeline, not just finishTime
            int endTime = (process.finishTime > 0) ? process.finishTime : timeline.size();

            for (int t = arrivalTime; t < endTime; ++t) {
                if (t >= timeline.size()) break; // Boundary check
                
                if (timeline[t][processIndex] == ' ') {
                    timeline[t][processIndex] = '.';
                    waitTime++;
                } else if (timeline[t][processIndex] == '.') {
                    waitTime++;
                }
            }
            
            process.waitingTime = waitTime;
        }
    }

    // Calculate context switches by analyzing the timeline
    void calculateContextSwitches() {
        contextSwitches = 0;
        int lastProcess = -1; // Track the last running process
        
        for (int t = 0; t < timeline.size(); ++t) {
            int currentProcess = -1;
            // Find which process is running at time t
            for (int p = 0; p < processes.size(); ++p) {
                if (timeline[t][p] == '*') {
                    currentProcess = p;
                    break;
                }
            }
            
            // If a different process is running, count a context switch
            if (currentProcess != -1 && lastProcess != -1 && currentProcess != lastProcess) {
                contextSwitches++;
            }
            
            if (currentProcess != -1) {
                lastProcess = currentProcess;
            }
        }
    }

    // Getter methods
    string getName() const { return name; }
    double getCpuUtilization() const { return cpuUtilization; }
    double getThroughput() const { return throughput; }
    int getContextSwitches() const { return contextSwitches; }
};

#endif // ALGORITHM_H