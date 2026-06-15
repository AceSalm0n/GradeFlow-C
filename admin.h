#ifndef ADMIN_H
#define ADMIN_H

#include "models.h"
#include "file_manager.h"

// ==================== 用户认证 ====================

/**
 * 管理员注册
 * 功能：创建新管理员账号，用户名不能重复
 * 返回值：成功返回新用户ID，失败返回-1
 */
int admin_register();

/**
 * 管理员登录
 * 功能：验证用户名和密码，连续错误3次锁定
 * 返回值：成功返回用户ID，失败返回-1
 */
int admin_login();

// ==================== 学院管理 ====================

/**
 * 添加学院
 * 功能：输入学院编号和名称，写入colleges.dat
 * 返回值：成功返回0，失败返回-1
 */
int admin_add_college();

/**
 * 删除学院
 * 功能：根据学院ID删除，级联删除该学院下的所有专业和班级
 * 参数：college_id - 学院ID
 * 返回值：成功返回0，失败返回-1
 */
int admin_delete_college(int college_id);

/**
 * 列出所有学院
 * 功能：显示所有未删除的学院信息
 */
void admin_list_colleges();

// ==================== 专业管理 ====================

/**
 * 添加专业
 * 功能：选择所属学院，输入专业编号和名称，写入majors.dat
 * 返回值：成功返回0，失败返回-1
 */
int admin_add_major();

/**
 * 删除专业
 * 功能：根据专业ID删除，级联删除该专业下的所有班级
 * 参数：major_id - 专业ID
 * 返回值：成功返回0，失败返回-1
 */
int admin_delete_major(int major_id);

/**
 * 列出某学院下的所有专业
 * 参数：college_id - 学院ID
 */
void admin_list_majors(int college_id);

/**
 * 列出所有专业（所有学院）
 */
void admin_list_all_majors();

// ==================== 班级管理 ====================

/**
 * 添加班级
 * 功能：选择所属专业，输入班级编号和名称，写入classes.dat
 * 返回值：成功返回0，失败返回-1
 */
int admin_add_class();

/**
 * 删除班级
 * 功能：根据班级ID删除
 * 参数：class_id - 班级ID
 * 返回值：成功返回0，失败返回-1
 */
int admin_delete_class(int class_id);

/**
 * 列出某专业下的所有班级
 * 参数：major_id - 专业ID
 */
void admin_list_classes(int major_id);

/**
 * 列出所有班级（所有专业）
 */
void admin_list_all_classes();

// ==================== 主菜单 ====================

/**
 * 管理员主菜单
 * 功能：循环显示菜单直到用户选择退出
 * 参数：user_id - 当前登录的管理员用户ID
 */
void admin_menu(int user_id);

#endif // ADMIN_H
