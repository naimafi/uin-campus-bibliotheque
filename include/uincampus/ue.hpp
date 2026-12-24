#pragma once

#include "uincampus/evaluation.hpp"
#include "uincampus/note.hpp"

#include <memory>
#include <span>
#include <string>

namespace uin
{
    /// Unite d'enseignement.
    /// Invariants : code et intitule non vides ; credits > 0 ;
    /// coefficient > 0 ; un mode d'evaluation toujours present.
    class UE
    {
    public:
        /// Si evaluation est nul, l'UE est evaluee par un examen seul.
        UE(
            std::string code,
            std::string intitule,
            int credits,
            double coefficient,
            std::shared_ptr<const ModeEvaluation> evaluation = nullptr
        );

        /// Examen seul, coefficient egal aux credits.
        UE(
            std::string code,
            std::string intitule,
            int credits
        );

        [[nodiscard]] const std::string& code() const
        {
            return code_;
        }

        [[nodiscard]] const std::string& intitule() const
        {
            return intitule_;
        }

        [[nodiscard]] int credits() const
        {
            return credits_;
        }

        [[nodiscard]] double coefficient() const
        {
            return coefficient_;
        }

        [[nodiscard]] const ModeEvaluation& evaluation() const
        {
            return *evaluation_;
        }

        [[nodiscard]] Note noteFinale(std::span<const Note> epreuves) const
        {
            return evaluation_->noteFinale(epreuves);
        }

    private:
        std::string code_;
        std::string intitule_;
        int credits_;
        double coefficient_;
        std::shared_ptr<const ModeEvaluation> evaluation_;
    };
}
