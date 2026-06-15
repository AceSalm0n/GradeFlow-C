# 学生成绩管理系统 — 项目文档

> C 语言控制台应用 · 文件持久化 · 四种角色权限
> 配套测试文档见 [TEST_CHECKLIST.md](TEST_CHECKLIST.md)

---

## 一、项目概述

| 项目 | 说明 |
|------|------|
| 语言 | C（控制台应用） |
| 数据存储 | 二进制文件（`data/*.dat`） |
| 角色 | 管理员、教务员、教师、学生 |
| 密码 | XOR 对称加密存储（密钥 `StudentManagementSystem2024`） |
| 成绩录入 | 受教务员设置的时间窗口控制 |
| 不及格显示 | ANSI 红色（`\033[31m`），及格绿色（`\033[32m`） |
| 成绩导出 | CSV（含 UTF-8 BOM，Excel 中文不乱码） |

### 核心业务流

```
管理员：建 学院 → 专业 → 班级（三级组织结构）
教务员：建 科目 / 录考生 / 设成绩录入时间窗口 / 看留言
教师：  设成绩比例 → 录入成绩 → 导出成绩单/分析表 / 看留言
学生：  注册登录 → 查看成绩 → 导出本人成绩单 → 给教务员留言
```

---

## 二、整体架构

```
基础设施层
├── file_manager.c/.h   二进制文件读写、自增ID管理
└── models.h            全部数据结构定义

业务逻辑层（按角色划分）
├── admin.c/.h          管理员：学院/专业/班级
├── academic.c/.h       教务员：科目/考生/时间窗口/留言
├── teacher.c/.h        教师：  成绩比例/录入/导出/留言
└── student.c/.h        学生：  查看成绩/导出/留言

测试驱动
├── test_admin.c        ├── test_teacher.c
├── test_academic.c     ├── test_student.c
└── test_file_io.c      （文件I/O单元测试）
```

---

## 三、编译与运行

### 各模块独立测试（开发期）

```bash
# 进入项目源码目录（即本文件所在目录）后执行：

gcc -Wall -o admin_app.exe     test_admin.c     admin.c     file_manager.c -I.
gcc -Wall -o academic_app.exe  test_academic.c  academic.c  file_manager.c -I.
gcc -Wall -o teacher_app.exe   test_teacher.c   teacher.c   file_manager.c -I.
gcc -Wall -o student_app.exe   test_student.c   student.c   file_manager.c -I.
```

Linux/macOS 把 `-o xxx.exe` 改为 `-o xxx`、运行用 `./xxx` 即可。

### 运行前提

- 终端需支持 ANSI 转义（Windows Terminal / VS Code 终端），否则颜色显示为 `[31m` 乱码。
- 首次运行自动创建 `data/` 目录与各 `.dat` 文件。

---

## 四、数据文件清单

| 文件 | 结构体 | 说明 |
|------|--------|------|
| `users.dat` | User | 登录凭证（用户名/XOR密码/角色） |
| `admins.dat` | Admin | 管理员详情 |
| `academic_affairs.dat` | AcademicAffairs | 教务员详情 |
| `teachers.dat` | Teacher | 教师详情 |
| `students.dat` | Student | 学生详情（学号=登录名） |
| `colleges.dat` | College | 学院 |
| `majors.dat` | Major | 专业 |
| `classes.dat` | Class | 班级 |
| `courses.dat` | Course | 科目（含三项成绩比例） |
| `scores.dat` | Score | 成绩（含备注枚举） |
| `time_windows.dat` | TimeWindow | 成绩录入时间窗口 |
| `messages.dat` | Message | 学生留言 |
| `auto_increment.dat` | AutoIncrement | 各表自增ID计数 |

> 所有业务表都带 `is_deleted` 字段，采用**逻辑删除**（软删除）。

---

## 五、数据结构（以 models.h 实际定义为准）

### 枚举

