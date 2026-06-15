#ifndef MODELS_H
#define MODELS_H

#include <time.h>
#include <stdbool.h>

// ==================== 枚举定义 ====================

// 用户角色枚举
typedef enum {
    ROLE_ADMIN = 1,           // 管理员
    ROLE_ACADEMIC_AFFAIRS = 2, // 教务员
    ROLE_TEACHER = 3,         // 教师
    ROLE_STUDENT = 4          // 学生
} UserRole;

// 成绩备注枚举
typedef enum {
    SCORE_NORMAL = 0,         // 正常
    SCORE_ABSENT = 1,         // 缺考
    SCORE_RETAKE = 2,         // 重修
    SCORE_DEFERRED = 3,       // 缓考
    SCORE_CHEATING = 4        // 作弊
} ScoreRemark;

// ==================== 组织结构 ====================

// 学院表 - 存储文件: colleges.dat
typedef struct {
    int id;                   // 学院ID（主键）
    char name[64];            // 学院名称
    char code[16];            // 学院代码
    bool is_deleted;          // 逻辑删除标记
} College;

// 专业表 - 存储文件: majors.dat
typedef struct {
    int id;                   // 专业ID（主键）
    int college_id;           // 所属学院ID（外键）
    char name[64];            // 专业名称
    char code[16];            // 专业代码
    bool is_deleted;          // 逻辑删除标记
} Major;

// 班级表 - 存储文件: classes.dat
typedef struct {
    int id;                   // 班级ID（主键）
    int major_id;             // 所属专业ID（外键）
    char name[64];            // 班级名称（如"2024级软件1班"）
    int grade;                // 年级（如2024）
    bool is_deleted;          // 逻辑删除标记
} Class;

// ==================== 用户体系 ====================

// 用户表（基础） - 存储文件: users.dat
typedef struct {
    int id;                   // 用户ID（主键）
    char username[32];        // 用户名（登录用）
    char password_hash[65];   // 密码哈希（SHA256，64字符+'\0'）
    char salt[33];            // 盐值（32字符+'\0'）
    UserRole role;            // 用户角色
    bool is_active;           // 是否启用
    time_t created_at;        // 创建时间
} User;

// 管理员表 - 存储文件: admins.dat
typedef struct {
    int id;                   // 管理员ID（主键）
    int user_id;              // 关联用户ID（外键）
    char name[64];            // 真实姓名
    char phone[16];           // 联系电话
    bool is_deleted;          // 逻辑删除标记
} Admin;

// 教务员表 - 存储文件: academic_affairs.dat
typedef struct {
    int id;                   // 教务员ID（主键）
    int user_id;              // 关联用户ID（外键）
    char name[64];            // 真实姓名
    char work_id[16];         // 工号
    int college_id;           // 所属学院ID（外键）
    char phone[16];           // 联系电话
    bool is_deleted;          // 逻辑删除标记
} AcademicAffairs;

// 教师表 - 存储文件: teachers.dat
typedef struct {
    int id;                   // 教师ID（主键）
    int user_id;              // 关联用户ID（外键）
    char name[64];            // 真实姓名
    char work_id[16];         // 工号
    int college_id;           // 所属学院ID（外键）
    char phone[16];           // 联系电话
    char title[32];           // 职称（如"副教授"）
    bool is_deleted;          // 逻辑删除标记
} Teacher;

// 学生表 - 存储文件: students.dat
typedef struct {
    int id;                   // 学生ID（主键）
    int user_id;              // 关联用户ID（外键）
    char student_id[20];      // 学号
    char name[64];            // 姓名
    int class_id;             // 所属班级ID（外键）
    char phone[16];           // 联系电话
    bool is_deleted;          // 逻辑删除标记
} Student;

// ==================== 教学业务 ====================

// 科目表 - 存储文件: courses.dat
typedef struct {
    int id;                   // 科目ID（主键）
    char code[16];            // 科目代码
    char name[64];            // 科目名称
    int credit;               // 学分
    int teacher_id;           // 授课教师ID（外键）
    float daily_ratio;        // 平时成绩比例（0-1，如0.3）
    float experiment_ratio;   // 实验成绩比例（0-1，如0.2）
    float exam_ratio;         // 期末成绩比例（0-1，如0.5）
    bool is_deleted;          // 逻辑删除标记
} Course;

// 成绩表 - 存储文件: scores.dat
typedef struct {
    int id;                   // 成绩ID（主键）
    int student_id;           // 学生ID（外键）
    int course_id;            // 科目ID（外键）
    float daily_score;        // 平时成绩（0-100）
    float experiment_score;   // 实验成绩（0-100）
    float exam_score;         // 期末成绩（0-100）
    float total_score;        // 总评成绩（自动计算）
    ScoreRemark remark;       // 备注（缺考/重修/缓考/作弊）
    int recorded_by;          // 录入人ID（教师ID）
    time_t recorded_at;       // 录入时间
    bool is_deleted;          // 逻辑删除标记
} Score;

// 时间窗口表 - 存储文件: time_windows.dat
typedef struct {
    int id;                   // 窗口ID（主键）
    int course_id;            // 关联科目ID（0表示全局窗口）
    time_t start_time;        // 开始时间
    time_t end_time;          // 结束时间
    char description[128];    // 描述信息
    bool is_deleted;          // 逻辑删除标记
} TimeWindow;

// 留言表 - 存储文件: messages.dat
typedef struct {
    int id;                   // 留言ID（主键）
    int student_id;           // 学生ID（发送者）
    int to_user_id;           // 接收者ID（教务员，0表示所有教务员）
    char content[512];        // 留言内容
    time_t sent_at;           // 发送时间
    bool is_read;             // 是否已读
    bool is_deleted;          // 逻辑删除标记
} Message;

// ==================== 自增ID管理 ====================

// 自增ID配置表 - 存储文件: auto_increment.dat
typedef struct {
    char table_name[32];      // 表名
    int next_id;              // 下一个可用ID
} AutoIncrement;

#endif // MODELS_H
