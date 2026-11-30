// ============================================================
// Reader.cpp : 借阅者实现
//
// 【本文件是"依赖关系"最实质的落点】
//   借书 / 还书这两件事放在这里，而不是 Library 里，原因是：
//   它们本质上是"读者与书之间发生的事"，规则也属于读者
//   （能不能借这类资源、有没有超过上限、还书算不算逾期）。
//   放进 Library 会让管理层越变越胖，且规则与角色相关时无法多态。
//
//   参数是 Book* 而不是 Book：要通过指针修改图书库里那个原对象的
//   可借数量，改副本等于没借。
// ============================================================
#include "Reader.h"
#include "Book.h"
#include "Util.h"

#include <iostream>
#include <sstream>

Reader::Reader() {}

Reader::Reader(const std::string& username,
               const std::string& password,
               const std::string& name,
               const std::string& id,
               const std::string& dept,
               int maxBorrow)
    : Person(username, password, name, id, dept, maxBorrow) {}

// ---------------- 角色信息 ----------------
std::string Reader::getRole() const { return "普通读者"; }
bool        Reader::canManageBooks() const { return false; }

// 深拷贝：协变返回 Reader*。records_ 是 vector<BorrowRecord>，
// 成员是 string 和 POD，默认拷贝构造逐元素复制即可，无需手写
Reader* Reader::clone() const {
    return new Reader(*this);
}

// 显示：Person 打公共字段，再补"借阅中几本、累计罚金"
void Reader::display(std::ostream& os) const {
    Person::display(os);
    os << " 借阅中:" << currentBorrowCount() << "本"
       << " 累计罚金:" << totalFine() << "元";
}

// 【解决】读者菜单与管理菜单混在一起的问题。
// 菜单标题里的 getIdLabel() 是虚函数，学生显示"学号、上限 5"，
// 教师显示"工号、上限 10"，而这段打印代码只写了一遍。
void Reader::printMenu() const {
    std::cout << "\n===== 【" << getRole() << "】" << getName()
              << "（" << getIdLabel() << ":" << getId() << "，借阅上限 " << getMaxBorrow()
              << " 本，借阅中 " << currentBorrowCount() << " 本）=====\n"
              << " 1. 查询图书 / 电子资源\n"
              << " 2. 借阅图书\n"
              << " 3. 归还图书\n"
              << " 4. 我的借阅记录（含逾期与罚金）\n"
              << " 5. 修改我的信息\n"
              << " 6. 修改密码\n"
              << " 0. 退出登录\n";
}

// 存盘：角色名 "reader" + 公共字段（普通读者没有第 8 个字段）
std::string Reader::serialize() const {
    return "reader|" + serializeBase();
}

// ---------------- 借阅类型权限 ----------------
// 【多态的核心落点之一】
//   普通读者（校外人员）不能使用电子资源 —— 因为电子资源没有副本成本，
//   但也涉及版权与账号权限。判断依据是 Book::isDigital()，
//   而不是"类型名 == 电子资源"的字符串比较：前者是接口，
//   后者一旦改名就失效。
//   Student / Teacher 重写本函数恒返回 true，
//   于是"同一句 canBorrowType(*book)"在不同身份下给出不同结果。
bool Reader::canBorrowType(const Book& book) const {
    // 校外普通读者不能使用电子资源
    return !book.isDigital();
}

