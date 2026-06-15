#include "file_manager.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#define MKDIR(path) mkdir(path, 0755)
#endif

// ==================== 文件路径配置 ====================

int init_data_directory() {
    struct stat st = {0};

    // 检查data目录是否存在，不存在则创建
    if (stat(DATA_DIR, &st) == -1) {
        if (MKDIR(DATA_DIR) != 0) {
            perror("创建data目录失败");
            return -1;
        }
    }

    // 初始化自增ID表
    if (init_auto_increment() != 0) {
        return -1;
    }

    return 0;
}

// ==================== 通用文件操作 ====================

int read_records(const char* filename, void** records, size_t record_size, int* count) {
    FILE* fp = fopen(filename, "rb");
    if (fp == NULL) {
        // 文件不存在时返回空数组
        *records = NULL;
        *count = 0;
        return 0;
    }

    // 获取文件大小
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    // 计算记录数量
    *count = file_size / record_size;

    if (*count == 0) {
        *records = NULL;
        fclose(fp);
        return 0;
    }

    // 分配内存
    *records = malloc(file_size);
    if (*records == NULL) {
        fclose(fp);
        return -1;
    }

    // 读取所有记录
    size_t read_count = fread(*records, record_size, *count, fp);
    fclose(fp);

    if (read_count != (size_t)*count) {
        free(*records);
        *records = NULL;
        *count = 0;
        return -1;
    }

    return 0;
}

int write_records(const char* filename, const void* records, size_t record_size, int count) {
    FILE* fp = fopen(filename, "wb");
    if (fp == NULL) {
        perror("打开文件失败");
        return -1;
    }

    if (count > 0 && records != NULL) {
        size_t written = fwrite(records, record_size, count, fp);
        if (written != (size_t)count) {
            fclose(fp);
            return -1;
        }
    }

    fclose(fp);
    return 0;
}

int append_record(const char* filename, const void* record, size_t record_size) {
    FILE* fp = fopen(filename, "ab");
    if (fp == NULL) {
        perror("打开文件失败");
        return -1;
    }

    size_t written = fwrite(record, record_size, 1, fp);
    fclose(fp);

    if (written != 1) {
        return -1;
    }

    return 0;
}

// ==================== 自增ID管理 ====================

int init_auto_increment() {
    // 检查文件是否存在
    FILE* fp = fopen(FILE_AUTO_INCREMENT, "rb");
    if (fp != NULL) {
        fclose(fp);
        return 0; // 文件已存在，无需初始化
    }

    // 初始化所有表的自增ID
    const char* table_names[] = {
        "colleges", "majors", "classes",
        "users", "admins", "academic_affairs", "teachers", "students",
        "courses", "scores", "time_windows", "messages"
    };
    int table_count = sizeof(table_names) / sizeof(table_names[0]);

    AutoIncrement* auto_incs = (AutoIncrement*)malloc(sizeof(AutoIncrement) * table_count);
    if (auto_incs == NULL) {
        return -1;
    }

    for (int i = 0; i < table_count; i++) {
        strncpy(auto_incs[i].table_name, table_names[i], sizeof(auto_incs[i].table_name) - 1);
        auto_incs[i].table_name[sizeof(auto_incs[i].table_name) - 1] = '\0';
        auto_incs[i].next_id = 1;
    }

    int result = write_records(FILE_AUTO_INCREMENT, auto_incs, sizeof(AutoIncrement), table_count);
    free(auto_incs);

    return result;
}

int get_next_id(const char* table_name) {
    AutoIncrement* auto_incs = NULL;
    int count = 0;

    // 读取自增ID表
    if (read_records(FILE_AUTO_INCREMENT, (void**)&auto_incs, sizeof(AutoIncrement), &count) != 0) {
        return -1;
    }

    if (auto_incs == NULL || count == 0) {
        return -1;
    }

    // 查找对应表
    int next_id = -1;
    for (int i = 0; i < count; i++) {
        if (strcmp(auto_incs[i].table_name, table_name) == 0) {
            next_id = auto_incs[i].next_id;
            auto_incs[i].next_id++; // 递增
            break;
        }
    }

    if (next_id == -1) {
        free(auto_incs);
        return -1;
    }

    // 写回文件
    int result = write_records(FILE_AUTO_INCREMENT, auto_incs, sizeof(AutoIncrement), count);
    free(auto_incs);

    if (result != 0) {
        return -1;
    }

    return next_id;
}

// ==================== 具体表操作实现（宏定义简化代码） ====================

#define IMPLEMENT_TABLE_OPERATIONS(TypeName, type_name, file_name) \
int read_##type_name##s(TypeName** records, int* count) { \
    return read_records(file_name, (void**)records, sizeof(TypeName), count); \
} \
\
int write_##type_name##s(const TypeName* records, int count) { \
    return write_records(file_name, records, sizeof(TypeName), count); \
} \
\
int append_##type_name(const TypeName* record) { \
    return append_record(file_name, record, sizeof(TypeName)); \
}

// College 学院操作
IMPLEMENT_TABLE_OPERATIONS(College, college, FILE_COLLEGES)

// Major 专业操作
IMPLEMENT_TABLE_OPERATIONS(Major, major, FILE_MAJORS)

// Class 班级操作（"class" 的复数为 "classes"，不符合 +s 规则，故手写）
int read_classes(Class** records, int* count) {
    return read_records(FILE_CLASSES, (void**)records, sizeof(Class), count);
}
int write_classes(const Class* records, int count) {
    return write_records(FILE_CLASSES, records, sizeof(Class), count);
}
int append_class(const Class* record) {
    return append_record(FILE_CLASSES, record, sizeof(Class));
}

// User 用户操作
IMPLEMENT_TABLE_OPERATIONS(User, user, FILE_USERS)

// Admin 管理员操作
IMPLEMENT_TABLE_OPERATIONS(Admin, admin, FILE_ADMINS)

// AcademicAffairs 教务员操作（复数同形，read/write 后缀已是 academic_affairs，手写避免多加 s）
int read_academic_affairs(AcademicAffairs** records, int* count) {
    return read_records(FILE_ACADEMIC, (void**)records, sizeof(AcademicAffairs), count);
}
int write_academic_affairs(const AcademicAffairs* records, int count) {
    return write_records(FILE_ACADEMIC, records, sizeof(AcademicAffairs), count);
}
int append_academic_affairs(const AcademicAffairs* record) {
    return append_record(FILE_ACADEMIC, record, sizeof(AcademicAffairs));
}

// Teacher 教师操作
IMPLEMENT_TABLE_OPERATIONS(Teacher, teacher, FILE_TEACHERS)

// Student 学生操作
IMPLEMENT_TABLE_OPERATIONS(Student, student, FILE_STUDENTS)

// Course 科目操作
IMPLEMENT_TABLE_OPERATIONS(Course, course, FILE_COURSES)

// Score 成绩操作
IMPLEMENT_TABLE_OPERATIONS(Score, score, FILE_SCORES)

// TimeWindow 时间窗口操作
IMPLEMENT_TABLE_OPERATIONS(TimeWindow, time_window, FILE_TIME_WINDOWS)

// Message 留言操作
IMPLEMENT_TABLE_OPERATIONS(Message, message, FILE_MESSAGES)
