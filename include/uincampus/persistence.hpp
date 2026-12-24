#pragma once

#include "uincampus/administratif.hpp"
#include "uincampus/enseignant.hpp"
#include "uincampus/matricule.hpp"
#include "uincampus/promotion.hpp"
#include "uincampus/semestre.hpp"

#include <filesystem>

namespace uin
{
    // Toutes les donnees d'une session.
    struct DonneesUIN
    {
        Semestre semestre;
        Promotion promotion;
        Enseignant responsable;
        Administratif agent;
        Matricule::Generateur generateur;
    };

    inline constexpr int versionFormat = 1;

    // Ecrit un fichier temporaire puis remplace l'ancien.
    void sauvegarder(
        const DonneesUIN& donnees,
        const std::filesystem::path& chemin
    );

    // Leve FormatInvalide si le fichier est illisible ou incoherent.
    [[nodiscard]] DonneesUIN charger(const std::filesystem::path& chemin);

    // CSV pour tableur : BOM UTF-8, ';' et virgule decimale.
    void exporterNotesCsv(
        const Promotion& promotion,
        const std::filesystem::path& chemin
    );
}