#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "models.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ==================== 文件路径配置 ====================

#define DATA_DIR "data/"
#define FILE_COLLEGES       DATA_DIR "colleges.dat"
#define FILE_MAJORS         DATA_DIR "majors.dat"
#define FILE_CLASSES        DATA_DIR "classes.dat"
#define FILE_USERS          DATA_DIR "users.dat"
#define FILE_ADMINS         DATA_DIR "admins.dat"
#define FILE_ACADEMIC       DATA_DIR "academic_affairs.dat"
#define FILE_TEACHERS       DATA_DIR "teachers.dat"
#define FILE_STUDENTS       DATA_DIR "students.dat"
#define FILE_COURSES        DATA_DIR "courses.dat"
#define FILE_SCORES         DATA_DIR "scores.dat"
#define FILE_TIME_WINDOWS   DATA_DIR "time_windows.dat"
#define FILE_MESSAGES       DATA_DIR "messages.dat"
#define FILE_AUTO_INCREMENT DATA_DIR "auto_increment.dat"

// ==================== 通用文件操作 ====================

/**
 * 初始化数据目录和所有数据文件
 * 返回值：成功返回0，失败返回-1
 */
int init_data_directory();

/**
 * 从文件读取所有记录
 * 参数：
 *   filename - 文件路径
 *   records - 输出参数，指向记录数组的指针
 *   record_size - 单条记录大小（sizeof(结构体)）
 *   count - 输出参数，返回读取的记录数
 * 返回值：成功返回0，失败返回-1
 */
int read_records(const char* filename, void** records, size_t record_size, int* count);

/**
 * 写入所有记录到文件（覆盖模式）
 * 参数：
 *   filename - 文件路径
 *   records - 记录数组指针
 *   record_size - 单条记录大小
 *   count - 记录数量
 * 返回值：成功返回0，失败返回-1
 */
int write_records(const char* filename, const void* records, size_t record_size, int count);

/**
 * 追加单条记录到文件
 * 参数：
 *   filename - 文件路径
 *   record - 记录指针
 *   record_size - 记录大小
 * 返回值：成功返回0，失败返回-1
 */
int append_record(const char* filename, const void* record, size_t record_size);

// ==================== 自增ID管理 ====================

/**
 * 获取下一个可用ID
 * 参数：table_name - 表名（如"users"）
 * 返回值：下一个可用ID（>=1），失败返回-1
 */
int get_next_id(const char* table_name);

/**
 * 初始化自增ID表
 * 返回值：成功返回0，失败返回-1
 */
int init_auto_increment();

// ==================== College 学院操作 ====================

int read_colleges(College** colleges, int* count);
int write_colleges(const College* colleges, int count);
int append_college(const College* college);

// ==================== Major 专业操作 ====================

int read_majors(Major** majors, int* count);
int write_majors(const Major* majors, int count);
int append_major(const Major* major);

// ==================== Class 班级操作 ====================

int read_classes(Class** classes, int* count);
int write_classes(const Class* classes, int count);
int append_class(const Class* class_obj);

// ==================== User 用户操作 ====================

int read_users(User** users, int* count);
int write_users(const User* users, int count);
int append_user(const User* user);

// ==================== Admin 管理员操作 ====================

int read_admins(Admin** admins, int* count);
int write_admins(const Admin* admins, int count);
int append_admin(const Admin* admin);

// ==================== AcademicAffairs 教务员操作 ====================

int read_academic_affairs(AcademicAffairs** academic_affairs, int* count);
int write_academic_affairs(const AcademicAffairs* academic_affairs, int count);
int append_academic_affairs(const AcademicAffairs* academic_affairs);

// ==================== Teacher 教师操作 ====================

int read_teachers(Teacher** teachers, int* count);
int write_teachers(const Teacher* teachers, int count);
int append_teacher(const Teacher* teacher);

// ==================== Student 学生操作 ====================

int read_students(Student** students, int* count);
int write_students(const Student* students, int count);
int append_student(const Student* student);

// ==================== Course 科目操作 ====================

int read_courses(Course** courses, int* count);
int write_courses(const Course* courses, int count);
int append_course(const Course* course);

// ==================== Score 成绩操作 ====================

int read_scores(Score** scores, int* count);
int write_scores(const Score* scores, int count);
int append_score(const Score* score);

// ==================== TimeWindow 时间窗口操作 ====================

int read_time_windows(TimeWindow** windows, int* count);
int write_time_windows(const TimeWindow* windows, int count);
int append_time_window(const TimeWindow* window);

// ==================== Message 留言操作 ====================

int read_messages(Message** messages, int* count);
int write_messages(const Message* messages, int count);
int append_message(const Message* message);

#endif // FILE_MANAGER_H
