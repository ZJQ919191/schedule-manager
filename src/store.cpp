#include "store.h"

#include <nlohmann/json.hpp>

#include <fstream>

using nlohmann::json;

bool loadItems(const std::string& path, std::vector<ScheduleItem>& out, std::string& err) {
    out.clear();
    std::ifstream f(path);
    if (!f.is_open()) return true; // 文件不存在：空数据

    try {
        json arr;
        f >> arr;
        if (!arr.is_array()) {
            err = "数据文件格式错误：顶层不是数组";
            return false;
        }
        for (const auto& j : arr) {
            ScheduleItem it;
            it.id          = j.value("id", 0);
            it.title       = j.value("title", std::string{});
            it.date        = j.value("date", std::string{});
            it.startMin    = j.value("startMin", 8 * 60);
            it.durationMin = j.value("durationMin", 60);
            it.category    = static_cast<Category>(j.value("category", 0));
            it.priority    = static_cast<Priority>(j.value("priority", 1));
            it.done        = j.value("done", false);
            it.reviewStage = j.value("reviewStage", 0);
            it.parentId    = j.value("parentId", 0);
            it.note        = j.value("note", std::string{});
            out.push_back(std::move(it));
        }
        return true;
    } catch (const std::exception& e) {
        err = std::string("解析失败：") + e.what();
        out.clear();
        return false;
    }
}

bool saveItems(const std::string& path, const std::vector<ScheduleItem>& items, std::string& err) {
    try {
        json arr = json::array();
        for (const auto& it : items) {
            arr.push_back(json{
                {"id", it.id},
                {"title", it.title},
                {"date", it.date},
                {"startMin", it.startMin},
                {"durationMin", it.durationMin},
                {"category", static_cast<int>(it.category)},
                {"priority", static_cast<int>(it.priority)},
                {"done", it.done},
                {"reviewStage", it.reviewStage},
                {"parentId", it.parentId},
                {"note", it.note},
            });
        }
        std::ofstream f(path, std::ios::trunc);
        if (!f.is_open()) {
            err = "无法写入 " + path;
            return false;
        }
        f << arr.dump(2);
        return true;
    } catch (const std::exception& e) {
        err = std::string("写入失败：") + e.what();
        return false;
    }
}

bool loadFocus(const std::string& path, std::vector<FocusSession>& out, std::string& err) {
    out.clear();
    std::ifstream f(path);
    if (!f.is_open()) return true;

    try {
        json arr;
        f >> arr;
        if (!arr.is_array()) return true;
        for (const auto& j : arr) {
            FocusSession s;
            s.date    = j.value("date", std::string{});
            s.minutes = j.value("minutes", 0);
            s.task    = j.value("task", std::string{});
            out.push_back(std::move(s));
        }
        return true;
    } catch (const std::exception& e) {
        err = std::string("专注记录解析失败：") + e.what();
        out.clear();
        return false;
    }
}

bool saveFocus(const std::string& path, const std::vector<FocusSession>& sessions, std::string& err) {
    try {
        json arr = json::array();
        for (const auto& s : sessions)
            arr.push_back(json{{"date", s.date}, {"minutes", s.minutes}, {"task", s.task}});
        std::ofstream f(path, std::ios::trunc);
        if (!f.is_open()) {
            err = "无法写入 " + path;
            return false;
        }
        f << arr.dump(2);
        return true;
    } catch (const std::exception& e) {
        err = std::string("专注记录写入失败：") + e.what();
        return false;
    }
}
