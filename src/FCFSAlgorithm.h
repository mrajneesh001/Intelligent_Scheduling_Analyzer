#ifndef FCFS_ALGORITHM_H
#define FCFS_ALGORITHM_H

#include "Algorithm.h"

class FCFSAlgorithm : public Algorithm {
public:
    FCFSAlgorithm(const vector<Process>& procList, int timelineLength)
        : Algorithm("FCFS", procList, timelineLength) {}

    void execute() override {
        int time = processes[0].arrivalTime;
        for (size_t i = 0; i < processes.size(); ++i) {
            int processIndex = i;
            int arrivalTime = processes[i].arrivalTime;
            int serviceTime = processes[i].serviceTime;

            // Track CPU execution time for this process
            int cpuTimeExecuted = 0;
            int startTime = time;
            
            // Sort I/O bursts by start time
            vector<IOBurst> ioBursts = processes[i].ioBursts;
            sort(ioBursts.begin(), ioBursts.end(), [](const IOBurst& a, const IOBurst& b) {
                return a.startTime < b.startTime;
            });

            // Set response time (first time process gets CPU)
            processes[processIndex].responseTime = time - arrivalTime;

            // Execute process with I/O handling
            size_t ioIndex = 0;
            while (cpuTimeExecuted < serviceTime && time < timeline.size()) {
                // Check if we need to handle I/O
                if (ioIndex < ioBursts.size() && cpuTimeExecuted == ioBursts[ioIndex].startTime) {
                    // Mark I/O time
                    for (int j = 0; j < ioBursts[ioIndex].duration && time < timeline.size(); j++) {
                        timeline[time][processIndex] = 'i';
                        time++;
                    }
                    ioIndex++;
                } else {
                    // Execute CPU burst
                    timeline[time][processIndex] = '*';
                    time++;
                    cpuTimeExecuted++;
                }
            }

            // Mark waiting time before process started
            for (int j = arrivalTime; j < startTime && j < timeline.size(); j++)
                timeline[j][processIndex] = '.';

            processes[processIndex].finishTime = time;
            processes[processIndex].turnaroundTime = processes[processIndex].finishTime - arrivalTime;
            
            // Calculate total I/O time
            int totalIOTime = 0;
            for (const auto& io : ioBursts) {
                totalIOTime += io.duration;
            }
            processes[processIndex].waitingTime = processes[processIndex].turnaroundTime - serviceTime - totalIOTime;
        }
    }
};

#endif // FCFS_ALGORITHM_H
