// ============================================================
// Record.cpp : 借阅记录的序列化与逾期计算
//
// 【本文件解决的核心问题】
//   "什么时候算逾期、要罚多少钱" —— 这个问题如果写在 Library 的
//   显示代码里，改罚金规则就得改界面；写在这里，界面只负责调用。
// ============================================================
#include "Record.h"
#include "Util.h"

#include <cstdio>
#include <sstream>
#include <vector>

// 默认构造：解决"记录刚创建、还没归还"的初始状态问题。
// 若不初始化，returned / fine 会是随机值，导致刚借的书显示为已归还。
// 行格式：username|isbn|bookTitle|borrowDate|returnDate|returned|fine
BorrowRecord::BorrowRecord()
    : returned(false), fine(0.0) {}

// 序列化：boolean 存成 1/0，避免 "true/false" 与分隔符混用
std::string BorrowRecord::serialize() const {
    std::ostringstream oss;
    oss << username << '|' << isbn << '|' << bookTitle << '|'
        << borrowDate << '|' << returnDate << '|' << (returned ? 1 : 0)
        << '|' << fine;
    return oss.str();
}

// 反序列化：字段数不足 6 时保持默认值（记录为空），由调用方判定为坏行；
// fine 字段单独 try-catch，老版本文件没有这一列也不会崩。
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

// 【逾期天数】
//   已归还：应还日期（借出日期 + 允许天数）与归还日期之差
//   未归还：应还日期与"当前日期"之差
//   关键点：先算 dueDate 再比较，而不是直接比较借出日期 ——
//   不同资源借期不同（30/15/7 天），只有 dueDate 才是统一口径。
//   结果为负说明还没到期，截断为 0，避免出现"负逾期"。
int BorrowRecord::overdueDays(const std::string& todayStr, int borrowDays) const {
    if (borrowDate.empty()) return 0;
    std::string dueDate = addDays(borrowDate, borrowDays);
    std::string endDate = returned ? returnDate : todayStr;
    if (endDate.empty()) return 0;
    int days = daysBetween(dueDate, endDate);
    return days > 0 ? days : 0;
}

// 【罚金】= 逾期天数 × 每天罚金。
// perDay <= 0 直接返回 0：电子资源罚金标准就是 0，不必特殊判断类型，
// 由数据（0.0）自然表达"不罚款"这条业务规则。
double BorrowRecord::fineAmount(const std::string& todayStr, int borrowDays, double perDay) const {
    int days = overdueDays(todayStr, borrowDays);
    if (days <= 0 || perDay <= 0.0) return 0.0;
    return days * perDay;
}
