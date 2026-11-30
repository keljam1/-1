// ============================================================
// Record.h : 借阅记录（BorrowRecord）
//
// 【本类解决的问题】
//   1. 借了什么、什么时候还，这些数据该放哪：如果放 Library 里，
//      读者和记录就是两张平行表，还得自己维护对应关系。这里把
//      vector<BorrowRecord> 作为 Reader 的成员，体现「读者 — 借阅记录」
//      的组合关系（has-a）：读者在，记录就在；读者销毁，记录随之销毁。
//   2. 逾期和罚金怎么算：这是纯粹的"由数据推导结果"的计算，
//      放在记录上最自然 —— 知道借出日期和规则，就能算出逾期天数。
//   3. 罚金标准因资源类型而异（纸质 0.5、杂志 0.3、电子 0）：本结构
//      不写死标准，而是由调用方把 borrowDays / perDay 传进来，
//      于是同一份代码能服务三种资源，不用 if-else 判断类型。
//   4. 存盘还原：serialize / parse 成对提供，与其他类保持一致的格式。
// ============================================================
#ifndef RECORD_H
#define RECORD_H

#include <string>

struct BorrowRecord {
    std::string username;     // 借阅人账号
    std::string isbn;         // 图书 ISBN
    std::string bookTitle;    // 图书书名（冗余保存：书被删除后记录仍可读）
    std::string borrowDate;   // 借出日期 YYYY-MM-DD
    std::string returnDate;   // 归还日期，未归还为空
    bool        returned;     // 是否已归还
    double      fine;         // 归还时结算的逾期罚金（元）

    BorrowRecord();           // 默认构造函数：returned=false、fine=0

    // 序列化 / 反序列化（实验六：文件流保存对象）
    std::string serialize() const;
    static BorrowRecord parse(const std::string& line);

    // 逾期天数。borrowDays 由资源类型决定（纸质 30 / 杂志 15 / 电子 7），
    // todayStr 是"用于计算的当前日期"，测试时可传入任意日期。
    int overdueDays(const std::string& todayStr, int borrowDays) const;

    // 应缴罚金 = 逾期天数 × 每天罚金（perDay 同样由资源类型决定）
    double fineAmount(const std::string& todayStr, int borrowDays, double perDay) const;
};

#endif // RECORD_H
