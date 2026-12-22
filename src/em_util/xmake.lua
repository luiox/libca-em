-- 嵌入式实用工具库（头文件内 static inline 实现不占独立编译单元）
target("em_util")
    set_kind("object")
    set_group("em")
    add_files("**.c")
    add_deps("em_base")

