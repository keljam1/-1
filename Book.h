// ============================================================
// Book.h : 图书资源抽象基类
//   * 抽象类：含纯虚函数，不能实例化，只用于统一接口（依赖倒置原则）
//   * 实验一：默认构造函数 + 重载构造函数 + 数据成员合法性校验
//   * 实验三：作为基类派生出 PaperBook（纸质书）、Magazine（杂志）、EBook（电子书）
//   * 实验四：虚函数（display / clone / borrowDays / finePerDay）实现运行时多态
//   * 实验四：运算符重载（operator<< / operator== / operator<）
//   * 实验五：以 vector<unique_ptr<Book>> 组织多种子类对象
// ============================================================
#ifndef BOOK_H
#define BOOK_H

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

class Book {
public:
    // ---- 默认构造函数（实验一要求）----
    Book();
    // ---- 重载构造函数（实验一要求）----
    Book(const std::string& isbn,
         const std::string& title,
         const std::string& author,
         const std::string& publisher,
         int year,
         int count);

    // 基类析构函数必须为 virtual：通过基类指针 delete 派生类对象时才不会漏析构
    virtual ~Book() {}

    // ---------------- 纯虚函数：统一接口 ----------------
    virtual std::string getType() const = 0;                 // 资源类型名
    virtual std::string serialize() const = 0;               // 序列化为一行文本
    virtual bool        isDigital() const = 0;               // 是否电子资源
    virtual int         borrowDays() const = 0;              // 允许借阅天数
    virtual double      finePerDay() const = 0;              // 逾期罚金（元 / 天）
    virtual void        displayExtra(std::ostream& os) const = 0; // 各类型特有的信息
    virtual Book*       clone() const = 0;                   // 多态深拷贝

    // ---------------- 虚函数：统一显示 ----------------
    // 公共信息在基类打印，派生类信息由 displayExtra 提供（模板方法思路）
    virtual void display(std::ostream& os) const;

    // ---------------- 通用访问接口 ----------------
    const std::string& getIsbn()      const { return isbn_; }
    const std::string& getTitle()     const { return title_; }
    const std::string& getAuthor()    const { return author_; }
    const std::string& getPublisher() const { return publisher_; }
    int  getYear()      const { return year_; }
    int  getCount()     const { return count_; }      // 馆藏总数量
    int  getAvailable() const { return available_; }  // 当前可借数量

    void setTitle(const std::string& title);
    void setAuthor(const std::string& author);
    void setPublisher(const std::string& publisher);
    void setYear(int year);
    void setCount(int count);      // 修改馆藏总量（不得小于已借出数量）

    // ---------------- 借还操作 ----------------
    bool isAvailable() const { return available_ > 0; }  // 是否可借
    bool borrowOne();                                    // 可借则数量 -1
    bool returnOne();                                    // 归还则数量 +1

    // ---------------- 运算符重载 ----------------
    bool operator==(const Book& rhs) const { return isbn_ == rhs.isbn_; }
    bool operator==(const std::string& isbn) const { return isbn_ == isbn; }
    bool operator<(const Book& rhs) const { return title_ < rhs.title_; }  // 按书名排序

    friend std::ostream& operator<<(std::ostream& os, const Book& b) {
        b.display(os);   // 通过虚函数完成多态输出
        return os;
    }

    // ---------------- 静态工具 ----------------
    static bool isValidIsbn(const std::string& isbn);          // 校验 ISBN 合法性
    static std::unique_ptr<Book> parse(const std::string& line); // 工厂：由一行文本创建具体对象

protected:
    void validate() const;   // 数据成员合法性校验，非法时抛 std::invalid_argument

    std::string isbn_;
    std::string title_;
    std::string author_;
    std::string publisher_;
    int year_;
    int count_;       // 馆藏总数量
    int available_;   // 当前可借数量
};

#endif // BOOK_H
