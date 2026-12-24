#pragma once

#include <cstddef>
#include <format>
#include <string_view>

namespace uin
{
    constexpr double noteMin = 0.0;
    constexpr double noteMax = 20.0;
    constexpr double seuilAdmission = 10.0;

    // Seuil nécessaire pour valider une UE.
    constexpr double seuilValidation = seuilAdmission;

    constexpr std::size_t nbMentions = 5;

    enum class Mention
    {
        Ajourne,
        Passable,
        AssezBien,
        Bien,
        TresBien
    };

    Mention mentionPour(double moyenne);

    std::string_view libelle(Mention mention);

    bool estNoteValide(double valeur);
}

template <>
struct std::formatter<uin::Mention>
    : std::formatter<std::string_view>
{
    auto format(uin::Mention mention, std::format_context& ctx) const
    {
        return std::formatter<std::string_view>::format(
            uin::libelle(mention),
            ctx
        );
    }
};