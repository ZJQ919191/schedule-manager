#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "date.h"
#include "model.h"
#include "scheduler.h"
#include "store.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <string>
#include <vector>

// ============================================================
//  设计系统 · 颜色令牌
// ============================================================
namespace tk {
constexpr ImU32 Bg      = IM_COL32(18, 20, 26, 255);    // 页面底
constexpr ImU32 Panel   = IM_COL32(26, 29, 38, 255);    // 面板
constexpr ImU32 Card    = IM_COL32(34, 38, 51, 255);    // 卡片
constexpr ImU32 CardHi  = IM_COL32(42, 47, 62, 255);    // 卡片悬停
constexpr ImU32 Border  = IM_COL32(46, 52, 64, 255);    // 描边
constexpr ImU32 Text    = IM_COL32(228, 232, 240, 255); // 主文字
constexpr ImU32 Dim     = IM_COL32(139, 147, 167, 255); // 次要文字
constexpr ImU32 Faint   = IM_COL32(92, 100, 118, 255);  // 极弱文字
constexpr ImU32 Accent  = IM_COL32(91, 141, 239, 255);  // 主色
constexpr ImU32 Success = IM_COL32(74, 222, 128, 255);
constexpr ImU32 Warning = IM_COL32(251, 191, 36, 255);
constexpr ImU32 Danger  = IM_COL32(248, 113, 113, 255);
constexpr ImU32 Purple  = IM_COL32(167, 139, 250, 255);
} // namespace tk

static const ImU32 kCategoryColors[4] = {tk::Accent, tk::Success, tk::Warning, tk::Purple};
static const char* kCategoryNames[4]  = {"学习", "课程", "生活", "其他"};
static const char* kPriorityNames[3]  = {"低", "中", "高"};

// 周视图网格参数
static const int   kDayStartHour = 8;
static const int   kDayEndHour   = 23;
static const float kHourHeight   = 44.0f;
static const float kGutterWidth  = 62.0f;

// 字体
static ImFont* g_fontSmall   = nullptr;
static ImFont* g_fontRegular = nullptr;
static ImFont* g_fontHeading = nullptr;
static ImFont* g_fontLarge   = nullptr;

// ============================================================
//  应用状态
// ============================================================
struct AppState {
    std::vector<ScheduleItem> items;
    std::vector<FocusSession> focus;
    int         nextId       = 1;
    std::string dataPath      = "schedule_data.json";
    std::string focusPath     = "focus_data.json";

    // 表单
    char titleBuf[128] = "";
    char dateBuf[16]   = "";
    char noteBuf[256]  = "";
    int  startHour     = 8;
    int  startMinute   = 0;
    int  durationMin   = 60;
    int  category      = 0;
    int  priority      = 1;

    // 视图
    int         weekOffset = 0;
    std::string anchorDate;
    int         selectedId = -1;

    // 番茄钟
    float focusRemaining = 25 * 60.0f;
    bool  focusRunning   = false;
    int   focusMinutes   = 25;

    // 提示
    std::string status;
    double      statusUntil = 0.0;
};

// ============================================================
//  工具函数
// ============================================================
static std::string todayString() {
    std::time_t t = std::time(nullptr);
    std::tm   lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
    return buf;
}

// 程序所在目录：数据固定存在 exe 旁边，不随启动目录漂移
static std::string exeDir() {
#ifdef _WIN32
    char  buf[MAX_PATH] = {0};
    DWORD n             = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n == 0) return ".";
    std::string p(buf, n);
    const size_t pos = p.find_last_of("\\/");
    return (pos == std::string::npos) ? std::string(".") : p.substr(0, pos);
#else
    return ".";
#endif
}

static void setStatus(AppState& st, const std::string& msg) {
    st.status      = msg;
    st.statusUntil = ImGui::GetTime() + 5.0;
}

static void persist(AppState& st) {
    std::string err;
    if (!saveItems(st.dataPath, st.items, err)) setStatus(st, "保存失败：" + err);
}

static void persistFocus(AppState& st) {
    std::string err;
    if (!saveFocus(st.focusPath, st.focus, err)) setStatus(st, "专注记录保存失败：" + err);
}

static int totalFocusMinutes(const AppState& st, const std::string& date) {
    int sum = 0;
    for (const auto& f : st.focus)
        if (f.date == date) sum += f.minutes;
    return sum;
}

// 本周周一
static std::string mondayOf(const std::string& anyDate) {
    int      y = 0;
    unsigned m = 1, d = 1;
    if (!dateutil::parseDate(anyDate, y, m, d)) return anyDate;
    const int wd = dateutil::weekdayIndex(y, m, d);
    return dateutil::addDays(anyDate, -wd);
}

