// ============================================================
// Record.cpp : 借阅记录的序列化与逾期计算
// ============================================================
#include "Record.h"
#include "Util.h"

#include <cstdio>
#include <sstream>
#include <vector>

// 行格式：username|isbn|bookTitle|borrowDate|returnDate|returned|fine
BorrowRecord::BorrowRecord()
    : returned(false), fine(0.0) {}

std::string BorrowRecord::serialize() const {
    std::ostringstream oss;
    oss << username << '|' << isbn << '|' << bookTitle << '|'
        << borrowDate << '|' << returnDate << '|' << (returned ? 1 : 0)
        << '|' << fine;
    return oss.str();
}

BorrowRecord BorrowRecord::parse(const std::string& line) {
    BorrowRecord r;
    std::vector<std::string> f = splitLine(line);
    if (f.size() >= 6) {
        r.username   = f[0];
        r.isbn       = f[1];
        r.bookTitle  = f[2];
        r.borrowDate = f[3];
        r.returnDate = f[4];
        r.returned   = (f[5] == "1");
        if (f.size() >= 7) {
            try { r.fine = std::stod(f[6]); }
            catch (const std::exception&) { r.fine = 0.0; }
        }
    }
    return r;
}

// 逾期天数
//   已归还：应还日期（借出日期 + 允许天数）与归还日期之差
//   未归还：应还日期与"当前日期"之差
int BorrowRecord::overdueDays(const std::string& todayStr, int borrowDays) const {
    if (borrowDate.empty()) return 0;
    std::string dueDate = addDays(borrowDate, borrowDays);
    std::string endDate = returned ? returnDate : todayStr;
    if (endDate.empty()) return 0;
    int days = daysBetween(dueDate, endDate);
    return days > 0 ? days : 0;
}

double BorrowRecord::fineAmount(const std::string& todayStr, int borrowDays, double perDay) const {
    int days = overdueDays(todayStr, borrowDays);
    if (days <= 0 || perDay <= 0.0) return 0.0;
    return days * perDay;
}
