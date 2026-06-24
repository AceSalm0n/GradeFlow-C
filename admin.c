#include "modules.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// XOR 加密密钥（可自定义）
#define XOR_KEY "StudentManagementSystem2024"

// ==================== 加密/解密 ====================

/**
 * XOR 加密/解密函数（对称加密）
 * 参数：
 *   input - 输入字符串
 *   output - 输出缓冲区
 *   key - 加密密钥
 */
static void xor_encrypt_decrypt(const char* input, char* output, const char* key) {
    int input_len = strlen(input);
    int key_len = strlen(key);

    for (int i = 0; i < input_len; i++) {
        output[i] = input[i] ^ key[i % key_len];
    }
    output[input_len] = '\0';
}

// ==================== 用户认证 ====================

/**
 * 管理员注册
 * 功能：创建新管理员账号，用户名不能重复
 * 返回值：成功返回新用户ID，失败返回-1
 */
int admin_register() {
    printf("\n========== 管理员注册 ==========\n");

    char username[32];
    char password[65];

    // 输入用户名
    printf("请输入用户名: ");
    scanf("%31s", username);

    // 检查用户名是否重复
    User* users = NULL;
    int user_count = 0;
    read_users(&users, &user_count);

    for (int i = 0; i < user_count; i++) {
        if (!users[i].is_active) continue;
        if (strcmp(users[i].username, username) == 0) {
            printf("[错误] 用户名已存在，请更换用户名！\n");
            free(users);
            return -1;
        }
    }
    free(users);

    // 输入密码
    printf("请输入密码: ");
    scanf("%64s", password);

    // 创建新用户
    User new_user;
    new_user.id = get_next_id("users");
    if (new_user.id == -1) {
        printf("[错误] 无法生成用户ID\n");
        return -1;
    }

    strncpy(new_user.username, username, sizeof(new_user.username) - 1);
    new_user.username[sizeof(new_user.username) - 1] = '\0';

    // XOR 加密密码
    xor_encrypt_decrypt(password, new_user.password_hash, XOR_KEY);
    strcpy(new_user.salt, ""); // XOR加密不需要盐值
    new_user.role = ROLE_ADMIN;
    new_user.is_active = true;
    new_user.created_at = time(NULL);

    // 写入用户表
    if (append_user(&new_user) != 0) {
        printf("[错误] 写入用户表失败\n");
        return -1;
    }

    // 创建管理员详情记录
    Admin new_admin;
    new_admin.id = get_next_id("admins");
    new_admin.user_id = new_user.id;
    strncpy(new_admin.name, username, sizeof(new_admin.name) - 1);
    strcpy(new_admin.phone, "");
    new_admin.is_deleted = false;

    if (append_admin(&new_admin) != 0) {
        printf("[错误] 写入管理员表失败\n");
        return -1;
    }

    printf("[成功] 管理员账号注册成功！用户ID: %d\n", new_user.id);
    return new_user.id;
}

/**
 * 管理员登录
 * 功能：验证用户名和密码，连续错误3次锁定
 * 返回值：成功返回用户ID，失败返回-1
 */
int admin_login() {
    printf("\n========== 管理员登录 ==========\n");

    char username[32];
    char password[65];
    int fail_count = 0;

    while (fail_count < 3) {
        // 输入用户名和密码
        printf("请输入用户名: ");
        scanf("%31s", username);
        printf("请输入密码: ");
        scanf("%64s", password);

        // 读取用户表
        User* users = NULL;
        int user_count = 0;
        if (read_users(&users, &user_count) != 0) {
            printf("[错误] 读取用户表失败\n");
            return -1;
        }

        // 查找用户
        int found = 0;
        int user_id = -1;
        for (int i = 0; i < user_count; i++) {
            if (!users[i].is_active) continue;
            if (strcmp(users[i].username, username) == 0) {
                found = 1;
                user_id = users[i].id;

                // 解密密码并比对
                char decrypted[65];
                xor_encrypt_decrypt(users[i].password_hash, decrypted, XOR_KEY);

                if (strcmp(decrypted, password) == 0 && users[i].role == ROLE_ADMIN) {
                    printf("[成功] 登录成功！欢迎管理员 %s\n", username);
                    free(users);
                    return user_id;
                } else {
                    printf("[错误] 密码错误或非管理员账号\n");
                    break;
                }
            }
        }

        free(users);

        if (!found) {
            printf("[错误] 用户名不存在\n");
        }

        fail_count++;
        if (fail_count < 3) {
            printf("还有 %d 次尝试机会\n", 3 - fail_count);
        }
    }

    printf("[错误] 连续3次登录失败，本次会话已锁定\n");
    return -1;
}