static ImVec4 toVec4(ImU32 c) {
    return ImVec4(((c >> IM_COL32_R_SHIFT) & 0xFF) / 255.0f, ((c >> IM_COL32_G_SHIFT) & 0xFF) / 255.0f,
                  ((c >> IM_COL32_B_SHIFT) & 0xFF) / 255.0f, ((c >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f);
}

// ============================================================
//  主题
// ============================================================
static void applyTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = 10.0f;
    s.ChildRounding     = 8.0f;
    s.FrameRounding     = 6.0f;
    s.PopupRounding     = 8.0f;
    s.GrabRounding      = 6.0f;
    s.TabRounding       = 6.0f;
    s.ScrollbarRounding = 8.0f;

    s.WindowPadding    = ImVec2(0, 0);
    s.FramePadding     = ImVec2(10, 6);
    s.ItemSpacing      = ImVec2(10, 8);
    s.ItemInnerSpacing = ImVec2(8, 6);
    s.ScrollbarSize    = 12.0f;
    s.WindowBorderSize = 0.0f;
    s.FrameBorderSize  = 1.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                 = toVec4(tk::Text);
    c[ImGuiCol_TextDisabled]         = toVec4(tk::Faint);
    c[ImGuiCol_WindowBg]             = toVec4(tk::Bg);
    c[ImGuiCol_ChildBg]              = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg]              = toVec4(tk::Panel);
    c[ImGuiCol_Border]               = toVec4(tk::Border);
    c[ImGuiCol_FrameBg]              = toVec4(tk::Card);
    c[ImGuiCol_FrameBgHovered]       = toVec4(tk::CardHi);
    c[ImGuiCol_FrameBgActive]        = toVec4(tk::CardHi);
    c[ImGuiCol_TitleBg]              = toVec4(tk::Panel);
    c[ImGuiCol_TitleBgActive]        = toVec4(tk::Panel);
    c[ImGuiCol_MenuBarBg]            = toVec4(tk::Panel);
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]        = toVec4(tk::Border);
    c[ImGuiCol_ScrollbarGrabHovered] = toVec4(tk::Dim);
    c[ImGuiCol_ScrollbarGrabActive]  = toVec4(tk::Accent);
    c[ImGuiCol_CheckMark]            = toVec4(tk::Accent);
    c[ImGuiCol_SliderGrab]           = toVec4(tk::Accent);
    c[ImGuiCol_SliderGrabActive]     = toVec4(tk::Accent);
    c[ImGuiCol_Button]               = toVec4(tk::Card);
    c[ImGuiCol_ButtonHovered]        = toVec4(tk::CardHi);
    c[ImGuiCol_ButtonActive]         = toVec4(tk::Accent);
    c[ImGuiCol_Header]               = toVec4(tk::Card);
    c[ImGuiCol_HeaderHovered]        = toVec4(tk::CardHi);
    c[ImGuiCol_HeaderActive]         = toVec4(tk::Accent);
    c[ImGuiCol_Separator]            = toVec4(tk::Border);
    c[ImGuiCol_SeparatorHovered]     = toVec4(tk::Accent);
    c[ImGuiCol_Tab]                  = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TabHovered]           = toVec4(tk::Card);
    c[ImGuiCol_TabSelected]          = toVec4(tk::Card);
    c[ImGuiCol_TabDimmed]            = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TabDimmedSelected]    = toVec4(tk::Card);
    c[ImGuiCol_PlotHistogram]        = toVec4(tk::Accent);
    c[ImGuiCol_TableHeaderBg]        = toVec4(tk::Panel);
    c[ImGuiCol_TableBorderStrong]    = toVec4(tk::Border);
    c[ImGuiCol_TableBorderLight]     = toVec4(tk::Border);
    c[ImGuiCol_TableRowBg]           = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(1, 1, 1, 0.02f);
    c[ImGuiCol_TextSelectedBg]       = ImVec4(0.36f, 0.55f, 0.94f, 0.35f);
}

static void loadFonts(ImGuiIO& io) {
    const char* regular = "C:\\Windows\\Fonts\\msyh.ttc";
    const char* fallbacks[] = {"C:\\Windows\\Fonts\\msyh.ttf", "C:\\Windows\\Fonts\\simhei.ttf",
                               "C:\\Windows\\Fonts\\Deng.ttf", "C:\\Windows\\Fonts\\simsun.ttc"};

    auto pick = [&]() -> const char* {
        std::ifstream probe(regular, std::ios::binary);
        if (probe.good()) { probe.close(); return regular; }
        for (const char* p : fallbacks) {
            std::ifstream f(p, std::ios::binary);
            if (f.good()) { f.close(); return p; }
        }
        return nullptr;
    };

    const char* path = pick();
    if (!path) {
        g_fontSmall = g_fontRegular = g_fontHeading = g_fontLarge = io.Fonts->AddFontDefault();
        return;
    }

    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.OversampleV = 1;
    cfg.PixelSnapH  = true;

    const ImWchar* ranges = io.Fonts->GetGlyphRangesChineseSimplifiedCommon();
    g_fontSmall   = io.Fonts->AddFontFromFileTTF(path, 14.0f, &cfg, ranges);
    g_fontRegular = io.Fonts->AddFontFromFileTTF(path, 17.0f, &cfg, ranges);
    g_fontHeading = io.Fonts->AddFontFromFileTTF(path, 20.0f, &cfg, ranges);
    g_fontLarge   = io.Fonts->AddFontFromFileTTF(path, 30.0f, &cfg, ranges);

    if (!g_fontSmall) g_fontSmall = io.Fonts->AddFontDefault();
    if (!g_fontRegular) g_fontRegular = g_fontSmall;
    if (!g_fontHeading) g_fontHeading = g_fontRegular;
    if (!g_fontLarge) g_fontLarge = g_fontHeading;
}

// ============================================================
//  通用组件
// ============================================================
static void sectionLabel(const char* text) {
    ImGui::PushFont(g_fontSmall);
    ImGui::PushStyleColor(ImGuiCol_Text, toVec4(tk::Dim));
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    ImGui::PopFont();
}

// 顶部统计卡片
static void statCard(const char* label, const char* value, ImU32 accent, float width, float height) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2      p  = ImGui::GetCursorScreenPos();
    ImVec2      q  = ImVec2(p.x + width, p.y + height);

    dl->AddRectFilled(p, q, tk::Panel, 10.0f);
    dl->AddRectFilled(p, ImVec2(p.x + 3.0f, q.y), accent, 10.0f, ImDrawFlags_RoundCornersLeft);

    ImGui::PushFont(g_fontLarge);
    dl->AddText(ImVec2(p.x + 16, p.y + 10), tk::Text, value);
    ImGui::PopFont();

    ImGui::PushFont(g_fontSmall);
    dl->AddText(ImVec2(p.x + 16, p.y + height - 24), tk::Dim, label);
    ImGui::PopFont();

    ImGui::Dummy(ImVec2(width, height));
}

// 进度条
static void progressBar(float ratio, ImU32 color, float width, float height) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2      p  = ImGui::GetCursorScreenPos();
    ImVec2      q  = ImVec2(p.x + width, p.y + height);

    dl->AddRectFilled(p, q, tk::Card, height * 0.5f);
    ratio = std::clamp(ratio, 0.0f, 1.0f);
    if (ratio > 0.001f)
        dl->AddRectFilled(p, ImVec2(p.x + width * ratio, q.y), color, height * 0.5f);

    ImGui::Dummy(ImVec2(width, height));
}

