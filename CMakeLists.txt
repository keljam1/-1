cmake_minimum_required(VERSION 3.20)
project(LibraryManagementSystem CXX)

# 与命令行编译保持一致：-std=c++11
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 让生成的 library.exe 落在源码目录，和 books/users/records.txt 同级，
# 这样程序用相对路径读写数据文件不会跑偏。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

# MSVC 下源码是 UTF-8，必须加 /utf-8，否则中文字符串会乱码
if (MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# 全部源文件构成一个可执行目标
add_executable(library
    main.cpp
    Book.cpp
    PaperBook.cpp
    Magazine.cpp
    EBook.cpp
    Person.cpp
    Reader.cpp
    Student.cpp
    Teacher.cpp
    Admin.cpp
    Record.cpp
    Library.cpp
)

# 头文件登记进目标：CLion 才会认为它们"属于项目目标"，
# 从而提供补全、跳转、检查，顶部那条黄色提示也会消失。
target_sources(library PRIVATE
    Book.h
    PaperBook.h
    Magazine.h
    EBook.h
    Person.h
    Reader.h
    Student.h
    Teacher.h
    Admin.h
    Record.h
    Library.h
    Util.h
)
