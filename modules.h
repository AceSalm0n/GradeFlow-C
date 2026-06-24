#ifndef MODULES_H
#define MODULES_H

#include "models.h"
#include "file_manager.h"
#include <stddef.h>

int admin_register(void);
int admin_login(void);
int admin_add_college(void);
int admin_delete_college(int college_id);
void admin_list_colleges(void);
int admin_add_major(void);
int admin_delete_major(int major_id);
void admin_list_majors(int college_id);
void admin_list_all_majors(void);
int admin_add_class(void);
int admin_delete_class(int class_id);
void admin_list_classes(int major_id);
void admin_list_all_classes(void);
void admin_menu(int user_id);

int parse_time_string(const char* time_str, time_t* result);
void format_time(time_t t, char* buffer, size_t size);
int academic_register(void);
int academic_login(void);
int academic_add_course(void);
int academic_delete_course(int course_id);
void academic_list_courses(void);
int academic_add_student(void);
int academic_delete_student(int student_id);
void academic_list_students_by_class(int class_id);
void academic_list_all_students(void);
int academic_set_global_time_window(void);
int academic_set_teacher_time_window(void);
void academic_list_time_windows(void);
void academic_view_messages(void);
void academic_menu(int user_id);

extern int g_current_teacher;

#define COLOR_RED   "\033[31m"
#define COLOR_RESET "\033[0m"

const char* teacher_remark_to_string(ScoreRemark remark);
int is_within_time_window(int teacher_id);
int teacher_register(void);
int teacher_login(void);
int teacher_set_score_ratio(void);
int teacher_input_scores(void);
int teacher_export_scoresheet(void);
int teacher_export_analysis(void);
void teacher_view_messages(void);
void teacher_menu(int user_id);

extern Student g_current_student;

#define STU_COLOR_RED   "\033[31m"
#define STU_COLOR_GREEN "\033[32m"
#define STU_COLOR_RESET "\033[0m"

const char* student_get_remark_str(int remark);
int student_register(void);
int student_login(void);
void student_view_scores(void);
int student_export_scoresheet(void);
int student_message_to_academic(void);
void student_menu(int user_id);

#endif
