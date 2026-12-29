#include "Process.h"
#include <fstream>
#include <iostream>
#include <limits>

namespace {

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

} // namespace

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