// ---------------- 借书（依赖关系）----------------
// 【这一个函数解决了"借书"的全部规则问题，顺序不能乱】
//   1. 书存不存在    → 防止空指针解引用崩溃
//   2. 你有没有资格借这类资源 → 多态判断（普通读者 vs 学生/教师）
//   3. 书还有没有剩   → 防止超借，可借数为 0 时不能再借
//   4. 你有没有超上限 → 每人上限不同（3/5/10），由 getMaxBorrow() 给
//   只有四条都通过，才真正改库存、写记录。
//   把校验放在最前面，是为了让"失败时不产生任何副作用"——
//   若先 borrowOne() 再检查上限，失败后库存就少了一本，无法回滚。
bool Reader::borrowBook(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) {
        msg = ">> 借阅失败：图书不存在！";
        return false;
    }
    if (!canBorrowType(*book)) {
        msg = ">> 借阅失败：你的账号类型不能借阅【" + book->getType() + "】，请咨询管理员！";
        return false;
    }
    if (!book->isAvailable()) {
        msg = ">> 借阅失败：《" + book->getTitle() + "》已全部借出，请稍后再来！";
        return false;
    }
    if (currentBorrowCount() >= getMaxBorrow()) {
        std::ostringstream oss;
        oss << ">> 借阅失败：已达借阅上限（" << getMaxBorrow() << " 本），请先归还图书！";
        msg = oss.str();
        return false;
    }

    // 【为什么这行能生效】book 指向 Library::books_ 里那个对象的地址，
    // 所以这里的 --available_ 改的就是图书库里的真实数据。
    // 如果形参是 Book 值类型，这里改的是副本，借完库存不变。
    book->borrowOne();      // 通过指针修改图书对象的状态

    // 写一条借阅记录到自己的 records_（组合关系：记录属于这个读者）
    BorrowRecord r;
    r.username   = getUsername();
    r.isbn       = book->getIsbn();
    r.bookTitle  = book->getTitle();     // 冗余存书名：书被删了记录还能读
    r.borrowDate = date;
    r.returnDate = "";
    r.returned   = false;
    r.fine       = 0.0;
    records_.push_back(r);   // 组合关系：记录随读者一起保存

    // 应还日期 = 借出日期 + 该类资源的借期。
    // borrowDays() 是虚函数：纸质 30 天、杂志 15 天、电子 7 天，
    // 这里一句 if 都没有。
    std::ostringstream oss;
    oss << ">> 借阅成功！《" << book->getTitle() << "》"
        << " 借出日期:" << date
        << "，应还日期:" << addDays(date, book->borrowDays())
        << "（" << book->getType() << "借期 " << book->borrowDays() << " 天）";
    msg = oss.str();
    return true;
}

// ---------------- 还书（依赖关系 + 逾期罚款）----------------
// 【解决三个问题】
//   1. 你凭什么还这本书：必须是"你借过、且还没还"，否则拒绝
//   2. 逾期几天：由记录自身算（应还日期 vs 归还日期）
//   3. 罚多少钱：天数 × 该类资源的日罚金（0.5/0.3/0）
bool Reader::returnBook(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) {
        msg = ">> 归还失败：图书不存在！";
        return false;
    }

    // 【为什么从后往前找】
    // 同一个人可能先后借过同一本书两次（还了再借）。最新的记录在末尾，
    // 从后往前找到的第一条未归还记录就是本次要还的那次借阅。
    int idx = -1;
    for (int i = static_cast<int>(records_.size()) - 1; i >= 0; --i) {
        if (records_[i].isbn == book->getIsbn() && !records_[i].returned) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        msg = ">> 归还失败：你没有借阅《" + book->getTitle() + "》！";
        return false;
    }

    // 逾期天数与罚金都交给记录自己算：记录知道借出日期，
    // 借期与日罚金由图书类型给出（虚函数），三者凑齐即可结算
    int    overdue = records_[idx].overdueDays(date, book->borrowDays());
    double fine    = records_[idx].fineAmount(date, book->borrowDays(), book->finePerDay());

    // 先落账再改库存：这样即使后续打印出错，记录与库存也是一致的
    records_[idx].returned   = true;
    records_[idx].returnDate = date;
    records_[idx].fine       = fine;

    book->returnOne();      // 通过指针把书交还图书库（可借数 +1）

    std::ostringstream oss;
    oss << ">> 归还成功！《" << book->getTitle() << "》 归还日期:" << date;
    if (overdue > 0) {
        oss << "\n   逾期 " << overdue << " 天，应缴罚金 " << fine << " 元"
            << "（" << book->getType() << " " << book->finePerDay() << " 元/天）";
    } else {
        oss << "，未逾期，感谢按时归还！";
    }
    msg = oss.str();
    return true;
}

// ---------------- 借阅情况统计 ----------------
// 【解决】"还能借几本"的问题：上限判断要用"当前借了几本"，
// 而借阅记录里既有已还的也有未还的，必须只数未归还的。
int Reader::currentBorrowCount() const {
    int n = 0;
    for (std::vector<BorrowRecord>::size_type i = 0; i < records_.size(); ++i) {
        if (!records_[i].returned) ++n;
    }
    return n;
}

// 【解决】"这个人一共欠了多少罚款"的问题：把所有记录的罚金累加。
// 已归还记录的 fine 是结算时定下的；未归还的 fine 仍为 0，
// 未还部分的实时罚金由 Library::showMyRecords 现算，不算进这里。
double Reader::totalFine() const {
    double sum = 0.0;
    for (std::vector<BorrowRecord>::size_type i = 0; i < records_.size(); ++i) {
        sum += records_[i].fine;
    }
    return sum;
}

// 从 records.txt 加载时用：Library 解析出一行记录后，
// 找到对应读者，把记录塞进他的 records_
void Reader::addRecord(const BorrowRecord& r) {
    records_.push_back(r);
}
