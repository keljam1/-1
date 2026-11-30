// ============================================================
// Magazine.h : 杂志（Book 的派生类）
//
// 【本类解决的问题】
//   指导书实验三明确要求资源分「一般图书、杂志、电子资源」等不同种类。
//   原代码只有纸质书和电子书两类，缺杂志 —— 本类即为补齐这一条。
//
//   杂志与纸质书的实质差异（不是换个名字而已）：
//     - 借期更短：15 天（纸质书 30 天），因为期刊时效性强
//     - 罚金更低：0.3 元/天（纸质书 0.5 元/天）
//     - 特有字段：期号（2024-03）、刊期（月刊）
//   这些差异全部通过重写虚函数表达，Library 一行都不用改。
// ============================================================
#ifndef MAGAZINE_H
#define MAGAZINE_H

#include "Book.h"

class Magazine : public Book {
public:
    Magazine();                        // 默认构造函数（实验一要求）
    Magazine(const std::string& isbn,
             const std::string& title,
             const std::string& author,
             const std::string& publisher,
             int year,
             int count,
             const std::string& issue,  // 期号
             const std::string& cycle); // 刊期

    std::string getType() const override;         // "杂志"
    std::string serialize() const override;       // "magazine|..."
    bool        isDigital() const override;       // false
    int         borrowDays() const override;      // 杂志借期 15 天
    double      finePerDay() const override;      // 逾期 0.3 元/天
    void        displayExtra(std::ostream& os) const override;  // 期号 / 刊期
    Book*       clone() const override;

    const std::string& getIssue() const { return issue_; }
    const std::string& getCycle() const { return cycle_; }
    void setIssue(const std::string& issue);
    void setCycle(const std::string& cycle);

private:
    std::string issue_;   // 期号，例如 2024-03（派生类新增）
    std::string cycle_;   // 刊期：周刊 / 半月刊 / 月刊 / 季刊（派生类新增）
};

#endif // MAGAZINE_H
