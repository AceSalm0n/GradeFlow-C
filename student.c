#include "student.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>   // UTF-8 文件名 → UTF-16，配合 _wfopen
#include <conio.h>     // _getch 实现"按任意键继续"
#endif

// XOR 加密密钥（与其它模块保持一致）
#define XOR_KEY "StudentManagementSystem2024"

// 当前登录学生档案，id == -1 表示未登录
Student g_current_student = { .id = -1 };

// ==================== 内部工具 ====================

/**
 * XOR 加密/解密（对称）。声明为 static，避免与其它模块同名函数链接冲突。
 */
static void xor_encrypt_decrypt(const char* input, char* output, const char* key) {
    int input_len = (int)strlen(input);
    int key_len = (int)strlen(key);
    for (int i = 0; i < input_len; i++) {
        output[i] = input[i] ^ key[i % key_len];
    }
    output[input_len] = '\0';
}

/**
 * 格式化 time_t 为 "YYYY-MM-DD HH:MM:SS"
 */
static void student_format_time(time_t t, char* buffer, size_t size) {
    struct tm* tm_info = localtime(&t);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

/**
 * 清空 stdin 当前行剩余字符，遇到 EOF 安全退出
 */
static void student_flush_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { /* 丢弃 */ }
}

/**
 * 按任意键继续（用于分页）
 */
static void student_pause(void) {
    printf("--- 按任意键继续 ---");
#ifdef _WIN32
    _getch();
#else
    student_flush_line();
#endif
    printf("\n");
}

/**
 * 以 UTF-8 文件名打开文件用于写入（二进制模式，字节原样写入）。
 * Windows 上 fopen 按系统代码页(GBK)解析文件名，UTF-8 中文名会失败，
 * 故先转 UTF-16 再 _wfopen；其它平台直接 fopen。BOM 由调用方写入。
 */
static FILE* student_open_utf8_write(const char* utf8_path) {
#ifdef _WIN32
    wchar_t wpath[512];
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8_path, -1, wpath,
                                sizeof(wpath) / sizeof(wpath[0]));
    if (n == 0) return NULL;
    return _wfopen(wpath, L"wb");
#else
    return fopen(utf8_path, "wb");
#endif
}

// ==================== 工具函数（对外） ====================

const char* student_get_remark_str(int remark) {
    switch (remark) {
        case SCORE_ABSENT:   return "缺考";
        case SCORE_RETAKE:   return "重修";
        case SCORE_DEFERRED: return "缓考";
        case SCORE_CHEATING: return "作弊";
        case SCORE_NORMAL:
        default:             return "";
    }
}

// ==================== 用户认证 ====================

/**
 * 学生注册
 * 功能：用户名必须为本人学号且已被教务员录入(students.dat)；
 *       学号不存在则提示联系教务员；已注册学号不可重复注册；
 *       密码 XOR 加密后写入 users.dat
 * 返回值：成功返回新用户ID，失败返回-1
 */
