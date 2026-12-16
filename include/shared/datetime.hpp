#pragma once

#include <chrono>
#include <cstdint>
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

    // Acepta:
    // - "YYYY-MM-DD"
    // - "YYYY-MM-DD HH:MM:SS" / "YYYY-MM-DDTHH:MM:SS" (hora local)
    // - "YYYY-MM-DDTHH:MM:SSZ" / "YYYY-MM-DDTHH:MM:SS-06:00" / "-0600" (ISO-8601 con zona)
    static DateTime from_string(const std::string &str)
    {
        if (str.empty())
            return {};

        int y = 0, m = 0, d = 0, hh = 0, mm = 0, ss = 0;
        int consumed = 0;
        if (std::sscanf(str.c_str(), "%d-%d-%d%n", &y, &m, &d, &consumed) < 3)
            return {};

        const char *p = str.c_str() + consumed;
        if (*p == 'T' || *p == 't' || *p == ' ')
        {
            ++p;
            int hm_consumed = 0;
            if (std::sscanf(p, "%d:%d%n", &hh, &mm, &hm_consumed) < 2)
                return {};
            p += hm_consumed;

            if (*p == ':')
            {
                int s_consumed = 0;
                if (std::sscanf(p + 1, "%d%n", &ss, &s_consumed) == 1)
                    p += 1 + s_consumed;
            }

            // Fracción de segundos opcional (.123456 o ,123456)
            if (*p == '.' || *p == ',')
            {
                ++p;
                while (*p >= '0' && *p <= '9')
                    ++p;
            }
        }

        bool has_tz = false;
        int64_t tz_offset_sec = 0;

        if (*p == 'Z' || *p == 'z')
        {
            has_tz = true;
            tz_offset_sec = 0;
        }
        else if (*p == '+' || *p == '-')
        {
            const int sign = (*p == '-') ? -1 : 1;
            int tz_h = 0, tz_m = 0;
            if (std::sscanf(p + 1, "%2d:%2d", &tz_h, &tz_m) == 2 ||
                std::sscanf(p + 1, "%2d%2d", &tz_h, &tz_m) == 2)
            {
                has_tz = true;
                tz_offset_sec = static_cast<int64_t>(sign) * (tz_h * 3600 + tz_m * 60);
            }
            else if (std::sscanf(p + 1, "%2d", &tz_h) == 1)
            {
                has_tz = true;
                tz_offset_sec = static_cast<int64_t>(sign) * (tz_h * 3600);
            }
        }

        std::tm tm_val{};
        tm_val.tm_year = y - 1900;
        tm_val.tm_mon = m - 1;
        tm_val.tm_mday = d;
        tm_val.tm_hour = hh;
        tm_val.tm_min = mm;
        tm_val.tm_sec = ss;
        tm_val.tm_isdst = -1;

        if (has_tz)
        {
            const int64_t utc_sec = tm_to_utc_seconds(tm_val) - tz_offset_sec;
            return from_unix(static_cast<std::time_t>(utc_sec));
        }

        std::time_t ts = std::mktime(&tm_val);
        if (ts == static_cast<std::time_t>(-1))
            return {};
        return from_unix(ts);
    }

    std::string format(const char *fmt = "%Y-%m-%d %H:%M:%S") const
    {
        if (!valid_)
            return {};
        std::tm tm_val{};
        localtime_r(&timestamp_, &tm_val);
        char buf[64];
        std::size_t n = std::strftime(buf, sizeof(buf), fmt, &tm_val);
        return std::string(buf, n);
    }

    // Genera formato idéntico a Glib::DateTime::format_iso8601(): "2026-12-16T13:05:05-06:00"
    std::string format_iso8601() const
    {
        if (!valid_)
            return {};

        std::tm tm_local{};
        localtime_r(&timestamp_, &tm_local);

        const int64_t offset_sec =
            tm_to_utc_seconds(tm_local) - static_cast<int64_t>(timestamp_);
        const char sign = (offset_sec < 0) ? '-' : '+';
        const int64_t abs_off = (offset_sec < 0) ? -offset_sec : offset_sec;
        const int tz_h = static_cast<int>(abs_off / 3600);
        const int tz_m = static_cast<int>((abs_off % 3600) / 60);

        char buf[32];
        const int n = std::snprintf(
            buf,
            sizeof(buf),
            "%04d-%02d-%02dT%02d:%02d:%02d%c%02d:%02d",
            tm_local.tm_year + 1900,
            tm_local.tm_mon + 1,
            tm_local.tm_mday,
            tm_local.tm_hour,
            tm_local.tm_min,
            tm_local.tm_sec,
            sign,
            tz_h,
            tz_m);

        return (n > 0) ? std::string(buf, static_cast<std::size_t>(n)) : std::string{};
    }

private:
    static int64_t days_from_civil(int y, unsigned m, unsigned d) noexcept
    {
        y -= (m <= 2);
        const int era = (y >= 0 ? y : y - 399) / 400;
        const unsigned yoe = static_cast<unsigned>(y - era * 400);
        const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
    }

    static int64_t tm_to_utc_seconds(const std::tm &t) noexcept
    {
        const int64_t days = days_from_civil(
            t.tm_year + 1900,
            static_cast<unsigned>(t.tm_mon + 1),
            static_cast<unsigned>(t.tm_mday));
        return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
    }

    std::time_t timestamp_ = 0;
    bool valid_ = false;
};