#include "modules.h"
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

#if !defined(ROLE_APP_ADMIN) && !defined(ROLE_APP_ACADEMIC) && \
    !defined(ROLE_APP_TEACHER) && !defined(ROLE_APP_STUDENT)
#error "Define one ROLE_APP_* macro when building role_app.c"
#endif

static void flush_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard */
    }
}

static int read_menu_choice(void) {
    int choice;
    if (scanf("%d", &choice) != 1) {
        if (feof(stdin)) {
            return -99;
        }
        flush_line();
        return -1;
    }
    return choice;
}

static int run_role_entry(
    const char* title,
    const char* register_label,
    const char* login_label,
    int (*do_register)(void),
    int (*do_login)(void),
    void (*do_menu)(int)) {
    int logged_in = 0;
    int user_id = -1;

    while (1) {
        if (!logged_in) {
            int choice;

            printf("\n========================================\n");
            printf("   成绩管理系统 - %s\n", title);
            printf("========================================\n");
            printf("1. %s\n", register_label);
            printf("2. %s\n", login_label);
            printf("0. 退出系统\n");
            printf("请选择: ");

            choice = read_menu_choice();
            if (choice == -99) {
                printf("\n输入结束，退出系统\n");
                break;
            }
            if (choice == -1) {
                printf("无效输入\n");
                continue;
            }

            if (choice == 1) {
                do_register();
            } else if (choice == 2) {
                user_id = do_login();
                if (user_id != -1) {
                    logged_in = 1;
                }
            } else if (choice == 0) {
                printf("感谢使用，再见！\n");
                break;
            } else {
                printf("无效选择\n");
            }
        } else {
            do_menu(user_id);
            logged_in = 0;
            user_id = -1;
        }
    }

    return 0;
}

int main(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    if (init_data_directory() != 0) {
        printf("[错误] 无法初始化数据目录\n");
        return 1;
    }

#ifdef ROLE_APP_ADMIN
    return run_role_entry("管理员模块", "管理员注册", "管理员登录",
                          admin_register, admin_login, admin_menu);
#elif defined(ROLE_APP_ACADEMIC)
    return run_role_entry("教务员模块", "教务员注册", "教务员登录",
                          academic_register, academic_login, academic_menu);
#elif defined(ROLE_APP_TEACHER)
    return run_role_entry("教师模块", "教师注册", "教师登录",
                          teacher_register, teacher_login, teacher_menu);
#else
    return run_role_entry("学生模块", "学生注册", "学生登录",
                          student_register, student_login, student_menu);
#endif
}
