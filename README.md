# 成绩管理系统

> 基于 C 语言实现的成绩管理课程作业，使用二进制文件保存数据，支持管理员、教务员、教师、学生四类角色。  
> 当前项目已经整理为更精简的结构，并补充了一个最简单的 Windows GUI 启动器，便于课程展示。

## 项目概览

| 项目 | 说明 |
|---|---|
| 开发语言 | C |
| 运行方式 | 控制台程序 + Windows 简易 GUI 启动器 |
| 数据存储 | `data/*.dat` 二进制文件 |
| 角色模块 | 管理员、教务员、教师、学生 |
| 密码处理 | XOR 对称加密 |
| 导出能力 | CSV，包含 UTF-8 BOM |

## 当前文件结构

```text
main.c
app.h
modules.h
models.h
file_manager.c
file_manager.h

admin.c
academic.c
teacher.c
student.c

test_main.c
gui_launcher.c

build_gui.bat
build_gui.ps1

README.md
GUI_USAGE.md
TEST_CHECKLIST.md
```

## 文件说明

- `models.h`：定义系统中的结构体、枚举和公共数据模型。
- `file_manager.c/.h`：负责数据文件读写、初始化以及自增 ID 管理。
- `modules.h`：统一声明四个角色模块接口，替代原先分散的角色头文件。
- `admin.c`、`academic.c`、`teacher.c`、`student.c`：分别实现四类角色的业务逻辑。
- `main.c`：传统控制台主程序入口。
- `test_main.c`：统一测试入口，也可作为按角色快速启动的入口。
- `gui_launcher.c`：最简单的 Windows GUI 启动器，通过按钮启动不同角色入口。

## 编译方式

### 1. 编译主程序

```bash
gcc -Wall -o sms.exe main.c admin.c academic.c teacher.c student.c file_manager.c -I.
```

### 2. 编译统一测试入口

```bash
gcc -Wall -o test_main.exe test_main.c admin.c academic.c teacher.c student.c file_manager.c -I.
```

### 3. 编译 GUI 启动器

推荐直接运行脚本：

```powershell
powershell -ExecutionPolicy Bypass -File .\build_gui.ps1
```

或：

```bat
build_gui.bat
```

脚本会生成：

- `test_main.exe`
- `admin_app.exe`
- `academic_app.exe`
- `teacher_app.exe`
- `student_app.exe`
- `sms_gui.exe`

## 运行方式

### 控制台主程序

```bash
sms.exe
```

### 统一测试入口

```bash
test_main.exe
```

也可以直接指定模式：

```bash
test_main.exe admin
test_main.exe academic
test_main.exe teacher
test_main.exe student
test_main.exe file
```

### 单独角色入口

```bash
admin_app.exe
academic_app.exe
teacher_app.exe
student_app.exe
```

### GUI 启动器

```bash
sms_gui.exe
```

## 数据文件

程序运行后会在 `data/` 目录下生成或使用以下文件：

- `users.dat`
- `admins.dat`
- `academic_affairs.dat`
- `teachers.dat`
- `students.dat`
- `colleges.dat`
- `majors.dat`
- `classes.dat`
- `courses.dat`
- `scores.dat`
- `time_windows.dat`
- `messages.dat`
- `auto_increment.dat`

## 本次结构整合

为减少文件数量、便于课程作业展示，项目已做以下整合：

- 原 `admin.h`、`academic.h`、`teacher.h`、`student.h` 已合并为 `modules.h`。
- 原先分散的多个测试入口文件已合并为 `test_main.c`。
- GUI 启动器改为统一启动 `test_main.exe`，并通过参数切换角色模式。

## 已知限制

- 密码仅使用 XOR 加密，只适合作业演示，不适合真实生产环境。
- 数据层基于文件实现，没有数据库事务、权限隔离和并发控制。
- 控制台输入校验仍有继续打磨空间。
- 若 Windows 终端出现中文乱码，建议编辑器和终端统一使用 UTF-8 编码。

## 相关文档

- [GUI_USAGE.md](GUI_USAGE.md)
- [TEST_CHECKLIST.md](TEST_CHECKLIST.md)
