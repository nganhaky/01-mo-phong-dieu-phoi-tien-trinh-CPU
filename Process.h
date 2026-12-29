#ifndef PROCESS_H
#define PROCESS_H

#include <string>
#include <vector>

struct Process {
    std::string pid;
    long long arrival;
    long long burst;
    int inputIndex;
};

struct GanttSlice {
    std::string label;
    int processIndex;
    long long start;
    long long end;

    GanttSlice(std::string lbl = "", int idx = -1, long long s = 0, long long e = 0) {
        label = lbl;
        processIndex = idx;
        start = s;
        end = e;
    }
};

struct ProcessMetric {
    std::string pid;
    long long arrival;
    long long burst;
    long long firstRun;
    long long completion;
    long long turnaround;
    long long waiting;
    long long response;
    long long executedOnGantt;
};

struct ScheduleResult {
    std::string algoName;
    std::vector<GanttSlice> gantt;
    std::vector<ProcessMetric> metrics;

    double avgWaiting;
    double avgResponse;
    double avgTurnaround;

    long long maxWaiting;
    std::string maxWaitingPid;

    long long makespan;
    long long totalBusy;
    long long totalIdle;
    long long contextSwitches;

    bool valid;
    std::string verifyError;
};

bool isDuplicatePid(const std::vector<Process>& list, const std::string& pid);
bool loadDatasetFromFile(const std::string& filePath,
                         std::vector<Process>& outProcesses,
                         long long& outQuantum,
                         std::string& errorMsg);
bool inputDatasetFromKeyboard(std::vector<Process>& outProcesses, long long& outQuantum);

std::vector<Process> sortByArrival(const std::vector<Process>& processes);
bool validSimulationInput(const std::vector<Process>& processes, long long q, std::string& error);
ScheduleResult invalidSchedule(const std::string& name, const std::string& error);
void computeSummary(const std::vector<Process>& processes,
                    const std::vector<long long>& firstRun,
                    const std::vector<long long>& completion,
                    ScheduleResult& result);
void verifySchedule(const std::vector<Process>& processes, ScheduleResult& result, bool isFCFS);
ScheduleResult runFCFS(const std::vector<Process>& processes);

#endif