// 空状态
static void emptyState(const char* title, const char* hint) {
    ImGui::Dummy(ImVec2(0, 40));
    float avail = ImGui::GetContentRegionAvail().x;
    ImGui::PushFont(g_fontHeading);
    ImVec2 ts = ImGui::CalcTextSize(title);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - ts.x) * 0.5f);
    ImGui::TextColored(toVec4(tk::Faint), "%s", title);
    ImGui::PopFont();

    ImGui::PushFont(g_fontSmall);
    ImVec2 hs = ImGui::CalcTextSize(hint);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - hs.x) * 0.5f);
    ImGui::TextColored(toVec4(tk::Faint), "%s", hint);
    ImGui::PopFont();
}

// 主按钮
static bool accentButton(const char* label, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, toVec4(tk::Accent));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.42f, 0.60f, 0.96f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.34f, 0.50f, 0.88f, 1.0f));
    bool r = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return r;
}

// ============================================================
//  顶部栏（标题 + 统计 + 番茄钟）
// ============================================================
static void renderTopBar(AppState& st) {
    const std::string today = todayString();

    int todayTotal = 0, todayDone = 0;
    for (const auto& it : st.items) {
        if (it.date != today) continue;
        ++todayTotal;
        if (it.done) ++todayDone;
    }
    const int   focusMin = totalFocusMinutes(st, today);
    const float rate     = todayTotal > 0 ? static_cast<float>(todayDone) / todayTotal : 0.0f;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2      wp = ImGui::GetWindowPos();
    float       ww = ImGui::GetWindowWidth();

    const float barH = 84.0f;
    dl->AddRectFilled(wp, ImVec2(wp.x + ww, wp.y + barH), tk::Panel);
    dl->AddRectFilled(wp, ImVec2(wp.x + ww, wp.y + 2.0f), tk::Accent);

    ImGui::SetCursorPos(ImVec2(24, 18));
    ImGui::BeginGroup();
    ImGui::PushFont(g_fontHeading);
    ImGui::TextColored(toVec4(tk::Text), "日程管理与遗忘曲线复习排程");
    ImGui::PopFont();
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "%s  %s", today.c_str(),
                       dateutil::weekdayName(dateutil::weekdayIndex(std::stoi(today.substr(0, 4)),
                                                                    static_cast<unsigned>(std::stoi(today.substr(5, 2))),
                                                                    static_cast<unsigned>(std::stoi(today.substr(8, 2))))));
    ImGui::PopFont();
    ImGui::EndGroup();

    // 统计卡片
    char buf1[32], buf2[32], buf3[32];
    std::snprintf(buf1, sizeof(buf1), "%d/%d", todayDone, todayTotal);
    std::snprintf(buf2, sizeof(buf2), "%d%%", static_cast<int>(rate * 100 + 0.5f));
    std::snprintf(buf3, sizeof(buf3), "%d 分", focusMin);

    ImGui::SetCursorPos(ImVec2(430, 16));
    statCard("今日完成", buf1, tk::Accent, 120, 52);
    ImGui::SameLine(0, 10);
    statCard("完成率", buf2, tk::Success, 120, 52);
    ImGui::SameLine(0, 10);
    statCard("专注时长", buf3, tk::Warning, 130, 52);

    // 番茄钟
    const float pomoX = ImGui::GetWindowWidth() - 300.0f;
    ImGui::SetCursorPos(ImVec2(pomoX, 16));

    ImVec2 pp = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(pp, ImVec2(pp.x + 276, pp.y + 52), tk::Card, 10.0f);
    dl->AddRect(pp, ImVec2(pp.x + 276, pp.y + 52), tk::Border, 10.0f);

    const int   rem  = static_cast<int>(st.focusRemaining + 0.999f);
    char        time[16];
    std::snprintf(time, sizeof(time), "%02d:%02d", rem / 60, rem % 60);

    ImGui::SetCursorPos(ImVec2(pomoX + 16, 26));
    ImGui::PushFont(g_fontHeading);
    ImGui::TextColored(toVec4(st.focusRunning ? tk::Success : tk::Text), "%s", time);
    ImGui::PopFont();

    ImGui::SetCursorPos(ImVec2(pomoX + 96, 30));
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "番茄钟");
    ImGui::PopFont();

    ImGui::SetCursorPos(ImVec2(pomoX + 168, 22));
    if (st.focusRunning) {
        if (ImGui::Button("暂停", ImVec2(48, 28))) st.focusRunning = false;
    } else {
        if (accentButton("开始", ImVec2(48, 28))) st.focusRunning = true;
    }
    ImGui::SameLine(0, 6);
    if (ImGui::Button("重置", ImVec2(48, 28))) {
        st.focusRunning   = false;
        st.focusRemaining = st.focusMinutes * 60.0f;
    }

    ImGui::SetCursorPos(ImVec2(0, barH));
}

