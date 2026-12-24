#include "uincampus/bibliotheque/persistance.hpp"
#include "uincampus/uincampus.hpp"

#include <cstdlib>
#include <filesystem>
#include <format>
#include <iostream>
#include <ranges>
#include <string>

namespace bib = uin::bibliotheque;

namespace
{
    // Etudiants du campus (matricule) et responsable (ENS-001).
    bib::Usagers usagersDuCampus(const std::filesystem::path& chemin)
    {
        const uin::DonneesUIN campus = uin::charger(chemin);
        bib::Usagers usagers{{"ENS-001", bib::TypeUsager::Enseignant}};

        std::cout << std::format("Usagers :\n  ENS-001  {}\n",
                                 campus.responsable.nomComplet());

        for (const uin::Etudiant& e : campus.promotion.etudiants())
        {
            usagers.emplace(e.matricule().texte(), bib::TypeUsager::Etudiant);
            std::cout << std::format("  {}  {}\n",
                                     e.matricule().texte(), e.nomComplet());
        }
        return usagers;
    }

    bib::Date lireDate()
    {
        while (true)
        {
            const std::string s = uin::lireTexte(
                "Date AAAA-MM-JJ (Entree = aujourd'hui) : ");
            try
            {
                return s.empty() ? bib::Date::aujourdHui() : bib::Date{s};
            }
            catch (const std::invalid_argument& e)
            {
                std::cout << e.what() << '\n';
            }
        }
    }

    void afficher(const bib::Bibliotheque& biblio,
                  const std::vector<const bib::Ouvrage*>& ouvrages)
    {
        for (const bib::Ouvrage* o : ouvrages)
        {
            std::cout << std::format("{} | {} | {} | {} | {} disponible(s)\n",
                o->isbn(), o->titre(), o->auteurs(), o->cote(),
                biblio.disponibles(o->isbn()));

            for (const auto& [numero, e] : biblio.exemplaires())
            {
                if (e.isbn() == o->isbn())
                {
                    std::cout << std::format("    {} : {}\n",
                                             numero, bib::libelle(e.etat()));
                }
            }
        }
        if (ouvrages.empty())
        {
            std::cout << "Aucun ouvrage.\n";
        }
    }

    // Execute une operation du menu.
    void executer(int choix, bib::Bibliotheque& biblio,
                  const bib::Usagers& usagers)
    {
        auto texte = [](const char* invitation)
        {
            return uin::lireTexteNonVide(invitation);
        };

        if (choix == 1)
        {
            const std::string isbn = texte("ISBN : ");
            const std::string titre = texte("Titre : ");
            const std::string auteurs = texte("Auteurs : ");
            const int annee = uin::lireEntier("Annee : ", 1400, 2100);
            biblio.ajouterOuvrage(
                {isbn, titre, auteurs, annee, texte("Cote : ")});
        }
        else if (choix == 2)
        {
            const std::string numero = texte("Numero d'inventaire : ");
            const std::string isbn = texte("ISBN : ");
            if (!biblio.ouvrages().contains(isbn))
            {
                std::cout << "Refuse : aucun livre avec l'ISBN " << isbn
                          << ". Il faut d'abord l'ajouter (choix 1).\n";
                if (texte("L'ajouter maintenant ? (o/n) : ") == "o")
                {
                    executer(1, biblio, usagers);
                    std::cout << "Livre ajoute. Refaites le choix 2.\n";
                }
                return;
            }
            biblio.ajouterExemplaire({numero, isbn});
        }
        else if (choix == 3)
        {
            const std::string numero = texte("Numero d'inventaire : ");
            const std::string id = texte("Matricule ou ID enseignant : ");
            const auto usager = usagers.find(id);
            if (usager == usagers.end())
            {
                throw bib::ErreurBibliotheque{"Usager inconnu : " + id};
            }
            biblio.emprunter(numero, id, usager->second, lireDate());

            // Le pret qu'on vient de creer est le dernier de la liste.
            int enCours{0};
            for (const bib::Emprunt& e : biblio.emprunts())
            {
                if (e.usager == id && !e.retour)
                {
                    ++enCours;
                }
            }
            std::cout << std::format(
                "Emprunt enregistre. A rendre au plus tard le {}.\n"
                "Livres en cours : {}/{}\n",
                biblio.emprunts().back().echeance().texte(), enCours,
                bib::regleDe(usager->second)->quota());
        }
        else if (choix == 4)
        {
            const std::string numero = texte("Numero d'inventaire : ");
            const bib::Date retour = lireDate();
            const int retard = biblio.rendre(numero, retour);

            // On cherche en partant du pret le plus recent.
            for (const bib::Emprunt& e : biblio.emprunts() | std::views::reverse)
            {
                if (e.inventaire == numero && e.retour == retour)
                {
                    std::cout << std::format(
                        "Livre rendu. Garde {} jour(s), date limite {}.\n",
                        retour.joursDepuis(e.debut), e.echeance().texte());
                    break;
                }
            }

            if (retard == 0)
            {
                std::cout << "Aucun retard, aucune suspension.\n";
            }
            else
            {
                std::cout << std::format(
                    "Retard : {0} jour(s). Suspension : {0} jour(s), "
                    "jusqu'au {1}.\n",
                    retard, retour.plusJours(retard).texte());
            }
        }
        else if (choix == 5)
        {
            afficher(biblio, biblio.rechercher(
                texte("Titre, auteur ou cote : ")));
        }
        else if (choix == 6)
        {
            afficher(biblio, biblio.rechercher(""));
        }
        else
        {
            const bib::Date jour = lireDate();
            const auto retards = biblio.retards(jour);
            for (const bib::Emprunt& e : retards)
            {
                std::cout << std::format("{} | {} | echeance {} | {} jour(s)\n",
                    e.inventaire, e.usager, e.echeance().texte(),
                    e.joursDeRetard(jour));
            }
            if (retards.empty())
            {
                std::cout << "Aucun retard.\n";
            }
        }
    }
}

