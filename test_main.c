#include "modules.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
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

static int run_file_io_demo(void) {
    printf("=== 成绩管理系统 - 文件I/O测试 ===\n\n");

    printf("1. 初始化数据目录...\n");
    if (init_data_directory() != 0) {
        printf("   [失败] 无法创建数据目录\n");
        return 1;
    }
    printf("   [成功] 数据目录已创建\n\n");

    printf("2. 测试写入学院数据...\n");
    {
        College colleges[3] = {
            {1, "计算机学院", "CS", false},
            {2, "软件学院", "SE", false},
            {3, "信息安全学院", "IS", false}
        };
        if (write_colleges(colleges, 3) != 0) {
            printf("   [失败] 写入学院数据失败\n");
            return 1;
        }
    }
    printf("   [成功] 已写入3条学院数据\n\n");

    printf("3. 测试追加专业数据...\n");
    {
        Major major1 = {1, 1, "软件工程", "SE01", false};
        Major major2 = {2, 1, "计算机科学与技术", "CS01", false};
        if (append_major(&major1) != 0 || append_major(&major2) != 0) {
            printf("   [失败] 追加专业数据失败\n");
            return 1;
        }
    }
    printf("   [成功] 已追加2条专业数据\n\n");

    printf("4. 测试业务数据写入...\n");
    {
        User user = {
            .id = 1,
            .username = "admin",
            .password_hash = "dummy_hash_for_test",
            .salt = "dummy_salt",
            .role = ROLE_ADMIN,
            .is_active = true,
            .created_at = time(NULL)
        };
        Student student = {
            .id = 1,
            .user_id = 1,
            .student_id = "2024001001",
            .name = "张三",
            .class_id = 1,
            .phone = "13800138000",
            .is_deleted = false
        };
        Course course = {
            .id = 1,
            .code = "CS101",
            .name = "数据结构",
            .credit = 4,
            .teacher_id = 1,
            .daily_ratio = 0.3f,
            .experiment_ratio = 0.2f,
            .exam_ratio = 0.5f,
            .is_deleted = false
        };

        if (append_user(&user) != 0 ||
            append_student(&student) != 0 ||
            append_course(&course) != 0) {
            printf("   [失败] 业务数据写入失败\n");
            return 1;
        }
    }
    printf("   [成功] 示例业务数据写入完成\n\n");

    printf("=== 文件I/O测试完成 ===\n");
    return 0;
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

static int dispatch_mode(const char* mode) {
    if (strcmp(mode, "admin") == 0) {
        return run_role_entry("管理员模块", "管理员注册", "管理员登录",
                              admin_register, admin_login, admin_menu);
    }
    if (strcmp(mode, "academic") == 0) {
        return run_role_entry("教务员模块", "教务员注册", "教务员登录",
                              academic_register, academic_login, academic_menu);
    }
    if (strcmp(mode, "teacher") == 0) {
        return run_role_entry("教师模块", "教师注册", "教师登录",
                              teacher_register, teacher_login, teacher_menu);
    }
    if (strcmp(mode, "student") == 0) {
        return run_role_entry("学生模块", "学生注册", "学生登录",
                              student_register, student_login, student_menu);
    }
    if (strcmp(mode, "file") == 0) {
        return run_file_io_demo();
    }

    printf("未知模式: %s\n", mode);
    printf("可用模式: admin, academic, teacher, student, file\n");
    return 1;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    if (init_data_directory() != 0) {
        printf("[错误] 无法初始化数据目录\n");
        return 1;
    }

    if (argc >= 2) {
        return dispatch_mode(argv[1]);
    }

    while (1) {
        int choice;

        printf("\n========================================\n");
        printf("         成绩管理系统 - 统一测试入口\n");
        printf("========================================\n");
        printf("1. 管理员模块\n");
        printf("2. 教务员模块\n");
        printf("3. 教师模块\n");
        printf("4. 学生模块\n");
        printf("5. 文件I/O测试\n");
        printf("0. 退出\n");
        printf("请选择: ");

        choice = read_menu_choice();
        if (choice == -99) {
            printf("\n输入结束，退出系统\n");
            return 0;
        }
        if (choice == -1) {
            printf("无效输入\n");
            continue;
        }

        switch (choice) {
            case 1: dispatch_mode("admin"); break;
            case 2: dispatch_mode("academic"); break;
            case 3: dispatch_mode("teacher"); break;
            case 4: dispatch_mode("student"); break;
            case 5: dispatch_mode("file"); break;
            case 0: return 0;
            default: printf("无效选择\n"); break;
        }
    }
}
