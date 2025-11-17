#ifndef HRRN_ALGORITHM_H
#define HRRN_ALGORITHM_H

#include "Algorithm.h"
#include <algorithm>

class HRRNAlgorithm : public Algorithm {
public:
    HRRNAlgorithm(const vector<Process>& procList, int timelineLength)
        : Algorithm("HRRN", procList, timelineLength) {}

    void execute() override {
        vector<tuple<string, double, int, int, size_t>> presentProcesses; // name, ratio, executed, cpuExecuted, nextIO
        vector<int> cpuTimeExecuted(processes.size(), 0);
        vector<bool> hasStarted(processes.size(), false);
        int j = 0;
        
        // Sort I/O bursts
        for (auto& proc : processes) {
            sort(proc.ioBursts.begin(), proc.ioBursts.end(),
                 [](const IOBurst& a, const IOBurst& b) { return a.startTime < b.startTime; });
        }
        
        for (int currentInstant = 0; currentInstant < timeline.size(); currentInstant++) {
            while (j < processes.size() && processes[j].arrivalTime <= currentInstant) {
                presentProcesses.push_back(make_tuple(processes[j].name, 1.0, 0, 0, 0));
                j++;
            }
            
            // Calculate response ratio for every process
            for (auto& proc : presentProcesses) {
                string processName = get<0>(proc);
                int processIndex = processToIndex[processName];
                int waitTime = currentInstant - processes[processIndex].arrivalTime;
                int serviceTime = processes[processIndex].serviceTime;
                get<1>(proc) = calculateResponseRatio(waitTime, serviceTime);
            }

            // Sort by highest response ratio
            sort(presentProcesses.begin(), presentProcesses.end(), 
                [](const tuple<string, double, int, int, size_t>& a, const tuple<string, double, int, int, size_t>& b) {
                    return get<1>(a) > get<1>(b);
                });

            if (!presentProcesses.empty()) {
                int processIndex = processToIndex[get<0>(presentProcesses[0])];
                int serviceTime = processes[processIndex].serviceTime;
                
                // Set response time on first execution
                if (!hasStarted[processIndex]) {
                    processes[processIndex].responseTime = currentInstant - processes[processIndex].arrivalTime;
                    hasStarted[processIndex] = true;
                }
                
                // Execute with I/O handling (simplified: complete I/O before continuing)
                while (currentInstant < timeline.size() && get<3>(presentProcesses[0]) != serviceTime) {
                    size_t ioIdx = get<4>(presentProcesses[0]);
                    if (ioIdx < processes[processIndex].ioBursts.size() &&
                        get<3>(presentProcesses[0]) == processes[processIndex].ioBursts[ioIdx].startTime) {
                        // I/O burst
                        int ioDuration = processes[processIndex].ioBursts[ioIdx].duration;
                        for (int k = 0; k < ioDuration && currentInstant < timeline.size(); k++) {
                            timeline[currentInstant++][processIndex] = 'i';
                        }
                        get<4>(presentProcesses[0])++;
                    } else {
                        timeline[currentInstant][processIndex] = '*';
                        currentInstant++;
                        get<2>(presentProcesses[0])++;
                        get<3>(presentProcesses[0])++;
                    }
                }
                currentInstant--;
                presentProcesses.erase(presentProcesses.begin());
                processes[processIndex].finishTime = currentInstant + 1;
                processes[processIndex].turnaroundTime = processes[processIndex].finishTime - processes[processIndex].arrivalTime;
                int totalIOTime = 0;
                for (const auto& io : processes[processIndex].ioBursts) totalIOTime += io.duration;
                processes[processIndex].waitingTime = processes[processIndex].turnaroundTime - serviceTime - totalIOTime;
            }
        }
        fillInWaitTime();
    }
};

#endif // HRRN_ALGORITHM_H
