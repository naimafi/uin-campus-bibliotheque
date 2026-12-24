#pragma once

#include "uincampus/bibliotheque/date.hpp"
#include "uincampus/bibliotheque/ouvrage.hpp"
#include "uincampus/bibliotheque/regles.hpp"
#include "uincampus/erreurs.hpp"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace uin::bibliotheque
{
    // Regle metier non respectee (quota, exemplaire indisponible...).
    class ErreurBibliotheque final : public uin::ErreurUIN
    {
    public:
        using uin::ErreurUIN::ErreurUIN;
    };

    // Un pret. L'usager est designe par son identifiant (matricule).
    struct Emprunt
    {
        std::string inventaire;
        std::string usager;
        TypeUsager type;
        Date debut;
        std::optional<Date> retour{};

        [[nodiscard]] Date echeance() const
        {
            return debut.plusJours(regleDe(type)->dureeJours());
        }

        // 0 si rendu (ou consulte) au plus tard le jour de l'echeance.
        [[nodiscard]] int joursDeRetard(const Date& jour) const
        {
            const int retard = retour.value_or(jour).joursDepuis(echeance());
            return retard > 0 ? retard : 0;
        }
    };

    // Catalogue et prets.
    // Invariant : un exemplaire est "emprunte" si et seulement s'il a un pret
    // en cours. Chaque operation refusee laisse la bibliotheque inchangee.
    class Bibliotheque
    {
    public:
        void ajouterOuvrage(const Ouvrage& ouvrage);
        void ajouterExemplaire(const Exemplaire& exemplaire);

        void emprunter(const std::string& inventaire, const std::string& usager,
                       TypeUsager type, const Date& jour);

        // Retourne les jours de suspension (1 par jour de retard).
        int rendre(const std::string& inventaire, const Date& jour);

        // Utilise au chargement : verifie la coherence d'un pret enregistre.
        void restaurer(const Emprunt& emprunt);

        [[nodiscard]] std::vector<const Ouvrage*> rechercher(
            const std::string& texte) const;
        [[nodiscard]] std::vector<Emprunt> retards(const Date& jour) const;
        [[nodiscard]] std::optional<Date> suspenduJusquau(
            const std::string& usager) const;
        [[nodiscard]] int disponibles(const std::string& isbn) const;

        [[nodiscard]] const std::map<std::string, Ouvrage>& ouvrages() const
        {
            return ouvrages_;
        }
        [[nodiscard]] const std::map<std::string, Exemplaire>& exemplaires() const
        {
            return exemplaires_;
        }
        [[nodiscard]] const std::vector<Emprunt>& emprunts() const
        {
            return emprunts_;
        }

    private:
        std::map<std::string, Ouvrage> ouvrages_;
        std::map<std::string, Exemplaire> exemplaires_;
        std::vector<Emprunt> emprunts_;
    };
}
