#include "teacher.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>   // 用于 UTF-8 文件名 → UTF-16，配合 _wfopen
#endif

// XOR 加密密钥（与管理员/教务员模块保持一致）
#define XOR_KEY "StudentManagementSystem2024"

// 当前登录教师的 teacher_id，未登录为 -1
int g_current_teacher = -1;

/**
 * 以 UTF-8 文件名打开文件用于写入（二进制模式，字节原样写入）。
 * Windows 上 fopen 按系统代码页(GBK)解析文件名，直接传 UTF-8 中文名会失败，
 * 故先转为 UTF-16 再用 _wfopen；其它平台直接 fopen。
 * 采用 "wb" 二进制模式：源码中的 UTF-8 中文串原样落盘，由调用方手写 BOM。
 */
static FILE* open_utf8_write(const char* utf8_path) {
#ifdef _WIN32
    wchar_t wpath[512];
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8_path, -1, wpath,
                                sizeof(wpath) / sizeof(wpath[0]));
    if (n == 0) {
        return NULL; // 转换失败
    }
    return _wfopen(wpath, L"wb");
#else
    return fopen(utf8_path, "wb");
#endif
}

// ==================== 内部工具 ====================

/**
 * XOR 加密/解密（对称）
 * 声明为 static，避免与 admin.c / academic.c 中的同名函数在链接时冲突。
 * 集成阶段建议抽出独立 crypto 模块统一管理。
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
static void teacher_format_time(time_t t, char* buffer, size_t size) {
    struct tm* tm_info = localtime(&t);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

/**
 * 清空 stdin 当前行剩余字符，遇到 EOF 安全退出（避免死循环）
 */
static void flush_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* 丢弃 */
    }
}

/**
 * 读取一个 0.0~100.0 范围内的分数，超范围则重复提示
 */
static float read_score_value(const char* label) {
    float value;
    while (1) {
        printf("  %s（0.0~100.0）: ", label);
        if (scanf("%f", &value) != 1) {
            // 清空非法输入（EOF 安全）
            flush_stdin_line();
            printf("  [错误] 输入无效，请输入数字\n");
            continue;
        }
        if (value < 0.0f || value > 100.0f) {
            printf("  [错误] 分数必须在 0.0~100.0 之间\n");
            continue;
        }
        return value;
    }
}

// ==================== 工具函数（对外） ====================

const char* teacher_remark_to_string(ScoreRemark remark) {
    switch (remark) {
        case SCORE_ABSENT:   return "缺考";
        case SCORE_RETAKE:   return "重修";
        case SCORE_DEFERRED: return "缓考";
        case SCORE_CHEATING: return "作弊";
        case SCORE_NORMAL:
        default:             return "";
    }
}

// ==================== 时间窗口校验 ====================

/**
 * 检查指定教师当前是否处于成绩录入时间窗口内
 * 约定（与教务员模块一致）：
 *   course_id == 0           → 全局窗口（所有教师）
 *   course_id == -teacher_id → 该教师专属窗口（优先级最高）
 * 优先级：只要存在该教师的专属窗口，就以专属窗口为准（不再回退全局）。
 * 返回值：1=允许，0=禁止
 */
int is_within_time_window(int teacher_id) {
    TimeWindow* windows = NULL;
    int count = 0;

    if (read_time_windows(&windows, &count) != 0) {
        return 0; // 读取失败，保守禁止
    }

    time_t now = time(NULL);

    // 第一遍：查找该教师的专属窗口
    int has_teacher_window = 0;
    int teacher_allowed = 0;
    for (int i = 0; i < count; i++) {
        if (windows[i].is_deleted) continue;
        if (windows[i].course_id == -teacher_id) {
            has_teacher_window = 1;
            if (now >= windows[i].start_time && now <= windows[i].end_time) {
                teacher_allowed = 1;
                break; // 命中任一专属窗口即允许
            }
        }
    }

    if (has_teacher_window) {
        free(windows);
        return teacher_allowed; // 专属窗口优先，存在则只看专属
    }

    // 第二遍：回退到全局窗口
    int global_allowed = 0;
    for (int i = 0; i < count; i++) {
        if (windows[i].is_deleted) continue;
        if (windows[i].course_id == 0) {
            if (now >= windows[i].start_time && now <= windows[i].end_time) {
                global_allowed = 1;
                break;
            }
        }
    }

    free(windows);
    return global_allowed;
}

