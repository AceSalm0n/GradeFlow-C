#include "academic.h"
#include <stdio.h>

int main() {
    printf("========================================\n");
    printf("   学生成绩管理系统 - 教务员模块测试\n");
    printf("========================================\n\n");

    // 初始化数据目录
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
            printf("1. 教务员注册\n");
            printf("2. 教务员登录\n");
            printf("0. 退出系统\n");
            printf("请选择: ");
            scanf("%d", &choice);

            if (choice == 1) {
                academic_register();
            } else if (choice == 2) {
                user_id = academic_login();
                if (user_id != -1) {
                    logged_in = 1;
                    printf("\n按回车键继续...");
                    getchar();
                    getchar();
                }
            } else if (choice == 0) {
                printf("感谢使用，再见！\n");
                break;
            } else {
                printf("无效选择\n");
            }
        } else {
            // 已登录，进入教务员菜单
            academic_menu(user_id);
            logged_in = 0;
            user_id = -1;
        }
    }

    return 0;
}
