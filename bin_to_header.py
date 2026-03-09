#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
二进制文件转C头文件工具
将 shellcode.bin 转换为 shellcode_data.h，方便嵌入到其他程序中
"""

import sys
import os

def bin_to_header(bin_file, header_file, array_name="shellcode_data"):
    """
    将二进制文件转换为C头文件

    Args:
        bin_file: 输入的二进制文件路径
        header_file: 输出的头文件路径
        array_name: 数组变量名
    """
    try:
        # 读取二进制文件
        with open(bin_file, 'rb') as f:
            data = f.read()

        if len(data) == 0:
            print(f"警告: {bin_file} 是空文件")
            return False

        # 生成头文件
        with open(header_file, 'w', encoding='utf-8') as f:
            # 写入头文件保护
            guard = os.path.basename(header_file).upper().replace('.', '_').replace('-', '_')
            f.write(f"#ifndef {guard}\n")
            f.write(f"#define {guard}\n\n")

            # 写入注释
            f.write("/*\n")
            f.write(" * 自动生成的shellcode数据文件\n")
            f.write(f" * 源文件: {os.path.basename(bin_file)}\n")
            f.write(f" * 大小: {len(data)} 字节\n")
            f.write(" * 警告: 请勿手动修改此文件\n")
            f.write(" */\n\n")

            # 写入数组声明
            f.write(f"const unsigned char {array_name}[] = {{\n")

            # 每行16个字节
            bytes_per_line = 16
            for i in range(0, len(data), bytes_per_line):
                chunk = data[i:i+bytes_per_line]
                hex_values = ', '.join(f'0x{b:02x}' for b in chunk)
                f.write(f"    {hex_values}")

                # 最后一行不加逗号
                if i + bytes_per_line < len(data):
                    f.write(',')

                f.write('\n')

            f.write("};\n\n")

            # 写入大小常量
            f.write(f"const unsigned int {array_name}_size = sizeof({array_name});\n\n")

            # 兼容旧的变量名
            f.write(f"// 兼容性别名\n")
            f.write(f"#define shellcode_size {array_name}_size\n\n")

            # 结束头文件保护
            f.write(f"#endif // {guard}\n")

        print(f"✓ 成功生成头文件: {header_file}")
        print(f"  - 数组名: {array_name}")
        print(f"  - 大小: {len(data)} 字节")
        return True

    except FileNotFoundError:
        print(f"错误: 找不到文件 {bin_file}")
        return False
    except Exception as e:
        print(f"错误: {e}")
        return False

def main():
    if len(sys.argv) < 3:
        print("用法: python bin_to_header.py <输入.bin> <输出.h> [数组名]")
        print("示例: python bin_to_header.py shellcode.bin shellcode_data.h shellcode_data")
        sys.exit(1)

    bin_file = sys.argv[1]
    header_file = sys.argv[2]
    array_name = sys.argv[3] if len(sys.argv) > 3 else "shellcode_data"

    success = bin_to_header(bin_file, header_file, array_name)
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