int student_register() {
    printf("\n========== 学生注册 ==========\n");

    char student_no[20];
    char password[65];

    printf("请输入学号（即登录用户名）: ");
    scanf("%19s", student_no);

    // 1. 校验学号是否已被教务员录入 students.dat
    Student* students = NULL;
    int student_count = 0;
    read_students(&students, &student_count);

    int stu_idx = -1;
    for (int i = 0; i < student_count; i++) {
        if (!students[i].is_deleted &&
            strcmp(students[i].student_id, student_no) == 0) {
            stu_idx = i;
            break;
        }
    }

    if (stu_idx == -1) {
        printf("该学号未被教务员录入系统，请联系教务员\n");
        free(students);
        return -1;
    }

    // 2. 校验该学号是否已注册（users.dat 中存在同名且启用的账号）
    User* users = NULL;
    int user_count = 0;
    read_users(&users, &user_count);
    for (int i = 0; i < user_count; i++) {
        if (users[i].is_active && strcmp(users[i].username, student_no) == 0) {
            printf("[错误] 该学号已注册，请直接登录\n");
            free(users);
            free(students);
            return -1;
        }
    }
    free(users);

    printf("请输入密码: ");
    scanf("%64s", password);

    // 3. 创建/更新用户账号
    //    教务员添加考生时通常已建好 user 记录（默认密码），这里优先复用该 user_id；
    //    若不存在则新建。
    int existing_user_id = students[stu_idx].user_id;

    if (existing_user_id > 0) {
        // 复用教务员预建的账号，重置其密码并启用
        User* all_users = NULL;
        int all_count = 0;
        read_users(&all_users, &all_count);
        int found = -1;
        for (int i = 0; i < all_count; i++) {
            if (all_users[i].id == existing_user_id) { found = i; break; }
        }
        if (found != -1) {
            strncpy(all_users[found].username, student_no,
                    sizeof(all_users[found].username) - 1);
            all_users[found].username[sizeof(all_users[found].username) - 1] = '\0';
            xor_encrypt_decrypt(password, all_users[found].password_hash, XOR_KEY);
            strcpy(all_users[found].salt, "");
            all_users[found].role = ROLE_STUDENT;
            all_users[found].is_active = true;
            write_users(all_users, all_count);
            free(all_users);
            free(students);
            printf("[成功] 注册成功！学号 %s 已可登录\n", student_no);
            return existing_user_id;
        }
        free(all_users);
    }

    // 新建用户账号
    User new_user;
    new_user.id = get_next_id("users");
    if (new_user.id == -1) {
        printf("[错误] 无法生成用户ID\n");
        free(students);
        return -1;
    }
    strncpy(new_user.username, student_no, sizeof(new_user.username) - 1);
    new_user.username[sizeof(new_user.username) - 1] = '\0';
    xor_encrypt_decrypt(password, new_user.password_hash, XOR_KEY);
    strcpy(new_user.salt, "");
    new_user.role = ROLE_STUDENT;
    new_user.is_active = true;
    new_user.created_at = time(NULL);

    if (append_user(&new_user) != 0) {
        printf("[错误] 写入用户表失败\n");
        free(students);
        return -1;
    }

    // 回填 student 的 user_id 关联
    students[stu_idx].user_id = new_user.id;
    write_students(students, student_count);
    free(students);

    printf("[成功] 注册成功！学号 %s 已可登录\n", student_no);
    return new_user.id;
}

/**
 * 学生登录
 * 功能：输入学号+密码，解密比对；成功后将本人档案载入 g_current_student
 * 返回值：成功返回用户ID，失败返回-1
 */
int student_login() {
    printf("\n========== 学生登录 ==========\n");

    char student_no[20];
    char password[65];
    int fail_count = 0;

    while (fail_count < 3) {
        printf("请输入学号: ");
        scanf("%19s", student_no);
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
            if (strcmp(users[i].username, student_no) == 0) {
                found = 1;
                user_id = users[i].id;

                char decrypted[65];
                xor_encrypt_decrypt(users[i].password_hash, decrypted, XOR_KEY);

                if (strcmp(decrypted, password) == 0 && users[i].role == ROLE_STUDENT) {
                    // 载入本人档案到全局变量
                    Student* students = NULL;
                    int student_count = 0;
                    read_students(&students, &student_count);
                    g_current_student.id = -1;
                    for (int s = 0; s < student_count; s++) {
                        if (!students[s].is_deleted && students[s].user_id == user_id) {
                            g_current_student = students[s];
                            break;
                        }
                    }
                    free(students);
                    free(users);

                    if (g_current_student.id == -1) {
                        printf("[错误] 找不到对应的学生档案，请联系教务员\n");
                        return -1;
                    }
                    printf("[成功] 登录成功！欢迎 %s 同学（学号: %s）\n",
                           g_current_student.name, g_current_student.student_id);
                    return user_id;
                } else {
                    printf("[错误] 密码错误或非学生账号\n");
                    break;
                }
            }
        }
        free(users);

        if (!found) {
            printf("[错误] 学号不存在或尚未注册\n");
        }

        fail_count++;
        if (fail_count < 3) {
            printf("还有 %d 次尝试机会\n", 3 - fail_count);
        }
    }

    printf("[错误] 连续3次登录失败，本次会话已锁定\n");
    return -1;
}

