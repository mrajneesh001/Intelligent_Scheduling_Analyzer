#ifndef SPN_ALGORITHM_H
#define SPN_ALGORITHM_H

#include "Algorithm.h"
#include <queue>
#include <algorithm>

class SPNAlgorithm : public Algorithm {
public:
    SPNAlgorithm(const vector<Process>& procList, int timelineLength)
        : Algorithm("SPN", procList, timelineLength) {}

    void execute() override {
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;
        vector<int> cpuTimeExecuted(processes.size(), 0);
        vector<size_t> nextIOIndex(processes.size(), 0);
        int j = 0;
        
        // Sort I/O bursts for all processes
        for (auto& proc : processes) {
            sort(proc.ioBursts.begin(), proc.ioBursts.end(), 
                 [](const IOBurst& a, const IOBurst& b) { return a.startTime < b.startTime; });
        }
        
        for (int i = 0; i < timeline.size(); i++) {
            while (j < processes.size() && processes[j].arrivalTime <= i) {
                pq.push(make_pair(processes[j].serviceTime, j));
                j++;
            }
            
            if (!pq.empty()) {
                int processIndex = pq.top().second;
                int arrivalTime = processes[processIndex].arrivalTime;
                int serviceTime = processes[processIndex].serviceTime;
                pq.pop();

                // Mark waiting time
                for (int temp = arrivalTime; temp < i && temp < timeline.size(); temp++)
                    timeline[temp][processIndex] = '.';

                processes[processIndex].responseTime = i - arrivalTime;
                
                // Execute with I/O handling
                int startTime = i;
                while (cpuTimeExecuted[processIndex] < serviceTime && i < timeline.size()) {
                    size_t ioIdx = nextIOIndex[processIndex];
                    if (ioIdx < processes[processIndex].ioBursts.size() && 
                        cpuTimeExecuted[processIndex] == processes[processIndex].ioBursts[ioIdx].startTime) {
                        // I/O burst
                        int ioDuration = processes[processIndex].ioBursts[ioIdx].duration;
                        for (int k = 0; k < ioDuration && i < timeline.size(); k++) {
                            timeline[i++][processIndex] = 'i';
                        }
                        nextIOIndex[processIndex]++;
                    } else {
                        timeline[i++][processIndex] = '*';
                        cpuTimeExecuted[processIndex]++;
                    }
                }

                processes[processIndex].finishTime = i;
                processes[processIndex].turnaroundTime = processes[processIndex].finishTime - arrivalTime;
                int totalIOTime = 0;
                for (const auto& io : processes[processIndex].ioBursts) totalIOTime += io.duration;
                processes[processIndex].waitingTime = processes[processIndex].turnaroundTime - serviceTime - totalIOTime;
                i--;
            }
        }
    }
};

#endif // SPN_ALGORITHM_H
