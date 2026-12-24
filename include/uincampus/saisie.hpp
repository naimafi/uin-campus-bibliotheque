#pragma once

#include "uincampus/note.hpp"

#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace uin
{
    // Toutes les lectures levent SaisieInterrompue en fin d'entree.

    // Ligne de texte (peut etre vide).
    std::string lireTexte(std::string_view invitation);

    std::string lireTexteNonVide(std::string_view invitation);

    int lireEntier(
        std::string_view invitation,
        int minimum,
        int maximum
    );

    Note lireNote(std::string_view invitation);

    // Conversions sans exception.
    [[nodiscard]] std::optional<int> versEntier(std::string_view texte);

    [[nodiscard]] std::expected<double, std::string> versReel(
        std::string_view texte
    );
}