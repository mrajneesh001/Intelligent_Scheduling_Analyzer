#ifndef RR_ALGORITHM_H
#define RR_ALGORITHM_H

#include "Algorithm.h"
#include <queue>

class RRAlgorithm : public Algorithm {
private:
    int quantum;

public:
    RRAlgorithm(const vector<Process>& procList, int timelineLength, int q)
        : Algorithm("RR-" + to_string(q), procList, timelineLength), quantum(q) {}

    void execute() override {
        queue<int> readyQueue;
        queue<int> ioQueue;  // Queue for processes in I/O
        vector<int> remainingTime(processes.size());
        vector<int> cpuTimeExecuted(processes.size(), 0);
        vector<int> ioEndTime(processes.size(), -1);  // When I/O will finish
        vector<size_t> nextIOIndex(processes.size(), 0);  // Next I/O burst to handle
        vector<bool> hasStarted(processes.size(), false);
        
        for (size_t i = 0; i < processes.size(); ++i) {
            remainingTime[i] = processes[i].serviceTime;
            // Sort I/O bursts for each process
            sort(processes[i].ioBursts.begin(), processes[i].ioBursts.end(), 
                 [](const IOBurst& a, const IOBurst& b) { return a.startTime < b.startTime; });
        }

        int time = 0;
        int j = 0;
        if (j < processes.size() && processes[j].arrivalTime == 0) {
            readyQueue.push(j);
            j++;
        }
        
        int currentQuantum = quantum;
        for (time = 0; time < timeline.size(); time++) {
            // Check if any process in I/O is done
            vector<int> ioCompleted;
            while (!ioQueue.empty()) {
                int pid = ioQueue.front();
                if (ioEndTime[pid] <= time) {
                    ioQueue.pop();
                    ioCompleted.push_back(pid);
                } else {
                    break;
                }
            }
            
            // Add I/O completed processes back to ready queue
            for (int pid : ioCompleted) {
                readyQueue.push(pid);
            }
            
            // Check for newly arrived processes
            while (j < processes.size() && processes[j].arrivalTime == time) {
                readyQueue.push(j);
                j++;
            }
            
            if (!readyQueue.empty()) {
                int processIndex = readyQueue.front();
                int arrivalTime = processes[processIndex].arrivalTime;
                
                if (!hasStarted[processIndex]) {
                    processes[processIndex].responseTime = time - arrivalTime;
                    hasStarted[processIndex] = true;
                }
                
                // Execute on CPU
                remainingTime[processIndex]--;
                cpuTimeExecuted[processIndex]++;
                currentQuantum--;
                timeline[time][processIndex] = '*';
                
                if (remainingTime[processIndex] == 0) {
                    processes[processIndex].finishTime = time + 1;
                    processes[processIndex].turnaroundTime = processes[processIndex].finishTime - arrivalTime;
                    readyQueue.pop();
                    currentQuantum = quantum;
                } else {
                    // Check if process needs to go to I/O after this CPU burst
                    size_t ioIdx = nextIOIndex[processIndex];
                    if (ioIdx < processes[processIndex].ioBursts.size() && 
                        cpuTimeExecuted[processIndex] == processes[processIndex].ioBursts[ioIdx].startTime) {
                        // Process goes to I/O
                        int ioDuration = processes[processIndex].ioBursts[ioIdx].duration;
                        int ioStart = time + 1;
                        for (int k = 0; k < ioDuration && ioStart + k < timeline.size(); k++) {
                            timeline[ioStart + k][processIndex] = 'i';
                        }
                        ioEndTime[processIndex] = ioStart + ioDuration;
                        ioQueue.push(processIndex);
                        nextIOIndex[processIndex]++;
                        readyQueue.pop();
                        currentQuantum = quantum;
                    } else if (currentQuantum == 0) {
                        readyQueue.pop();
                        readyQueue.push(processIndex);
                        currentQuantum = quantum;
                    }
                }
            }
        }
        fillInWaitTime();
    }
};

#endif // RR_ALGORITHM_H
