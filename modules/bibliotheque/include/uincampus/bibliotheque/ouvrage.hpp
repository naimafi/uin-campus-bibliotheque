#pragma once

#include <string>

namespace uin::bibliotheque
{
    // Leve std::invalid_argument si le texte est vide ou contient ';'.
    void verifierTexte(const std::string& texte, const std::string& champ);

    // Un titre du catalogue. Invariant : champs non vides, sans ';'.
    class Ouvrage
    {
    public:
        Ouvrage(std::string isbn, std::string titre, std::string auteurs,
                int annee, std::string cote);

        [[nodiscard]] const std::string& isbn() const { return isbn_; }
        [[nodiscard]] const std::string& titre() const { return titre_; }
        [[nodiscard]] const std::string& auteurs() const { return auteurs_; }
        [[nodiscard]] int annee() const { return annee_; }
        [[nodiscard]] const std::string& cote() const { return cote_; }

        // Recherche sans tenir compte des majuscules (titre, auteurs, cote).
        [[nodiscard]] bool correspond(const std::string& recherche) const;

    private:
        std::string isbn_;
        std::string titre_;
        std::string auteurs_;
        int annee_;
        std::string cote_;
    };

    enum class Etat { Disponible, Emprunte, Perdu, EnReparation };

    [[nodiscard]] std::string libelle(Etat etat);

    // Un livre physique. Invariant : numero et ISBN valides.
    class Exemplaire
    {
    public:
        Exemplaire(std::string inventaire, std::string isbn,
                   Etat etat = Etat::Disponible);

        [[nodiscard]] const std::string& inventaire() const { return inventaire_; }
        [[nodiscard]] const std::string& isbn() const { return isbn_; }
        [[nodiscard]] Etat etat() const { return etat_; }
        void changerEtat(Etat etat) { etat_ = etat; }

    private:
        std::string inventaire_;
        std::string isbn_;
        Etat etat_;
    };
}
