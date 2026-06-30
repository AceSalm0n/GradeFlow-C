# GUI 使用说明

当前项目提供了一个最简单的 Windows GUI 启动器，用于课程作业展示。  
它不替换原有控制台业务逻辑，而是把不同角色入口集中到一个图形窗口中。

## 编译

推荐使用 PowerShell 脚本：

```powershell
powershell -ExecutionPolicy Bypass -File .\build_gui.ps1
```

或使用批处理脚本：

```bat
build_gui.bat
```

编译完成后会生成：

- `test_main.exe`
- `admin_app.exe`
- `academic_app.exe`
- `teacher_app.exe`
- `student_app.exe`
- `sms_gui.exe`

## 启动

运行：

```bat
sms_gui.exe
```

## GUI 功能

- 提供统一图形入口窗口。
- 通过按钮启动管理员、教务员、教师、学生四个角色入口。
- 每个按钮本质上会启动 `test_main.exe`，并传入对应模式参数。
- 支持直接打开 `data/` 数据目录，便于查看生成的数据文件。

## 设计说明

- 真正的业务流程仍然在控制台窗口中运行。
- GUI 仅负责入口整合，不改动原有核心业务逻辑。
