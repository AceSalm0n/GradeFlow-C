#ifndef APP_H
#define APP_H

/**
 * app.h —— 统一入口聚合头文件
 * 汇总所有模块的公共接口，main.c 只需 #include "app.h"。
 *
 * 层次：
 *   models.h        数据结构（被各模块间接包含）
 *   file_manager.h  二进制文件读写 / 自增ID
 *   admin/academic/teacher/student.h  四个角色的 注册/登录/菜单
 */

#include "models.h"
#include "file_manager.h"
#include "admin.h"
#include "academic.h"
#include "teacher.h"
#include "student.h"

#endif // APP_H
