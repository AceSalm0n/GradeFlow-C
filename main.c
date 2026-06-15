#include "app.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>   // 设置控制台为 UTF-8，保证中文与框线正常显示
#endif

// ==================== 通用 UI 工具 ====================

/**
 * 读取一个整数菜单选项；遇到 EOF 返回特殊值 -99（供上层安全退出）。
 * 非数字输入清空缓冲并返回 -1（视为无效选择）。
 */
static int read_choice(void) {
    int choice;
    int r = scanf("%d", &choice);
    if (r == EOF) {
        return -99;          // EOF：通知上层退出
    }
    if (r != 1) {
        // 清空当前行的非法输入
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { /* 丢弃 */ }
        return -1;           // 无效输入
    }
    return choice;
}

/**
 * 打印一行居中文本，两侧用 ASCII 框线包裹（框内宽度 INNER_W 个显示列）。
 * 注意：中文按 2 列宽估算，纯英文/数字按 1 列。
 */
#define INNER_W 40

/**
 * 估算字符串显示宽度：非 ASCII 字节（UTF-8 多字节）整体按中文 2 列计。
 * 简化处理：每 3 字节 UTF-8 中文算 2 列，ASCII 算 1 列。
 */
static int disp_width(const char* s) {
    int w = 0;
    for (const unsigned char* p = (const unsigned char*)s; *p; ) {
        if (*p < 0x80) { w += 1; p += 1; }
        else           { w += 2; p += 3; } // 假定为3字节UTF-8汉字
    }
    return w;
}

/** 顶部边框 */
static void box_top(void) {
    printf("╔");
    for (int i = 0; i < INNER_W; i++) printf("═");
    printf("╗\n");
}
/** 底部边框 */
static void box_bottom(void) {
    printf("╚");
    for (int i = 0; i < INNER_W; i++) printf("═");
    printf("╝\n");
}
/** 分隔线 */
static void box_sep(void) {
    printf("╟");
    for (int i = 0; i < INNER_W; i++) printf("─");
    printf("╢\n");
}
/** 居中标题行 */
static void box_center(const char* text) {
    int w = disp_width(text);
    int pad = INNER_W - w;
    if (pad < 0) pad = 0;
    int left = pad / 2, right = pad - left;
    printf("║");
    for (int i = 0; i < left; i++) printf(" ");
    printf("%s", text);
    for (int i = 0; i < right; i++) printf(" ");
    printf("║\n");
}
/** 左对齐菜单项行（前置两空格缩进） */
static void box_item(const char* text) {
    int w = disp_width(text) + 2; // +2 缩进
    int pad = INNER_W - w;
    if (pad < 0) pad = 0;
    printf("║  %s", text);
    for (int i = 0; i < pad; i++) printf(" ");
    printf("║\n");
}

// ==================== 角色分发 ====================

/**
 * 通用角色入口：显示"注册 / 登录 / 返回"子菜单，
 * 登录成功后调用该角色自己的菜单函数（其内部已维护各自全局状态）。
 *
 * 参数：
 *   role_title  - 角色名（用于标题）
 *   do_register - 该角色注册函数指针
 *   do_login    - 该角色登录函数指针（返回 user_id，失败 -1）
 *   do_menu     - 该角色主菜单函数指针（参数为 user_id）
 */
static void role_entry(const char* role_title,
                       int (*do_register)(void),
                       int (*do_login)(void),
                       void (*do_menu)(int)) {
    while (1) {
        char title[64];
        snprintf(title, sizeof(title), "%s 入口", role_title);

        box_top();
        box_center(title);
        box_sep();
        box_item("1. 注册账号");
        box_item("2. 登录");
        box_item("0. 返回主菜单");
        box_bottom();
        printf("请选择 > ");

        int choice = read_choice();
        if (choice == -99) {            // EOF
            printf("\n输入结束，返回主菜单\n");
            return;
        }

        switch (choice) {
            case 1:
                do_register();
                break;
            case 2: {
                int user_id = do_login();
                if (user_id != -1) {
                    do_menu(user_id);   // 进入角色功能菜单，返回后回到本入口
                }
                break;
            }
            case 0:
                return;
            default:
                printf("无效选择，请重新输入\n");
                break;
        }
    }
}

// ==================== 主菜单 ====================

static void print_main_menu(void) {
    box_top();
    box_center("学 生 成 绩 管 理 系 统");
    box_sep();
    box_item("1. 管理员  (学院/专业/班级)");
    box_item("2. 教务员  (科目/考生/时间窗口)");
    box_item("3. 教师    (成绩录入/导出)");
    box_item("4. 学生    (查看/导出/留言)");
    box_item("0. 退出系统");
    box_bottom();
    printf("请选择角色 > ");
}

int main(void) {
#ifdef _WIN32
    // 控制台切换到 UTF-8 代码页，保证中文与框线字符正确显示
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    // 初始化数据目录与文件
    if (init_data_directory() != 0) {
        printf("[致命错误] 无法初始化数据目录，程序退出\n");
        return 1;
    }

    while (1) {
        printf("\n");
        print_main_menu();

        int choice = read_choice();
        if (choice == -99) {            // EOF：安全退出
            printf("\n输入结束，系统退出。\n");
            break;
        }

        switch (choice) {
            case 1:
                role_entry("管理员", admin_register, admin_login, admin_menu);
                break;
            case 2:
                role_entry("教务员", academic_register, academic_login, academic_menu);
                break;
            case 3:
                role_entry("教师", teacher_register, teacher_login, teacher_menu);
                break;
            case 4:
                role_entry("学生", student_register, student_login, student_menu);
                break;
            case 0:
                printf("\n感谢使用，再见！\n");
                return 0;
            default:
                printf("无效选择，请重新输入\n");
                break;
        }
    }

    return 0;
}

