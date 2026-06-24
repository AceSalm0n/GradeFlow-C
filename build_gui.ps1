$ErrorActionPreference = "Stop"

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$commonFlags = @(
    "-Wall",
    "-finput-charset=UTF-8",
    "-fexec-charset=UTF-8"
)

Write-Host "正在编译统一测试入口..."
gcc @commonFlags -o test_main.exe test_main.c admin.c academic.c teacher.c student.c file_manager.c -I.

Write-Host "正在编译 GUI 启动器..."
gcc @commonFlags -mwindows -o sms_gui.exe gui_launcher.c -luser32 -lkernel32 -lshell32

Write-Host ""
Write-Host "编译完成。"
Write-Host "运行 test_main.exe 可打开统一测试入口。"
Write-Host "运行 sms_gui.exe 可打开图形界面启动器。"
