#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define APP_CLASS_NAME L"SMSGuiLauncherWindow"
#define APP_TITLE L"成绩管理系统"

#define IDC_BTN_ADMIN 1001
#define IDC_BTN_ACADEMIC 1002
#define IDC_BTN_TEACHER 1003
#define IDC_BTN_STUDENT 1004
#define IDC_BTN_DATA 1005
#define IDC_BTN_ABOUT 1006

static const wchar_t* kLauncherExe = L"test_main.exe";

static void show_message(HWND hwnd, UINT flags, const wchar_t* title, const wchar_t* text) {
    MessageBoxW(hwnd, text, title, flags | MB_SETFOREGROUND);
}

static BOOL file_exists(const wchar_t* path) {
    DWORD attrs = GetFileAttributesW(path);
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static void launch_console_app(HWND hwnd, const wchar_t* mode_name, const wchar_t* role_name) {
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    wchar_t command_line[MAX_PATH];

    if (!file_exists(kLauncherExe)) {
        wchar_t message[512];
        swprintf(
            message,
            sizeof(message) / sizeof(message[0]),
            L"未找到 %ls。\n\n请先编译统一入口程序，例如：\n"
            L"gcc -Wall -finput-charset=UTF-8 -fexec-charset=UTF-8 -o test_main.exe test_main.c admin.c academic.c teacher.c student.c file_manager.c -I.",
            kLauncherExe
        );
        show_message(hwnd, MB_ICONWARNING, L"缺少可执行文件", message);
        return;
    }

    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    swprintf(
        command_line,
        sizeof(command_line) / sizeof(command_line[0]),
        L"\"%ls\" %ls",
        kLauncherExe,
        mode_name
    );

    if (!CreateProcessW(
            NULL,
            command_line,
            NULL,
            NULL,
            FALSE,
            CREATE_NEW_CONSOLE,
            NULL,
            NULL,
            &si,
            &pi)) {
        wchar_t message[256];
        swprintf(
            message,
            sizeof(message) / sizeof(message[0]),
            L"启动 %ls 模块失败。",
            role_name
        );
        show_message(hwnd, MB_ICONERROR, L"启动失败", message);
        return;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

static void open_data_folder(HWND hwnd) {
    if (!CreateDirectoryW(L"data", NULL)) {
        DWORD err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS) {
            show_message(hwnd, MB_ICONERROR, L"目录错误", L"创建 data 目录失败。");
            return;
        }
    }

    if ((INT_PTR)ShellExecuteW(hwnd, L"open", L"data", NULL, NULL, SW_SHOWNORMAL) <= 32) {
        show_message(hwnd, MB_ICONERROR, L"目录错误", L"打开 data 目录失败。");
    }
}

static void create_button(HWND hwnd, const wchar_t* text, int id, int x, int y, int w, int h) {
    CreateWindowW(
        L"BUTTON",
        text,
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        x, y, w, h,
        hwnd,
        (HMENU)(INT_PTR)id,
        (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
        NULL
    );
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_CREATE:
            CreateWindowW(
                L"STATIC",
                L"成绩管理系统\n课程作业最简 GUI 启动器",
                WS_VISIBLE | WS_CHILD,
                24, 20, 340, 40,
                hwnd,
                NULL,
                (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
                NULL
            );

            create_button(hwnd, L"管理员", IDC_BTN_ADMIN, 24, 80, 150, 38);
            create_button(hwnd, L"教务员", IDC_BTN_ACADEMIC, 194, 80, 150, 38);
            create_button(hwnd, L"教师", IDC_BTN_TEACHER, 24, 132, 150, 38);
            create_button(hwnd, L"学生", IDC_BTN_STUDENT, 194, 132, 150, 38);
            create_button(hwnd, L"打开数据目录", IDC_BTN_DATA, 24, 196, 150, 34);
            create_button(hwnd, L"关于", IDC_BTN_ABOUT, 194, 196, 150, 34);
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case IDC_BTN_ADMIN:
                    launch_console_app(hwnd, L"admin", L"管理员");
                    return 0;
                case IDC_BTN_ACADEMIC:
                    launch_console_app(hwnd, L"academic", L"教务员");
                    return 0;
                case IDC_BTN_TEACHER:
                    launch_console_app(hwnd, L"teacher", L"教师");
                    return 0;
                case IDC_BTN_STUDENT:
                    launch_console_app(hwnd, L"student", L"学生");
                    return 0;
                case IDC_BTN_DATA:
                    open_data_folder(hwnd);
                    return 0;
                case IDC_BTN_ABOUT:
                    show_message(
                        hwnd,
                        MB_ICONINFORMATION,
                        L"关于",
                        L"这个 GUI 保留现有 C 语言业务模块不变。\n"
                        L"点击按钮后，会在新的控制台窗口中打开对应角色模块。"
                    );
                    return 0;
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int cmd_show) {
    WNDCLASSW wc;
    HWND hwnd;
    MSG msg;

    (void)prev_instance;
    (void)cmd_line;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = APP_CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassW(&wc)) {
        show_message(NULL, MB_ICONERROR, L"启动错误", L"注册主窗口失败。");
        return 1;
    }

    hwnd = CreateWindowExW(
        0,
        APP_CLASS_NAME,
        APP_TITLE,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        390, 290,
        NULL,
        NULL,
        instance,
        NULL
    );

    if (hwnd == NULL) {
        show_message(NULL, MB_ICONERROR, L"启动错误", L"创建主窗口失败。");
        return 1;
    }

    ShowWindow(hwnd, cmd_show);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}
#else
int main(void) {
    return 0;
}
#endif
