#include "modules.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// XOR 加密密钥（与管理员一致）
#define XOR_KEY "StudentManagementSystem2024"

// ==================== 加密/解密（复用） ====================

static void xor_encrypt_decrypt(const char* input, char* output, const char* key) {
    int input_len = strlen(input);
    int key_len = strlen(key);

    for (int i = 0; i < input_len; i++) {
        output[i] = input[i] ^ key[i % key_len];
    }
    output[input_len] = '\0';
}

// ==================== 时间处理 ====================

/**
 * 解析时间字符串转换为 time_t
 * 参数：
 *   time_str - 时间字符串（格式："YYYY-MM-DD HH:MM"）
 *   result - 输出参数，转换后的 time_t
 * 返回值：成功返回0，失败返回-1
 */
int parse_time_string(const char* time_str, time_t* result) {
    struct tm tm_time = {0};

    // 解析格式 "YYYY-MM-DD HH:MM"
    if (sscanf(time_str, "%d-%d-%d %d:%d",
               &tm_time.tm_year, &tm_time.tm_mon, &tm_time.tm_mday,
               &tm_time.tm_hour, &tm_time.tm_min) != 5) {
        return -1;
    }

    // 调整时间结构体
    tm_time.tm_year -= 1900;  // 年份从1900开始
    tm_time.tm_mon -= 1;       // 月份从0开始
    tm_time.tm_sec = 0;

    // 转换为 time_t
    *result = mktime(&tm_time);
    if (*result == -1) {
        return -1;
    }

    return 0;
}

/**
 * 格式化 time_t 为字符串
 * 参数：
 *   t - time_t 时间
 *   buffer - 输出缓冲区
 *   size - 缓冲区大小
 */
void format_time(time_t t, char* buffer, size_t size) {
    struct tm* tm_info = localtime(&t);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}


/**
 * 教务员注册
 * 功能：创建新教务员账号，用户名不能重复
 * 返回值：成功返回新用户ID，失败返回-1
 */
int academic_register() {
    printf("\n========== 教务员注册 ==========\n");

    char username[32];
    char password[65];
    char name[64];
    char work_id[16];
    int college_id;

    // 输入用户名
    printf("请输入用户名: ");
    scanf("%31s", username);

    // 检查用户名是否重复
    User* users = NULL;
    int user_count = 0;
    read_users(&users, &user_count);

    for (int i = 0; i < user_count; i++) {
        if (users[i].is_active && strcmp(users[i].username, username) == 0) {
            printf("[错误] 用户名已存在，请更换用户名！\n");
            free(users);
            return -1;
        }
    }
    free(users);

    // 输入密码
    printf("请输入密码: ");
    scanf("%64s", password);

    // 输入真实姓名
    printf("请输入真实姓名: ");
    scanf("%63s", name);

    // 输入工号
    printf("请输入工号: ");
    scanf("%15s", work_id);

    // 输入所属学院ID
    printf("请输入所属学院ID: ");
    scanf("%d", &college_id);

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
    strcpy(new_user.salt, "");
    new_user.role = ROLE_ACADEMIC_AFFAIRS;
    new_user.is_active = true;
    new_user.created_at = time(NULL);

    // 写入用户表
    if (append_user(&new_user) != 0) {
        printf("[错误] 写入用户表失败\n");
        return -1;
    }

    // 创建教务员详情记录
    AcademicAffairs new_academic;
    new_academic.id = get_next_id("academic_affairs");
    new_academic.user_id = new_user.id;
    strncpy(new_academic.name, name, sizeof(new_academic.name) - 1);
    strncpy(new_academic.work_id, work_id, sizeof(new_academic.work_id) - 1);
    new_academic.college_id = college_id;
    strcpy(new_academic.phone, "");
    new_academic.is_deleted = false;

    if (append_academic_affairs(&new_academic) != 0) {
        printf("[错误] 写入教务员表失败\n");
        return -1;
    }

    printf("[成功] 教务员账号注册成功！用户ID: %d\n", new_user.id);
    return new_user.id;
}

/**
 * 教务员登录
 * 功能：验证用户名和密码，连续错误3次锁定
 * 返回值：成功返回用户ID，失败返回-1
 */