// ==================== 成绩查看 ====================

/**
 * 查看本人成绩
 * 功能：遍历所有未删除科目，逐科展示本人成绩；
 *       总评<60红色、及格(>=60)绿色；该科无成绩显示"暂未录入"；
 *       每屏最多10条，超出分页（按任意键继续）
 */
void student_view_scores() {
    printf("\n========== 我的成绩 ==========\n");
    printf("姓名: %s   学号: %s\n", g_current_student.name, g_current_student.student_id);

    Course* courses = NULL;
    int course_count = 0;
    read_courses(&courses, &course_count);

    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    // 统计有效科目数
    int total_courses = 0;
    for (int i = 0; i < course_count; i++) {
        if (!courses[i].is_deleted) total_courses++;
    }

    if (total_courses == 0) {
        printf("系统中暂无任何科目\n");
        free(courses);
        free(scores);
        return;
    }

    const int PAGE_SIZE = 10;
    int shown_on_page = 0;
    int index = 0; // 已显示的科目序号

    printf("%-4s %-24s %-8s %-8s %-8s %-10s %-8s\n",
           "序号", "科目名称", "平时分", "实验分", "期末分", "总评", "备注");
    printf("--------------------------------------------------------------------------\n");

    for (int i = 0; i < course_count; i++) {
        if (courses[i].is_deleted) continue;
        index++;

        // 查找本人在该科目的成绩
        Score* sc = NULL;
        for (int s = 0; s < score_count; s++) {
            if (!scores[s].is_deleted &&
                scores[s].student_id == g_current_student.id &&
                scores[s].course_id == courses[i].id) {
                sc = &scores[s];
                break;
            }
        }

        if (sc == NULL) {
            // 暂未录入
            printf("%-4d %-24s %-8s %-8s %-8s %-10s %-8s\n",
                   index, courses[i].name, "-", "-", "-", "暂未录入", "-");
        } else {
            // 按及格与否着色总评
            const char* color;
            if (sc->total_score < 60.0f) {
                color = STU_COLOR_RED;     // 不及格红色
            } else {
                color = STU_COLOR_GREEN;   // 及格绿色
            }
            printf("%-4d %-24s %-8.1f %-8.1f %-8.1f %s%-8.1f%s   %-8s\n",
                   index, courses[i].name,
                   sc->daily_score, sc->experiment_score, sc->exam_score,
                   color, sc->total_score, STU_COLOR_RESET,
                   student_get_remark_str(sc->remark));
        }

        shown_on_page++;
        // 分页：满10条且后面还有科目时暂停
        if (shown_on_page == PAGE_SIZE && index < total_courses) {
            printf("--------------------------------------------------------------------------\n");
            student_pause();
            shown_on_page = 0;
            printf("%-4s %-24s %-8s %-8s %-8s %-10s %-8s\n",
                   "序号", "科目名称", "平时分", "实验分", "期末分", "总评", "备注");
            printf("--------------------------------------------------------------------------\n");
        }
    }

    printf("--------------------------------------------------------------------------\n");
    printf("共 %d 门科目\n", total_courses);

    free(courses);
    free(scores);
}

// ==================== 成绩导出 ====================

/**
 * 解析本人所在班级名称、所属学院名称
 * 出参：class_name / college_name（调用方提供足够缓冲区）
 */