```c
typedef enum {                  // 用户角色
    ROLE_ADMIN = 1, ROLE_ACADEMIC_AFFAIRS = 2,
    ROLE_TEACHER = 3, ROLE_STUDENT = 4
} UserRole;

typedef enum {                  // 成绩备注
    SCORE_NORMAL = 0,  SCORE_ABSENT = 1,  SCORE_RETAKE = 2,
    SCORE_DEFERRED = 3, SCORE_CHEATING = 4   // 无/缺考/重修/缓考/作弊
} ScoreRemark;
```

### 用户体系（登录凭证与角色详情分离）

```c
typedef struct {                // 登录基础表
    int id;
    char username[32];
    char password_hash[65];     // XOR 加密后的密码
    char salt[33];              // 保留字段（XOR 未用）
    UserRole role;
    bool is_active;
    time_t created_at;
} User;

// Admin / AcademicAffairs / Teacher / Student 均通过 user_id 外键关联 User
typedef struct { int id; int user_id; char student_id[20]; char name[64];
                 int class_id; char phone[16]; bool is_deleted; } Student;
```

### 组织结构（三级）

```c
typedef struct { int id; char name[64]; char code[16]; bool is_deleted; } College;
typedef struct { int id; int college_id; char name[64]; char code[16]; bool is_deleted; } Major;
typedef struct { int id; int major_id; char name[64]; int grade; bool is_deleted; } Class;
// College ← Major ← Class ← Student
```

### 教学业务

```c
typedef struct {                // 科目（含三项成绩比例，和应为1.0）
    int id; char code[16]; char name[64]; int credit;
    int teacher_id;             // 授课教师（= Teacher.id）
    float daily_ratio;          // 平时
    float experiment_ratio;     // 实验
    float exam_ratio;           // 期末
    bool is_deleted;
} Course;

typedef struct {                // 成绩
    int id;
    int student_id;             // 外键 = Student.id
    int course_id;              // 外键 = Course.id
    float daily_score, experiment_score, exam_score;
    float total_score;          // 总评 = 各分×对应比例之和
    ScoreRemark remark;
    int recorded_by; time_t recorded_at; bool is_deleted;
} Score;

typedef struct {                // 时间窗口（course_id 字段复用为类型标识）
    int id;
    int course_id;              //  0 = 全局窗口；<0 = 教师专属(-teacher_id)；>0 = 科目专属
    time_t start_time, end_time;
    char description[128];
    bool is_deleted;
} TimeWindow;

typedef struct {                // 留言
    int id;
    int student_id;             // 发送学生 = Student.id
    int to_user_id;             // 接收教务员 User.id（0 = 所有教务员）
    char content[512];
    time_t sent_at; bool is_read; bool is_deleted;
} Message;
```

---

## 六、四个角色模块

所有模块函数以角色名为前缀（`admin_` / `academic_` / `teacher_` / `student_`），
主菜单分别为 `admin_menu()` / `academic_menu()` / `teacher_menu()` / `student_menu()`。

### 6.1 管理员（admin.c）

```
管理员菜单
├── 1. 学院管理（添加 / 删除[级联专业+班级] / 列出）
├── 2. 专业管理（添加 / 删除[级联班级] / 列出全部 / 按学院列出）
├── 3. 班级管理（添加 / 删除 / 列出全部 / 按专业列出）
└── 0. 退出登录
```

- 注册/登录：用户名重复检测、XOR 加密、连续错误 3 次锁定。
- **级联删除**：删学院连带其下专业和班级；删专业连带其下班级；删除前统计数量并 `y/n` 确认。

### 6.2 教务员（academic.c）

```
教务员菜单
├── 1. 科目管理（添加[校验比例和=1.0] / 删除[级联成绩] / 列出）
├── 2. 考生管理（添加[学号=用户名,默认密码123456] / 删除[级联成绩+禁用账号] / 列出全部 / 按班级列出）
├── 3. 时间窗口管理（设全局 / 设教师专属 / 查看全部）
├── 4. 查看学生留言（按时间倒序）
└── 0. 退出登录
```

- 时间输入格式 `YYYY-MM-DD HH:MM`，经 `parse_time_string()` 转 `time_t`。
- 时间窗口三类：全局(`course_id=0`)、教师专属(`course_id=-teacher_id`，优先级最高)、科目专属(预留)。

### 6.3 教师（teacher.c）

