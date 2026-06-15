#include "teacher.h"
#include <stdio.h>

int main() {
    printf("========================================\n");
    printf("   学生成绩管理系统 - 教师模块测试\n");
    printf("========================================\n\n");

    if (init_data_directory() != 0) {
        printf("[错误] 无法初始化数据目录\n");
        return 1;
    }

    int choice;
    int logged_in = 0;
    int user_id = -1;

    while (1) {
        if (!logged_in) {
            printf("\n========== 主菜单 ==========\n");
            printf("1. 教师注册\n");
            printf("2. 教师登录\n");
            printf("0. 退出系统\n");
            printf("请选择: ");
            if (scanf("%d", &choice) != 1) {
                if (feof(stdin)) { printf("\n输入结束，退出系统\n"); break; }
                while (getchar() != '\n');
                continue;
            }

            if (choice == 1) {
                teacher_register();
            } else if (choice == 2) {
                user_id = teacher_login();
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
            teacher_menu(user_id);
            logged_in = 0;
            user_id = -1;
        }
    }

    return 0;
}
