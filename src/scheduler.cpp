#include "scheduler.h"

#include "date.h"

#include <algorithm>
#include <cstdio>

namespace sched {

bool overlaps(const ScheduleItem& a, const ScheduleItem& b) {
    if (a.date != b.date) return false;
    const int aEnd = a.startMin + a.durationMin;
    const int bEnd = b.startMin + b.durationMin;
    return a.startMin < bEnd && b.startMin < aEnd;
}

std::vector<const ScheduleItem*> conflictsFor(const std::vector<ScheduleItem>& items,
                                             const ScheduleItem&              candidate) {
    std::vector<const ScheduleItem*> out;
    for (const auto& it : items) {
        if (it.id == candidate.id) continue;
        if (overlaps(it, candidate)) out.push_back(&it);
    }
    return out;
}

std::string formatMinutes(int m) {
    if (m < 0) m = 0;
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", m / 60, m % 60);
    return buf;
}

bool findFreeSlot(const std::vector<ScheduleItem>& items,
                  const std::string&               date,
                  int                              durationMin,
                  int&                             outStart,
                  int                              dayStart,
                  int                              dayEnd) {
    std::vector<std::pair<int, int>> busy;
    for (const auto& it : items) {
        if (it.date != date) continue;
        busy.push_back({it.startMin, it.startMin + it.durationMin});
    }
    std::sort(busy.begin(), busy.end());

    int cursor = dayStart;
    for (const auto& b : busy) {
        if (b.first - cursor >= durationMin) {
            outStart = cursor;
            return true;
        }
        cursor = std::max(cursor, b.second);
        if (cursor + durationMin > dayEnd) return false;
    }
    if (cursor + durationMin <= dayEnd) {
        outStart = cursor;
        return true;
    }
    return false;
}

std::vector<ScheduleItem> makeReviewTasks(const ScheduleItem& source, int& nextId) {
    static const int offsets[] = {1, 2, 4, 7, 15};
    std::vector<ScheduleItem> out;
    for (int i = 0; i < 5; ++i) {
        ScheduleItem t;
        t.id          = nextId++;
        t.title       = "[复习] " + source.title;
        t.date        = dateutil::addDays(source.date, offsets[i]);
        t.startMin    = source.startMin;
        t.durationMin = std::max(15, source.durationMin / 2);
        t.category    = Category::Study;
        t.priority    = source.priority;
        t.done        = false;
        t.reviewStage = i + 1;
        t.parentId    = source.id;
        t.note        = "遗忘曲线第 " + std::to_string(i + 1) + " 轮复习";
        out.push_back(t);
    }
    return out;
}

const char* reviewOffsetsText() {
    return "第 1 / 2 / 4 / 7 / 15 天";
}

} // namespace sched