// ==================== 用户认证 ====================

/**
 * 教师注册
 * 功能：创建新教师账号，密码 XOR 加密，用户名不能重复
 * 返回值：成功返回新用户ID，失败返回-1
 */
int teacher_register() {
    printf("\n========== 教师注册 ==========\n");

    char username[32];
    char password[65];
    char name[64];
    char work_id[16];
    char title[32];
    int college_id;

    printf("请输入用户名: ");
    scanf("%31s", username);

    // 用户名重复检测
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

    printf("请输入密码: ");
    scanf("%64s", password);
    printf("请输入真实姓名: ");
    scanf("%63s", name);
    printf("请输入工号: ");
    scanf("%15s", work_id);
    printf("请输入职称（如 副教授）: ");
    scanf("%31s", title);
    printf("请输入所属学院ID: ");
    scanf("%d", &college_id);

    // 创建用户
    User new_user;
    new_user.id = get_next_id("users");
    if (new_user.id == -1) {
        printf("[错误] 无法生成用户ID\n");
        return -1;
    }
    strncpy(new_user.username, username, sizeof(new_user.username) - 1);
    new_user.username[sizeof(new_user.username) - 1] = '\0';
    xor_encrypt_decrypt(password, new_user.password_hash, XOR_KEY);
    strcpy(new_user.salt, "");
    new_user.role = ROLE_TEACHER;
    new_user.is_active = true;
    new_user.created_at = time(NULL);

    if (append_user(&new_user) != 0) {
        printf("[错误] 写入用户表失败\n");
        return -1;
    }

    // 创建教师详情
    Teacher new_teacher;
    new_teacher.id = get_next_id("teachers");
    new_teacher.user_id = new_user.id;
    strncpy(new_teacher.name, name, sizeof(new_teacher.name) - 1);
    new_teacher.name[sizeof(new_teacher.name) - 1] = '\0';
    strncpy(new_teacher.work_id, work_id, sizeof(new_teacher.work_id) - 1);
    new_teacher.work_id[sizeof(new_teacher.work_id) - 1] = '\0';
    new_teacher.college_id = college_id;
    strcpy(new_teacher.phone, "");
    strncpy(new_teacher.title, title, sizeof(new_teacher.title) - 1);
    new_teacher.title[sizeof(new_teacher.title) - 1] = '\0';
    new_teacher.is_deleted = false;

    if (append_teacher(&new_teacher) != 0) {
        printf("[错误] 写入教师表失败\n");
        return -1;
    }

    printf("[成功] 教师账号注册成功！用户ID: %d, 教师ID: %d\n",
           new_user.id, new_teacher.id);
    return new_user.id;
}

/**
 * 教师登录
 * 功能：验证用户名和密码，连续错误3次锁定；
 *       成功后将 Teacher.id 写入全局 g_current_teacher
 * 返回值：成功返回用户ID，失败返回-1
 */
