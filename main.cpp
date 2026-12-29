#include <iostream>
#include <string>
#include <vector>
#include <fstream>  
#include <limits>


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

std::string trimLine(const std::string& s) {
    int start = 0;
    if ((int)s.size() >= 3 &&
        (unsigned char)s[0] == 0xEF &&
        (unsigned char)s[1] == 0xBB &&
        (unsigned char)s[2] == 0xBF) {
        start = 3;
    }
    while (start < (int)s.size() &&
           (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        start++;
    }
    int end = (int)s.size();
    while (end > start &&
           (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        end--;
    }
    return s.substr(start, end - start);
}

std::vector<std::string> splitWords(const std::string& line) {
    std::vector<std::string> words;
    std::string current;
    for (int i = 0; i < (int)line.size(); i++) {
        char c = line[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (!current.empty()) {
                words.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    if (!current.empty()) {
        words.push_back(current);
    }
    return words;
}

bool parseInteger(const std::string& s, long long& outValue) {
    if (s.empty()) return false;
    int i = 0;
    bool isNegative = false;
    if (s[0] == '-') {
        isNegative = true;
        i = 1;
    } else if (s[0] == '+') {
        i = 1;
    }
    if (i >= (int)s.size()) return false;

    long long value = 0;
    for (; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        int digit = s[i] - '0';
        if (value > (std::numeric_limits<long long>::max() - digit) / 10) return false;
        value = value * 10 + digit;
    }
    outValue = isNegative ? -value : value;
    return true;
}

bool isDuplicatePid(const std::vector<Process>& list, const std::string& pid) {
    for (int i = 0; i < (int)list.size(); i++) {
        if (list[i].pid == pid) return true;
    }
    return false;
}

bool loadDatasetFromFile(const std::string& filePath,
                         std::vector<Process>& outProcesses,
                         long long& outQuantum,
                         std::string& errorMsg) {
                             outProcesses.clear();
                             outQuantum = 0;
                             errorMsg.clear();
                             
                             std::ifstream fin(filePath.c_str());
                             if (!fin.is_open()) {
                                 errorMsg = "Khong the mo tep '" + filePath + "'.";
                                 return false;
                                }
                                
                                std::string rawLine;
                                int lineNo = 0;
                                bool hasHeader = false;
                                long long expectedN = 0;
                                
                                while (std::getline(fin, rawLine)) {
                                    lineNo++;
                                    std::string line = trimLine(rawLine);
                                    if (line.empty()) continue;
                                    
                                    std::vector<std::string> tokens = splitWords(line);
                                    
                                    if (!hasHeader) {
                                        if ((int)tokens.size() != 2) {
                                            errorMsg = "Dong " + std::to_string(lineNo) + ": Tieu de phai gom dung 2 so nguyen 'n q'.";
                                            return false;
                                        }
                                        if (!parseInteger(tokens[0], expectedN) || !parseInteger(tokens[1], outQuantum)) {
                                            errorMsg = "Dong " + std::to_string(lineNo) + ": Gia tri n hoac q khong phai so nguyen.";
                                            return false;
                                        }
                                        if (expectedN <= 0) {
                                            errorMsg = "Dong " + std::to_string(lineNo) + ": So tien trinh n phai > 0.";
                                            return false;
                                        }
                                        if (outQuantum <= 0) {
                errorMsg = "Dong " + std::to_string(lineNo) + ": Luong tu thoi gian q phai > 0 (hien tai q = "
                           + std::to_string(outQuantum) + ").";
                return false;
            }
            hasHeader = true;
            continue;
        }

        if ((int)tokens.size() != 3) {
            errorMsg = "Dong " + std::to_string(lineNo) + ": Moi dong phai gom dung 3 gia tri 'PID A B'.";
            return false;
        }

        Process p;
        p.pid = tokens[0];
        if (!parseInteger(tokens[1], p.arrival)) {
            errorMsg = "Dong " + std::to_string(lineNo) + ": Thoi diem den cua '" + p.pid + "' khong hop le.";
            return false;
        }
        if (!parseInteger(tokens[2], p.burst)) {
            errorMsg = "Dong " + std::to_string(lineNo) + ": Thoi luong chay cua '" + p.pid + "' khong hop le.";
            return false;
        }

        if (isDuplicatePid(outProcesses, p.pid)) {
            errorMsg = "Dong " + std::to_string(lineNo) + ": Trung ma tien trinh '" + p.pid + "'.";
            return false;
        }
        if (p.arrival < 0) {
            errorMsg = "Dong " + std::to_string(lineNo) + ": Thoi diem den am tai '" + p.pid + "'.";
            return false;
        }
        if (p.burst <= 0) {
            errorMsg = "Dong " + std::to_string(lineNo) + ": Thoi luong chay phai > 0 tai '" + p.pid + "'.";
            return false;
        }

        p.inputIndex = (int)outProcesses.size();
        outProcesses.push_back(p);
    }

    if (!hasHeader) {
        errorMsg = "Tep du lieu rong.";
        return false;
    }
    if ((long long)outProcesses.size() != expectedN) {
        errorMsg = "So dong tien trinh (" + std::to_string(outProcesses.size())
                   + ") khong khop voi n khai bao (" + std::to_string(expectedN) + ").";
        return false;
    }
    return true;
}

bool inputDatasetFromKeyboard(std::vector<Process>& outProcesses, long long& outQuantum) {
    std::string line;
    long long n = 0;

    std::cout << "Nhap so tien trinh n (> 0): ";
    if (!std::getline(std::cin, line) || !parseInteger(trimLine(line), n) || n <= 0) {
        std::cout << "[LOI] n phai la so nguyen duong.\n";
        return false;
    }

    std::cout << "Nhap luong tu thoi gian q (> 0): ";
    long long tempQuantum = 0;
    if (!std::getline(std::cin, line) || !parseInteger(trimLine(line), tempQuantum) || tempQuantum <= 0) {
        std::cout << "[LOI] q phai la so nguyen duong.\n";
        return false;
    }

    std::vector<Process> temp;
    std::cout << "Nhap " << n << " dong theo mau: PID Arrival Burst (vi du: P1 0 5)\n";
    for (int i = 0; i < (int)n; i++) {
        std::cout << "  Tien trinh #" << (i + 1) << ": ";
        if (!std::getline(std::cin, line)) return false;
        std::vector<std::string> tokens = splitWords(trimLine(line));
        if ((int)tokens.size() != 3) {
            std::cout << "[LOI] Phai nhap dung 3 gia tri: PID Arrival Burst.\n";
            return false;
        }

        Process p;
        p.pid = tokens[0];
        if (!parseInteger(tokens[1], p.arrival) || !parseInteger(tokens[2], p.burst)) {
            std::cout << "[LOI] Arrival va Burst phai la so nguyen.\n";
            return false;
        }
        if (isDuplicatePid(temp, p.pid)) {
            std::cout << "[LOI] Trung ma tien trinh '" << p.pid << "'.\n";
            return false;
        }
        if (p.arrival < 0 || p.burst <= 0) {
            std::cout << "[LOI] Yeu cau Arrival >= 0 va Burst > 0.\n";
            return false;
        }
        p.inputIndex = i;
        temp.push_back(p);
    }

    outQuantum = tempQuantum;
    outProcesses = temp;
    std::cout << "Da nhap thanh cong " << n << " tien trinh (q = " << outQuantum << ").\n";
    return true;
}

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