// ============================================================
//  侧边栏
// ============================================================
static void renderSidebar(AppState& st) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2      p  = ImGui::GetCursorScreenPos();
    float       w  = ImGui::GetContentRegionAvail().x;
    float       h  = ImGui::GetContentRegionAvail().y;
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), tk::Panel);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 18));
    ImGui::BeginChild("sidebar", ImVec2(0, 0), ImGuiChildFlags_None);

    ImGui::PushFont(g_fontHeading);
    ImGui::TextColored(toVec4(tk::Text), "新建日程");
    ImGui::PopFont();
    ImGui::Spacing();

    sectionLabel("标题");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##title", "例如：高等数学 第三章", st.titleBuf, IM_ARRAYSIZE(st.titleBuf));

    sectionLabel("日期");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##date", "YYYY-MM-DD", st.dateBuf, IM_ARRAYSIZE(st.dateBuf));

    sectionLabel("开始时间");
    ImGui::SetNextItemWidth(64);
    ImGui::InputInt("##h", &st.startHour, 1, 1, ImGuiInputTextFlags_CharsDecimal);
    ImGui::SameLine(0, 4);
    ImGui::TextColored(toVec4(tk::Dim), ":");
    ImGui::SameLine(0, 4);
    ImGui::SetNextItemWidth(64);
    ImGui::InputInt("##m", &st.startMinute, 15, 15);
    st.startHour   = std::clamp(st.startHour, 0, 23);
    st.startMinute = std::clamp(st.startMinute, 0, 59);
    ImGui::SameLine();
    ImGui::TextColored(toVec4(tk::Faint), "%s", sched::formatMinutes(st.startHour * 60 + st.startMinute).c_str());

    sectionLabel("时长（分钟）");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputInt("##dur", &st.durationMin, 15, 60);
    st.durationMin = std::clamp(st.durationMin, 5, 600);

    sectionLabel("分类");
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##cat", &st.category, kCategoryNames, 4);

    sectionLabel("优先级");
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##pri", &st.priority, kPriorityNames, 3);

    sectionLabel("备注");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##note", "可选", st.noteBuf, IM_ARRAYSIZE(st.noteBuf));

    ImGui::Spacing();

    // 冲突预览
    ScheduleItem preview;
    preview.title       = st.titleBuf;
    preview.date        = st.dateBuf;
    preview.startMin    = st.startHour * 60 + st.startMinute;
    preview.durationMin = st.durationMin;
    auto conflicts      = sched::conflictsFor(st.items, preview);
    if (!conflicts.empty()) {
        ImVec2 bp = ImGui::GetCursorScreenPos();
        float  bw = ImGui::GetContentRegionAvail().x;
        ImGui::GetWindowDrawList()->AddRectFilled(bp, ImVec2(bp.x + bw, bp.y + 24.0f * (1 + std::min<size_t>(conflicts.size(), 2)) + 16),
                                                  IM_COL32(251, 191, 36, 26), 8.0f);
        ImGui::PushFont(g_fontSmall);
        ImGui::TextColored(toVec4(tk::Warning), "  ⚠ 与 %d 个日程冲突", static_cast<int>(conflicts.size()));
        for (size_t i = 0; i < conflicts.size() && i < 2; ++i)
            ImGui::TextColored(toVec4(tk::Dim), "     %s  %s", sched::formatMinutes(conflicts[i]->startMin).c_str(),
                               conflicts[i]->title.c_str());
        ImGui::PopFont();
        ImGui::Spacing();
    }

    if (accentButton("添加日程", ImVec2(-1, 36))) {
        int      y = 0;
        unsigned m = 1, d = 1;
        if (st.titleBuf[0] == '\0') {
            setStatus(st, "标题不能为空");
        } else if (!dateutil::parseDate(st.dateBuf, y, m, d)) {
            setStatus(st, "日期格式错误，应为 YYYY-MM-DD");
        } else {
            ScheduleItem it;
            it.id          = st.nextId++;
            it.title       = st.titleBuf;
            it.date        = dateutil::formatDate(y, m, d);
            it.startMin    = st.startHour * 60 + st.startMinute;
            it.durationMin = st.durationMin;
            it.category    = static_cast<Category>(st.category);
            it.priority    = static_cast<Priority>(st.priority);
            it.note        = st.noteBuf;
            st.items.push_back(it);
            persist(st);
            setStatus(st, "已添加：" + it.title);
            st.titleBuf[0] = '\0';
            st.noteBuf[0]  = '\0';
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    sectionLabel("全部日程");

    ImGui::BeginChild("list", ImVec2(0, 0), ImGuiChildFlags_None);
    if (st.items.empty()) {
        ImGui::Spacing();
        ImGui::TextColored(toVec4(tk::Faint), "还没有日程，先在上方添加一条。");
    }
    for (size_t i = 0; i < st.items.size(); ++i) {
        ScheduleItem& it = st.items[i];
        ImGui::PushID(it.id);

        ImVec2 cp = ImGui::GetCursorScreenPos();
        float  cw = ImGui::GetContentRegionAvail().x;
        bool   sel = (it.id == st.selectedId);
        ImGui::GetWindowDrawList()->AddRectFilled(cp, ImVec2(cp.x + cw, cp.y + 46),
                                                  sel ? tk::CardHi : IM_COL32(0, 0, 0, 0), 6.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(cp, ImVec2(cp.x + 3, cp.y + 46),
                                                  kCategoryColors[static_cast<int>(it.category) % 4], 6.0f,
                                                  ImDrawFlags_RoundCornersLeft);

        ImGui::SetCursorScreenPos(ImVec2(cp.x + 10, cp.y + 5));
        ImGui::BeginGroup();
        ImGui::PushFont(g_fontSmall);
        ImGui::TextColored(toVec4(tk::Faint), "%s  %s", it.date.c_str(), sched::formatMinutes(it.startMin).c_str());
        ImGui::PopFont();
        if (it.done)
            ImGui::TextColored(toVec4(tk::Faint), "%s", it.title.c_str());
        else
            ImGui::TextUnformatted(it.title.c_str());
        ImGui::EndGroup();

        ImGui::SetCursorScreenPos(ImVec2(cp.x + cw - 84, cp.y + 12));
        ImGui::PushFont(g_fontSmall);
        if (ImGui::SmallButton(it.done ? "撤销" : "完成")) {
            it.done = !it.done;
            persist(st);
        }
        ImGui::SameLine(0, 4);
        if (ImGui::SmallButton("删除")) {
            st.items.erase(st.items.begin() + static_cast<long>(i));
            persist(st);
            ImGui::PopFont();
            ImGui::PopID();
            break;
        }
        ImGui::PopFont();

        ImGui::SetCursorScreenPos(ImVec2(cp.x, cp.y + 48));
        ImGui::Dummy(ImVec2(1, 1));
        ImGui::PopID();
    }
    ImGui::EndChild();

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

// ============================================================
//  周视图
// ============================================================
static void renderWeekView(AppState& st) {
    int      ay = 0;
    unsigned am = 1, ad = 1;
    if (!dateutil::parseDate(st.anchorDate, ay, am, ad)) st.anchorDate = todayString();
    dateutil::parseDate(st.anchorDate, ay, am, ad);

    const int         wd     = dateutil::weekdayIndex(ay, am, ad);
    const std::string monday = dateutil::addDays(st.anchorDate, -wd + st.weekOffset * 7);

    if (ImGui::Button("◀  上一周")) st.weekOffset--;
    ImGui::SameLine();
    if (ImGui::Button("本周")) st.weekOffset = 0;
    ImGui::SameLine();
    if (ImGui::Button("下一周  ▶")) st.weekOffset++;
    ImGui::SameLine(0, 20);
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "%s  —  %s", monday.c_str(), dateutil::addDays(monday, 6).c_str());
    ImGui::PopFont();

    ImGui::Spacing();

    ImDrawList* dl        = ImGui::GetWindowDrawList();
    ImVec2      origin    = ImGui::GetCursorScreenPos();
    const float availW    = ImGui::GetContentRegionAvail().x;
    const float colW      = (availW - kGutterWidth) / 7.0f;
    const int   hourCount = kDayEndHour - kDayStartHour;
    const float headerH   = 34.0f;
    const float gridH     = hourCount * kHourHeight;
    const float gridTop   = origin.y + headerH;
    const float right     = origin.x + availW;

    const std::string today = todayString();

    // 表头
    dl->AddRectFilled(origin, ImVec2(right, origin.y + headerH), tk::Card, 6.0f);

    for (int day = 0; day < 7; ++day) {
        const float       x       = origin.x + kGutterWidth + day * colW;
        const std::string dateStr = dateutil::addDays(monday, day);
        const bool        isToday = (dateStr == today);

        if (isToday)
            dl->AddRectFilled(ImVec2(x, gridTop), ImVec2(x + colW, gridTop + gridH), IM_COL32(91, 141, 239, 18));

        ImGui::PushFont(g_fontSmall);
        char head[32];
        std::snprintf(head, sizeof(head), "%s", dateutil::weekdayName(day));
        ImVec2 hs = ImGui::CalcTextSize(head);
        dl->AddText(ImVec2(x + (colW - hs.x) * 0.5f, origin.y + 5), isToday ? tk::Accent : tk::Dim, head);

        std::snprintf(head, sizeof(head), "%s", dateStr.substr(5).c_str());
        hs = ImGui::CalcTextSize(head);
        dl->AddText(ImVec2(x + (colW - hs.x) * 0.5f, origin.y + 18), isToday ? tk::Text : tk::Faint, head);
        ImGui::PopFont();

        dl->AddLine(ImVec2(x, origin.y), ImVec2(x, gridTop + gridH), tk::Border);
    }
    dl->AddLine(ImVec2(right, origin.y), ImVec2(right, gridTop + gridH), tk::Border);

    // 横线 + 时间
    for (int h = 0; h <= hourCount; ++h) {
        const float y = gridTop + h * kHourHeight;
        dl->AddLine(ImVec2(origin.x + kGutterWidth, y), ImVec2(right, y), tk::Border);
        if (h < hourCount) {
            char tb[8];
            std::snprintf(tb, sizeof(tb), "%02d:00", kDayStartHour + h);
            ImGui::PushFont(g_fontSmall);
            dl->AddText(ImVec2(origin.x + 10, y + 4), tk::Faint, tb);
            ImGui::PopFont();
        }
    }

    // 日程块
    for (const auto& it : st.items) {
        int      iy = 0;
        unsigned im = 1, idd = 1;
        if (!dateutil::parseDate(it.date, iy, im, idd)) continue;

        int      my = 0;
        unsigned mm = 1, md = 1;
        dateutil::parseDate(monday, my, mm, md);
        const int d2 = dateutil::daysFromCivil(iy, im, idd) - dateutil::daysFromCivil(my, mm, md);
        if (d2 < 0 || d2 > 6) continue;

        const float x   = origin.x + kGutterWidth + d2 * colW;
        const float y0  = gridTop + (it.startMin - kDayStartHour * 60) / 60.0f * kHourHeight;
        const float hgt = std::max(20.0f, it.durationMin / 60.0f * kHourHeight);
        const ImVec2 p0(x + 4, y0 + 1);
        const ImVec2 p1(x + colW - 4, y0 + hgt - 1);

        ImU32 base = kCategoryColors[static_cast<int>(it.category) % 4];
        ImU32 fill = it.done ? ((base & 0x00FFFFFF) | 0x33000000) : ((base & 0x00FFFFFF) | 0xCC000000);
        dl->AddRectFilled(p0, p1, fill, 5.0f);
        dl->AddRectFilled(p0, ImVec2(p0.x + 3, p1.y), base, 5.0f, ImDrawFlags_RoundCornersLeft);
        if (it.id == st.selectedId)
            dl->AddRect(p0, p1, tk::Warning, 5.0f, 0, 2.0f);

        dl->PushClipRect(p0, p1, true);
        ImGui::PushFont(g_fontSmall);
        char line[160];
        std::snprintf(line, sizeof(line), "%s", sched::formatMinutes(it.startMin).c_str());
        dl->AddText(ImVec2(p0.x + 8, p0.y + 2), IM_COL32(255, 255, 255, 190), line);
        std::snprintf(line, sizeof(line), "%s", it.title.c_str());
        dl->AddText(ImVec2(p0.x + 8, p0.y + 16), IM_COL32(255, 255, 255, 255), line);
        ImGui::PopFont();
        dl->PopClipRect();

        ImGui::SetCursorScreenPos(p0);
        ImGui::PushID(it.id);
        if (ImGui::InvisibleButton("##b", ImVec2(std::max(1.0f, p1.x - p0.x), std::max(1.0f, p1.y - p0.y))))
            st.selectedId = it.id;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s\n%s ~ %s\n分类：%s　优先级：%s%s%s", it.title.c_str(),
                              sched::formatMinutes(it.startMin).c_str(),
                              sched::formatMinutes(it.startMin + it.durationMin).c_str(),
                              kCategoryNames[static_cast<int>(it.category) % 4],
                              kPriorityNames[static_cast<int>(it.priority) % 3],
                              it.note.empty() ? "" : "\n备注：", it.note.c_str());
        ImGui::PopID();
    }

    ImGui::SetCursorScreenPos(ImVec2(origin.x, gridTop + gridH + 8));
    ImGui::Dummy(ImVec2(1, 1));

    ImGui::SetCursorScreenPos(ImVec2(origin.x + kGutterWidth, gridTop));
    if (ImGui::InvisibleButton("##grid", ImVec2(std::max(1.0f, 7 * colW), std::max(1.0f, gridH)))) {
        ImVec2    mp   = ImGui::GetIO().MousePos;
        const int col  = std::clamp(static_cast<int>((mp.x - origin.x - kGutterWidth) / colW), 0, 6);
        const int hour = std::clamp(kDayStartHour + static_cast<int>((mp.y - gridTop) / kHourHeight), kDayStartHour,
                                    kDayEndHour - 1);
        const std::string clicked = dateutil::addDays(monday, col);
        std::snprintf(st.dateBuf, sizeof(st.dateBuf), "%s", clicked.c_str());
        st.startHour   = hour;
        st.startMinute = 0;
        setStatus(st, "已填入：" + clicked + " " + sched::formatMinutes(hour * 60));
    }
}

// ============================================================
//  日视图
// ============================================================
static void renderDayView(AppState& st) {
    static char dayBuf[16] = "";
    if (dayBuf[0] == '\0') std::snprintf(dayBuf, sizeof(dayBuf), "%s", st.anchorDate.c_str());

    ImGui::SetNextItemWidth(150);
    ImGui::InputText("##day", dayBuf, IM_ARRAYSIZE(dayBuf));
    ImGui::SameLine();
    if (ImGui::Button("今天")) std::snprintf(dayBuf, sizeof(dayBuf), "%s", todayString().c_str());
    ImGui::SameLine();
    if (ImGui::Button("找空闲时段")) {
        int start = 0;
        if (sched::findFreeSlot(st.items, dayBuf, 60, start))
            setStatus(st, "最近可用：" + sched::formatMinutes(start));
        else
            setStatus(st, "这一天没有 60 分钟空闲了");
    }

    ImGui::Spacing();

    const std::string day = dayBuf;
    for (int h = kDayStartHour; h < kDayEndHour; ++h) {
        std::vector<const ScheduleItem*> here;
        for (const auto& it : st.items) {
            if (it.date != day) continue;
            if (it.startMin < (h + 1) * 60 && it.startMin + it.durationMin > h * 60) here.push_back(&it);
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2      p  = ImGui::GetCursorScreenPos();
        float       w  = ImGui::GetContentRegionAvail().x;

        ImGui::PushFont(g_fontSmall);
        ImGui::TextColored(toVec4(tk::Faint), "%02d:00", h);
        ImGui::PopFont();
        ImGui::SameLine(kGutterWidth);

        if (here.empty()) {
            dl->AddLine(ImVec2(p.x + kGutterWidth, p.y + 9), ImVec2(p.x + w, p.y + 9), IM_COL32(46, 52, 64, 120));
        } else {
            float cx = 0;
            for (size_t i = 0; i < here.size(); ++i) {
                ImU32  base = kCategoryColors[static_cast<int>(here[i]->category) % 4];
                ImVec4 c    = toVec4(base);
                ImGui::TextColored(c, "%s", here[i]->title.c_str());
                cx += ImGui::CalcTextSize(here[i]->title.c_str()).x + 8;
                if (i + 1 < here.size()) ImGui::SameLine(cx);
            }
        }
    }
}

// ============================================================
//  复习计划
// ============================================================
static void renderReviewView(AppState& st) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2      p  = ImGui::GetCursorScreenPos();
    float       w  = ImGui::GetContentRegionAvail().x;

    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + 84), IM_COL32(74, 222, 128, 18), 10.0f);
    dl->AddRectFilled(p, ImVec2(p.x + 3, p.y + 84), tk::Success, 10.0f, ImDrawFlags_RoundCornersLeft);

    ImGui::SetCursorScreenPos(ImVec2(p.x + 18, p.y + 14));
    ImGui::PushFont(g_fontHeading);
    ImGui::TextColored(toVec4(tk::Success), "遗忘曲线复习排程");
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(ImVec2(p.x + 18, p.y + 44));
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "完成学习任务后，按 %s 自动生成 5 轮复习，让「什么时候复习」由算法决定。",
                       sched::reviewOffsetsText());
    ImGui::PopFont();

    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 100));

    if (st.selectedId <= 0) {
        ImGui::PushFont(g_fontSmall);
        ImGui::TextColored(toVec4(tk::Faint), "提示：先在周视图点击一个任务块，或在左侧列表点选，再生成复习计划。");
        ImGui::PopFont();
    } else {
        auto it = std::find_if(st.items.begin(), st.items.end(),
                               [&](const ScheduleItem& x) { return x.id == st.selectedId; });
        if (it == st.items.end()) {
            ImGui::TextDisabled("已选任务不存在。");
        } else {
            ImGui::PushFont(g_fontSmall);
            ImGui::TextColored(toVec4(tk::Dim), "已选：");
            ImGui::PopFont();
            ImGui::SameLine();
            ImGui::TextUnformatted(it->title.c_str());
            ImGui::SameLine();
            ImGui::TextColored(toVec4(tk::Faint), "(%s)", it->date.c_str());
            ImGui::Spacing();
            if (accentButton("生成 5 轮复习计划", ImVec2(200, 34))) {
                auto tasks = sched::makeReviewTasks(*it, st.nextId);
                st.items.insert(st.items.end(), tasks.begin(), tasks.end());
                persist(st);
                setStatus(st, "已生成 5 轮复习任务");
            }
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const std::string today = todayString();
    int               shown = 0;

    for (auto& it : st.items) {
        if (it.reviewStage <= 0) continue;
        ++shown;
        ImGui::PushID(it.id);

        ImVec2 cp = ImGui::GetCursorScreenPos();
        float  cw = ImGui::GetContentRegionAvail().x;
        ImU32  accent = it.done ? tk::Faint : (it.date < today ? tk::Danger : (it.date == today ? tk::Warning : tk::Accent));
        ImGui::GetWindowDrawList()->AddRectFilled(cp, ImVec2(cp.x + cw, cp.y + 40), tk::Card, 6.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(cp, ImVec2(cp.x + 3, cp.y + 40), accent, 6.0f,
                                                  ImDrawFlags_RoundCornersLeft);

        ImGui::SetCursorScreenPos(ImVec2(cp.x + 14, cp.y + 4));
        ImGui::PushFont(g_fontSmall);
        const char* tag = it.done ? "已完成" : (it.date < today ? "逾期" : (it.date == today ? "今天" : "待复习"));
        ImGui::TextColored(toVec4(accent), "%s", tag);
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(cp.x + 14, cp.y + 21));
        ImGui::PushFont(g_fontSmall);
        ImGui::TextColored(toVec4(tk::Dim), "第 %d 轮 · %s", it.reviewStage, it.date.c_str());
        ImGui::PopFont();
        ImGui::SetCursorScreenPos(ImVec2(cp.x + 130, cp.y + 20));
        if (it.done)
            ImGui::TextColored(toVec4(tk::Faint), "%s", it.title.c_str());
        else
            ImGui::TextUnformatted(it.title.c_str());

        ImGui::SetCursorScreenPos(ImVec2(cp.x + cw - 72, cp.y + 9));
        ImGui::PushFont(g_fontSmall);
        if (ImGui::SmallButton(it.done ? "撤销" : "完成")) {
            it.done = !it.done;
            persist(st);
        }
        ImGui::PopFont();

        ImGui::SetCursorScreenPos(ImVec2(cp.x, cp.y + 42));
        ImGui::Dummy(ImVec2(1, 1));
        ImGui::PopID();
    }

    if (shown == 0) emptyState("还没有复习任务", "选中一个学习任务，点击上方按钮生成");
}

// ============================================================
//  统计视图
// ============================================================
static void renderStatsView(AppState& st) {
    const std::string today  = todayString();
    const std::string monday = mondayOf(today);

    int weekTotal = 0, weekDone = 0;
    std::map<int, int> catMinutes;
    int                weekFocus = 0;

    for (int i = 0; i < 7; ++i) {
        const std::string d = dateutil::addDays(monday, i);
        weekFocus += totalFocusMinutes(st, d);
    }
    for (const auto& it : st.items) {
        if (it.date < monday || it.date > dateutil::addDays(monday, 6)) continue;
        ++weekTotal;
        if (it.done) ++weekDone;
        catMinutes[static_cast<int>(it.category) % 4] += it.durationMin;
    }

    // ---- 概览卡片 ----
    ImGui::PushFont(g_fontHeading);
    ImGui::TextColored(toVec4(tk::Text), "本周概览");
    ImGui::PopFont();
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "%s 起", monday.c_str());
    ImGui::PopFont();
    ImGui::Spacing();

    char b1[32], b2[32], b3[32];
    std::snprintf(b1, sizeof(b1), "%d", weekTotal);
    std::snprintf(b2, sizeof(b2), "%d", weekDone);
    std::snprintf(b3, sizeof(b3), "%d 分", weekFocus);
    statCard("本周任务", b1, tk::Accent, 150, 56);
    ImGui::SameLine(0, 12);
    statCard("已完成", b2, tk::Success, 150, 56);
    ImGui::SameLine(0, 12);
    statCard("专注总时长", b3, tk::Warning, 170, 56);

    ImGui::Spacing();
    ImGui::Spacing();

    // ---- 完成率 ----
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "本周完成率");
    ImGui::PopFont();
    const float rate = weekTotal > 0 ? static_cast<float>(weekDone) / weekTotal : 0.0f;
    char        rbuf[16];
    std::snprintf(rbuf, sizeof(rbuf), "%.0f%%", rate * 100.0f);
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 40);
    ImGui::PushFont(g_fontHeading);
    ImGui::TextColored(toVec4(tk::Success), "%s", rbuf);
    ImGui::PopFont();
    progressBar(rate, tk::Success, ImGui::GetContentRegionAvail().x, 14.0f);

    ImGui::Spacing();
    ImGui::Spacing();

    // ---- 分类分布 ----
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "时间分配（按分类）");
    ImGui::PopFont();
    ImGui::Spacing();

    int maxMin = 1;
    for (auto& kv : catMinutes) maxMin = std::max(maxMin, kv.second);

    for (int c = 0; c < 4; ++c) {
        const int mins = catMinutes.count(c) ? catMinutes[c] : 0;
        ImGui::PushID(c);
        ImGui::PushFont(g_fontSmall);
        ImGui::TextColored(toVec4(tk::Text), "%s", kCategoryNames[c]);
        ImGui::SameLine(70);
        char mb[32];
        std::snprintf(mb, sizeof(mb), "%d 分钟", mins);
        ImGui::TextColored(toVec4(tk::Faint), "%s", mb);
        ImGui::PopFont();
        ImGui::SetCursorPosX(70);
        progressBar(static_cast<float>(mins) / static_cast<float>(maxMin), kCategoryColors[c],
                    ImGui::GetContentRegionAvail().x - 90, 10.0f);
        ImGui::PopID();
        ImGui::Spacing();
    }

    ImGui::Spacing();
    ImGui::PushFont(g_fontSmall);
    ImGui::TextColored(toVec4(tk::Dim), "近 7 天完成情况");
    ImGui::PopFont();
    ImGui::Spacing();

    // ---- 7 天柱状图 ----
    int daily[7] = {0};
    for (const auto& it : st.items) {
        if (!it.done) continue;
        for (int i = 0; i < 7; ++i) {
            if (it.date == dateutil::addDays(monday, i)) { ++daily[i]; break; }
        }
    }
    int maxDaily = 1;
    for (int v : daily) maxDaily = std::max(maxDaily, v);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2      p  = ImGui::GetCursorScreenPos();
    const float chartW = ImGui::GetContentRegionAvail().x;
    const float chartH = 120.0f;
    const float bw     = chartW / 7.0f;
    const float pad    = 10.0f;

    for (int i = 0; i < 7; ++i) {
        const float h  = (chartH - pad * 2) * (static_cast<float>(daily[i]) / maxDaily);
        const float bx = p.x + i * bw + bw * 0.25f;
        const float by = p.y + chartH - pad - h;
        const float bwid = bw * 0.5f;

        dl->AddRectFilled(ImVec2(bx, p.y + pad), ImVec2(bx + bwid, p.y + chartH - pad), IM_COL32(34, 38, 51, 180),
                          4.0f);
        if (daily[i] > 0)
            dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bwid, p.y + chartH - pad), tk::Accent, 4.0f);

        if (daily[i] > 0) {
            char nb[8];
            std::snprintf(nb, sizeof(nb), "%d", daily[i]);
            ImGui::PushFont(g_fontSmall);
            ImVec2 ns = ImGui::CalcTextSize(nb);
            dl->AddText(ImVec2(bx + (bwid - ns.x) * 0.5f, by - 18), tk::Text, nb);
            ImGui::PopFont();
        }

        ImGui::PushFont(g_fontSmall);
        const char* dn = dateutil::weekdayName(i);
        ImVec2      ds = ImGui::CalcTextSize(dn);
        dl->AddText(ImVec2(bx + (bwid - ds.x) * 0.5f, p.y + chartH - pad + 4), tk::Faint, dn);
        ImGui::PopFont();
    }
    ImGui::Dummy(ImVec2(chartW, chartH + 24));
}

