#pragma once

#include "model.h"

#include <string>
#include <vector>

namespace sched {

// 两个日程在时间上是否重叠（同一天）
bool overlaps(const ScheduleItem& a, const ScheduleItem& b);

// 返回与候选日程冲突的所有条目
std::vector<const ScheduleItem*> conflictsFor(const std::vector<ScheduleItem>& items,
                                             const ScheduleItem&              candidate);

// 分钟数 -> "HH:MM"
std::string formatMinutes(int m);

// 在指定日期找一个足够长的空闲时段
// dayStart / dayEnd 为可排程窗口（分钟），默认 8:00-23:00
bool findFreeSlot(const std::vector<ScheduleItem>& items,
                  const std::string&               date,
                  int                              durationMin,
                  int&                             outStart,
                  int                              dayStart = 8 * 60,
                  int                              dayEnd   = 23 * 60);

// 根据艾宾浩斯遗忘曲线生成复习任务：+1 / +2 / +4 / +7 / +15 天
std::vector<ScheduleItem> makeReviewTasks(const ScheduleItem& source, int& nextId);

// 遗忘曲线的间隔天数文案，供界面展示
const char* reviewOffsetsText();

} // namespace sched
