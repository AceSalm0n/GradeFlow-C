#include "file_manager.h"
#include <stdio.h>

// 测试文件 I/O 功能
int main() {
    printf("=== 学生成绩管理系统 - 文件I/O测试 ===\n\n");

    // 初始化数据目录
    printf("1. 初始化数据目录...\n");
    if (init_data_directory() != 0) {
        printf("   [失败] 无法创建数据目录\n");
        return 1;
    }
    printf("   [成功] 数据目录已创建\n\n");

    // 测试自增ID
    printf("2. 测试自增ID功能...\n");
    int id1 = get_next_id("users");
    int id2 = get_next_id("users");
    int id3 = get_next_id("students");
    printf("   users表ID: %d, %d\n", id1, id2);
    printf("   students表ID: %d\n", id3);
    if (id1 == 1 && id2 == 2 && id3 == 1) {
        printf("   [成功] 自增ID功能正常\n\n");
    } else {
        printf("   [失败] 自增ID异常\n\n");
        return 1;
    }

    // 测试写入学院数据
    printf("3. 测试写入学院数据...\n");
    College colleges[3] = {
        {1, "计算机学院", "CS", false},
        {2, "软件学院", "SE", false},
        {3, "信息安全学院", "IS", false}
    };
    if (write_colleges(colleges, 3) != 0) {
        printf("   [失败] 写入学院数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入3条学院数据\n\n");

    // 测试读取学院数据
    printf("4. 测试读取学院数据...\n");
    College* read_colleges_data = NULL;
    int college_count = 0;
    if (read_colleges(&read_colleges_data, &college_count) != 0) {
        printf("   [失败] 读取学院数据失败\n");
        return 1;
    }
    printf("   [成功] 读取到%d条学院数据:\n", college_count);
    for (int i = 0; i < college_count; i++) {
        printf("   - ID:%d, 名称:%s, 代码:%s\n",
               read_colleges_data[i].id,
               read_colleges_data[i].name,
               read_colleges_data[i].code);
    }
    free(read_colleges_data);
    printf("\n");

    // 测试追加专业数据
    printf("5. 测试追加专业数据...\n");
    Major major1 = {1, 1, "软件工程", "SE01", false};
    Major major2 = {2, 1, "计算机科学与技术", "CS01", false};
    if (append_major(&major1) != 0 || append_major(&major2) != 0) {
        printf("   [失败] 追加专业数据失败\n");
        return 1;
    }
    printf("   [成功] 已追加2条专业数据\n\n");

    // 测试读取专业数据
    printf("6. 测试读取专业数据...\n");
    Major* read_majors_data = NULL;
    int major_count = 0;
    if (read_majors(&read_majors_data, &major_count) != 0) {
        printf("   [失败] 读取专业数据失败\n");
        return 1;
    }
    printf("   [成功] 读取到%d条专业数据:\n", major_count);
    for (int i = 0; i < major_count; i++) {
        printf("   - ID:%d, 学院ID:%d, 名称:%s, 代码:%s\n",
               read_majors_data[i].id,
               read_majors_data[i].college_id,
               read_majors_data[i].name,
               read_majors_data[i].code);
    }
    free(read_majors_data);
    printf("\n");

    // 测试用户数据
    printf("7. 测试写入用户数据...\n");
    User user = {
        .id = 1,
        .username = "admin",
        .password_hash = "dummy_hash_for_test",
        .salt = "dummy_salt",
        .role = ROLE_ADMIN,
        .is_active = true,
        .created_at = time(NULL)
    };
    if (append_user(&user) != 0) {
        printf("   [失败] 写入用户数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入1条用户数据\n\n");

    // 测试学生数据
    printf("8. 测试写入学生数据...\n");
    Student student = {
        .id = 1,
        .user_id = 1,
        .student_id = "2024001001",
        .name = "张三",
        .class_id = 1,
        .phone = "13800138000",
        .is_deleted = false
    };
    if (append_student(&student) != 0) {
        printf("   [失败] 写入学生数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入1条学生数据\n\n");

    // 测试科目数据
    printf("9. 测试写入科目数据...\n");
    Course course = {
        .id = 1,
        .code = "CS101",
        .name = "数据结构",
        .credit = 4,
        .teacher_id = 1,
        .daily_ratio = 0.3,
        .experiment_ratio = 0.2,
        .exam_ratio = 0.5,
        .is_deleted = false
    };
    if (append_course(&course) != 0) {
        printf("   [失败] 写入科目数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入1条科目数据\n\n");

    // 测试成绩数据
    printf("10. 测试写入成绩数据...\n");
    Score score = {
        .id = 1,
        .student_id = 1,
        .course_id = 1,
        .daily_score = 85.0,
        .experiment_score = 90.0,
        .exam_score = 88.0,
        .total_score = 87.4, // 0.3*85 + 0.2*90 + 0.5*88
        .remark = SCORE_NORMAL,
        .recorded_by = 1,
        .recorded_at = time(NULL),
        .is_deleted = false
    };
    if (append_score(&score) != 0) {
        printf("   [失败] 写入成绩数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入1条成绩数据\n\n");

    // 测试时间窗口数据
    printf("11. 测试写入时间窗口数据...\n");
    time_t now = time(NULL);
    TimeWindow window = {
        .id = 1,
        .course_id = 1,
        .start_time = now,
        .end_time = now + 7 * 24 * 3600, // 7天后
        .description = "数据结构成绩录入窗口",
        .is_deleted = false
    };
    if (append_time_window(&window) != 0) {
        printf("   [失败] 写入时间窗口数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入1条时间窗口数据\n\n");

    // 测试留言数据
    printf("12. 测试写入留言数据...\n");
    Message message = {
        .id = 1,
        .student_id = 1,
        .to_user_id = 0, // 发给所有教务员
        .content = "请问如何查询往年成绩？",
        .sent_at = time(NULL),
        .is_read = false,
        .is_deleted = false
    };
    if (append_message(&message) != 0) {
        printf("   [失败] 写入留言数据失败\n");
        return 1;
    }
    printf("   [成功] 已写入1条留言数据\n\n");

    printf("=== 所有测试完成！===\n");
    printf("数据文件已生成在 data/ 目录下\n");

    return 0;
}
