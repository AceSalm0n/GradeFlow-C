@echo off
setlocal

chcp 65001 >nul

set COMMON_FLAGS=-Wall -finput-charset=UTF-8 -fexec-charset=UTF-8

echo 正在编译统一测试入口...
gcc %COMMON_FLAGS% -o test_main.exe test_main.c admin.c academic.c teacher.c student.c file_manager.c -I.
if errorlevel 1 goto :fail

echo 正在编译单独角色入口...
gcc %COMMON_FLAGS% -DROLE_APP_ADMIN -o admin_app.exe role_app.c admin.c academic.c teacher.c student.c file_manager.c -I.
if errorlevel 1 goto :fail
gcc %COMMON_FLAGS% -DROLE_APP_ACADEMIC -o academic_app.exe role_app.c admin.c academic.c teacher.c student.c file_manager.c -I.
if errorlevel 1 goto :fail
gcc %COMMON_FLAGS% -DROLE_APP_TEACHER -o teacher_app.exe role_app.c admin.c academic.c teacher.c student.c file_manager.c -I.
if errorlevel 1 goto :fail
gcc %COMMON_FLAGS% -DROLE_APP_STUDENT -o student_app.exe role_app.c admin.c academic.c teacher.c student.c file_manager.c -I.
if errorlevel 1 goto :fail

echo 正在编译 GUI 启动器...
gcc %COMMON_FLAGS% -mwindows -o sms_gui.exe gui_launcher.c -luser32 -lkernel32 -lshell32
if errorlevel 1 goto :fail

echo.
echo 编译完成。
echo 运行 test_main.exe 可打开统一测试入口。
echo 运行 admin_app.exe、academic_app.exe、teacher_app.exe、student_app.exe 可打开单独角色入口。
echo 运行 sms_gui.exe 可打开图形界面启动器。
exit /b 0

:fail
echo.
echo 编译失败。
exit /b 1
