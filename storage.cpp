#include "storage.hpp"
#include <map>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <locale>
#include <cmath>
#include <iostream>
#include <cstdio>
#include <ctime>

struct Aggregate {
    double sum = 0;
    long long count = 0;
    void add(double x) { sum += x; ++count; }
    double mean() const { return count ? sum / count : 0.0; }
};

static std::map<long long, Aggregate> hours;
static std::map<long long, Aggregate> days;

static bool file_empty(const char* name) {
    std::ifstream f(name);
    return !f.good() || f.peek() == std::char_traits<char>::eof();
}

static bool upsert_period(const char* file, long long key, const Aggregate& a) {
    std::map<long long, std::string> rows;
    {
        std::ifstream in(file);
        std::string line;
        bool first = true;
        while (std::getline(in, line)) {
            if (first) { first = false; continue; }
            auto pos = line.find(',');
            if (pos == std::string::npos) continue;
            long long k = std::stoll(line.substr(0, pos));
            rows[k] = line;
        }
    }
    {
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss << key << "," << a.count << "," << std::setprecision(17) << a.mean();
        rows[key] = oss.str();
    }
    std::string tmp = std::string(file) + ".tmp";
    {
        std::ofstream out(tmp);
        if (!out) return false;
        out << "start,count,mean\n";
        for (auto& kv : rows) out << kv.second << "\n";
        out.flush();
        if (!out) return false;
    }
    std::remove(file);
    if (std::rename(tmp.c_str(), file) != 0) return false;
    return true;
}

void on_measurement(long long t, double value) {
    long long hour = (t / 3600) * 3600;
    long long day  = (t / 86400) * 86400;

    bool need_header = file_empty("raw.csv");
    std::ofstream out("raw.csv", std::ios::app);
    if (!out) { std::cerr << "Cannot open raw.csv\n"; std::exit(1); }
    if (need_header) out << "timestamp,temp\n";
    out.imbue(std::locale::classic());
    out << t << "," << value << "\n";
    out.flush();
    if (!out) { std::cerr << "Write raw.csv failed\n"; std::exit(1); }

    hours[hour].add(value);
    days[day].add(value);
}

void service(long long now) {
    for (auto it = hours.begin(); it != hours.end(); ) {
        if (it->first + 3600 <= now) {
            if (upsert_period("hourly.csv", it->first, it->second))
                it = hours.erase(it);
            else ++it;
        } else ++it;
    }
    for (auto it = days.begin(); it != days.end(); ) {
        if (it->first + 86400 <= now) {
            if (upsert_period("daily.csv", it->first, it->second))
                it = days.erase(it);
            else ++it;
        } else ++it;
    }
}

static std::map<long long, std::pair<long long, double>> load_periods(const char* file) {
    std::map<long long, std::pair<long long, double>> res;
    std::ifstream in(file);
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) { first = false; continue; }
        auto p1 = line.find(',');
        if (p1 == std::string::npos) continue;
        auto p2 = line.find(',', p1 + 1);
        if (p2 == std::string::npos) continue;
        long long k = std::stoll(line.substr(0, p1));
        long long cnt = std::stoll(line.substr(p1 + 1, p2 - p1 - 1));
        double mean = std::stod(line.substr(p2 + 1));
        res[k] = {cnt, mean};
    }
    return res;
}

