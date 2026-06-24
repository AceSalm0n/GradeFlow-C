@echo off
setlocal

echo 正在编译统一测试入口...
gcc -Wall -o test_main.exe test_main.c admin.c academic.c teacher.c student.c file_manager.c -I.
if errorlevel 1 goto :fail

echo 正在编译 GUI 启动器...
gcc -Wall -mwindows -o sms_gui.exe gui_launcher.c -luser32 -lkernel32 -lshell32
if errorlevel 1 goto :fail

echo.
echo 编译完成。
echo 运行 test_main.exe 可打开统一测试入口。
echo 运行 sms_gui.exe 可打开图形界面启动器。
exit /b 0

:fail
echo.
echo 编译失败。
exit /b 1