int main(int argc, char* argv[])
{
    std::filesystem::path campus{"donnees.csv"};
    std::filesystem::path donnees{"bibliotheque.csv"};

    for (int i = 1; i < argc; ++i)
    {
        const std::string option = argv[i];

        if (option == "--version")
        {
            std::cout << uin::version() << '\n';
            return EXIT_SUCCESS;
        }
        if (option == "--campus" && i + 1 < argc)
        {
            campus = argv[++i];
        }
        else if (option == "--donnees" && i + 1 < argc)
        {
            donnees = argv[++i];
        }
        else
        {
            std::cout << "uin-bibliotheque [--campus F] [--donnees F] "
                         "[--aide] [--version]\n";
            return option == "--aide" ? EXIT_SUCCESS : EXIT_FAILURE;
        }
    }

    try
    {
        const bib::Usagers usagers = usagersDuCampus(campus);
        bib::Bibliotheque biblio = std::filesystem::exists(donnees)
            ? bib::charger(donnees, usagers)
            : bib::Bibliotheque{};

        while (true)
        {
            std::cout << "\n1. Ajouter un ouvrage\n2. Ajouter un exemplaire\n"
                         "3. Emprunter\n4. Rendre\n5. Rechercher\n"
                         "6. Catalogue\n7. Retards\n8. Exporter (CSV)\n"
                         "0. Quitter\n";

            const int choix = uin::lireEntier("Choix : ", 0, 8);
            if (choix == 0)
            {
                break;
            }

            try
            {
                if (choix == 8)
                {
                    bib::exporterCatalogue(biblio, "catalogue.csv");
                    std::cout << "catalogue.csv cree.\n";
                }
                else
                {
                    executer(choix, biblio, usagers);
                    // Sauvegarde apres chaque operation reussie.
                    bib::sauvegarder(biblio, donnees);
                }
            }
            catch (const bib::ErreurBibliotheque& e)
            {
                std::cout << "Refuse : " << e.what() << '\n';
            }
            catch (const std::invalid_argument& e)
            {
                std::cout << "Refuse : " << e.what() << '\n';
            }
        }
    }
    catch (const uin::SaisieInterrompue& e)
    {
        std::cerr << '\n' << e.what() << '\n';
        return 2;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Erreur : " << e.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
