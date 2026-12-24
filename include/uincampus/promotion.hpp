#pragma once

#include "uincampus/etudiant.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace uin
{
    /// Etudiants d'une meme promotion.
    /// Invariants : nom non vide ; matricules uniques.
    class Promotion
    {
    public:
        static constexpr std::size_t effectifMax = 200;

        // Les ex aequo partagent le meme rang (1, 2, 2, 4).
        struct LigneClassement
        {
            int rang;
            const Etudiant* etudiant;
        };

        explicit Promotion(std::string nom);

        [[nodiscard]] const std::string& nom() const
        {
            return nom_;
        }

        [[nodiscard]] std::size_t effectif() const
        {
            return etudiants_.size();
        }

        [[nodiscard]] const std::vector<Etudiant>& etudiants() const
        {
            return etudiants_;
        }

        /// Garantie forte.
        /// Leve CapaciteAtteinte ou ConflitDonnees.
        void inscrire(Etudiant etudiant);

        [[nodiscard]] bool estInscrit(std::string_view matricule) const;

        /// Pointeur invalide apres une inscription ou un retrait.
        [[nodiscard]] const Etudiant* chercher(
            std::string_view matricule
        ) const;

        /// Garantie forte. Leve std::out_of_range si introuvable.
        [[nodiscard]] Etudiant retirer(std::string_view matricule);

        [[nodiscard]] std::vector<LigneClassement> classement() const;

    private:
        std::string nom_;
        std::vector<Etudiant> etudiants_;
    };
}