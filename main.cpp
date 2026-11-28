// ============================================================
// main.cpp : 程序入口
//   实验一要求"采用多文件方式组织代码"：
//   类的声明放在 .h，成员函数的定义放在 .cpp，
//   对象的创建与使用放在 main.cpp（本文件）。
// ============================================================
#include "Library.h"

#include <exception>
#include <iostream>

int main() {
    try {
        Library library;        // 定义对象：构造函数完成初始化
        library.loadData();     // 从文件加载数据（实验六）
        library.run();          // 进入主循环，调用成员函数发挥作用
    } catch (const std::exception& e) {
        // 兜底：任何未预期的异常都不让程序直接崩溃
        std::cerr << "程序异常终止：" << e.what() << std::endl;
        return 1;
    }
    return 0;
}
