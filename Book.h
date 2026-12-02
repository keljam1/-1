/* ============================================================================
 * 文件：Book.h          职责：★ 全部图书类（抽象基类 + 三种派生）都在这一个文件
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里（这是 25% 那一栏的主战场）
 *   · 基类和子类怎么区分        → class Book（有 = 0）/ class PaperBook : public Book
 *   · 哪里用了纯虚函数          → Book 里 7 个 "... = 0" 的声明
 *   · 虚析构为什么必须 virtual  → virtual ~Book()
 *   · 普通虚函数与纯虚的区别    → isDigital()（有默认实现，只有 EBook 覆盖）
 *   · 不同类型显示不同信息      → displayExtra()（纯虚），实现见 Book.cpp
 *   · 运算符重载在哪            → operator<< / operator== / operator<（本文件内）
 *   · 对象怎么存成一行文本      → toLine()；一行文本怎么还原对象 → createFromLine()
 *   · 两种构造（实验一）        → Book() 默认构造 / Book(...) 带参重载构造
 *   · 数据合法性验证            → validate()（调 Util.h 的 isValidIsbn）
 *   · 增加/减少馆藏数量         → addCount() / subCount()
 * ----------------------------------------------------------------------------
 * 三棵继承树全貌（答辩可直接画这个）：
 *                 Book（抽象基类，不能 new）
 *          ┌───────┼────────┐
 *     PaperBook  Magazine  EBook
 *     一般图书     杂志    电子资源
 * ----------------------------------------------------------------------------
 * 对应评分栏：25% 继承派生与虚函数多态 / 15% 类设计与对象使用 / 15% 文件流
 * ==========================================================================*/
#ifndef BOOK_H
#define BOOK_H

#include <iostream>
#include <string>
#include <vector>
#include "Util.h"

class Book {
public:
    Book();                                   // 默认构造（实验一）
    Book(const std::string& isbn,            // 带参重载构造（实验一）
         const std::string& title,
         const std::string& author,
         const std::string& publisher,
         int year, double price, int pages, int total, int available);
    virtual ~Book() {}                        // ★ 基类析构必须是虚函数

    /* ---- 7 个纯虚函数：统一接口，派生类必须全部实现；含纯虚的类是抽象类 ---- */
    virtual std::string typeName()    const = 0;   // "一般图书" / "杂志" / "电子资源"
    virtual int         borrowDays()  const = 0;   // 借期（30 / 15 / 7 天）
    virtual double      finePerDay()  const = 0;   // 逾期罚金（0.5 / 0.3 / 0 元）
    virtual void        displayExtra(std::ostream& os) const = 0;  // 按类型显示差异信息
    virtual std::string extraToLine() const = 0;   // 派生类字段 → 文本
    virtual void        setExtraFromLine(const std::string& s) = 0; // 文本 → 派生类字段
    virtual Book*       clone()       const = 0;   // 多态深拷贝

    /* ---- 普通虚函数：大多数子类一样、个别例外才覆盖 ---- */
    virtual bool isDigital() const { return false; }   // 只有 EBook 覆盖成 true

    /* ---- 所有类型共用的行为 ---- */
    bool        validate() const;                     // 实验一：ISBN / 字段合法性
    void        display(std::ostream& os) const;      // 模板方法：公共字段 + 虚 displayExtra
    std::string toLine() const;                       // 实验六：对象 → 一行文本
    static Book* createFromLine(const std::string& line);  // 工厂：一行文本 → 派生类对象

    bool isAvailable() const { return available_ > 0; }
    void borrowOne() { if (available_ > 0) --available_; }
    void returnOne() { if (available_ < total_) ++available_; }
    bool addCount(int n);                              // 增加馆藏数量
    bool subCount(int n);                              // 减少馆藏数量

    /* get / set（实验一要求「初始化、修改、获取、输出」） */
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

    /* 运算符重载（实验四）。注意：operator<< 内调用 display()，而 display() 内
     * 调用虚 displayExtra() —— 所以一条 cout << *b 就走完了多态。 */
    bool operator==(const Book& o) const { return isbn_ == o.isbn_; }
    bool operator< (const Book& o) const { return title_ < o.title_; }
    friend std::ostream& operator<<(std::ostream& os, const Book& b) {
        b.display(os);
        return os;
    }

protected:
    void setBase(const std::vector<std::string>& f);  // 供工厂还原基类字段

    std::string isbn_, title_, author_, publisher_;
    int         year_, pages_, total_, available_;
    double      price_;
};

/* ---------------- 派生类：声明在 .h，实现在 Book.cpp（实验一「多文件组织」）---- */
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
    std::string binding_;      // 一般图书特有：装帧（精装 / 平装）
};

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
    std::string issue_;        // 杂志特有：期号
};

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
    bool        isDigital() const override;   // ★ 普通虚函数：只有电子资源覆盖
private:
    std::string format_;       // 电子资源特有：格式（PDF / EPUB）
};

#endif