static void student_resolve_org(char* class_name, char* college_name) {
    strcpy(class_name, "未知班级");
    strcpy(college_name, "未知学院");

    Class* classes = NULL;
    int class_count = 0;
    read_classes(&classes, &class_count);
    int major_id = -1;
    for (int i = 0; i < class_count; i++) {
        if (classes[i].id == g_current_student.class_id) {
            strcpy(class_name, classes[i].name);
            major_id = classes[i].major_id;
            break;
        }
    }
    free(classes);

    if (major_id == -1) return;

    Major* majors = NULL;
    int major_count = 0;
    read_majors(&majors, &major_count);
    int college_id = -1;
    for (int i = 0; i < major_count; i++) {
        if (majors[i].id == major_id) { college_id = majors[i].college_id; break; }
    }
    free(majors);

    if (college_id == -1) return;

    College* colleges = NULL;
    int college_count = 0;
    read_colleges(&colleges, &college_count);
    for (int i = 0; i < college_count; i++) {
        if (colleges[i].id == college_id) {
            strcpy(college_name, colleges[i].name);
            break;
        }
    }
    free(colleges);
}

/**
 * 根据 teacher_id 查教师姓名
 */
static void student_resolve_teacher(int teacher_id, char* teacher_name) {
    strcpy(teacher_name, "未分配");
    if (teacher_id <= 0) return;
    Teacher* teachers = NULL;
    int teacher_count = 0;
    read_teachers(&teachers, &teacher_count);
    for (int i = 0; i < teacher_count; i++) {
        if (teachers[i].id == teacher_id && !teachers[i].is_deleted) {
            strcpy(teacher_name, teachers[i].name);
            break;
        }
    }
    free(teachers);
}

/**
 * 导出本人成绩单（CSV）
 * 文件名：[学号]_[姓名]_成绩单.csv
 * 列：学院,班级,科目名称,任课教师姓名,学号,姓名,平时分,实验分,期末考试分,总评,备注
 * 无成绩科目也列出（分数列留空）
 * 返回值：成功返回0，失败返回-1
 */
int student_export_scoresheet() {
    printf("\n========== 导出我的成绩单 ==========\n");

    char class_name[64], college_name[64];
    student_resolve_org(class_name, college_name);

    // 构造文件名：[学号]_[姓名]_成绩单.csv
    char filename[256];
    snprintf(filename, sizeof(filename), "%s_%s_成绩单.csv",
             g_current_student.student_id, g_current_student.name);

    FILE* fp = student_open_utf8_write(filename);
    if (fp == NULL) {
        printf("[错误] 无法创建文件 %s\n", filename);
        return -1;
    }

    // UTF-8 BOM，确保 Excel 正确识别中文
    fwrite("\xEF\xBB\xBF", 1, 3, fp);
    fprintf(fp, "学院,班级,科目名称,任课教师姓名,学号,姓名,平时分,实验分,期末考试分,总评,备注\n");

    Course* courses = NULL;
    int course_count = 0;
    read_courses(&courses, &course_count);
    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    int rows = 0;
    for (int i = 0; i < course_count; i++) {
        if (courses[i].is_deleted) continue;

        char teacher_name[64];
        student_resolve_teacher(courses[i].teacher_id, teacher_name);

        // 查找本人该科目成绩
        Score* sc = NULL;
        for (int s = 0; s < score_count; s++) {
            if (!scores[s].is_deleted &&
                scores[s].student_id == g_current_student.id &&
                scores[s].course_id == courses[i].id) {
                sc = &scores[s];
                break;
            }
        }

        if (sc) {
            fprintf(fp, "%s,%s,%s,%s,%s,%s,%.1f,%.1f,%.1f,%.1f,%s\n",
                    college_name, class_name, courses[i].name, teacher_name,
                    g_current_student.student_id, g_current_student.name,
                    sc->daily_score, sc->experiment_score, sc->exam_score,
                    sc->total_score, student_get_remark_str(sc->remark));
        } else {
            // 无成绩科目：分数列留空
            fprintf(fp, "%s,%s,%s,%s,%s,%s,,,,,未录入\n",
                    college_name, class_name, courses[i].name, teacher_name,
                    g_current_student.student_id, g_current_student.name);
        }
        rows++;
    }

    fclose(fp);
    free(courses);
    free(scores);

    printf("[成功] 成绩单已导出，共 %d 门科目\n", rows);
    printf("文件保存路径: %s\n", filename);
    return 0;
}

