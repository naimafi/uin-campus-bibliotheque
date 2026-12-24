#pragma once

#include "uincampus/regles.hpp"

#include <compare>
#include <expected>
#include <format>
#include <iosfwd>
#include <string>

namespace uin
{
    /// Note sur 20.
    /// Invariant : noteMin <= valeur() <= noteMax.
    class Note
    {
    public:
        /// Leve std::invalid_argument si la valeur est hors bareme.
        explicit Note(double valeur);

        /// Version sans exception : la note, ou un message d'erreur.
        [[nodiscard]] static std::expected<Note, std::string> essayer(
            double valeur
        );

        [[nodiscard]] static Note depuisBareme(
            double valeur,
            double bareme
        );

        [[nodiscard]] double valeur() const
        {
            return valeur_;
        }

        [[nodiscard]] bool estValidante() const
        {
            return valeur_ >= seuilValidation;
        }

        [[nodiscard]] Mention mention() const
        {
            return mentionPour(valeur_);
        }

        friend auto operator<=>(const Note&, const Note&) = default;

        friend std::ostream& operator<<(std::ostream& flux, const Note& note);

    private:
        double valeur_;
    };

    namespace litteraux
    {
        // Exemples : 14.5_note, 16_note
        [[nodiscard]] Note operator""_note(long double valeur);
        [[nodiscard]] Note operator""_note(unsigned long long valeur);
    }
}

template <>
struct std::formatter<uin::Note>
    : std::formatter<double>
{
    auto format(const uin::Note& note, std::format_context& ctx) const
    {
        return std::formatter<double>::format(note.valeur(), ctx);
    }
};
