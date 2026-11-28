// ============================================================
// Magazine.h : 杂志（Book 的派生类）
//   指导书实验三要求图书资源分为「一般图书、杂志、电子资源」等不同种类，
//   本类即「杂志」，派生类新增成员：期号 issue_、刊期 cycle_
// ============================================================
#ifndef MAGAZINE_H
#define MAGAZINE_H

#include "Book.h"

class Magazine : public Book {
public:
    Magazine();                        // 默认构造函数
    Magazine(const std::string& isbn,
             const std::string& title,
             const std::string& author,
             const std::string& publisher,
             int year,
             int count,
             const std::string& issue,
             const std::string& cycle);

    std::string getType() const override;
    std::string serialize() const override;
    bool        isDigital() const override;
    int         borrowDays() const override;      // 杂志借期 15 天
    double      finePerDay() const override;      // 逾期 0.3 元/天
    void        displayExtra(std::ostream& os) const override;
    Book*       clone() const override;

    const std::string& getIssue() const { return issue_; }
    const std::string& getCycle() const { return cycle_; }
    void setIssue(const std::string& issue);
    void setCycle(const std::string& cycle);

private:
    std::string issue_;   // 期号，例如 2024-03
    std::string cycle_;   // 刊期：周刊 / 半月刊 / 月刊 / 季刊
};

#endif // MAGAZINE_H
