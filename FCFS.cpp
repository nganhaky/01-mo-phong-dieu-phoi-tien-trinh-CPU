#include "Process.h"
#include <limits>

namespace {

bool comesBefore(const Process& a, const Process& b) {
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.inputIndex < b.inputIndex;
}

void mergeSortHelper(std::vector<Process>& arr, std::vector<Process>& temp, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortHelper(arr, temp, left, mid);
    mergeSortHelper(arr, temp, mid + 1, right);

    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right) {
        if (comesBefore(arr[i], arr[j])) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }
    while (i <= mid) temp[k++] = arr[i++];
    while (j <= right) temp[k++] = arr[j++];

    for (int idx = left; idx <= right; idx++) {
        arr[idx] = temp[idx];
    }
}

} // namespace

std::vector<Process> sortByArrival(const std::vector<Process>& processes) {
    std::vector<Process> sorted = processes;
    if (sorted.size() <= 1) return sorted;
    std::vector<Process> temp(sorted.size());
    mergeSortHelper(sorted, temp, 0, (int)sorted.size() - 1);
    return sorted;
}

bool validSimulationInput(const std::vector<Process>& processes, long long q, std::string& error) {
    if (processes.empty() || q <= 0) {
        error = "Danh sach rong hoac q khong duong.";
        return false;
    }
    long long total = 0, maxArrival = 0;
    const long long limit = std::numeric_limits<long long>::max();
    for (int i = 0; i < (int)processes.size(); ++i) {
        const Process& p = processes[i];
        if (p.inputIndex != i || p.arrival < 0 || p.burst <= 0 || total > limit - p.burst) {
            error = "Du lieu hoac tong thoi gian khong hop le.";
            return false;
        }
        total += p.burst;
        if (p.arrival > maxArrival) maxArrival = p.arrival;
    }
    if (maxArrival > limit - total) {
        error = "Moc thoi gian vuot gioi han long long.";
        return false;
    }
    return true;
}

ScheduleResult invalidSchedule(const std::string& name, const std::string& error) {
    ScheduleResult r{};
    r.algoName = name;
    r.valid = false;
    r.verifyError = error;
    return r;
}

void computeSummary(const std::vector<Process>& processes,
                    const std::vector<long long>& firstRun,
                    const std::vector<long long>& completion,
                    ScheduleResult& result) {
    int n = (int)processes.size();
    result.metrics.resize(n);

    std::vector<long long> ganttSum(n, 0);
    result.totalBusy = 0;
    result.totalIdle = 0;

    for (int i = 0; i < (int)result.gantt.size(); i++) {
        long long dur = result.gantt[i].end - result.gantt[i].start;
        if (result.gantt[i].processIndex < 0) {
            result.totalIdle += dur;
        } else {
            result.totalBusy += dur;
            ganttSum[result.gantt[i].processIndex] += dur;
        }
    }

    long double sumW = 0, sumR = 0, sumTAT = 0;
    result.maxWaiting = -1;
    result.maxWaitingPid.clear();

    for (int i = 0; i < n; i++) {
        ProcessMetric m;
        m.pid = processes[i].pid;
        m.arrival = processes[i].arrival;
        m.burst = processes[i].burst;
        m.firstRun = firstRun[i];
        m.completion = completion[i];
        m.turnaround = m.completion - m.arrival;
        m.waiting = m.turnaround - m.burst;
        m.response = m.firstRun - m.arrival;
        m.executedOnGantt = ganttSum[i];

        sumW += m.waiting;
        sumR += m.response;
        sumTAT += m.turnaround;

        if (m.waiting > result.maxWaiting) {
            result.maxWaiting = m.waiting;
            result.maxWaitingPid = m.pid;
        }
        result.metrics[i] = m;
    }

    result.avgWaiting = (double)sumW / n;
    result.avgResponse = (double)sumR / n;
    result.avgTurnaround = (double)sumTAT / n;
    result.makespan = result.gantt.empty() ? 0 : result.gantt.back().end;
}

void verifySchedule(const std::vector<Process>& processes, ScheduleResult& result, bool isFCFS) {
    int n = (int)processes.size();
    result.valid = true;
    result.verifyError.clear();

    std::vector<long long> sumGantt(n, 0);
    long long expectedTime = 0;

    for (int i = 0; i < (int)result.gantt.size(); i++) {
        const GanttSlice& s = result.gantt[i];
        if (s.start != expectedTime || s.end <= s.start) {
            result.valid = false;
            result.verifyError = "Bieu do Gantt bi gian doan hoac chong lan.";
            return;
        }
        expectedTime = s.end;

        if (s.processIndex >= 0) {
            if (s.start < processes[s.processIndex].arrival) {
                result.valid = false;
                result.verifyError = "Tien trinh " + processes[s.processIndex].pid + " chay truoc khi den.";
                return;
            }
            sumGantt[s.processIndex] += (s.end - s.start);
        }
    }

    for (int i = 0; i < n; i++) {
        const ProcessMetric& m = result.metrics[i];
        if (sumGantt[i] != processes[i].burst) {
            result.valid = false;
            result.verifyError = "Tong thoi gian chay cua " + m.pid + " khong bang Burst ban dau.";
            return;
        }
        if (m.waiting < 0 || m.response < 0 || m.turnaround != m.waiting + m.burst || m.response > m.waiting) {
            result.valid = false;
            result.verifyError = "Sai cong thuc chi so thoi gian tai " + m.pid + ".";
            return;
        }
        if (isFCFS && m.response != m.waiting) {
            result.valid = false;
            result.verifyError = "FCFS phai co Response == Waiting tai " + m.pid + ".";
            return;
        }
    }
}

ScheduleResult runFCFS(const std::vector<Process>& processes) {
    std::string inputError;
    if (!validSimulationInput(processes, 1, inputError)) return invalidSchedule("FCFS", inputError);
    int n = (int)processes.size();
    std::vector<Process> sorted = sortByArrival(processes);

    ScheduleResult res;
    res.algoName = "FCFS";
    res.contextSwitches = 0;

    std::vector<long long> firstRun(n, -1);
    std::vector<long long> completion(n, 0);

    long long currentTime = 0;
    int lastPidIndex = -1;

    for (int i = 0; i < n; i++) {
        const Process& p = sorted[i];

        if (currentTime < p.arrival) {
            res.gantt.push_back(GanttSlice("IDLE", -1, currentTime, p.arrival));
            currentTime = p.arrival;
        }

        if (lastPidIndex != -1 && lastPidIndex != p.inputIndex) {
            res.contextSwitches++;
        }

        firstRun[p.inputIndex] = currentTime;
        long long finishTime = currentTime + p.burst;
        completion[p.inputIndex] = finishTime;
        res.gantt.push_back(GanttSlice(p.pid, p.inputIndex, currentTime, finishTime));

        currentTime = finishTime;
        lastPidIndex = p.inputIndex;
    }

    computeSummary(processes, firstRun, completion, res);
    verifySchedule(processes, res, true);
    return res;
}
