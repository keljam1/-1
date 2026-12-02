# ============================================================================
# CMake 构建配置（等价于命令行那条 g++ 命令，只给 IDE 看，不参与程序运行逻辑）
# ----------------------------------------------------------------------------
# 【答辩定位】老师问「IDE 怎么配置 / 为什么有这个文件」→ 翻这里
#   · 只列 4 个 .cpp        → add_executable(library ...)
#   · C++11 标准            → CMAKE_CXX_STANDARD 11
#   · 编译警告              → target_compile_options(-Wall -Wextra)
#   · MSVC 中文乱码         → /utf-8
#   · exe 输出到源码目录    → CMAKE_RUNTIME_OUTPUT_DIRECTORY（保证能找到三个 txt）
#   · 头文件登记给 IDE      → target_sources(... .h)，仅影响补全跳转，不影响编译
# ============================================================================
cmake_minimum_required(VERSION 3.10)
project(LibrarySystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 关键：让 library.exe 落在源码目录，与 books.txt / users.txt / records.txt 同级。
# 程序用相对路径打开数据文件，若 exe 跑到 build/ 里就会找不到数据。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(library
    main.cpp
    Book.cpp
    User.cpp
    Library.cpp
)

# 把头文件登记到 target：CLion / VS Code CMake Tools 才会给补全和跳转
target_sources(library PRIVATE
    Util.h
    Book.h
    User.h
    Library.h
)

if(MSVC)
    target_compile_options(library PRIVATE /utf-8 /W4)
else()
    target_compile_options(library PRIVATE -Wall -Wextra)
endif()
