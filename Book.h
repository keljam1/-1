/* ============================================================================
 * 文件：Book.h          全部图书类：抽象基类 Book + 三种派生资源
 * PaperBook（一般图书）/ Magazine（杂志）/ EBook（电子资源）
 * ==========================================================================*/
#ifndef BOOK_H
#define BOOK_H

#include <iostream>
#include <string>
#include <vector>
#include "Util.h"

// 抽象基类：所有资源共有的字段和行为放这里，各类型不同的部分交给纯虚函数
class Book {
public:
    Book();                                   // 默认构造：字段清零，供工厂还原对象用
    Book(const std::string& isbn,            // 带参构造：添加图书时一次性填入
         const std::string& title,
         const std::string& author,
         const std::string& publisher,
         int year, double price, int pages, int total, int available);
    virtual ~Book() {}                        // 虚析构：经基类指针 delete 时才能完整析构派生类

    /* ---- 纯虚函数：只定接口不给实现，派生类必须全部实现 ----
     * 含纯虚函数的类是抽象类，不能创建对象，只能 new 三种派生类。
     */
    virtual std::string typeName()    const = 0;   // 类型名："一般图书" / "杂志" / "电子资源"
    virtual int         borrowDays()  const = 0;   // 借期天数：30 / 15 / 7
    virtual double      finePerDay()  const = 0;   // 每天罚金：0.5 / 0.3 / 0
    virtual void        displayExtra(std::ostream& os) const = 0;  // 输出该类特有字段
    virtual std::string extraToLine() const = 0;   // 特有字段 → 文本（存盘用）
    virtual void        setExtraFromLine(const std::string& s) = 0; // 文本 → 特有字段（读盘用）
    virtual Book*       clone()       const = 0;   // 多态深拷贝：复制出正确派生类型

    /* ---- 普通虚函数：基类给默认实现，只有个别派生类需要覆盖 ---- */
    virtual bool isDigital() const { return false; }   // 是否电子资源；只有 EBook 改成 true

    /* ---- 所有类型共用的行为 ---- */
    bool        validate() const;                     // 校验所有字段是否合法
    void        display(std::ostream& os) const;      // 打印图书：公共字段 + 虚 displayExtra
    std::string toLine() const;                       // 对象 → 一行 '|' 分隔文本
    static Book* createFromLine(const std::string& line);  // 工厂：一行文本 → 正确的派生类对象

    bool isAvailable() const { return available_ > 0; }          // 还有可借复本吗
    void borrowOne() { if (available_ > 0) --available_; }       // 借出：可借数减 1
    void returnOne() { if (available_ < total_) ++available_; }  // 归还：可借数加 1，不超过馆藏
    bool addCount(int n);                              // 增加馆藏：总数和可借数一起加
    bool subCount(int n);                              // 减少馆藏：已借出的不能减

    /* get / set：供修改图书、构造对象、反序列化时使用 */
    const std::string& getIsbn()      const { return isbn_; }
    const std::string& getTitle()     const { return title_; }
    const std::string& getAuthor()    const { return author_; }
    const std::string& getPublisher() const { return publisher_; }
    int    getYear()      const { return year_; }
    double getPrice()     const { return price_; }
    int    getPages()     const { return pages_; }
    int    getTotal()     const { return total_; }
    int    getAvailable() const { return available_; }

    void setIsbn     (const std::string& v) { isbn_ = v; }
    void setTitle    (const std::string& v) { title_ = v; }
    void setAuthor   (const std::string& v) { author_ = v; }
    void setPublisher(const std::string& v) { publisher_ = v; }
    void setYear     (int v)    { year_ = v; }
    void setPrice    (double v) { price_ = v; }
    void setPages    (int v)    { pages_ = v; }
    void setTotal    (int v)    { total_ = v; }
    void setAvailable(int v)    { available_ = v; }

    /* 运算符重载：== 按 ISBN 判断是否同一本书，< 按书名排序，<< 输出整本书 */
    bool operator==(const Book& o) const { return isbn_ == o.isbn_; }
    bool operator< (const Book& o) const { return title_ < o.title_; }
    friend std::ostream& operator<<(std::ostream& os, const Book& b) {
        b.display(os);       // 转调 display()，其中会调用虚 displayExtra()
        return os;
    }

protected:
    void setBase(const std::vector<std::string>& f);  // 供工厂函数回填基类字段

    std::string isbn_, title_, author_, publisher_;
    int         year_, pages_, total_, available_;
    double      price_;
};

// 一般图书：特有字段是装帧；借期 30 天，罚金 0.5 元/天
class PaperBook : public Book {
public:
    PaperBook();
    std::string typeName() const override;
    int         borrowDays() const override;
    double      finePerDay() const override;
    void        displayExtra(std::ostream& os) const override;
    std::string extraToLine() const override;
    void        setExtraFromLine(const std::string& s) override;
    Book*       clone() const override;
private:
    std::string binding_;      // 装帧：精装 / 平装
};

// 杂志：特有字段是期号；借期 15 天，罚金 0.3 元/天
class Magazine : public Book {
public:
    Magazine();
    std::string typeName() const override;
    int         borrowDays() const override;
    double      finePerDay() const override;
    void        displayExtra(std::ostream& os) const override;
    std::string extraToLine() const override;
    void        setExtraFromLine(const std::string& s) override;
    Book*       clone() const override;
private:
    std::string issue_;        // 期号：如 2026年第12期
};

// 电子资源：特有字段是格式；借期 7 天，不罚款，且学生无权借阅
class EBook : public Book {
public:
    EBook();
    std::string typeName()   const override;
    int         borrowDays() const override;
    double      finePerDay() const override;
    void        displayExtra(std::ostream& os) const override;
    std::string extraToLine() const override;
    void        setExtraFromLine(const std::string& s) override;
    Book*       clone() const override;
    bool        isDigital() const override;   // 覆盖基类默认实现，返回 true
private:
    std::string format_;       // 格式：PDF / EPUB
};

#endif
