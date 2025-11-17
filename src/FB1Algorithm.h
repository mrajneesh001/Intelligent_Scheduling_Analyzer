#ifndef FB1_ALGORITHM_H
#define FB1_ALGORITHM_H

#include "Algorithm.h"
#include <queue>

class FB1Algorithm : public Algorithm {
public:
    FB1Algorithm(const vector<Process>& procList, int timelineLength)
        : Algorithm("FB-1", procList, timelineLength) {}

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
                    int priorityLevel = 0; // Return at priority 0 after I/O
                    pq.push(make_pair(priorityLevel, k));
                    ioEndTime[k] = -1;
                }
            }
            
            // Check for new arrivals
            while (j < processes.size() && processes[j].arrivalTime == time) {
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
                
                // Execute CPU
                remainingServiceTime[processIndex]--;
                cpuTimeExecuted[processIndex]++;
                timeline[time][processIndex] = '*';
                
                if (remainingServiceTime[processIndex] == 0) {
                    processes[processIndex].finishTime = time + 1;
                    processes[processIndex].turnaroundTime = processes[processIndex].finishTime - arrivalTime;
                } else {
                    // Check if process needs I/O after this CPU burst
                    size_t ioIdx = nextIOIndex[processIndex];
                    if (ioIdx < processes[processIndex].ioBursts.size() &&
                        cpuTimeExecuted[processIndex] == processes[processIndex].ioBursts[ioIdx].startTime) {
                        // Go to I/O
                        int ioDuration = processes[processIndex].ioBursts[ioIdx].duration;
                        int ioStart = time + 1;
                        for (int k = 0; k < ioDuration && ioStart + k < timeline.size(); k++) {
                            timeline[ioStart + k][processIndex] = 'i';
                        }
                        ioEndTime[processIndex] = ioStart + ioDuration;
                        nextIOIndex[processIndex]++;
                    } else {
                        if (pq.size() >= 1)
                            pq.push(make_pair(priorityLevel + 1, processIndex));
                        else
                            pq.push(make_pair(priorityLevel, processIndex));
                    }
                }
            }
        }
        fillInWaitTime();
    }
};

#endif // FB1_ALGORITHM_H
