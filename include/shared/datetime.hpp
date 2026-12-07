#pragma once

#include <chrono>
#include <cstdio>
#include <ctime>
#include <string>

class DateTime
{
public:
    DateTime() = default;

    explicit operator bool() const noexcept { return valid_; }
    bool is_valid() const noexcept { return valid_; }
    std::time_t to_unix() const noexcept { return timestamp_; }

    static DateTime now_local()
    {
        return from_unix(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
    }

    static DateTime create_now_local() { return now_local(); }

    static DateTime from_unix(std::time_t ts)
    {
        DateTime dt;
        dt.timestamp_ = ts;
        dt.valid_ = true;
        return dt;
    }

    // Acepta "YYYY-MM-DD HH:MM:SS" o "YYYY-MM-DDTHH:MM:SS" (típico de SQLite/ISO-8601)
    static DateTime from_string(const std::string &str)
    {
        if (str.empty()) return {};

        int y = 0, m = 0, d = 0, hh = 0, mm = 0, ss = 0;
        char sep = ' ';
        int matched = std::sscanf(str.c_str(), "%d-%d-%d%c%d:%d:%d", &y, &m, &d, &sep, &hh, &mm, &ss);
        if (matched < 3) return {};

        std::tm tm_val{};
        tm_val.tm_year = y - 1900;
        tm_val.tm_mon = m - 1;
        tm_val.tm_mday = d;
        tm_val.tm_hour = (matched >= 5) ? hh : 0;
        tm_val.tm_min = (matched >= 6) ? mm : 0;
        tm_val.tm_sec = (matched >= 7) ? ss : 0;
        tm_val.tm_isdst = -1;

        std::time_t ts = std::mktime(&tm_val);
        if (ts == static_cast<std::time_t>(-1)) return {};
        return from_unix(ts);
    }

    std::string format(const char *fmt = "%Y-%m-%d %H:%M:%S") const
    {
        if (!valid_) return {};
        std::tm tm_val{};
        localtime_r(&timestamp_, &tm_val);
        char buf[64];
        std::size_t n = std::strftime(buf, sizeof(buf), fmt, &tm_val);
        return std::string(buf, n);
    }

    std::string format_iso8601() const
    {
        return format("%Y-%m-%dT%H:%M:%S");
    }

private:
    std::time_t timestamp_ = 0;
    bool valid_ = false;
};