// ==================== 留言 ====================

/**
 * 给教务员留言
 * 功能：fgets 读入留言内容（最多200字符，避免空格截断），
 *       自动附加发送人(本人)学号、姓名、当前时间，追加写入 messages.dat
 * 说明：沿用现有 Message 结构——student_id 存本人主键ID，
 *       to_user_id=0 表示发给所有教务员；学号/姓名由读取方按 student_id 关联得到。
 * 返回值：成功返回0，失败返回-1
 */
int student_message_to_academic() {
    printf("\n========== 给教务员留言 ==========\n");
    printf("请输入留言内容（最多200字符，回车结束）:\n> ");

    // 清掉上一次 scanf 残留的换行，避免 fgets 读到空行
    student_flush_line();

    char content[256];
    if (fgets(content, sizeof(content), stdin) == NULL) {
        printf("[错误] 读取留言失败\n");
        return -1;
    }
    // 去除结尾换行
    content[strcspn(content, "\n")] = '\0';

    if (strlen(content) == 0) {
        printf("[错误] 留言内容不能为空\n");
        return -1;
    }

    // 构造留言记录
    Message msg;
    msg.id = get_next_id("messages");
    if (msg.id == -1) {
        printf("[错误] 无法生成留言ID\n");
        return -1;
    }
    msg.student_id = g_current_student.id;   // 发送人(本人)主键ID
    msg.to_user_id = 0;                      // 0 = 发给所有教务员
    strncpy(msg.content, content, sizeof(msg.content) - 1);
    msg.content[sizeof(msg.content) - 1] = '\0';
    msg.sent_at = time(NULL);                // 当前时间
    msg.is_read = false;
    msg.is_deleted = false;

    if (append_message(&msg) != 0) {
        printf("[错误] 写入留言失败\n");
        return -1;
    }

    char tbuf[32];
    student_format_time(msg.sent_at, tbuf, sizeof(tbuf));
    printf("[成功] 留言已发送\n");
    printf("发送人: [%s] %s | 时间: %s\n",
           g_current_student.student_id, g_current_student.name, tbuf);
    return 0;
}

// ==================== 主菜单 ====================

/**
 * 学生主菜单
 * 参数：user_id - 当前登录的学生用户ID
 */
void student_menu(int user_id) {
    (void)user_id; // 学生身份通过全局 g_current_student 标识
    int choice;

    while (1) {
        printf("\n========================================\n");
        printf("            学生服务中心\n");
        printf("========================================\n");
        printf("当前登录: %s（学号: %s）\n",
               g_current_student.name, g_current_student.student_id);
        printf("----------------------------------------\n");
        printf("1. 查看本人成绩\n");
        printf("2. 导出本人成绩单（CSV）\n");
        printf("3. 给教务员留言\n");
        printf("0. 退出登录\n");
        printf("========================================\n");
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) {       // EOF 安全退出
                printf("\n输入结束，退出登录\n");
                g_current_student.id = -1;
                return;
            }
            student_flush_line();
            printf("无效输入\n");
            continue;
        }

        switch (choice) {
            case 1: student_view_scores();           break;
            case 2: student_export_scoresheet();     break;
            case 3: student_message_to_academic();   break;
            case 0:
                printf("退出登录\n");
                g_current_student.id = -1;
                return;
            default:
                printf("无效选择，请重新输入\n");
                break;
        }
    }
}

