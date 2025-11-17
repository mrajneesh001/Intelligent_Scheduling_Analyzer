#ifndef SRT_ALGORITHM_H
#define SRT_ALGORITHM_H

#include "Algorithm.h"
#include <queue>
#include <algorithm>

class SRTAlgorithm : public Algorithm {
public:
    SRTAlgorithm(const vector<Process>& procList, int timelineLength)
        : Algorithm("SRT", procList, timelineLength) {}

    void execute() override {
        // SRT with I/O: processes go to I/O queue when needed
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;
        vector<int> cpuTimeExecuted(processes.size(), 0);
        vector<int> remainingTime(processes.size());
        vector<size_t> nextIOIndex(processes.size(), 0);
        vector<int> ioEndTime(processes.size(), -1);
        vector<bool> hasStarted(processes.size(), false);
        
        for (size_t i = 0; i < processes.size(); i++) {
            remainingTime[i] = processes[i].serviceTime;
            sort(processes[i].ioBursts.begin(), processes[i].ioBursts.end(),
                 [](const IOBurst& a, const IOBurst& b) { return a.startTime < b.startTime; });
        }
        
        int j = 0;
        for (int i = 0; i < timeline.size(); i++) {
            // Check for I/O completions
            for (size_t k = 0; k < processes.size(); k++) {
                if (ioEndTime[k] == i) {
                    pq.push(make_pair(remainingTime[k], k));
                    ioEndTime[k] = -1;
                }
            }
            
            // Check for new arrivals
            while (j < processes.size() && processes[j].arrivalTime == i) {
                pq.push(make_pair(remainingTime[j], j));
                j++;
            }
            
            if (!pq.empty()) {
                int processIndex = pq.top().second;
                int remTime = pq.top().first;
                pq.pop();
                
                // Set response time on first execution
                if (!hasStarted[processIndex]) {
                    processes[processIndex].responseTime = i - processes[processIndex].arrivalTime;
                    hasStarted[processIndex] = true;
                }
                
                // Execute CPU
                timeline[i][processIndex] = '*';
                cpuTimeExecuted[processIndex]++;
                remainingTime[processIndex]--;

                if (remainingTime[processIndex] == 0) {
                    processes[processIndex].finishTime = i + 1;
                    processes[processIndex].turnaroundTime = processes[processIndex].finishTime - processes[processIndex].arrivalTime;
                } else {
                    // Check if process needs I/O after this CPU burst
                    size_t ioIdx = nextIOIndex[processIndex];
                    if (ioIdx < processes[processIndex].ioBursts.size() &&
                        cpuTimeExecuted[processIndex] == processes[processIndex].ioBursts[ioIdx].startTime) {
                        // Go to I/O
                        int ioDuration = processes[processIndex].ioBursts[ioIdx].duration;
                        int ioStart = i + 1;
                        for (int k = 0; k < ioDuration && ioStart + k < timeline.size(); k++) {
                            timeline[ioStart + k][processIndex] = 'i';
                        }
                        ioEndTime[processIndex] = ioStart + ioDuration;
                        nextIOIndex[processIndex]++;
                    } else {
                        pq.push(make_pair(remainingTime[processIndex], processIndex));
                    }
                }
            }
        }
        fillInWaitTime();
    }
};

#endif // SRT_ALGORITHM_H
