#pragma once

#include "uincampus/bibliotheque/bibliotheque.hpp"

#include <filesystem>
#include <map>
#include <string>

namespace uin::bibliotheque
{
    // Identifiant d'usager vers son type (vient des donnees du campus).
    using Usagers = std::map<std::string, TypeUsager>;

    // Ecrit un fichier temporaire puis remplace l'ancien.
    void sauvegarder(const Bibliotheque& biblio,
                     const std::filesystem::path& chemin);

    // Leve ErreurBibliotheque avec le fichier, la ligne et la cause.
    [[nodiscard]] Bibliotheque charger(const std::filesystem::path& chemin,
                                       const Usagers& usagers);

    // Catalogue pour un tableur francais (BOM et point-virgule).
    void exporterCatalogue(const Bibliotheque& biblio,
                           const std::filesystem::path& chemin);
}
