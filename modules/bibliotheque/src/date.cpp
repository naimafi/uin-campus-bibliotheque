#include "uincampus/bibliotheque/date.hpp"

#include <format>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace uin::bibliotheque
{
    Date::Date(const std::string& texte)
    {
        std::istringstream flux{texte};
        int a{}, m{}, j{};
        char s1{}, s2{}, reste{};

        const bool lu = static_cast<bool>(flux >> a >> s1 >> m >> s2 >> j)
                        && !(flux >> reste);

        const std::chrono::year_month_day date{
            std::chrono::year{a},
            std::chrono::month{static_cast<unsigned>(m)},
            std::chrono::day{static_cast<unsigned>(j)}
        };

        if (!lu || s1 != '-' || s2 != '-' || a < 1900 || a > 2200 || !date.ok())
        {
            throw std::invalid_argument(
                "Date invalide (format AAAA-MM-JJ) : " + texte);
        }

        jour_ = std::chrono::sys_days{date};
    }

    Date Date::aujourdHui()
    {
        return Date{std::chrono::floor<std::chrono::days>(
            std::chrono::system_clock::now())};
    }

    std::string Date::texte() const
    {
        const std::chrono::year_month_day d{jour_};

        return std::format("{:04}-{:02}-{:02}",
            static_cast<int>(d.year()),
            static_cast<unsigned>(d.month()),
            static_cast<unsigned>(d.day()));
    }

    Date Date::plusJours(int jours) const
    {
        return Date{jour_ + std::chrono::days{jours}};
    }

    int Date::joursDepuis(const Date& autre) const
    {
        return static_cast<int>((jour_ - autre.jour_).count());
    }

    std::ostream& operator<<(std::ostream& flux, const Date& date)
    {
        return flux << date.texte();
    }
}
