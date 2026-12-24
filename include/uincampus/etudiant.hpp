#pragma once

#include "uincampus/matricule.hpp"
#include "uincampus/note.hpp"
#include "uincampus/regles.hpp"
#include "uincampus/ue.hpp"
#include "uincampus/personne.hpp"

#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace uin
{
    struct Identite
    {
        Matricule matricule;
        std::string nom;
        std::string prenom;
    };

    struct ResultatUE
    {
        std::shared_ptr<const UE> ue; // UE partagee, jamais nulle
        Note note;
    };

    class Etudiant : public Personne
    {
    public:
        explicit Etudiant(Identite identite);

        Etudiant(
            Identite identite,
            std::initializer_list<ResultatUE> resultats
        );

        [[nodiscard]] std::string_view statut() const override
        {
            return "Etudiant";
        }

        [[nodiscard]] const Matricule& matricule() const
        {
            return matricule_;
        }

        // Garantie forte. Leve std::invalid_argument si ue est nul.
        void enregistrerResultat(std::shared_ptr<const UE> ue, Note note);

        [[nodiscard]] const std::vector<ResultatUE>& resultats() const
        {
            return resultats_;
        }

        [[nodiscard]] bool aDesResultats() const
        {
            return !resultats_.empty();
        }

        [[nodiscard]] double moyenne() const;

        [[nodiscard]] int creditsObtenus() const;

        [[nodiscard]] int creditsInscrits() const;

        [[nodiscard]] Mention mention() const;

        // A appeler seulement si aDesResultats().
        [[nodiscard]] const ResultatUE& meilleurResultat() const;

    private:
        Matricule matricule_;
        std::vector<ResultatUE> resultats_;
    };
}