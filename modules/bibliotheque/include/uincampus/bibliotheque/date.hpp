#pragma once

#include <chrono>
#include <compare>
#include <iosfwd>
#include <string>

namespace uin::bibliotheque
{
    // Objet valeur : une date du calendrier. Invariant : date toujours valide.
    class Date
    {
    public:
        // Format AAAA-MM-JJ. Leve std::invalid_argument.
        explicit Date(const std::string& texte);

        [[nodiscard]] static Date aujourdHui();

        [[nodiscard]] std::string texte() const;
        [[nodiscard]] Date plusJours(int jours) const;
        // Nombre de jours ecoules depuis une autre date.
        [[nodiscard]] int joursDepuis(const Date& autre) const;

        friend auto operator<=>(const Date&, const Date&) = default;
        friend std::ostream& operator<<(std::ostream& flux, const Date& date);

    private:
        explicit Date(std::chrono::sys_days jour) : jour_{jour} {}

        std::chrono::sys_days jour_;
    };
}
