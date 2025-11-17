#ifndef AGING_ALGORITHM_H
#define AGING_ALGORITHM_H

#include "Algorithms.h"
#include <queue>
#include <algorithm>
#include <limits>

class AgingAlgorithm : public Algorithm {
public:
    AgingAlgorithm(const std::vector<Process>& procList, int timelineLength)
        : Algorithm("Aging", procList, timelineLength) {}

    void execute() override {
        // Aging algorithm: priorities age over time, quantum = 1
        std::vector<int> priority(processes.size(), 0);
        std::vector<int> remainingTime(processes.size());
        std::vector<int> cpuTimeExecuted(processes.size(), 0);
        std::vector<size_t> nextIOIndex(processes.size(), 0);
        std::vector<int> ioEndTime(processes.size(), -1);
        std::vector<bool> inSystem(processes.size(), false);
        std::vector<bool> hasStarted(processes.size(), false);
        int j = 0;
        
        // Sort I/O bursts for all processes
        for (auto& proc : processes) {
            sort(proc.ioBursts.begin(), proc.ioBursts.end(),
                 [](const IOBurst& a, const IOBurst& b) { return a.startTime < b.startTime; });
        }
        
        for (size_t i = 0; i < processes.size(); i++) {
            remainingTime[i] = processes[i].serviceTime;
            priority[i] = processes[i].serviceTime; // Initial priority = service time
        }
        
        for (int time = 0; time < timeline.size(); time++) {
            // Check for I/O completions
            for (size_t k = 0; k < processes.size(); k++) {
                if (ioEndTime[k] == time) {
                    inSystem[k] = true;
                    priority[k] = processes[k].serviceTime; // Reset priority after I/O
                    ioEndTime[k] = -1;
                }
            }
            
            // Check for new arrivals
            while (j < processes.size() && processes[j].arrivalTime == time) {
                inSystem[j] = true;
                j++;
            }
            
            // Age all waiting processes (decrease priority = higher priority)
            for (size_t k = 0; k < processes.size(); k++) {
                if (inSystem[k] && remainingTime[k] > 0 && ioEndTime[k] == -1) {
                    priority[k]--;
                }
            }
            
            // Find highest priority process (lowest priority value)
            int selectedProcess = -1;
            int highestPriority = std::numeric_limits<int>::max();
            for (size_t k = 0; k < processes.size(); k++) {
                if (inSystem[k] && remainingTime[k] > 0 && ioEndTime[k] == -1) {
                    if (priority[k] < highestPriority) {
                        highestPriority = priority[k];
                        selectedProcess = k;
                    }
                }
            }
            
            if (selectedProcess != -1) {
                // Set response time on first execution
                if (!hasStarted[selectedProcess]) {
                    processes[selectedProcess].responseTime = time - processes[selectedProcess].arrivalTime;
                    hasStarted[selectedProcess] = true;
                }
                
                // Execute CPU for 1 time unit
                timeline[time][selectedProcess] = '*';
                remainingTime[selectedProcess]--;
                cpuTimeExecuted[selectedProcess]++;
                priority[selectedProcess] = processes[selectedProcess].serviceTime; // Reset priority after execution
                
                if (remainingTime[selectedProcess] == 0) {
                    processes[selectedProcess].finishTime = time + 1;
                    processes[selectedProcess].turnaroundTime = 
                        processes[selectedProcess].finishTime - processes[selectedProcess].arrivalTime;
                    inSystem[selectedProcess] = false;
                } else {
                    // Check if process needs I/O after this CPU burst
                    size_t ioIdx = nextIOIndex[selectedProcess];
                    if (ioIdx < processes[selectedProcess].ioBursts.size() &&
                        cpuTimeExecuted[selectedProcess] == processes[selectedProcess].ioBursts[ioIdx].startTime) {
                        // Go to I/O
                        int ioDuration = processes[selectedProcess].ioBursts[ioIdx].duration;
                        int ioStart = time + 1;
                        for (int k = 0; k < ioDuration && ioStart + k < timeline.size(); k++) {
                            timeline[ioStart + k][selectedProcess] = 'i';
                        }
                        ioEndTime[selectedProcess] = ioStart + ioDuration;
                        inSystem[selectedProcess] = false; // Process leaves ready queue during I/O
                        nextIOIndex[selectedProcess]++;
                    }
                }
            }
        }
        fillInWaitTime();
    }
};

#endif // AGING_ALGORITHM_H