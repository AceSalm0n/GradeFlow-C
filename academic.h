#ifndef ACADEMIC_H
#define ACADEMIC_H

#include "models.h"
#include "file_manager.h"

// ==================== 时间处理 ====================

/**
 * 解析时间字符串转换为 time_t
 * 参数：
 *   time_str - 时间字符串（格式："YYYY-MM-DD HH:MM"）
 *   result - 输出参数，转换后的 time_t
 * 返回值：成功返回0，失败返回-1
 */
int parse_time_string(const char* time_str, time_t* result);

/**
 * 格式化 time_t 为字符串
 * 参数：
 *   t - time_t 时间
 *   buffer - 输出缓冲区
 *   size - 缓冲区大小
 */
void format_time(time_t t, char* buffer, size_t size);

// ==================== 用户认证 ====================

/**
 * 教务员注册
 * 功能：创建新教务员账号，用户名不能重复
 * 返回值：成功返回新用户ID，失败返回-1
 */
int academic_register();

/**
 * 教务员登录
 * 功能：验证用户名和密码，连续错误3次锁定
 * 返回值：成功返回用户ID，失败返回-1
 */
int academic_login();

// ==================== 科目管理 ====================

/**
 * 添加科目
 * 功能：输入科目编号、名称、学分、成绩比例等信息，写入courses.dat
 * 返回值：成功返回0，失败返回-1
 */
int academic_add_course();

/**
 * 删除科目
 * 功能：根据科目ID删除，同时删除该科目下所有成绩记录
 * 参数：course_id - 科目ID
 * 返回值：成功返回0，失败返回-1
 */
int academic_delete_course(int course_id);

/**
 * 列出所有科目
 * 功能：显示所有未删除的科目信息
 */
void academic_list_courses();

// ==================== 考生管理 ====================

/**
 * 添加考生
 * 功能：输入学号、姓名、所属班级，同时创建用户账号，写入students.dat和users.dat
 * 返回值：成功返回0，失败返回-1
 */
int academic_add_student();

/**
 * 删除考生
 * 功能：根据学生ID删除，同时删除其所有成绩记录
 * 参数：student_id - 学生ID
 * 返回值：成功返回0，失败返回-1
 */
int academic_delete_student(int student_id);

/**
 * 列出某班级所有考生
 * 参数：class_id - 班级ID
 */
void academic_list_students_by_class(int class_id);

/**
 * 列出所有考生
 */
void academic_list_all_students();

// ==================== 时间窗口管理 ====================

/**
 * 设置全局时间窗口
 * 功能：为所有教师设置统一的成绩录入时间窗口
 * 返回值：成功返回0，失败返回-1
 */
int academic_set_global_time_window();

/**
 * 为单个教师设置时间窗口
 * 功能：为指定教师设置专属时间窗口（优先级高于全局）
 * 返回值：成功返回0，失败返回-1
 */
int academic_set_teacher_time_window();

/**
 * 查看所有时间窗口
 * 功能：显示全局窗口和所有教师专属窗口
 */
void academic_list_time_windows();

// ==================== 留言管理 ====================

/**
 * 查看学生留言
 * 功能：按时间倒序显示所有留言
 */
void academic_view_messages();

// ==================== 主菜单 ====================

/**
 * 教务员主菜单
 * 功能：循环显示菜单直到用户选择退出
 * 参数：user_id - 当前登录的教务员用户ID
 */
void academic_menu(int user_id);

#endif // ACADEMIC_H