// ==================== 学院管理 ====================

/**
 * 添加学院
 * 功能：输入学院编号和名称，写入colleges.dat
 * 返回值：成功返回0，失败返回-1
 */
int admin_add_college() {
    printf("\n========== 添加学院 ==========\n");

    College new_college;
    new_college.id = get_next_id("colleges");
    if (new_college.id == -1) {
        printf("[错误] 无法生成学院ID\n");
        return -1;
    }

    // 输入学院编号
    printf("请输入学院编号: ");
    scanf("%15s", new_college.code);

    // 输入学院名称
    printf("请输入学院名称: ");
    scanf("%63s", new_college.name);

    new_college.is_deleted = false;

    // 写入文件
    if (append_college(&new_college) != 0) {
        printf("[错误] 写入学院数据失败\n");
        return -1;
    }

    printf("[成功] 学院添加成功！学院ID: %d\n", new_college.id);
    return 0;
}

/**
 * 删除学院
 * 功能：根据学院ID删除，级联删除该学院下的所有专业和班级
 * 参数：college_id - 学院ID
 * 返回值：成功返回0，失败返回-1
 */
int admin_delete_college(int college_id) {
    printf("\n========== 删除学院 ==========\n");

    // 读取学院数据
    College* colleges = NULL;
    int college_count = 0;
    if (read_colleges(&colleges, &college_count) != 0) {
        printf("[错误] 读取学院数据失败\n");
        return -1;
    }

    // 查找学院
    int college_index = -1;
    for (int i = 0; i < college_count; i++) {
        if (colleges[i].id == college_id && !colleges[i].is_deleted) {
            college_index = i;
            break;
        }
    }

    if (college_index == -1) {
        printf("[错误] 学院不存在\n");
        free(colleges);
        return -1;
    }

    // 统计该学院下的专业和班级数量
    Major* majors = NULL;
    int major_count = 0;
    read_majors(&majors, &major_count);

    Class* classes = NULL;
    int class_count = 0;
    read_classes(&classes, &class_count);

    int major_to_delete = 0;
    int class_to_delete = 0;

    // 统计该学院下的专业
    int* major_ids = (int*)malloc(sizeof(int) * major_count);
    for (int i = 0; i < major_count; i++) {
        if (majors[i].college_id == college_id && !majors[i].is_deleted) {
            major_ids[major_to_delete++] = majors[i].id;
        }
    }

    // 统计这些专业下的班级
    for (int i = 0; i < class_count; i++) {
        if (classes[i].is_deleted) continue;
        for (int j = 0; j < major_to_delete; j++) {
            if (classes[i].major_id == major_ids[j]) {
                class_to_delete++;
                break;
            }
        }
    }

    // 提示确认
    printf("警告：删除学院 [%s] 将同时删除 %d 个专业和 %d 个班级\n",
           colleges[college_index].name, major_to_delete, class_to_delete);
    printf("确认删除？(y/n): ");
    char confirm;
    scanf(" %c", &confirm);

    if (confirm != 'y' && confirm != 'Y') {
        printf("取消删除\n");
        free(colleges);
        free(majors);
        free(classes);
        free(major_ids);
        return 0;
    }

    // 执行删除
    colleges[college_index].is_deleted = true;

    // 删除专业
    for (int i = 0; i < major_count; i++) {
        if (majors[i].college_id == college_id) {
            majors[i].is_deleted = true;
        }
    }

    // 删除班级
    for (int i = 0; i < class_count; i++) {
        for (int j = 0; j < major_to_delete; j++) {
            if (classes[i].major_id == major_ids[j]) {
                classes[i].is_deleted = true;
                break;
            }
        }
    }

    // 写回文件
    write_colleges(colleges, college_count);
    write_majors(majors, major_count);
    write_classes(classes, class_count);

    free(colleges);
    free(majors);
    free(classes);
    free(major_ids);

    printf("[成功] 学院及其下属专业、班级已删除\n");
    return 0;
}