int academic_login() {
    printf("\n========== 教务员登录 ==========\n");

    char username[32];
    char password[65];
    int fail_count = 0;

    while (fail_count < 3) {
        printf("请输入用户名: ");
        scanf("%31s", username);
        printf("请输入密码: ");
        scanf("%64s", password);

        User* users = NULL;
        int user_count = 0;
        if (read_users(&users, &user_count) != 0) {
            printf("[错误] 读取用户表失败\n");
            return -1;
        }

        int found = 0;
        int user_id = -1;
        for (int i = 0; i < user_count; i++) {
            if (!users[i].is_active) continue;
            if (strcmp(users[i].username, username) == 0) {
                found = 1;
                user_id = users[i].id;

                char decrypted[65];
                xor_encrypt_decrypt(users[i].password_hash, decrypted, XOR_KEY);

                if (strcmp(decrypted, password) == 0 && users[i].role == ROLE_ACADEMIC_AFFAIRS) {
                    printf("[成功] 登录成功！欢迎教务员 %s\n", username);
                    free(users);
                    return user_id;
                } else {
                    printf("[错误] 密码错误或非教务员账号\n");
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


/**
 * 添加科目
 * 功能：输入科目编号、名称、学分、成绩比例等信息，写入courses.dat
 * 返回值：成功返回0，失败返回-1
 */
int academic_add_course() {
    printf("\n========== 添加科目 ==========\n");

    Course new_course;
    new_course.id = get_next_id("courses");
    if (new_course.id == -1) {
        printf("[错误] 无法生成科目ID\n");
        return -1;
    }

    // 输入科目编号
    printf("请输入科目编号: ");
    scanf("%15s", new_course.code);

    // 输入科目名称
    printf("请输入科目名称: ");
    scanf("%63s", new_course.name);

    // 输入学分
    printf("请输入学分: ");
    scanf("%d", &new_course.credit);

    // 输入授课教师ID
    printf("请输入授课教师ID（输入0表示暂无）: ");
    scanf("%d", &new_course.teacher_id);

    // 输入成绩比例
    printf("请输入平时成绩比例（0-1，如0.3）: ");
    scanf("%f", &new_course.daily_ratio);

    printf("请输入实验成绩比例（0-1，如0.2）: ");
    scanf("%f", &new_course.experiment_ratio);

    printf("请输入期末成绩比例（0-1，如0.5）: ");
    scanf("%f", &new_course.exam_ratio);

    // 验证比例之和是否为1
    float total = new_course.daily_ratio + new_course.experiment_ratio + new_course.exam_ratio;
    if (total < 0.99 || total > 1.01) {
        printf("[错误] 成绩比例之和必须为1.0（当前为%.2f）\n", total);
        return -1;
    }

    new_course.is_deleted = false;

    // 写入文件
    if (append_course(&new_course) != 0) {
        printf("[错误] 写入科目数据失败\n");
        return -1;
    }

    printf("[成功] 科目添加成功！科目ID: %d\n", new_course.id);
    return 0;
}

/**
 * 删除科目
 * 功能：根据科目ID删除，同时删除该科目下所有成绩记录
 * 参数：course_id - 科目ID
 * 返回值：成功返回0，失败返回-1
 */
int academic_delete_course(int course_id) {
    printf("\n========== 删除科目 ==========\n");

    // 读取科目数据
    Course* courses = NULL;
    int course_count = 0;
    if (read_courses(&courses, &course_count) != 0) {
        printf("[错误] 读取科目数据失败\n");
        return -1;
    }

    // 查找科目
    int course_index = -1;
    for (int i = 0; i < course_count; i++) {
        if (courses[i].id == course_id && !courses[i].is_deleted) {
            course_index = i;
            break;
        }
    }

    if (course_index == -1) {
        printf("[错误] 科目不存在\n");
        free(courses);
        return -1;
    }

    // 统计该科目下的成绩记录数量
    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    int score_to_delete = 0;
    for (int i = 0; i < score_count; i++) {
        if (scores[i].course_id == course_id && !scores[i].is_deleted) {
            score_to_delete++;
        }
    }

    // 提示确认
    printf("警告：删除科目 [%s] 将同时删除 %d 条成绩记录\n",
           courses[course_index].name, score_to_delete);
    printf("确认删除？(y/n): ");
    char confirm;
    scanf(" %c", &confirm);

    if (confirm != 'y' && confirm != 'Y') {
        printf("取消删除\n");
        free(courses);
        free(scores);
        return 0;
    }

    // 执行删除
    courses[course_index].is_deleted = true;

    // 删除成绩记录
    for (int i = 0; i < score_count; i++) {
        if (scores[i].course_id == course_id) {
            scores[i].is_deleted = true;
        }
    }

    // 写回文件
    write_courses(courses, course_count);
    write_scores(scores, score_count);

    free(courses);
    free(scores);

    printf("[成功] 科目及其成绩记录已删除\n");
    return 0;
}

/**
 * 列出所有科目
 * 功能：显示所有未删除的科目信息
 */
void academic_list_courses() {
    printf("\n========== 科目列表 ==========\n");

    Course* courses = NULL;
    int course_count = 0;

    if (read_courses(&courses, &course_count) != 0) {
        printf("[错误] 读取科目数据失败\n");
        return;
    }

    printf("%-5s %-10s %-30s %-6s %-10s %-6s %-6s %-6s\n",
           "ID", "科目编号", "科目名称", "学分", "教师ID", "平时", "实验", "期末");
    printf("-------------------------------------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < course_count; i++) {
        if (!courses[i].is_deleted) {
            printf("%-5d %-10s %-30s %-6d %-10d %.2f   %.2f   %.2f\n",
                   courses[i].id,
                   courses[i].code,
                   courses[i].name,
                   courses[i].credit,
                   courses[i].teacher_id,
                   courses[i].daily_ratio,
                   courses[i].experiment_ratio,
                   courses[i].exam_ratio);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无科目数据\n");
    } else {
        printf("-------------------------------------------------------------------------------\n");
        printf("共 %d 个科目\n", active_count);
    }

    free(courses);
}


/**
 * 添加考生
 * 功能：输入学号、姓名、所属班级，同时创建用户账号，写入students.dat和users.dat
 * 返回值：成功返回0，失败返回-1
 */
int academic_add_student() {
    printf("\n========== 添加考生 ==========\n");

    char student_id[20];
    char name[64];
    int class_id;
    char default_password[65] = "123456"; // 默认密码

    // 输入学号
    printf("请输入学号（将作为登录用户名）: ");
    scanf("%19s", student_id);

    // 检查学号是否重复
    User* users = NULL;
    int user_count = 0;
    read_users(&users, &user_count);

    for (int i = 0; i < user_count; i++) {
        if (users[i].is_active && strcmp(users[i].username, student_id) == 0) {
            printf("[错误] 学号已存在，请更换学号！\n");
            free(users);
            return -1;
        }
    }
    free(users);

    // 输入姓名
    printf("请输入姓名: ");
    scanf("%63s", name);

    // 输入所属班级ID
    printf("请输入所属班级ID: ");
    scanf("%d", &class_id);

    // 验证班级是否存在
    Class* classes = NULL;
    int class_count = 0;
    read_classes(&classes, &class_count);

    int class_exists = 0;
    for (int i = 0; i < class_count; i++) {
        if (classes[i].id == class_id && !classes[i].is_deleted) {
            class_exists = 1;
            break;
        }
    }
    free(classes);

    if (!class_exists) {
        printf("[错误] 班级不存在\n");
        return -1;
    }

    // 创建用户账号
    User new_user;
    new_user.id = get_next_id("users");
    if (new_user.id == -1) {
        printf("[错误] 无法生成用户ID\n");
        return -1;
    }

    strncpy(new_user.username, student_id, sizeof(new_user.username) - 1);
    new_user.username[sizeof(new_user.username) - 1] = '\0';

    // XOR 加密默认密码
    xor_encrypt_decrypt(default_password, new_user.password_hash, XOR_KEY);
    strcpy(new_user.salt, "");
    new_user.role = ROLE_STUDENT;
    new_user.is_active = true;
    new_user.created_at = time(NULL);

    if (append_user(&new_user) != 0) {
        printf("[错误] 写入用户表失败\n");
        return -1;
    }

    // 创建学生记录
    Student new_student;
    new_student.id = get_next_id("students");
    new_student.user_id = new_user.id;
    strncpy(new_student.student_id, student_id, sizeof(new_student.student_id) - 1);
    strncpy(new_student.name, name, sizeof(new_student.name) - 1);
    new_student.class_id = class_id;
    strcpy(new_student.phone, "");
    new_student.is_deleted = false;

    if (append_student(&new_student) != 0) {
        printf("[错误] 写入学生表失败\n");
        return -1;
    }

    printf("[成功] 考生添加成功！学号: %s, 默认密码: %s\n", student_id, default_password);
    return 0;
}

/**
 * 删除考生
 * 功能：根据学生ID删除，同时删除其所有成绩记录
 * 参数：student_id - 学生ID
 * 返回值：成功返回0，失败返回-1
 */
int academic_delete_student(int student_id) {
    printf("\n========== 删除考生 ==========\n");

    // 读取学生数据
    Student* students = NULL;
    int student_count = 0;
    if (read_students(&students, &student_count) != 0) {
        printf("[错误] 读取学生数据失败\n");
        return -1;
    }

    // 查找学生
    int student_index = -1;
    for (int i = 0; i < student_count; i++) {
        if (students[i].id == student_id && !students[i].is_deleted) {
            student_index = i;
            break;
        }
    }

    if (student_index == -1) {
        printf("[错误] 学生不存在\n");
        free(students);
        return -1;
    }

    // 统计该学生的成绩记录数量
    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    int score_to_delete = 0;
    for (int i = 0; i < score_count; i++) {
        if (scores[i].student_id == student_id && !scores[i].is_deleted) {
            score_to_delete++;
        }
    }

    // 提示确认
    printf("警告：删除考生 [%s - %s] 将同时删除 %d 条成绩记录\n",
           students[student_index].student_id, students[student_index].name, score_to_delete);
    printf("确认删除？(y/n): ");
    char confirm;
    scanf(" %c", &confirm);

    if (confirm != 'y' && confirm != 'Y') {
        printf("取消删除\n");
        free(students);
        free(scores);
        return 0;
    }

    // 执行删除
    students[student_index].is_deleted = true;

    // 删除成绩记录
    for (int i = 0; i < score_count; i++) {
        if (scores[i].student_id == student_id) {
            scores[i].is_deleted = true;
        }
    }

    // 禁用用户账号
    User* users = NULL;
    int user_count = 0;
    read_users(&users, &user_count);
    for (int i = 0; i < user_count; i++) {
        if (users[i].id == students[student_index].user_id) {
            users[i].is_active = false;
            break;
        }
    }

    // 写回文件
    write_students(students, student_count);
    write_scores(scores, score_count);
    write_users(users, user_count);

    free(students);
    free(scores);
    free(users);

    printf("[成功] 考生及其成绩记录已删除\n");
    return 0;
}

/**
 * 列出某班级所有考生
 * 参数：class_id - 班级ID
 */
void academic_list_students_by_class(int class_id) {
    printf("\n========== 班级考生列表 ==========\n");

    Student* students = NULL;
    int student_count = 0;

    if (read_students(&students, &student_count) != 0) {
        printf("[错误] 读取学生数据失败\n");
        return;
    }

    printf("%-5s %-20s %-30s %-10s\n", "ID", "学号", "姓名", "班级ID");
    printf("---------------------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < student_count; i++) {
        if (!students[i].is_deleted && students[i].class_id == class_id) {
            printf("%-5d %-20s %-30s %-10d\n",
                   students[i].id,
                   students[i].student_id,
                   students[i].name,
                   students[i].class_id);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("该班级暂无考生数据\n");
    } else {
        printf("---------------------------------------------------------------\n");
        printf("共 %d 名考生\n", active_count);
    }

    free(students);
}

/**
 * 列出所有考生
 */
void academic_list_all_students() {
    printf("\n========== 所有考生列表 ==========\n");

    Student* students = NULL;
    int student_count = 0;

    if (read_students(&students, &student_count) != 0) {
        printf("[错误] 读取学生数据失败\n");
        return;
    }

    printf("%-5s %-20s %-30s %-10s\n", "ID", "学号", "姓名", "班级ID");
    printf("---------------------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < student_count; i++) {
        if (!students[i].is_deleted) {
            printf("%-5d %-20s %-30s %-10d\n",
                   students[i].id,
                   students[i].student_id,
                   students[i].name,
                   students[i].class_id);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无考生数据\n");
    } else {
        printf("---------------------------------------------------------------\n");
        printf("共 %d 名考生\n", active_count);
    }

    free(students);
}


/**
 * 设置全局时间窗口
 * 功能：为所有教师设置统一的成绩录入时间窗口
 * 返回值：成功返回0，失败返回-1
 */
int academic_set_global_time_window() {
    printf("\n========== 设置全局时间窗口 ==========\n");

    char start_str[32];
    char end_str[32];
    char description[128];

    printf("请输入开始时间（格式：YYYY-MM-DD HH:MM）: ");
    getchar(); // 清除输入缓冲
    fgets(start_str, sizeof(start_str), stdin);
    start_str[strcspn(start_str, "\n")] = 0; // 去除换行符

    printf("请输入结束时间（格式：YYYY-MM-DD HH:MM）: ");
    fgets(end_str, sizeof(end_str), stdin);
    end_str[strcspn(end_str, "\n")] = 0;

    printf("请输入描述信息: ");
    fgets(description, sizeof(description), stdin);
    description[strcspn(description, "\n")] = 0;

    // 解析时间
    time_t start_time, end_time;
    if (parse_time_string(start_str, &start_time) != 0) {
        printf("[错误] 开始时间格式错误\n");
        return -1;
    }

    if (parse_time_string(end_str, &end_time) != 0) {
        printf("[错误] 结束时间格式错误\n");
        return -1;
    }

    if (end_time <= start_time) {
        printf("[错误] 结束时间必须晚于开始时间\n");
        return -1;
    }

    // 创建时间窗口记录（course_id=0表示全局窗口）
    TimeWindow new_window;
    new_window.id = get_next_id("time_windows");
    if (new_window.id == -1) {
        printf("[错误] 无法生成时间窗口ID\n");
        return -1;
    }

    new_window.course_id = 0; // 0表示全局窗口
    new_window.start_time = start_time;
    new_window.end_time = end_time;
    strncpy(new_window.description, description, sizeof(new_window.description) - 1);
    new_window.is_deleted = false;

    if (append_time_window(&new_window) != 0) {
        printf("[错误] 写入时间窗口失败\n");
        return -1;
    }

    printf("[成功] 全局时间窗口设置成功！\n");
    printf("开始时间: %s\n", start_str);
    printf("结束时间: %s\n", end_str);
    return 0;
}

/**
 * 为单个教师设置时间窗口
 * 功能：为指定教师设置专属时间窗口（优先级高于全局）
 * 返回值：成功返回0，失败返回-1
 */
int academic_set_teacher_time_window() {
    printf("\n========== 为教师设置专属时间窗口 ==========\n");

    int teacher_id;
    char start_str[32];
    char end_str[32];
    char description[128];

    // 输入教师ID
    printf("请输入教师ID: ");
    scanf("%d", &teacher_id);

    // 验证教师是否存在
    Teacher* teachers = NULL;
    int teacher_count = 0;
    read_teachers(&teachers, &teacher_count);

    int teacher_exists = 0;
    for (int i = 0; i < teacher_count; i++) {
        if (teachers[i].id == teacher_id && !teachers[i].is_deleted) {
            teacher_exists = 1;
            printf("教师：%s (工号: %s)\n", teachers[i].name, teachers[i].work_id);
            break;
        }
    }
    free(teachers);

    if (!teacher_exists) {
        printf("[错误] 教师不存在\n");
        return -1;
    }

    printf("请输入开始时间（格式：YYYY-MM-DD HH:MM）: ");
    getchar();
    fgets(start_str, sizeof(start_str), stdin);
    start_str[strcspn(start_str, "\n")] = 0;

    printf("请输入结束时间（格式：YYYY-MM-DD HH:MM）: ");
    fgets(end_str, sizeof(end_str), stdin);
    end_str[strcspn(end_str, "\n")] = 0;

    printf("请输入描述信息: ");
    fgets(description, sizeof(description), stdin);
    description[strcspn(description, "\n")] = 0;

    // 解析时间
    time_t start_time, end_time;
    if (parse_time_string(start_str, &start_time) != 0) {
        printf("[错误] 开始时间格式错误\n");
        return -1;
    }

    if (parse_time_string(end_str, &end_time) != 0) {
        printf("[错误] 结束时间格式错误\n");
        return -1;
    }

    if (end_time <= start_time) {
        printf("[错误] 结束时间必须晚于开始时间\n");
        return -1;
    }

    // 创建时间窗口记录（使用负数course_id存储teacher_id，以区分全局窗口）
    TimeWindow new_window;
    new_window.id = get_next_id("time_windows");
    if (new_window.id == -1) {
        printf("[错误] 无法生成时间窗口ID\n");
        return -1;
    }

    new_window.course_id = -teacher_id; // 负数表示教师专属窗口
    new_window.start_time = start_time;
    new_window.end_time = end_time;
    {
        const char* prefix = "[教师专属] ";
        int available = (int)sizeof(new_window.description) - (int)strlen(prefix) - 1;
        if (available < 0) {
            available = 0;
        }
        snprintf(new_window.description, sizeof(new_window.description),
                 "%s%.*s", prefix, available, description);
    }
    new_window.is_deleted = false;

    if (append_time_window(&new_window) != 0) {
        printf("[错误] 写入时间窗口失败\n");
        return -1;
    }

    printf("[成功] 教师专属时间窗口设置成功！\n");
    return 0;
}

/**
 * 查看所有时间窗口
 * 功能：显示全局窗口和所有教师专属窗口
 */
void academic_list_time_windows() {
    printf("\n========== 时间窗口列表 ==========\n");

    TimeWindow* windows = NULL;
    int window_count = 0;

    if (read_time_windows(&windows, &window_count) != 0) {
        printf("[错误] 读取时间窗口数据失败\n");
        return;
    }

    printf("%-5s %-15s %-20s %-20s %-30s\n",
           "ID", "类型", "开始时间", "结束时间", "描述");
    printf("---------------------------------------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < window_count; i++) {
        if (!windows[i].is_deleted) {
            char start_buf[32], end_buf[32];
            format_time(windows[i].start_time, start_buf, sizeof(start_buf));
            format_time(windows[i].end_time, end_buf, sizeof(end_buf));

            const char* type;
            if (windows[i].course_id == 0) {
                type = "全局窗口";
            } else if (windows[i].course_id < 0) {
                type = "教师专属";
            } else {
                type = "科目专属";
            }

            printf("%-5d %-15s %-20s %-20s %-30s\n",
                   windows[i].id,
                   type,
                   start_buf,
                   end_buf,
                   windows[i].description);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无时间窗口数据\n");
    } else {
        printf("---------------------------------------------------------------------------------\n");
        printf("共 %d 个时间窗口\n", active_count);
    }

    free(windows);
}


/**
 * 查看学生留言
 * 功能：按时间倒序显示所有留言
 */
void academic_view_messages() {
    printf("\n========== 学生留言 ==========\n");

    Message* messages = NULL;
    int message_count = 0;

    if (read_messages(&messages, &message_count) != 0) {
        printf("[错误] 读取留言数据失败\n");
        return;
    }

    // 读取学生信息用于显示
    Student* students = NULL;
    int student_count = 0;
    read_students(&students, &student_count);

    // 按时间倒序排序（简单冒泡排序）
    for (int i = 0; i < message_count - 1; i++) {
        for (int j = 0; j < message_count - i - 1; j++) {
            if (messages[j].sent_at < messages[j + 1].sent_at) {
                Message temp = messages[j];
                messages[j] = messages[j + 1];
                messages[j + 1] = temp;
            }
        }
    }

    printf("%-5s %-20s %-30s %-20s %-40s\n",
           "ID", "学号", "姓名", "时间", "留言内容");
    printf("------------------------------------------------------------------------------------\n");

    int active_count = 0;
    for (int i = 0; i < message_count; i++) {
        if (!messages[i].is_deleted) {
            // 查找学生信息
            char student_id_str[20] = "未知";
            char student_name[64] = "未知";

            for (int j = 0; j < student_count; j++) {
                if (students[j].id == messages[i].student_id) {
                    strncpy(student_id_str, students[j].student_id, sizeof(student_id_str) - 1);
                    strncpy(student_name, students[j].name, sizeof(student_name) - 1);
                    break;
                }
            }

            char time_buf[32];
            format_time(messages[i].sent_at, time_buf, sizeof(time_buf));

            // 截断过长的留言内容
            char content_display[41];
            strncpy(content_display, messages[i].content, 40);
            content_display[40] = '\0';

            printf("%-5d %-20s %-30s %-20s %-40s\n",
                   messages[i].id,
                   student_id_str,
                   student_name,
                   time_buf,
                   content_display);
            active_count++;
        }
    }

    if (active_count == 0) {
        printf("暂无留言\n");
    } else {
        printf("------------------------------------------------------------------------------------\n");
        printf("共 %d 条留言\n", active_count);
    }

    free(messages);
    free(students);
}

// ==================== 主菜单 ====================

/**
 * 教务员主菜单
 * 功能：循环显示菜单直到用户选择退出
 * 参数：user_id - 当前登录的教务员用户ID
 */
void academic_menu(int user_id) {
    int choice;

    while (1) {
        printf("\n========================================\n");
        printf("          教务员管理系统\n");
        printf("========================================\n");
        printf("1. 科目管理\n");
        printf("2. 考生管理\n");
        printf("3. 时间窗口管理\n");
        printf("4. 查看学生留言\n");
        printf("0. 退出登录\n");
        printf("========================================\n");
        printf("请选择: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: {
                // 科目管理子菜单
                int sub_choice;
                while (1) {
                    printf("\n--- 科目管理 ---\n");
                    printf("1. 添加科目\n");
                    printf("2. 删除科目\n");
                    printf("3. 列出所有科目\n");
                    printf("0. 返回上级\n");
                    printf("请选择: ");
                    scanf("%d", &sub_choice);

                    if (sub_choice == 1) {
                        academic_add_course();
                    } else if (sub_choice == 2) {
                        academic_list_courses();
                        printf("\n请输入要删除的科目ID: ");
                        int course_id;
                        scanf("%d", &course_id);
                        academic_delete_course(course_id);
                    } else if (sub_choice == 3) {
                        academic_list_courses();
                    } else if (sub_choice == 0) {
                        break;
                    } else {
                        printf("无效选择\n");
                    }
                }
                break;
            }

            case 2: {
                // 考生管理子菜单
                int sub_choice;
                while (1) {
                    printf("\n--- 考生管理 ---\n");
                    printf("1. 添加考生\n");
                    printf("2. 删除考生\n");
                    printf("3. 列出所有考生\n");
                    printf("4. 按班级列出考生\n");
                    printf("0. 返回上级\n");
                    printf("请选择: ");
                    scanf("%d", &sub_choice);

                    if (sub_choice == 1) {
                        academic_add_student();
                    } else if (sub_choice == 2) {
                        academic_list_all_students();
                        printf("\n请输入要删除的学生ID: ");
                        int student_id;
                        scanf("%d", &student_id);
                        academic_delete_student(student_id);
                    } else if (sub_choice == 3) {
                        academic_list_all_students();
                    } else if (sub_choice == 4) {
                        printf("请输入班级ID: ");
                        int class_id;
                        scanf("%d", &class_id);
                        academic_list_students_by_class(class_id);
                    } else if (sub_choice == 0) {
                        break;
                    } else {
                        printf("无效选择\n");
                    }
                }
                break;
            }

            case 3: {
                // 时间窗口管理子菜单
                int sub_choice;
                while (1) {
                    printf("\n--- 时间窗口管理 ---\n");
                    printf("1. 设置全局时间窗口\n");
                    printf("2. 为教师设置专属时间窗口\n");
                    printf("3. 查看所有时间窗口\n");
                    printf("0. 返回上级\n");
                    printf("请选择: ");
                    scanf("%d", &sub_choice);

                    if (sub_choice == 1) {
                        academic_set_global_time_window();
                    } else if (sub_choice == 2) {
                        academic_set_teacher_time_window();
                    } else if (sub_choice == 3) {
                        academic_list_time_windows();
                    } else if (sub_choice == 0) {
                        break;
                    } else {
                        printf("无效选择\n");
                    }
                }
                break;
            }

            case 4:
                academic_view_messages();
                break;

            case 0:
                printf("退出登录\n");
                return;

            default:
                printf("无效选择，请重新输入\n");
                break;
        }
    }
}
