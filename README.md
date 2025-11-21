# CPU Scheduling Algorithms with Recommendation I/O Support

A comprehensive implementation of 8 CPU scheduling algorithms with full I/O burst support, including trace visualization, statistical analysis, and performance comparison capabilities.

## Features

- **8 Scheduling Algorithms Implemented:**
  - FCFS (First-Come-First-Served)
  - RR (Round Robin) with configurable quantum values
  - SPN (Shortest Process Next)
  - SRT (Shortest Remaining Time)
  - HRRN (Highest Response Ratio Next)
  - FB-1 (Feedback with quantum = 1)
  - FB-2i (Feedback with quantum = 2^i)
  - Aging (Priority-based with aging mechanism)


- **Three Operation Modes:**
  - **Trace Mode:** Visual timeline showing process execution, I/O, and waiting states
  - **Stats Mode:** Detailed statistics including finish time, turnaround time, and normalized turnaround
  - **Analysis Mode:** Performance comparison with weighted scoring across multiple metrics

## Building

### Using Makefile
```bash
make all
```
This compiles `main.cpp` using C++14 standard with the `src` directory in the include path and produces an executable named `main`.

### Using g++ directly
```bash
g++ -std=c++14 -Isrc main.cpp -o main
```

**Compilation Flags Explained:**
- `-std=c++14`: Use C++14 standard features
- `-Isrc`: Add `src` directory to include search path for header files
- `main.cpp`: Source file to compile (includes all headers)
- `-o main`: Name the output executable as `main`

**Note:** The project uses header-only implementation. Only `main.cpp` needs to be compiled as it includes all necessary headers (`Algorithm.h`, `recommendation_engine.h`, etc.).

### Mode Types
- `trace` - Display execution timeline
- `stats` - Display statistical metrics
- `ANALYSIS` - Compare algorithms with weighted scoring

### Process Definition Format
```
ProcessName,ArrivalTime,ServiceTime[,IOStart1:IODuration1,IOStart2:IODuration2,...]
```

**I/O Format:**
- `IOStart`: Cumulative CPU time executed before I/O begins
- `IODuration`: Duration of the I/O operation
- Example: `A,0,20,5:3,12:4` means Process A needs I/O after 5 CPU units (duration 3) and after 12 CPU units (duration 4)

### Quantum Values Format
Round Robin and Feedback algorithms use quantum values specified as:
```
1,2-1,2-2,2-4,3,4,5,6,7,8
```
Meaning: RR-1 (quantum=1), RR-2 (quantum=2), FB-1 (quantum=1), FB-2i (quantum=2^i), plus other algorithms

### Analysis Weights (ANALYSIS mode only)
```
avgTurnaroundTime:0.25,avgResponseTime:0.25,fairness:0.25,throughput:0.25
```
Weights must sum to 1.0

## Usage

### Running with Input File

**On Linux/macOS:**
```bash
./main < testcases/io_tests/test01-trace.txt > output.txt
```

**On Windows PowerShell:**
```powershell
Get-Content testcases\io_tests\test01-trace.txt | .\main > output.txt
```

## Metrics Calculated

1. **CPU Utilization**: Percentage of time CPU is actively executing processes
   - Formula: (CPU Busy Time / Total Timeline) × 100

2. **Turnaround Time**: Time from arrival to completion
   - Formula: Finish Time - Arrival Time

3. **Normalized Turnaround**: Turnaround time relative to service time
   - Formula: Turnaround Time / Service Time

4. **Response Time**: Time from arrival to first execution
   - Formula: First Execution Time - Arrival Time

5. **Waiting Time**: Total time spent in ready queue (not including I/O)
   - Counted by summing all `.` markers in timeline

6. **Throughput**: Number of processes completed within timeline

7. **Context Switches**: Number of times CPU switches between processes

8. **Fairness**: Standard deviation of waiting times (lower is better)

## Test Cases


## Project Structure

```
├── main.cpp                       # Entry point and mode dispatcher
├── recommendation_engine.h        # Algorithm ranking and recommendation system (header-only)
├── parser.h                       # Input file parser (header-only)
├── makefile                       # Build configuration
├── README.md                      # Project documentation
├── src/
│   ├── Algorithm.h                # Base class with common utilities
│   ├── Algorithms.h               # Header aggregator for all algorithms
│   ├── FCFSAlgorithm.h            # First-Come-First-Served
│   ├── RRAlgorithm.h              # Round Robin
│   ├── SPNAlgorithm.h             # Shortest Process Next
│   ├── SRTAlgorithm.h             # Shortest Remaining Time
│   ├── HRRNAlgorithm.h            # Highest Response Ratio Next
│   ├── FB1Algorithm.h             # Feedback (quantum=1)
│   ├── FB2iAlgorithm.h            # Feedback (quantum=2^i)
│   └── AgingAlgorithm.h           # Aging with priority
└── testcases/
     
```

**Note:** This project uses a **header-only architecture**. All algorithm implementations are in `.h` files, making the codebase modular and easy to compile with a single command.

## Implementation Details

### I/O Handling
- I/O start times are cumulative CPU execution time, not wall-clock time
- When a process reaches an I/O point, it immediately goes to I/O state
- After I/O completion, the process returns to the ready queue
- I/O operations are properly scheduled and don't block other processes

### Process State Transitions
1. **New** → **Ready**: Process arrives
2. **Ready** → **Running**: Process gets CPU
3. **Running** → **I/O**: Process needs I/O
4. **I/O** → **Ready**: I/O completes
5. **Running** → **Ready**: Quantum expires (preemptive algorithms)
6. **Running** → **Terminated**: Process completes

### Algorithm-Specific Notes

- **FCFS**: Non-preemptive, processes run to completion or I/O
- **RR**: Preemptive with configurable quantum, supports multiple quantum values
- **SPN**: Non-preemptive, selects shortest job when CPU is free
- **SRT**: Preemptive version of SPN, checks for shorter jobs every time unit
- **HRRN**: Non-preemptive, uses response ratio = (waiting + service) / service
- **FB-1**: Multi-level feedback with quantum=1, priority降低 after quantum expires
- **FB-2i**: Multi-level feedback with exponentially increasing quantum (1, 2, 4, 8...)
- **Aging**: Priority-based with aging to prevent starvation