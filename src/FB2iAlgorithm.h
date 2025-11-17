#ifndef FB2I_ALGORITHM_H
#define FB2I_ALGORITHM_H

#include "Algorithms.h"
#include <queue>
#include <cmath>

class FB2iAlgorithm : public Algorithm {
public:
    FB2iAlgorithm(const std::vector<Process>& procList, int timelineLength)
        : Algorithm("FB-2i", procList, timelineLength) {}

    void execute() override {
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;
        unordered_map<int, int> remainingServiceTime;
        vector<int> cpuTimeExecuted(processes.size(), 0);
        vector<size_t> nextIOIndex(processes.size(), 0);
        vector<int> ioEndTime(processes.size(), -1);
        vector<bool> hasStarted(processes.size(), false);
        int j = 0;
        
        // Sort I/O bursts for all processes
        for (auto& proc : processes) {
            sort(proc.ioBursts.begin(), proc.ioBursts.end(),
                 [](const IOBurst& a, const IOBurst& b) { return a.startTime < b.startTime; });
        }
        
        if (j < processes.size() && processes[0].arrivalTime == 0) {
            pq.push(make_pair(0, j));
            remainingServiceTime[j] = processes[j].serviceTime;
            j++;
        }
        
        for (int time = 0; time < timeline.size(); time++) {
            // Check for I/O completions
            for (size_t k = 0; k < processes.size(); k++) {
                if (ioEndTime[k] == time) {
                    pq.push(make_pair(0, k)); // Return at priority 0
                    ioEndTime[k] = -1;
                }
            }
            
            // Check for new arrivals
            while (j < processes.size() && processes[j].arrivalTime <= time) {
                pq.push(make_pair(0, j));
                remainingServiceTime[j] = processes[j].serviceTime;
                j++;
            }
            
            if (!pq.empty()) {
                int priorityLevel = pq.top().first;
                int processIndex = pq.top().second;
                int arrivalTime = processes[processIndex].arrivalTime;
                pq.pop();

                // Set response time on first execution
                if (!hasStarted[processIndex]) {
                    processes[processIndex].responseTime = time - arrivalTime;
                    hasStarted[processIndex] = true;
                }

                int currentQuantum = pow(2, priorityLevel);
                int temp = time;
                
                while (currentQuantum && remainingServiceTime[processIndex] && temp < timeline.size()) {
                    // Execute CPU
                    timeline[temp][processIndex] = '*';
                    currentQuantum--;
                    remainingServiceTime[processIndex]--;
                    cpuTimeExecuted[processIndex]++;
                    temp++;
                    
                    // Check if process needs I/O after executing CPU
                    size_t ioIdx = nextIOIndex[processIndex];
                    if (ioIdx < processes[processIndex].ioBursts.size() &&
                        cpuTimeExecuted[processIndex] == processes[processIndex].ioBursts[ioIdx].startTime) {
                        // Schedule I/O starting at next time unit
                        int ioDuration = processes[processIndex].ioBursts[ioIdx].duration;
                        int ioStart = temp;
                        for (int k = 0; k < ioDuration && ioStart + k < timeline.size(); k++) {
                            timeline[ioStart + k][processIndex] = 'i';
                        }
                        ioEndTime[processIndex] = ioStart + ioDuration;
                        nextIOIndex[processIndex]++;
                        break; // Exit quantum loop
                    }
                }

                if (remainingServiceTime[processIndex] == 0) {
                    processes[processIndex].finishTime = temp;
                    processes[processIndex].turnaroundTime = processes[processIndex].finishTime - arrivalTime;
                } else if (ioEndTime[processIndex] == -1) {
                    // Only re-queue if not in I/O
                    if (pq.size() >= 1)
                        pq.push(make_pair(priorityLevel + 1, processIndex));
                    else
                        pq.push(make_pair(priorityLevel, processIndex));
                }
                time = temp - 1;
            }
        }
        fillInWaitTime();
    }
};

#endif // FB2I_ALGORITHM_H