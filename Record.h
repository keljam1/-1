// ============================================================
// Record.h : 借阅记录（BorrowRecord）
//   Reader 类中以 vector<BorrowRecord> 作为成员变量，
//   体现「读者 —— 借阅记录」的组合关系（has-a）。
//   借阅记录同时负责逾期天数与罚金的计算。
// ============================================================
#ifndef RECORD_H
#define RECORD_H

#include <string>

struct BorrowRecord {
    std::string username;     // 借阅人账号
    std::string isbn;         // 图书 ISBN
    std::string bookTitle;    // 图书书名（冗余保存，便于记录独立显示）
    std::string borrowDate;   // 借出日期 YYYY-MM-DD
    std::string returnDate;   // 归还日期，未归还为空
    bool        returned;     // 是否已归还
    double      fine;         // 归还时结算的逾期罚金（元）

    BorrowRecord();           // 默认构造函数

    // 序列化 / 反序列化（实验六：文件流保存对象）
    std::string serialize() const;
    static BorrowRecord parse(const std::string& line);

    // 逾期天数：borrowDays 为该类资源允许借阅的天数，todayStr 为用于计算的"当前日期"
    int overdueDays(const std::string& todayStr, int borrowDays) const;

    // 应缴罚金 = 逾期天数 × 每天罚金
    double fineAmount(const std::string& todayStr, int borrowDays, double perDay) const;
};

#endif // RECORD_H
