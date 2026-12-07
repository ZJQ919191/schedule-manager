#pragma once

#include "model.h"

#include <string>
#include <vector>

// 日程：读取成功返回 true；文件不存在视为空数据（也返回 true）
bool loadItems(const std::string& path, std::vector<ScheduleItem>& out, std::string& err);
bool saveItems(const std::string& path, const std::vector<ScheduleItem>& items, std::string& err);

// 专注记录
bool loadFocus(const std::string& path, std::vector<FocusSession>& out, std::string& err);
bool saveFocus(const std::string& path, const std::vector<FocusSession>& sessions, std::string& err);
