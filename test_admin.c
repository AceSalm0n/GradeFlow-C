#include "admin.h"
#include <stdio.h>

int main() {
    printf("========================================\n");
    printf("   学生成绩管理系统 - 管理员模块测试\n");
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
            printf("1. 管理员注册\n");
            printf("2. 管理员登录\n");
            printf("0. 退出系统\n");
            printf("请选择: ");
            scanf("%d", &choice);

            if (choice == 1) {
                admin_register();
            } else if (choice == 2) {
                user_id = admin_login();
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
            // 已登录，进入管理员菜单
            admin_menu(user_id);
            logged_in = 0;
            user_id = -1;
        }
    }

    return 0;
}