/**
 * 列出所有学院
 * 功能：显示所有未删除的学院信息
 */
void admin_list_colleges() {
    printf("\n========== 学院列表 ==========\n");

    College* colleges = NULL;
    int college_count = 0;

    if (read_colleges(&colleges, &college_count) != 0) {
        printf("[错误] 读取学院数据失败\n");
        return;
    }

    printf("%-5s %-10s %-30s\n", "ID", "学院编号", "学院名称");
    printf("--------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < college_count; i++) {
        if (!colleges[i].is_deleted) {
            printf("%-5d %-10s %-30s\n",
                   colleges[i].id,
                   colleges[i].code,
                   colleges[i].name);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无学院数据\n");
    } else {
        printf("--------------------------------------------------\n");
        printf("共 %d 个学院\n", active_count);
    }

    free(colleges);
}

// ==================== 专业管理 ====================

/**
 * 添加专业
 * 功能：选择所属学院，输入专业编号和名称，写入majors.dat
 * 返回值：成功返回0，失败返回-1
 */
int admin_add_major() {
    printf("\n========== 添加专业 ==========\n");

    // 先列出所有学院
    admin_list_colleges();

    Major new_major;
    new_major.id = get_next_id("majors");
    if (new_major.id == -1) {
        printf("[错误] 无法生成专业ID\n");
        return -1;
    }

    // 选择所属学院
    printf("\n请输入所属学院ID: ");
    scanf("%d", &new_major.college_id);

    // 验证学院是否存在
    College* colleges = NULL;
    int college_count = 0;
    read_colleges(&colleges, &college_count);

    int college_exists = 0;
    for (int i = 0; i < college_count; i++) {
        if (colleges[i].id == new_major.college_id && !colleges[i].is_deleted) {
            college_exists = 1;
            break;
        }
    }
    free(colleges);

    if (!college_exists) {
        printf("[错误] 学院不存在\n");
        return -1;
    }

    // 输入专业编号
    printf("请输入专业编号: ");
    scanf("%15s", new_major.code);

    // 输入专业名称
    printf("请输入专业名称: ");
    scanf("%63s", new_major.name);

    new_major.is_deleted = false;

    // 写入文件
    if (append_major(&new_major) != 0) {
        printf("[错误] 写入专业数据失败\n");
        return -1;
    }

    printf("[成功] 专业添加成功！专业ID: %d\n", new_major.id);
    return 0;
}

/**
 * 删除专业
 * 功能：根据专业ID删除，级联删除该专业下的所有班级
 * 参数：major_id - 专业ID
 * 返回值：成功返回0，失败返回-1
 */
int admin_delete_major(int major_id) {
    printf("\n========== 删除专业 ==========\n");

    // 读取专业数据
    Major* majors = NULL;
    int major_count = 0;
    if (read_majors(&majors, &major_count) != 0) {
        printf("[错误] 读取专业数据失败\n");
        return -1;
    }

    // 查找专业
    int major_index = -1;
    for (int i = 0; i < major_count; i++) {
        if (majors[i].id == major_id && !majors[i].is_deleted) {
            major_index = i;
            break;
        }
    }

    if (major_index == -1) {
        printf("[错误] 专业不存在\n");
        free(majors);
        return -1;
    }

    // 统计该专业下的班级数量
    Class* classes = NULL;
    int class_count = 0;
    read_classes(&classes, &class_count);

    int class_to_delete = 0;
    for (int i = 0; i < class_count; i++) {
        if (classes[i].major_id == major_id && !classes[i].is_deleted) {
            class_to_delete++;
        }
    }

    // 提示确认
    printf("警告：删除专业 [%s] 将同时删除 %d 个班级\n",
           majors[major_index].name, class_to_delete);
    printf("确认删除？(y/n): ");
    char confirm;
    scanf(" %c", &confirm);

    if (confirm != 'y' && confirm != 'Y') {
        printf("取消删除\n");
        free(majors);
        free(classes);
        return 0;
    }

    // 执行删除
    majors[major_index].is_deleted = true;

    // 删除班级
    for (int i = 0; i < class_count; i++) {
        if (classes[i].major_id == major_id) {
            classes[i].is_deleted = true;
        }
    }

    // 写回文件
    write_majors(majors, major_count);
    write_classes(classes, class_count);

    free(majors);
    free(classes);

    printf("[成功] 专业及其下属班级已删除\n");
    return 0;
}

/**
 * 列出某学院下的所有专业
 * 参数：college_id - 学院ID
 */
void admin_list_majors(int college_id) {
    printf("\n========== 专业列表 ==========\n");

    Major* majors = NULL;
    int major_count = 0;

    if (read_majors(&majors, &major_count) != 0) {
        printf("[错误] 读取专业数据失败\n");
        return;
    }

    printf("%-5s %-10s %-30s %-10s\n", "ID", "专业编号", "专业名称", "学院ID");
    printf("--------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < major_count; i++) {
        if (!majors[i].is_deleted && majors[i].college_id == college_id) {
            printf("%-5d %-10s %-30s %-10d\n",
                   majors[i].id,
                   majors[i].code,
                   majors[i].name,
                   majors[i].college_id);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("该学院暂无专业数据\n");
    } else {
        printf("--------------------------------------------------\n");
        printf("共 %d 个专业\n", active_count);
    }

    free(majors);
}

/**
 * 列出所有专业（所有学院）
 */
void admin_list_all_majors() {
    printf("\n========== 所有专业列表 ==========\n");

    Major* majors = NULL;
    int major_count = 0;

    if (read_majors(&majors, &major_count) != 0) {
        printf("[错误] 读取专业数据失败\n");
        return;
    }

    printf("%-5s %-10s %-30s %-10s\n", "ID", "专业编号", "专业名称", "学院ID");
    printf("--------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < major_count; i++) {
        if (!majors[i].is_deleted) {
            printf("%-5d %-10s %-30s %-10d\n",
                   majors[i].id,
                   majors[i].code,
                   majors[i].name,
                   majors[i].college_id);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无专业数据\n");
    } else {
        printf("--------------------------------------------------\n");
        printf("共 %d 个专业\n", active_count);
    }

    free(majors);
}

// ==================== 班级管理 ====================

/**
 * 添加班级
 * 功能：选择所属专业，输入班级编号和名称，写入classes.dat
 * 返回值：成功返回0，失败返回-1
 */
int admin_add_class() {
    printf("\n========== 添加班级 ==========\n");

    // 先列出所有专业
    admin_list_all_majors();

    Class new_class;
    new_class.id = get_next_id("classes");
    if (new_class.id == -1) {
        printf("[错误] 无法生成班级ID\n");
        return -1;
    }

    // 选择所属专业
    printf("\n请输入所属专业ID: ");
    scanf("%d", &new_class.major_id);

    // 验证专业是否存在
    Major* majors = NULL;
    int major_count = 0;
    read_majors(&majors, &major_count);

    int major_exists = 0;
    for (int i = 0; i < major_count; i++) {
        if (majors[i].id == new_class.major_id && !majors[i].is_deleted) {
            major_exists = 1;
            break;
        }
    }
    free(majors);

    if (!major_exists) {
        printf("[错误] 专业不存在\n");
        return -1;
    }

    // 输入班级名称
    printf("请输入班级名称（如\"2024级软件1班\"）: ");
    scanf("%63s", new_class.name);

    // 输入年级
    printf("请输入年级（如2024）: ");
    scanf("%d", &new_class.grade);

    new_class.is_deleted = false;

    // 写入文件
    if (append_class(&new_class) != 0) {
        printf("[错误] 写入班级数据失败\n");
        return -1;
    }

    printf("[成功] 班级添加成功！班级ID: %d\n", new_class.id);
    return 0;
}

/**
 * 删除班级
 * 功能：根据班级ID删除
 * 参数：class_id - 班级ID
 * 返回值：成功返回0，失败返回-1
 */
int admin_delete_class(int class_id) {
    printf("\n========== 删除班级 ==========\n");

    // 读取班级数据
    Class* classes = NULL;
    int class_count = 0;
    if (read_classes(&classes, &class_count) != 0) {
        printf("[错误] 读取班级数据失败\n");
        return -1;
    }

    // 查找班级
    int class_index = -1;
    for (int i = 0; i < class_count; i++) {
        if (classes[i].id == class_id && !classes[i].is_deleted) {
            class_index = i;
            break;
        }
    }

    if (class_index == -1) {
        printf("[错误] 班级不存在\n");
        free(classes);
        return -1;
    }

    // 提示确认
    printf("确认删除班级 [%s]？(y/n): ", classes[class_index].name);
    char confirm;
    scanf(" %c", &confirm);

    if (confirm != 'y' && confirm != 'Y') {
        printf("取消删除\n");
        free(classes);
        return 0;
    }

    // 执行删除
    classes[class_index].is_deleted = true;

    // 写回文件
    write_classes(classes, class_count);
    free(classes);

    printf("[成功] 班级已删除\n");
    return 0;
}

/**
 * 列出某专业下的所有班级
 * 参数：major_id - 专业ID
 */
void admin_list_classes(int major_id) {
    printf("\n========== 班级列表 ==========\n");

    Class* classes = NULL;
    int class_count = 0;

    if (read_classes(&classes, &class_count) != 0) {
        printf("[错误] 读取班级数据失败\n");
        return;
    }

    printf("%-5s %-30s %-10s %-10s\n", "ID", "班级名称", "年级", "专业ID");
    printf("--------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < class_count; i++) {
        if (!classes[i].is_deleted && classes[i].major_id == major_id) {
            printf("%-5d %-30s %-10d %-10d\n",
                   classes[i].id,
                   classes[i].name,
                   classes[i].grade,
                   classes[i].major_id);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("该专业暂无班级数据\n");
    } else {
        printf("--------------------------------------------------\n");
        printf("共 %d 个班级\n", active_count);
    }

    free(classes);
}

/**
 * 列出所有班级（所有专业）
 */
void admin_list_all_classes() {
    printf("\n========== 所有班级列表 ==========\n");

    Class* classes = NULL;
    int class_count = 0;

    if (read_classes(&classes, &class_count) != 0) {
        printf("[错误] 读取班级数据失败\n");
        return;
    }

    printf("%-5s %-30s %-10s %-10s\n", "ID", "班级名称", "年级", "专业ID");
    printf("--------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < class_count; i++) {
        if (!classes[i].is_deleted) {
            printf("%-5d %-30s %-10d %-10d\n",
                   classes[i].id,
                   classes[i].name,
                   classes[i].grade,
                   classes[i].major_id);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无班级数据\n");
    } else {
        printf("--------------------------------------------------\n");
        printf("共 %d 个班级\n", active_count);
    }

    free(classes);
}

// ==================== 主菜单 ====================

/**
 * 管理员主菜单
 * 功能：循环显示菜单直到用户选择退出
 * 参数：user_id - 当前登录的管理员用户ID
 */
void admin_menu(int user_id) {
    int choice;

    while (1) {
        printf("\n========================================\n");
        printf("          管理员管理系统\n");
        printf("========================================\n");
        printf("1. 学院管理\n");
        printf("2. 专业管理\n");
        printf("3. 班级管理\n");
        printf("0. 退出登录\n");
        printf("========================================\n");
        printf("请选择: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: {
                // 学院管理子菜单
                int sub_choice;
                while (1) {
                    printf("\n--- 学院管理 ---\n");
                    printf("1. 添加学院\n");
                    printf("2. 删除学院\n");
                    printf("3. 列出所有学院\n");
                    printf("0. 返回上级\n");
                    printf("请选择: ");
                    scanf("%d", &sub_choice);

                    if (sub_choice == 1) {
                        admin_add_college();
                    } else if (sub_choice == 2) {
                        admin_list_colleges();
                        printf("\n请输入要删除的学院ID: ");
                        int college_id;
                        scanf("%d", &college_id);
                        admin_delete_college(college_id);
                    } else if (sub_choice == 3) {
                        admin_list_colleges();
                    } else if (sub_choice == 0) {
                        break;
                    } else {
                        printf("无效选择\n");
                    }
                }
                break;
            }

            case 2: {
                // 专业管理子菜单
                int sub_choice;
                while (1) {
                    printf("\n--- 专业管理 ---\n");
                    printf("1. 添加专业\n");
                    printf("2. 删除专业\n");
                    printf("3. 列出所有专业\n");
                    printf("4. 列出某学院的专业\n");
                    printf("0. 返回上级\n");
                    printf("请选择: ");
                    scanf("%d", &sub_choice);

                    if (sub_choice == 1) {
                        admin_add_major();
                    } else if (sub_choice == 2) {
                        admin_list_all_majors();
                        printf("\n请输入要删除的专业ID: ");
                        int major_id;
                        scanf("%d", &major_id);
                        admin_delete_major(major_id);
                    } else if (sub_choice == 3) {
                        admin_list_all_majors();
                    } else if (sub_choice == 4) {
                        admin_list_colleges();
                        printf("\n请输入学院ID: ");
                        int college_id;
                        scanf("%d", &college_id);
                        admin_list_majors(college_id);
                    } else if (sub_choice == 0) {
                        break;
                    } else {
                        printf("无效选择\n");
                    }
                }
                break;
            }

            case 3: {
                // 班级管理子菜单
                int sub_choice;
                while (1) {
                    printf("\n--- 班级管理 ---\n");
                    printf("1. 添加班级\n");
                    printf("2. 删除班级\n");
                    printf("3. 列出所有班级\n");
                    printf("4. 列出某专业的班级\n");
                    printf("0. 返回上级\n");
                    printf("请选择: ");
                    scanf("%d", &sub_choice);

                    if (sub_choice == 1) {
                        admin_add_class();
                    } else if (sub_choice == 2) {
                        admin_list_all_classes();
                        printf("\n请输入要删除的班级ID: ");
                        int class_id;
                        scanf("%d", &class_id);
                        admin_delete_class(class_id);
                    } else if (sub_choice == 3) {
                        admin_list_all_classes();
                    } else if (sub_choice == 4) {
                        admin_list_all_majors();
                        printf("\n请输入专业ID: ");
                        int major_id;
                        scanf("%d", &major_id);
                        admin_list_classes(major_id);
                    } else if (sub_choice == 0) {
                        break;
                    } else {
                        printf("无效选择\n");
                    }
                }
                break;
            }

            case 0:
                printf("退出登录\n");
                return;

            default:
                printf("无效选择，请重新输入\n");
                break;
        }
    }
}