```
教师工作台
├── 1. 设置成绩比例（三整数，和必须=100）
├── 2. 录入/修改学生成绩（先校验时间窗口）
├── 3. 导出班级成绩单（CSV）
├── 4. 导出成绩分析表（CSV + 控制台柱状图）
├── 5. 查看学生留言
└── 0. 退出登录
```

- 登录后将 `Teacher.id` 存入全局 `g_current_teacher`。
- **`is_within_time_window(teacher_id)`**：先查教师专属窗口，存在即只按专属判定（优先于全局）；否则按全局判定；都没有则拒绝。
- 录入时总评自动计算，`总评<60` 红色显示并标注「(不及格)」。
- 成绩单文件名 `[班级]_[科目]_成绩单.csv`；分析表 `[班级]_[科目]_分析表.csv`，含最高/最低/平均分与五个分数段统计。

### 6.4 学生（student.c）

```
学生服务中心
├── 1. 查看本人成绩（不及格红/及格绿/无成绩"暂未录入"，每屏10条分页）
├── 2. 导出本人成绩单（CSV）
├── 3. 给教务员留言（fgets 读入，不被空格截断）
└── 0. 退出登录
```

- 注册要求学号必须已被教务员录入 `students.dat`，否则提示「该学号未被教务员录入系统，请联系教务员」；已注册不可重复注册。
- 登录后将本人档案存入全局 `g_current_student`。
- 成绩单文件名 `[学号]_[姓名]_成绩单.csv`，无成绩科目也列出（分数列留空）。
- 备注中文转换由共用辅助函数 `student_get_remark_str(int remark)` 提供。

---

## 七、关键技术点

### 7.1 XOR 密码加密（对称）

```c
void xor_encrypt_decrypt(const char* in, char* out, const char* key) {
    int n = strlen(in), k = strlen(key);
    for (int i = 0; i < n; i++) out[i] = in[i] ^ key[i % k];
    out[n] = '\0';
}
```

加密、解密同一函数；`data/users.dat` 中密码为密文，非明文。

### 7.2 时间窗口判定优先级

| 全局窗口 | 教师专属窗口 | 结果 |
|---|---|---|
| 有效 | 无 | 允许 |
| 过期/无 | 无 | 拒绝 |
| 任意 | 有效 | 允许 |
| 有效 | 过期 | **拒绝**（专属优先，忽略全局） |

### 7.3 CSV 中文不乱码（Windows 关键）

- 文件名含中文：用 `MultiByteToWideChar` 转 UTF-16 后 `_wfopen`（直接 `fopen` 会按 GBK 解析失败）。
- 文件内容：开头写入 UTF-8 BOM `\xEF\xBB\xBF`，Excel 才会按 UTF-8 解码。
- CSV 内**不写入**任何 ANSI 颜色码（颜色仅用于控制台显示）。

### 7.4 EOF 安全

菜单与输入循环检测 `feof(stdin)`，管道/重定向触发 EOF 时安全退出，不死循环。

---

## 八、注意事项与已知限制

1. **加密强度**：XOR 仅满足"非明文存储"要求，生产环境应换 SHA256+盐。
2. **文件写入**：每次修改重写整个文件，数据量大时性能下降。
3. **外键一致性**：靠 `xxx_id` 手动维护，无数据库级约束。
4. **并发**：未加文件锁，不支持多进程同时写入。
5. **输入校验**：用户名/姓名等未做长度与特殊字符过滤。
6. **`Message` 结构**：沿用 `int student_id` 外键 + `to_user_id` 设计，学生姓名/学号由读取方按 `student_id` 反查（保证教务员、教师都能正确读到学生留言）。

---

## 九、相关文档

- [TEST_CHECKLIST.md](TEST_CHECKLIST.md) — 完整手动测试步骤（正常流程 + 边界情况 + 时间窗口矩阵）

## 十、后续可扩展

- [ ] 统一 `main.c` 入口：单次登录后按角色分发到对应菜单
- [ ] 抽出独立 `crypto` 模块（消除各模块重复的 XOR 函数）
- [ ] 升级加密算法、增加数据备份/恢复
- [ ] 考生批量导入（CSV）、留言回复

