#ifndef TEACHER_H
#define TEACHER_H

#include "models.h"
#include "file_manager.h"

// ==================== 全局变量 ====================

/**
 * 当前登录教师的 teacher_id（即 Teacher.id，与 Course.teacher_id 对应）
 * 登录成功后由 teacher_login() 设置，未登录时为 -1
 */
extern int g_current_teacher;

// ==================== ANSI 颜色 ====================

#define COLOR_RED   "\033[31m"   // 红色（不及格）
#define COLOR_RESET "\033[0m"    // 恢复默认色

// ==================== 工具函数 ====================

/**
 * 将成绩备注枚举转换为中文字符串
 * 参数：remark - ScoreRemark 枚举值
 * 返回值：对应中文（"缺考"/"重修"/"缓考"/"作弊"），正常返回空串 ""
 */
const char* teacher_remark_to_string(ScoreRemark remark);

/**
 * 检查指定教师当前是否处于成绩录入时间窗口内
 * 逻辑：先查该 teacher_id 的专属窗口（course_id == -teacher_id），
 *       存在专属窗口则只依据专属窗口判定（优先级高于全局）；
 *       否则查全局窗口（course_id == 0）。
 * 参数：teacher_id - 教师ID
 * 返回值：1=允许录入，0=禁止录入
 */
int is_within_time_window(int teacher_id);

// ==================== 用户认证 ====================

/**
 * 教师注册
 * 功能：创建新教师账号，密码 XOR 加密，用户名不能重复
 * 返回值：成功返回新用户ID，失败返回-1
 */
int teacher_register();

/**
 * 教师登录
 * 功能：验证用户名和密码，连续错误3次锁定；
 *       成功后将 Teacher.id 写入全局 g_current_teacher
 * 返回值：成功返回用户ID，失败返回-1
 */
int teacher_login();

// ==================== 成绩比例 ====================

/**
 * 设置成绩比例
 * 功能：为本教师负责的某科目设置平时/实验/期末比例（三个整数，和必须为100）
 * 返回值：成功返回0，失败返回-1
 */
int teacher_set_score_ratio();

// ==================== 成绩录入 ====================

/**
 * 录入/修改学生成绩（核心功能）
 * 功能：先校验时间窗口；选择班级→选择本人科目→逐个学生录入；
 *       总评自动按比例计算；已存在成绩则更新；总评<60 红色显示
 * 返回值：成功返回0，失败返回-1
 */
int teacher_input_scores();

// ==================== 成绩导出 ====================

/**
 * 导出班级成绩单（CSV）
 * 功能：导出指定班级+科目的所有学生成绩到 [班级]_[科目]_成绩单.csv
 * 返回值：成功返回0，失败返回-1
 */
int teacher_export_scoresheet();

/**
 * 导出分析表（CSV）+ 控制台柱状图
 * 功能：统计最高/最低/平均分及各分数段人数，导出 CSV 并绘制 ASCII 柱状图
 * 返回值：成功返回0，失败返回-1
 */
int teacher_export_analysis();

// ==================== 留言 ====================

/**
 * 查看学生留言
 * 功能：仅显示发给本教师或发给所有教师（to_user_id==0）的留言，按时间倒序
 */
void teacher_view_messages();

// ==================== 主菜单 ====================

/**
 * 教师主菜单
 * 参数：user_id - 当前登录的教师用户ID
 */
void teacher_menu(int user_id);

#endif // TEACHER_H