int teacher_login() {
    printf("\n========== 教师登录 ==========\n");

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

                if (strcmp(decrypted, password) == 0 && users[i].role == ROLE_TEACHER) {
                    // 关联 Teacher.id 写入全局变量
                    Teacher* teachers = NULL;
                    int teacher_count = 0;
                    read_teachers(&teachers, &teacher_count);
                    g_current_teacher = -1;
                    for (int t = 0; t < teacher_count; t++) {
                        if (!teachers[t].is_deleted && teachers[t].user_id == user_id) {
                            g_current_teacher = teachers[t].id;
                            printf("[成功] 登录成功！欢迎教师 %s（教师ID: %d）\n",
                                   teachers[t].name, teachers[t].id);
                            break;
                        }
                    }
                    free(teachers);
                    free(users);

                    if (g_current_teacher == -1) {
                        printf("[错误] 找不到对应的教师档案，请联系管理员\n");
                        return -1;
                    }
                    return user_id;
                } else {
                    printf("[错误] 密码错误或非教师账号\n");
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

// ==================== 成绩比例 ====================

/**
 * 列出本教师负责的所有科目，并返回未删除科目数量
 * 参数：courses(出参,需调用方free) / count(出参,文件中总记录数)
 * 返回值：属于本教师的有效科目数
 */
static int teacher_list_own_courses(Course** courses, int* count) {
    if (read_courses(courses, count) != 0) {
        return 0;
    }
    int own = 0;
    printf("%-5s %-12s %-30s %-6s %-22s\n",
           "ID", "科目编号", "科目名称", "学分", "平时/实验/期末(%)");
    printf("--------------------------------------------------------------------------\n");
    for (int i = 0; i < *count; i++) {
        Course* c = &(*courses)[i];
        if (c->is_deleted || c->teacher_id != g_current_teacher) continue;
        printf("%-5d %-12s %-30s %-6d %.0f / %.0f / %.0f\n",
               c->id, c->code, c->name, c->credit,
               c->daily_ratio * 100, c->experiment_ratio * 100, c->exam_ratio * 100);
        own++;
    }
    printf("--------------------------------------------------------------------------\n");
    if (own == 0) {
        printf("（你名下暂无科目，请联系教务员将科目的授课教师设为你的教师ID: %d）\n",
               g_current_teacher);
    }
    return own;
}

/**
 * 设置成绩比例
 * 功能：为本教师负责的某科目设置平时/实验/期末比例（三个整数，和必须为100）
 * 返回值：成功返回0，失败返回-1
 */
int teacher_set_score_ratio() {
    printf("\n========== 设置成绩比例 ==========\n");

    Course* courses = NULL;
    int count = 0;
    int own = teacher_list_own_courses(&courses, &count);
    if (own == 0) {
        free(courses);
        return -1;
    }

    printf("\n请输入要设置的科目ID: ");
    int course_id;
    scanf("%d", &course_id);

    // 定位科目并校验归属
    int idx = -1;
    for (int i = 0; i < count; i++) {
        if (courses[i].id == course_id && !courses[i].is_deleted &&
            courses[i].teacher_id == g_current_teacher) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        printf("[错误] 科目不存在或不属于你\n");
        free(courses);
        return -1;
    }

    // 循环录入三个整数比例，直到和为100
    int daily, experiment, exam;
    while (1) {
        printf("请输入平时分比例（整数，0-100）: ");
        scanf("%d", &daily);
        printf("请输入实验分比例（整数，0-100）: ");
        scanf("%d", &experiment);
        printf("请输入期末分比例（整数，0-100）: ");
        scanf("%d", &exam);

        if (daily < 0 || experiment < 0 || exam < 0 ||
            daily > 100 || experiment > 100 || exam > 100) {
            printf("[错误] 每项比例需在 0-100 之间，请重新输入\n");
            continue;
        }
        if (daily + experiment + exam != 100) {
            printf("[错误] 三项之和必须等于100（当前为 %d），请重新输入\n",
                   daily + experiment + exam);
            continue;
        }
        break;
    }

    // 存为 0~1 的小数（与 Course 结构一致）
    courses[idx].daily_ratio = daily / 100.0f;
    courses[idx].experiment_ratio = experiment / 100.0f;
    courses[idx].exam_ratio = exam / 100.0f;

    if (write_courses(courses, count) != 0) {
        printf("[错误] 写入科目数据失败\n");
        free(courses);
        return -1;
    }

    printf("[成功] 科目 [%s] 成绩比例已设置为 平时%d%% / 实验%d%% / 期末%d%%\n",
           courses[idx].name, daily, experiment, exam);
    free(courses);
    return 0;
}

// ==================== 成绩录入 ====================

/**
 * 列出所有班级（供选择）
 */
static void teacher_list_classes() {
    Class* classes = NULL;
    int count = 0;
    read_classes(&classes, &count);
    printf("%-5s %-30s %-8s\n", "ID", "班级名称", "年级");
    printf("--------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        if (classes[i].is_deleted) continue;
        printf("%-5d %-30s %-8d\n", classes[i].id, classes[i].name, classes[i].grade);
    }
    printf("--------------------------------------------------\n");
    free(classes);
}

/**
 * 计算总评：平时×平时比例 + 实验×实验比例 + 期末×期末比例
 */
static float teacher_calc_total(float daily, float experiment, float exam,
                                const Course* c) {
    return daily * c->daily_ratio
         + experiment * c->experiment_ratio
         + exam * c->exam_ratio;
}

/**
 * 录入/修改学生成绩（核心功能）
 * 返回值：成功返回0，失败返回-1
 */
int teacher_input_scores() {
    printf("\n========== 录入/修改成绩 ==========\n");

    // 1. 时间窗口校验
    if (!is_within_time_window(g_current_teacher)) {
        printf("当前不在录入时间段内，请联系教务员\n");
        return -1;
    }

    // 2. 选择班级
    teacher_list_classes();
    printf("\n请选择班级ID: ");
    int class_id;
    scanf("%d", &class_id);

    // 校验班级存在
    Class* classes = NULL;
    int class_count = 0;
    read_classes(&classes, &class_count);
    int class_ok = 0;
    char class_name[64] = "";
    for (int i = 0; i < class_count; i++) {
        if (classes[i].id == class_id && !classes[i].is_deleted) {
            class_ok = 1;
            strncpy(class_name, classes[i].name, sizeof(class_name) - 1);
            break;
        }
    }
    free(classes);
    if (!class_ok) {
        printf("[错误] 班级不存在\n");
        return -1;
    }

    // 3. 选择本人科目
    Course* courses = NULL;
    int course_count = 0;
    int own = teacher_list_own_courses(&courses, &course_count);
    if (own == 0) {
        free(courses);
        return -1;
    }
    printf("\n请选择科目ID: ");
    int course_id;
    scanf("%d", &course_id);

    Course selected_course;
    int course_idx = -1;
    for (int i = 0; i < course_count; i++) {
        if (courses[i].id == course_id && !courses[i].is_deleted &&
            courses[i].teacher_id == g_current_teacher) {
            selected_course = courses[i];
            course_idx = i;
            break;
        }
    }
    free(courses);
    if (course_idx == -1) {
        printf("[错误] 科目不存在或不属于你\n");
        return -1;
    }

    // 比例完整性提示
    float ratio_sum = selected_course.daily_ratio + selected_course.experiment_ratio
                    + selected_course.exam_ratio;
    if (ratio_sum < 0.99f || ratio_sum > 1.01f) {
        printf("[警告] 该科目成绩比例之和不为100%%（当前%.0f%%），请先设置成绩比例\n",
               ratio_sum * 100);
        return -1;
    }

    // 4. 列出该班所有学生
    Student* students = NULL;
    int student_count = 0;
    read_students(&students, &student_count);

    // 读入现有成绩（用于判断新增/修改）
    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    printf("\n=== 班级[%s] 科目[%s] 学生名单 ===\n", class_name, selected_course.name);
    int class_student_total = 0;
    for (int i = 0; i < student_count; i++) {
        if (!students[i].is_deleted && students[i].class_id == class_id) {
            class_student_total++;
        }
    }
    if (class_student_total == 0) {
        printf("该班级暂无学生\n");
        free(students);
        free(scores);
        return -1;
    }

    // 5. 逐个学生录入
    for (int i = 0; i < student_count; i++) {
        if (students[i].is_deleted || students[i].class_id != class_id) continue;

        Student* stu = &students[i];
        printf("\n------------------------------------------\n");
        printf("学号: %s   姓名: %s\n", stu->student_id, stu->name);

        // 查找该学生在该科目下是否已有成绩
        int existing = -1;
        for (int s = 0; s < score_count; s++) {
            if (!scores[s].is_deleted &&
                scores[s].student_id == stu->id &&
                scores[s].course_id == course_id) {
                existing = s;
                break;
            }
        }

        if (existing != -1) {
            // 显示原有成绩，染色提示
            float old_total = scores[existing].total_score;
            const char* color = (old_total < 60.0f) ? COLOR_RED : "";
            const char* reset = (old_total < 60.0f) ? COLOR_RESET : "";
            printf("已有成绩 → 平时:%.1f 实验:%.1f 期末:%.1f 总评:%s%.1f%s 备注:%s\n",
                   scores[existing].daily_score,
                   scores[existing].experiment_score,
                   scores[existing].exam_score,
                   color, old_total, reset,
                   teacher_remark_to_string(scores[existing].remark));
            printf("是否修改该学生成绩？(y/n): ");
            char c;
            scanf(" %c", &c);
            if (c != 'y' && c != 'Y') {
                printf("跳过\n");
                continue;
            }
        }

        // 录入三项分数（带范围校验）
        float daily = read_score_value("平时分");
        float experiment = read_score_value("实验分");
        float exam = read_score_value("期末分");

        // 备注
        int remark;
        while (1) {
            printf("  备注（0=无 1=缺考 2=重修 3=缓考 4=作弊）: ");
            if (scanf("%d", &remark) != 1) {
                flush_stdin_line();
                printf("  [错误] 输入无效\n");
                continue;
            }
            if (remark < 0 || remark > 4) {
                printf("  [错误] 备注取值 0-4\n");
                continue;
            }
            break;
        }

        float total = teacher_calc_total(daily, experiment, exam, &selected_course);

        // 显示总评（<60 红色）
        const char* color = (total < 60.0f) ? COLOR_RED : "";
        const char* reset = (total < 60.0f) ? COLOR_RESET : "";
        printf("  → 总评: %s%.1f%s %s\n", color, total, reset,
               (total < 60.0f) ? "(不及格)" : "");

        if (existing != -1) {
            // 修改原记录
            scores[existing].daily_score = daily;
            scores[existing].experiment_score = experiment;
            scores[existing].exam_score = exam;
            scores[existing].total_score = total;
            scores[existing].remark = (ScoreRemark)remark;
            scores[existing].recorded_by = g_current_teacher;
            scores[existing].recorded_at = time(NULL);
        } else {
            // 新增记录（先扩容数组）
            Score* tmp = (Score*)realloc(scores, sizeof(Score) * (score_count + 1));
            if (tmp == NULL) {
                printf("[错误] 内存分配失败\n");
                free(students);
                free(scores);
                return -1;
            }
            scores = tmp;
            Score* ns = &scores[score_count];
            ns->id = get_next_id("scores");
            ns->student_id = stu->id;
            ns->course_id = course_id;
            ns->daily_score = daily;
            ns->experiment_score = experiment;
            ns->exam_score = exam;
            ns->total_score = total;
            ns->remark = (ScoreRemark)remark;
            ns->recorded_by = g_current_teacher;
            ns->recorded_at = time(NULL);
            ns->is_deleted = false;
            score_count++;
        }
    }

    // 6. 一次性写回
    if (write_scores(scores, score_count) != 0) {
        printf("\n[错误] 保存成绩失败\n");
        free(students);
        free(scores);
        return -1;
    }

    printf("\n[成功] 成绩已保存\n");
    free(students);
    free(scores);
    return 0;
}

// ==================== 成绩导出 ====================

/**
 * 让教师选择班级与本人科目，并解析出导出所需的上下文信息。
 * 出参：
 *   class_id/course_id  - 选中的班级与科目ID
 *   class_name/course_name/teacher_name/college_name - 用于CSV列与文件名
 *   out_course          - 选中科目的完整副本（用于比例等）
 * 返回值：成功返回0，失败返回-1
 */
static int teacher_pick_class_course(int* class_id, int* course_id,
                                     char* class_name, char* course_name,
                                     char* teacher_name, char* college_name,
                                     Course* out_course) {
    // 选班级
    teacher_list_classes();
    printf("\n请选择班级ID: ");
    if (scanf("%d", class_id) != 1) return -1;

    Class* classes = NULL;
    int class_count = 0;
    read_classes(&classes, &class_count);
    int major_id = -1;
    int class_ok = 0;
    for (int i = 0; i < class_count; i++) {
        if (classes[i].id == *class_id && !classes[i].is_deleted) {
            class_ok = 1;
            strcpy(class_name, classes[i].name);
            major_id = classes[i].major_id;
            break;
        }
    }
    free(classes);
    if (!class_ok) {
        printf("[错误] 班级不存在\n");
        return -1;
    }

    // 班级 → 专业 → 学院，解析学院名称
    strcpy(college_name, "未知学院");
    if (major_id != -1) {
        Major* majors = NULL;
        int major_count = 0;
        read_majors(&majors, &major_count);
        int college_id = -1;
        for (int i = 0; i < major_count; i++) {
            if (majors[i].id == major_id) { college_id = majors[i].college_id; break; }
        }
        free(majors);
        if (college_id != -1) {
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
    }

    // 选科目
    Course* courses = NULL;
    int course_count = 0;
    int own = teacher_list_own_courses(&courses, &course_count);
    if (own == 0) { free(courses); return -1; }
    printf("\n请选择科目ID: ");
    if (scanf("%d", course_id) != 1) { free(courses); return -1; }
    int course_ok = 0;
    for (int i = 0; i < course_count; i++) {
        if (courses[i].id == *course_id && !courses[i].is_deleted &&
            courses[i].teacher_id == g_current_teacher) {
            *out_course = courses[i];
            strcpy(course_name, courses[i].name);
            course_ok = 1;
            break;
        }
    }
    free(courses);
    if (!course_ok) {
        printf("[错误] 科目不存在或不属于你\n");
        return -1;
    }

    // 教师姓名
    strcpy(teacher_name, "未知教师");
    Teacher* teachers = NULL;
    int teacher_count = 0;
    read_teachers(&teachers, &teacher_count);
    for (int i = 0; i < teacher_count; i++) {
        if (teachers[i].id == g_current_teacher) {
            strcpy(teacher_name, teachers[i].name);
            break;
        }
    }
    free(teachers);

    return 0;
}

/**
 * 导出班级成绩单（CSV）
 * 列：学院,班级,科目名称,任课教师姓名,学号,姓名,平时分,实验分,期末考试分,总评,备注
 * 文件名：[班级名称]_[科目名称]_成绩单.csv
 * 返回值：成功返回0，失败返回-1
 */
int teacher_export_scoresheet() {
    printf("\n========== 导出班级成绩单 ==========\n");

    int class_id, course_id;
    char class_name[64], course_name[64], teacher_name[64], college_name[64];
    Course course;
    if (teacher_pick_class_course(&class_id, &course_id, class_name, course_name,
                                  teacher_name, college_name, &course) != 0) {
        return -1;
    }

    // 构造文件名
    char filename[256];
    snprintf(filename, sizeof(filename), "%s_%s_成绩单.csv", class_name, course_name);

    FILE* fp = open_utf8_write(filename);
    if (fp == NULL) {
        printf("[错误] 无法创建文件 %s\n", filename);
        return -1;
    }

    // 写入 UTF-8 BOM，确保 Excel 正确识别中文（否则按 GBK 解析会乱码）
    fwrite("\xEF\xBB\xBF", 1, 3, fp);

    // CSV 标题行（不含任何 ANSI 转义码）
    fprintf(fp, "学院,班级,科目名称,任课教师姓名,学号,姓名,平时分,实验分,期末考试分,总评,备注\n");

    // 读取数据
    Student* students = NULL;
    int student_count = 0;
    read_students(&students, &student_count);
    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    int rows = 0;
    for (int i = 0; i < student_count; i++) {
        if (students[i].is_deleted || students[i].class_id != class_id) continue;

        // 查找该学生该科目成绩
        Score* sc = NULL;
        for (int s = 0; s < score_count; s++) {
            if (!scores[s].is_deleted &&
                scores[s].student_id == students[i].id &&
                scores[s].course_id == course_id) {
                sc = &scores[s];
                break;
            }
        }

        if (sc) {
            fprintf(fp, "%s,%s,%s,%s,%s,%s,%.1f,%.1f,%.1f,%.1f,%s\n",
                    college_name, class_name, course_name, teacher_name,
                    students[i].student_id, students[i].name,
                    sc->daily_score, sc->experiment_score, sc->exam_score,
                    sc->total_score, teacher_remark_to_string(sc->remark));
        } else {
            // 未录入成绩的学生也列出（成绩留空）
            fprintf(fp, "%s,%s,%s,%s,%s,%s,,,,,未录入\n",
                    college_name, class_name, course_name, teacher_name,
                    students[i].student_id, students[i].name);
        }
        rows++;
    }

    fclose(fp);
    free(students);
    free(scores);

    if (rows == 0) {
        printf("[提示] 该班级没有学生，已生成空成绩单\n");
    }
    printf("[成功] 成绩单已导出，共 %d 名学生\n", rows);
    printf("文件保存路径: %s\n", filename);
    return 0;
}

// ==================== 分析表导出 ====================

/**
 * 在控制台绘制一行横向柱状图
 * 参数：label-标签, value-数值, max-最大值（用于缩放）
 */
static void teacher_draw_bar(const char* label, int value, int max) {
    printf("%-12s | ", label);
    int bar_len = 0;
    if (max > 0) {
        bar_len = (int)((double)value / max * 40); // 最长40字符
    }
    for (int i = 0; i < bar_len; i++) putchar('#');
    printf(" %d\n", value);
}

/**
 * 导出分析表（CSV）+ 控制台柱状图
 * 列：学院,班级,人数,科目名称,最高分,最低分,平均分,
 *     90及以上人数,80-89人数,70-79人数,60-69人数,60以下人数
 * 文件名：[班级名称]_[科目名称]_分析表.csv
 * 返回值：成功返回0，失败返回-1
 */
int teacher_export_analysis() {
    printf("\n========== 导出分析表 ==========\n");

    int class_id, course_id;
    char class_name[64], course_name[64], teacher_name[64], college_name[64];
    Course course;
    if (teacher_pick_class_course(&class_id, &course_id, class_name, course_name,
                                  teacher_name, college_name, &course) != 0) {
        return -1;
    }

    // 读取数据并统计
    Student* students = NULL;
    int student_count = 0;
    read_students(&students, &student_count);
    Score* scores = NULL;
    int score_count = 0;
    read_scores(&scores, &score_count);

    int n = 0;                 // 有成绩的人数
    float highest = -1.0f;
    float lowest = 101.0f;
    float sum = 0.0f;
    int seg90 = 0, seg80 = 0, seg70 = 0, seg60 = 0, segLow = 0;

    for (int i = 0; i < student_count; i++) {
        if (students[i].is_deleted || students[i].class_id != class_id) continue;
        for (int s = 0; s < score_count; s++) {
            if (!scores[s].is_deleted &&
                scores[s].student_id == students[i].id &&
                scores[s].course_id == course_id) {
                float t = scores[s].total_score;
                n++;
                sum += t;
                if (t > highest) highest = t;
                if (t < lowest) lowest = t;
                if (t >= 90)      seg90++;
                else if (t >= 80) seg80++;
                else if (t >= 70) seg70++;
                else if (t >= 60) seg60++;
                else              segLow++;
                break;
            }
        }
    }
    free(students);
    free(scores);

    if (n == 0) {
        printf("[提示] 该班级该科目暂无成绩记录，无法生成分析表\n");
        highest = 0;
        lowest = 0;
    }
    float average = (n > 0) ? (sum / n) : 0.0f;

    // 写 CSV
    char filename[256];
    snprintf(filename, sizeof(filename), "%s_%s_分析表.csv", class_name, course_name);
    FILE* fp = open_utf8_write(filename);
    if (fp == NULL) {
        printf("[错误] 无法创建文件 %s\n", filename);
        return -1;
    }
    // 写入 UTF-8 BOM，确保 Excel 正确识别中文（否则按 GBK 解析会乱码）
    fwrite("\xEF\xBB\xBF", 1, 3, fp);
    fprintf(fp, "学院,班级,人数,科目名称,最高分,最低分,平均分,"
                "90及以上人数,80-89人数,70-79人数,60-69人数,60以下人数\n");
    fprintf(fp, "%s,%s,%d,%s,%.1f,%.1f,%.2f,%d,%d,%d,%d,%d\n",
            college_name, class_name, n, course_name,
            highest, lowest, average,
            seg90, seg80, seg70, seg60, segLow);
    fclose(fp);

    // 控制台输出统计摘要
    printf("\n=== 成绩分析：%s / %s ===\n", class_name, course_name);
    printf("人数: %d  最高分: %.1f  最低分: %.1f  平均分: %.2f\n",
           n, highest, lowest, average);

    // 控制台柱状图
    printf("\n分数段分布：\n");
    int max_seg = seg90;
    if (seg80 > max_seg) max_seg = seg80;
    if (seg70 > max_seg) max_seg = seg70;
    if (seg60 > max_seg) max_seg = seg60;
    if (segLow > max_seg) max_seg = segLow;

    teacher_draw_bar("90及以上", seg90, max_seg);
    teacher_draw_bar("80-89", seg80, max_seg);
    teacher_draw_bar("70-79", seg70, max_seg);
    teacher_draw_bar("60-69", seg60, max_seg);
    teacher_draw_bar("60以下", segLow, max_seg);

    printf("\n[成功] 分析表已导出\n");
    printf("文件保存路径: %s\n", filename);
    return 0;
}

// ==================== 留言 ====================

/**
 * 查看学生留言
 * 功能：仅显示发给本教师对应用户或发给所有教师（to_user_id==0）的留言，按时间倒序
 * 说明：留言 to_user_id 指向接收者的 User.id；需先由 g_current_teacher 找到本教师的 user_id
 */
void teacher_view_messages() {
    printf("\n========== 学生留言 ==========\n");

    // 找到本教师的 user_id
    int my_user_id = -1;
    Teacher* teachers = NULL;
    int teacher_count = 0;
    read_teachers(&teachers, &teacher_count);
    for (int i = 0; i < teacher_count; i++) {
        if (teachers[i].id == g_current_teacher) {
            my_user_id = teachers[i].user_id;
            break;
        }
    }
    free(teachers);

    Message* messages = NULL;
    int message_count = 0;
    if (read_messages(&messages, &message_count) != 0) {
        printf("[错误] 读取留言失败\n");
        return;
    }

    Student* students = NULL;
    int student_count = 0;
    read_students(&students, &student_count);

    // 按时间倒序（冒泡）
    for (int i = 0; i < message_count - 1; i++) {
        for (int j = 0; j < message_count - i - 1; j++) {
            if (messages[j].sent_at < messages[j + 1].sent_at) {
                Message tmp = messages[j];
                messages[j] = messages[j + 1];
                messages[j + 1] = tmp;
            }
        }
    }

    int shown = 0;
    for (int i = 0; i < message_count; i++) {
        if (messages[i].is_deleted) continue;
        // 只显示给本教师 或 给所有教师(0) 的留言
        if (messages[i].to_user_id != 0 && messages[i].to_user_id != my_user_id) continue;

        char sid[20] = "未知", sname[64] = "未知";
        for (int s = 0; s < student_count; s++) {
            if (students[s].id == messages[i].student_id) {
                strncpy(sid, students[s].student_id, sizeof(sid) - 1);
                strncpy(sname, students[s].name, sizeof(sname) - 1);
                break;
            }
        }

        char tbuf[32];
        teacher_format_time(messages[i].sent_at, tbuf, sizeof(tbuf));
        printf("[%s] %s | %s | %s\n", sid, sname, tbuf, messages[i].content);
        shown++;
    }

    if (shown == 0) {
        printf("暂无留言\n");
    } else {
        printf("--------------------------------------------------\n");
        printf("共 %d 条留言\n", shown);
    }

    free(messages);
    free(students);
}

// ==================== 主菜单 ====================

/**
 * 教师主菜单
 * 参数：user_id - 当前登录的教师用户ID
 */
void teacher_menu(int user_id) {
    (void)user_id; // 教师身份通过全局 g_current_teacher 标识
    int choice;

    while (1) {
        printf("\n========================================\n");
        printf("            教师工作台\n");
        printf("========================================\n");
        printf("1. 设置成绩比例\n");
        printf("2. 录入/修改学生成绩\n");
        printf("3. 导出班级成绩单（CSV）\n");
        printf("4. 导出成绩分析表（CSV）\n");
        printf("5. 查看学生留言\n");
        printf("0. 退出登录\n");
        printf("========================================\n");
        printf("请选择: ");
        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) {       // EOF：安全退出，避免死循环
                printf("\n输入结束，退出登录\n");
                g_current_teacher = -1;
                return;
            }
            flush_stdin_line();
            printf("无效输入\n");
            continue;
        }

        switch (choice) {
            case 1: teacher_set_score_ratio();  break;
            case 2: teacher_input_scores();     break;
            case 3: teacher_export_scoresheet();break;
            case 4: teacher_export_analysis();  break;
            case 5: teacher_view_messages();    break;
            case 0:
                printf("退出登录\n");
                g_current_teacher = -1;
                return;
            default:
                printf("无效选择，请重新输入\n");
                break;
        }
    }
}