// ============================================================
//  主函数
// ============================================================
int main(int, char**) {
    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW 初始化失败\n");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1440, 900, "日程管理与遗忘曲线复习排程系统", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "创建窗口失败\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    applyTheme();
    loadFonts(io);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    AppState st;
    st.anchorDate = todayString();
    std::snprintf(st.dateBuf, sizeof(st.dateBuf), "%s", st.anchorDate.c_str());

    const std::string dir = exeDir();
    st.dataPath  = dir + "\\schedule_data.json";
    st.focusPath = dir + "\\focus_data.json";

    std::string err;
    if (!loadItems(st.dataPath, st.items, err)) setStatus(st, "读取失败：" + err);
    loadFocus(st.focusPath, st.focus, err);

    int mx = 0;
    for (const auto& it : st.items) mx = std::max(mx, it.id);
    st.nextId = mx + 1;

    // 演示用：SM_TAB=0..3 指定启动时打开的标签页
    int  initTab = 0;
    bool firstFrame = true;
    if (const char* tb = std::getenv("SM_TAB")) initTab = std::clamp(std::atoi(tb), 0, 3);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // 番茄钟
        if (st.focusRunning) {
            st.focusRemaining -= io.DeltaTime;
            if (st.focusRemaining <= 0.0f) {
                st.focusRemaining = 0.0f;
                st.focusRunning   = false;
                FocusSession fs;
                fs.date    = todayString();
                fs.minutes = st.focusMinutes;
                fs.task    = "";
                st.focus.push_back(fs);
                persistFocus(st);
                setStatus(st, "🍅 一个番茄钟完成，休息一下");
                st.focusRemaining = st.focusMinutes * 60.0f;
            }
        }

        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);
        ImGui::Begin("##root", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus |
                         ImGuiWindowFlags_NoScrollbar);

        ImGui::PushFont(g_fontRegular);
        renderTopBar(st);

        // 主体：侧栏 + 内容
        const float bodyH = ImGui::GetWindowHeight() - 84.0f;
        ImGui::SetCursorPos(ImVec2(0, 84));
        ImGui::BeginChild("body", ImVec2(0, bodyH), ImGuiChildFlags_None);
        ImGui::BeginChild("left", ImVec2(370, 0), ImGuiChildFlags_None);
        renderSidebar(st);
        ImGui::EndChild();

        ImGui::SameLine(0, 0);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 16));
        ImGui::BeginChild("right", ImVec2(0, 0), ImGuiChildFlags_None);

        if (ImGui::BeginTabBar("##tabs", ImGuiTabBarFlags_None)) {
            const ImGuiTabItemFlags f0 = (firstFrame && initTab == 0) ? ImGuiTabItemFlags_SetSelected : 0;
            const ImGuiTabItemFlags f1 = (firstFrame && initTab == 1) ? ImGuiTabItemFlags_SetSelected : 0;
            const ImGuiTabItemFlags f2 = (firstFrame && initTab == 2) ? ImGuiTabItemFlags_SetSelected : 0;
            const ImGuiTabItemFlags f3 = (firstFrame && initTab == 3) ? ImGuiTabItemFlags_SetSelected : 0;

            if (ImGui::BeginTabItem("  周视图  ", nullptr, f0)) {
                renderWeekView(st);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("  日视图  ", nullptr, f1)) {
                renderDayView(st);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("  复习计划  ", nullptr, f2)) {
                renderReviewView(st);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("  统计  ", nullptr, f3)) {
                renderStatsView(st);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
            firstFrame = false;
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();

        ImGui::EndChild();

        // 底部提示
        if (!st.status.empty() && ImGui::GetTime() < st.statusUntil) {
            ImGui::SetCursorPos(ImVec2(24, ImGui::GetWindowHeight() - 34));
            ImGui::PushFont(g_fontSmall);
            ImGui::TextColored(toVec4(tk::Success), "● %s", st.status.c_str());
            ImGui::PopFont();
        }

        ImGui::PopFont();
        ImGui::End();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.071f, 0.078f, 0.102f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    persist(st);
    persistFocus(st);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