void recover() {
    auto hourly_done = load_periods("hourly.csv");
    auto daily_done  = load_periods("daily.csv");

    for (auto& kv : hourly_done) {
        Aggregate a;
        a.count = kv.second.first;
        a.sum = kv.second.first * kv.second.second;
        hours[kv.first] = a;
    }
    for (auto& kv : daily_done) {
        Aggregate a;
        a.count = kv.second.first;
        a.sum = kv.second.first * kv.second.second;
        days[kv.first] = a;
    }

    std::map<long long, std::pair<long long, double>> raw_hours;
    std::vector<std::pair<long long, double>> raw_rows;

    {
        std::ifstream in("raw.csv");
        std::string line;
        bool first = true;
        while (std::getline(in, line)) {
            if (first) { first = false; continue; }
            auto pos = line.find(',');
            if (pos == std::string::npos) continue;
            long long t = 0;
            double v = 0;
            try {
                t = std::stoll(line.substr(0, pos));
                v = std::stod(line.substr(pos + 1));
            } catch (...) {
                continue;
            }
            long long hour = (t / 3600) * 3600;
            long long day  = (t / 86400) * 86400;
            raw_rows.push_back({t, v});
            if (hourly_done.find(hour) == hourly_done.end()) {
                auto& h = raw_hours[hour];
                if (h.first == 0) h = {0, 0.0};
                h.first += 1;
                h.second += v;
            }
            (void)day;
        }
    }

    for (auto& kv : raw_hours) {
        Aggregate a;
        a.count = kv.second.first;
        a.sum = kv.second.second;
        if (hours.find(kv.first) == hours.end())
            hours[kv.first] = a;
    }

    for (auto& row : raw_rows) {
        long long t = row.first;
        double v = row.second;
        long long day = (t / 86400) * 86400;
        if (daily_done.find(day) != daily_done.end()) continue;

        if (days.find(day) == days.end()) {
            days[day] = Aggregate{};
        }
    }

    for (auto& hk : hourly_done) {
        long long day = (hk.first / 86400) * 86400;
        if (daily_done.find(day) == daily_done.end()) {
            days[day].count += hk.second.first;
            days[day].sum += hk.second.first * hk.second.second;
        }
    }

    for (auto& row : raw_rows) {
        long long t = row.first;
        double v = row.second;
        long long hour = (t / 3600) * 3600;
        long long day  = (t / 86400) * 86400;
        if (daily_done.find(day) != daily_done.end()) continue;
        if (hourly_done.find(hour) != hourly_done.end()) continue;
        days[day].add(v);
    }
}

static long long month_ago_utc(long long now) {
    std::time_t tt = (std::time_t)now;
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &tt);
#else
    gmtime_r(&tt, &tm);
#endif
    int y = tm.tm_year + 1900;
    int m = tm.tm_mon;
    int d = tm.tm_mday;
    if (m == 0) { m = 11; --y; } else { --m; }
    int days_in_month[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
    if (leap) days_in_month[1] = 29;
    if (d > days_in_month[m]) d = days_in_month[m];
    tm.tm_year = y - 1900;
    tm.tm_mon = m;
    tm.tm_mday = d;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
#ifdef _WIN32
    return (long long)_mkgmtime(&tm);
#else
    return (long long)timegm(&tm);
#endif
}

static long long year_start_utc(long long now) {
    std::time_t tt = (std::time_t)now;
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &tt);
#else
    gmtime_r(&tt, &tm);
#endif
    tm.tm_mon = 0;
    tm.tm_mday = 1;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
#ifdef _WIN32
    return (long long)_mkgmtime(&tm);
#else
    return (long long)timegm(&tm);
#endif
}

static void rewrite_filtered(const char* file, long long min_key) {
    std::vector<std::string> keep;
    {
        std::ifstream in(file);
        std::string line;
        bool first = true;
        while (std::getline(in, line)) {
            if (first) { first = false; continue; }
            auto pos = line.find(',');
            if (pos == std::string::npos) continue;
            long long k = 0;
            try { k = std::stoll(line.substr(0, pos)); } catch (...) { continue; }
            if (k >= min_key) keep.push_back(line);
        }
    }
    std::string tmp = std::string(file) + ".tmp";
    {
        std::ofstream out(tmp);
        if (!out) return;
        out << "start,count,mean\n";
        for (auto& l : keep) out << l << "\n";
        out.flush();
    }
    std::remove(file);
    std::rename(tmp.c_str(), file);
}

void cleanup(long long now) {
    if (!file_empty("raw.csv")) {
        std::vector<std::string> keep;
        {
            std::ifstream in("raw.csv");
            std::string line;
            bool first = true;
            while (std::getline(in, line)) {
                if (first) { first = false; continue; }
                auto pos = line.find(',');
                if (pos == std::string::npos) continue;
                long long t = 0;
                try { t = std::stoll(line.substr(0, pos)); } catch (...) { continue; }
                if (t >= now - 86400) keep.push_back(line);
            }
        }
        std::string tmp = "raw.csv.tmp";
        {
            std::ofstream out(tmp);
            out << "timestamp,temp\n";
            for (auto& l : keep) out << l << "\n";
            out.flush();
        }
        std::remove("raw.csv");
        std::rename(tmp.c_str(), "raw.csv");
    }

    rewrite_filtered("hourly.csv", month_ago_utc(now));
    rewrite_filtered("daily.csv", year_start_utc(now));
}