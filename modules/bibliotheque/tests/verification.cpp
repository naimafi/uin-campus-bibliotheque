// Programme de verification (ET-30, ET-31 niveau de base).
#include "uincampus/bibliotheque/persistance.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace bib = uin::bibliotheque;

namespace
{
    int echecs{0};

    void verifier(const std::string& nom, bool reussi)
    {
        std::cout << (reussi ? "[OK]    " : "[ECHEC] ") << nom << '\n';
        echecs += reussi ? 0 : 1;
    }

    template <typename Action>
    bool refuse(Action action)
    {
        try
        {
            action();
        }
        catch (const bib::ErreurBibliotheque&)
        {
            return true;
        }
        return false;
    }
}

int main()
{
    const auto type = bib::TypeUsager::Etudiant;
    const bib::Date jour{"2027-01-01"};

    bib::Bibliotheque b;
    b.ajouterOuvrage({"111", "Le C++", "Stroustrup", 2013, "INF-1"});
    for (const char* n : {"E1", "E2", "E3", "E4"})
    {
        b.ajouterExemplaire({n, "111"});
    }
    for (const char* n : {"E1", "E2", "E3"})
    {
        b.emprunter(n, "A", type, jour);
    }

    verifier("emprunt au-dela du quota refuse",
             refuse([&] { b.emprunter("E4", "A", type, jour); }));
    verifier("retour d'un exemplaire non emprunte refuse",
             refuse([&] { b.rendre("E4", jour); }));
    verifier("rendu le jour de l'echeance : aucune penalite",
             b.rendre("E1", jour.plusJours(14)) == 0);
    verifier("rendu le lendemain : 1 jour de suspension",
             b.rendre("E2", jour.plusJours(15)) == 1);
    verifier("recherche par auteur", b.rechercher("strou").size() == 1);

    const std::filesystem::path f{"verification_biblio.csv"};
    bib::sauvegarder(b, f);
    const bib::Bibliotheque relu = bib::charger(f, {{"A", type}});
    verifier("aller-retour avec un pret en cours",
             relu.emprunts().size() == 3 && relu.disponibles("111") == 3);
    verifier("usager inconnu refuse au chargement",
             refuse([&] { (void)bib::charger(f, {}); }));
    std::filesystem::remove(f);

    return echecs == 0 ? 0 : 1;
}
