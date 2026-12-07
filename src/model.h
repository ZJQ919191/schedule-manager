#pragma once

#include <string>

// 一条日程 / 任务
enum class Category { Study = 0, Course = 1, Life = 2, Other = 3 };
enum class Priority { Low = 0, Normal = 1, High = 2 };

struct ScheduleItem {
    int         id          = 0;
    std::string title;                  // 标题
    std::string date;                   // "YYYY-MM-DD"
    int         startMin    = 8 * 60;   // 从 0 点开始的分钟数
    int         durationMin = 60;       // 时长（分钟）
    Category    category    = Category::Study;
    Priority    priority    = Priority::Normal;
    bool        done        = false;    // 是否已完成
    int         reviewStage = 0;        // 0=普通任务；1..5=遗忘曲线第几轮复习
    int         parentId    = 0;        // 复习任务指向的原始任务 id
    std::string note;                   // 备注
};

// 一次番茄钟专注记录（用于统计）
struct FocusSession {
    std::string date;      // "YYYY-MM-DD"
    int         minutes = 0;
    std::string task;      // 专注时关联的任务标题（可空）
};
