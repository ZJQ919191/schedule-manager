#pragma once

// 极简日期工具：不依赖 <chrono> 日历，MinGW 上更稳。
// 算法来自 Howard Hinnant 的 days_from_civil / civil_from_days。

#include <cstdio>
#include <string>

namespace dateutil {

inline int daysFromCivil(int y, unsigned m, unsigned d) {
    y -= (m <= 2);
    const int      era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153u * (m + (m > 2 ? -3u : 9u)) + 2u) / 5u + d - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
}

inline void civilFromDays(int z, int& y, unsigned& m, unsigned& d) {
    z += 719468;
    const int      era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    y = static_cast<int>(yoe) + era * 400;
    const unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const unsigned mp  = (5u * doy + 2u) / 153u;
    d = doy - (153u * mp + 2u) / 5u + 1u;
    m = mp + (mp < 10u ? 3u : -9u);
    y += (m <= 2);
}

inline bool parseDate(const std::string& s, int& y, unsigned& m, unsigned& d) {
    int      yy = 0;
    unsigned mm = 0, dd = 0;
    if (std::sscanf(s.c_str(), "%d-%u-%u", &yy, &mm, &dd) != 3) return false;
    if (mm < 1 || mm > 12 || dd < 1 || dd > 31) return false;
    y = yy;
    m = mm;
    d = dd;
    return true;
}

inline std::string formatDate(int y, unsigned m, unsigned d) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u", y, m, d);
    return buf;
}

// 0 = 周一 ... 6 = 周日
inline int weekdayIndex(int y, unsigned m, unsigned d) {
    int days = daysFromCivil(y, m, d);
    int wd   = (days + 4) % 7; // 1970-01-01 是周四
    if (wd < 0) wd += 7;
    return (wd + 6) % 7;
}

inline std::string addDays(const std::string& s, int delta) {
    int      y = 0;
    unsigned m = 1, d = 1;
    if (!parseDate(s, y, m, d)) return s;
    int      z  = daysFromCivil(y, m, d) + delta;
    int      yy = 0;
    unsigned mm = 1, dd = 1;
    civilFromDays(z, yy, mm, dd);
    return formatDate(yy, mm, dd);
}

inline const char* weekdayName(int idx) {
    static const char* names[] = {"周一", "周二", "周三", "周四", "周五", "周六", "周日"};
    if (idx < 0 || idx > 6) return "?";
    return names[idx];
}

} // namespace dateutil
