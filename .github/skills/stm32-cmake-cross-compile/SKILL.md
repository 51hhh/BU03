---
name: stm32-cmake-cross-compile
description: Use when building STM32 firmware with CMake and arm-none-eabi-gcc, switching build roles/configurations, or diagnosing MinGW Makefiles build failures. Triggers on compiler errors, linker issues, or CMake cache corruption.
---

# STM32 CMake 交叉编译

## Overview
使用 CMake + MinGW Makefiles + arm-none-eabi-gcc 工具链编译 STM32 裸机固件。

## 编译命令

```powershell
# 标准编译
cmake --build D:\path\cmake-build-debug --target LED.elf -- -j 14

# CLion 的 CMake（带完整路径）
& "E:\CLion 2026.1\bin\cmake\win\x64\bin\cmake.exe" --build cmake-build-debug --target LED.elf -- -j 14
```

## 角色/配置切换

通过 `CMakeLists.txt` 中的宏定义切换：

```cmake
add_definitions(-DUWB_ROLE=0)  # TAG
add_definitions(-DUWB_ROLE=1)  # ANCHOR
```

**切换后必须**：
1. 重新运行 cmake configure（`cmake -B cmake-build-debug -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug`）
2. 编译

## 常见问题

### --clean-first 导致 cache 丢失

```
Error: could not load cache
```

**原因**：`--clean-first` 删除了 `CMakeCache.txt`  
**修复**：

```powershell
# 先配置
& "E:\CLion 2026.1\bin\cmake\win\x64\bin\cmake.exe" -B cmake-build-debug -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug

# 再编译
cmake --build cmake-build-debug --target LED.elf -- -j 14
```

### 依赖文件缺失

```
Fatal error: can't create CMakeFiles\LED.elf.dir\...obj: No such file or directory
```

**原因**：cmake configure 后目录结构不完整  
**修复**：重新 configure，不要直接 clean-first

### PowerShell 中带空格路径

```powershell
# ❌ 错误
"E:\CLion 2026.1\bin\cmake" -B ...  # PowerShell 当作字符串

# ✅ 正确
& "E:\CLion 2026.1\bin\cmake\win\x64\bin\cmake.exe" -B ...  # 用 & 调用运算符
```

## 编译产物

| 文件 | 用途 |
|------|------|
| `LED.elf` | 带调试符号，用于 GDB/烧录 |
| `LED.hex` | Intel HEX 格式 |
| `LED.bin` | 纯二进制 |
| `LED.map` | 链接器映射（内存布局） |

## 内存使用查看

编译末尾自动输出：
```
Memory region    Used Size   Region Size  %age Used
      CCMRAM:        0 B        64 KB      0.00%
         RAM:     7336 B       128 KB      5.60%
       FLASH:    81236 B         1 MB      7.75%
```

## 典型大小参考

| 配置 | FLASH | RAM |
|------|-------|-----|
| TAG (ROLE=0) | ~81236 B | ~7336 B |
| ANCHOR (ROLE=1) | ~81124 B | ~7336 B |
