#include "caronte/core/time_utils.hpp"

#include <chrono>
#include <cctype>
#include <format>

namespace caronte {

namespace {

bool is_all_digits(std::string_view sv) {
    for (unsigned char ch : sv) {
        if (!std::isdigit(ch)) return false;
    }
    return !sv.empty();
}

int parse_int(std::string_view sv) {
    int value = 0;
    for (char ch : sv) {
        value = value * 10 + (ch - '0');
    }
    return value;
}

} // namespace

std::string utc_now_iso8601() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto day_point = floor<days>(now);
    const year_month_day ymd{day_point};
    const hh_mm_ss hms{floor<seconds>(now - day_point)};

    return std::format(
        "{:04d}-{:02d}-{:02d}T{:02d}:{:02d}:{:02d}Z",
        static_cast<int>(ymd.year()),
        static_cast<unsigned>(ymd.month()),
        static_cast<unsigned>(ymd.day()),
        hms.hours().count(),
        hms.minutes().count(),
        hms.seconds().count()
    );
}

bool is_valid_iso_date(std::string_view date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    const auto y_sv = date.substr(0, 4);
    const auto m_sv = date.substr(5, 2);
    const auto d_sv = date.substr(8, 2);
    if (!is_all_digits(y_sv) || !is_all_digits(m_sv) || !is_all_digits(d_sv)) {
        return false;
    }

    const int year_val = parse_int(y_sv);
    const unsigned month_val = static_cast<unsigned>(parse_int(m_sv));
    const unsigned day_val = static_cast<unsigned>(parse_int(d_sv));

    const std::chrono::year_month_day ymd{
        std::chrono::year{year_val},
        std::chrono::month{month_val},
        std::chrono::day{day_val}
    };
    return ymd.ok();
}

bool is_valid_iso_month(std::string_view month) {
    if (month.size() != 7 || month[4] != '-') {
        return false;
    }
    const auto y_sv = month.substr(0, 4);
    const auto m_sv = month.substr(5, 2);
    if (!is_all_digits(y_sv) || !is_all_digits(m_sv)) {
        return false;
    }
    const int m = parse_int(m_sv);
    return m >= 1 && m <= 12;
}

} // namespace caronte
