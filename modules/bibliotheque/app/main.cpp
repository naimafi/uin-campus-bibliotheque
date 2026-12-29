#include "uincampus/bibliotheque/persistance.hpp"
#include "uincampus/uincampus.hpp"

#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>

// La saisie cachee n'est pas la meme sous Windows et sous Linux.
#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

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

    // Retour et retards : on ne peut pas constater un jour qui n'est pas arrive.
    bib::Date lireDatePassee()
    {
        while (true)
        {
            const bib::Date date = lireDate();
            if (date <= bib::Date::aujourdHui())
            {
                return date;
            }
            std::cout << "Refuse : ce jour n'est pas encore arrive.\n";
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

    // L'utilisateur a tape 0 pour abandonner la saisie.
    struct Annulation
    {
    };

    // Repose la meme question tant que la reponse est refusee.
    template <typename Verification>
    std::string saisir(const std::string& invitation, Verification verification)
    {
        while (true)
        {
            const std::string s = uin::lireTexteNonVide(invitation);
            if (s == "0")
            {
                throw Annulation{};
            }
            try
            {
                verification(s);
                return s;
            }
            catch (const std::exception& e)
            {
                std::cout << "Refuse : " << e.what() << " (0 = annuler)\n";
            }
        }
    }

    void ajouterOuvrage(bib::Bibliotheque& biblio)
    {
        // Chaque champ est controle avec les regles de la classe Ouvrage.
        const std::string isbn = saisir("ISBN : ", [&](const std::string& s)
        {
            bib::Ouvrage{s, "x", "x", 2000, "x"};
            if (biblio.ouvrages().contains(s))
            {
                throw bib::ErreurBibliotheque{"ISBN deja present"};
            }
        });
        const std::string titre = saisir("Titre : ", [](const std::string& s)
        {
            bib::Ouvrage{"1", s, "x", 2000, "x"};
        });
        const std::string auteurs = saisir("Auteurs : ", [](const std::string& s)
        {
            bib::Ouvrage{"1", "x", s, 2000, "x"};
        });
        const int annee = uin::lireEntier("Annee : ", 1400, 2100);
        const std::string cote = saisir("Cote : ", [](const std::string& s)
        {
            bib::Ouvrage{"1", "x", "x", 2000, s};
        });

        biblio.ajouterOuvrage({isbn, titre, auteurs, annee, cote});
        std::cout << "Ouvrage ajoute.\n";
    }

    void ajouterExemplaire(bib::Bibliotheque& biblio)
    {
        const std::string numero = saisir("Numero d'inventaire : ",
            [&](const std::string& s)
        {
            bib::Exemplaire{s, "1"};
            if (biblio.exemplaires().contains(s))
            {
                throw bib::ErreurBibliotheque{"Numero deja utilise"};
            }
        });
        const std::string isbn = saisir("ISBN : ", [](const std::string& s)
        {
            bib::Ouvrage{s, "x", "x", 2000, "x"};
        });

        if (!biblio.ouvrages().contains(isbn))
        {
            std::cout << "Aucun livre avec l'ISBN " << isbn << ".\n";
            if (uin::lireTexteNonVide("L'ajouter maintenant ? (o/n) : ") == "o")
            {
                ajouterOuvrage(biblio);
                std::cout << "Refaites maintenant le choix 2.\n";
            }
            return;
        }
        biblio.ajouterExemplaire({numero, isbn});
        std::cout << "Exemplaire ajoute.\n";
    }

    // Numero d'un exemplaire disponible, a partir d'un inventaire ou d'un ISBN.
    std::string trouverExemplaire(const bib::Bibliotheque& biblio,
                                  const std::string& saisie)
    {
        const auto it = biblio.exemplaires().find(saisie);
        if (it != biblio.exemplaires().end())
        {
            return saisie;
        }
        for (const auto& [numero, e] : biblio.exemplaires())
        {
            if (e.isbn() == saisie && e.etat() == bib::Etat::Disponible)
            {
                return numero;
            }
        }
        throw bib::ErreurBibliotheque{"Aucun exemplaire disponible : " + saisie};
    }

    void emprunter(bib::Bibliotheque& biblio, const bib::Usagers& usagers)
    {
        const std::string id = saisir("Matricule ou ID enseignant : ",
            [&](const std::string& s)
        {
            if (!usagers.contains(s))
            {
                throw bib::ErreurBibliotheque{"Usager inconnu : " + s};
            }
        });
        const bib::TypeUsager type = usagers.at(id);
        const int quota = bib::regleDe(type)->quota();

        int enCours{0};
        for (const bib::Emprunt& e : biblio.emprunts())
        {
            if (e.usager == id && !e.retour)
            {
                ++enCours;
            }
        }
        if (enCours >= quota)
        {
            throw bib::ErreurBibliotheque{"Quota atteint pour " + id};
        }

        // La date d'emprunt est toujours celle du jour (pas de reservation).
        const bib::Date jour = bib::Date::aujourdHui();
        std::cout << "Date d'emprunt : " << jour << '\n';
        if (const auto fin = biblio.suspenduJusquau(id); fin && jour < *fin)
        {
            throw bib::ErreurBibliotheque{
                id + " est suspendu jusqu'au " + fin->texte()};
        }

        const int nombre = uin::lireEntier(
            std::format("Nombre de livres (1 a {}) : ", quota - enCours),
            1, quota - enCours);

        for (int i = 1; i <= nombre; ++i)
        {
            std::string numero;
            try
            {
                saisir(std::format("Livre {} (ISBN ou inventaire) : ", i),
                    [&](const std::string& s)
                {
                    numero = trouverExemplaire(biblio, s);
                    biblio.emprunter(numero, id, type, jour);
                });
            }
            catch (const Annulation&)
            {
                // Les livres deja saisis restent empruntes.
                break;
            }
            ++enCours;
            std::cout << std::format("  Exemplaire {} emprunte, a rendre le {}.\n",
                numero, biblio.emprunts().back().echeance().texte());
        }
        std::cout << std::format("Livres en cours : {}/{}\n", enCours, quota);
    }

    void rendre(bib::Bibliotheque& biblio)
    {
        const std::string numero = saisir("Numero d'inventaire : ",
            [&](const std::string& s)
        {
            const auto it = biblio.exemplaires().find(s);
            if (it == biblio.exemplaires().end() ||
                it->second.etat() != bib::Etat::Emprunte)
            {
                throw bib::ErreurBibliotheque{"Exemplaire non emprunte : " + s};
            }
        });

        const bib::Date retour = lireDatePassee();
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
                "Retard : {0} jour(s). Suspension : {0} jour(s), jusqu'au {1}.\n",
                retard, retour.plusJours(retard).texte());
        }
    }

    // Execute une operation du menu.
    void executer(int choix, bib::Bibliotheque& biblio,
                  const bib::Usagers& usagers)
    {
        if (choix == 1)
        {
            ajouterOuvrage(biblio);
        }
        else if (choix == 2)
        {
            ajouterExemplaire(biblio);
        }
        else if (choix == 3)
        {
            emprunter(biblio, usagers);
        }
        else if (choix == 4)
        {
            rendre(biblio);
        }
        else if (choix == 5)
        {
            afficher(biblio, biblio.rechercher(
                uin::lireTexteNonVide("Titre, auteur ou cote : ")));
        }
        else if (choix == 6)
        {
            afficher(biblio, biblio.rechercher(""));
        }
        else
        {
            const bib::Date jour = lireDatePassee();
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

namespace
{
    // Lit un mot de passe sans rien afficher.
    std::string lireMotDePasse(const std::string& invitation)
    {
        std::cout << invitation << std::flush;
        std::string mot;

#ifdef _WIN32
        while (true)
        {
            const int c = _getch();
            if (c == '\r' || c == '\n')
            {
                break;
            }
            if (c == 3 || c == 26 || c == EOF) // Ctrl+C, Ctrl+Z
            {
                throw uin::SaisieInterrompue{};
            }
            if (c == 0 || c == 224) // touches speciales (fleches...)
            {
                _getch();
            }
            else if (c == '\b')
            {
                if (!mot.empty())
                {
                    mot.pop_back();
                }
            }
            else
            {
                mot += static_cast<char>(c);
            }
        }
#else
        termios ancien{};
        const bool terminal = tcgetattr(STDIN_FILENO, &ancien) == 0;
        if (terminal)
        {
            termios cache = ancien;
            cache.c_lflag &= ~static_cast<tcflag_t>(ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &cache);
        }
        const bool lu = static_cast<bool>(std::getline(std::cin, mot));
        if (terminal)
        {
            tcsetattr(STDIN_FILENO, TCSANOW, &ancien);
        }
        if (!lu)
        {
            throw uin::SaisieInterrompue{};
        }
#endif
        std::cout << '\n';
        return mot;
    }

    // On garde une empreinte du mot de passe, pas le mot de passe lui-meme.
    // Protection simple (FNV-1a), pas une securite professionnelle.
    std::string empreinte(const std::string& mot)
    {
        unsigned long long h{14695981039346656037ULL};
        for (unsigned char c : "uin-bibliotheque:" + mot)
        {
            h ^= c;
            h *= 1099511628211ULL;
        }
        return std::to_string(h);
    }

    // Cree le mot de passe la premiere fois, puis le demande (3 essais).
    bool verifierAcces()
    {
        const std::filesystem::path fichier{"motdepasse.txt"};

        if (!std::filesystem::exists(fichier))
        {
            std::cout << "Premiere utilisation : choisissez un mot de passe.\n";
            while (true)
            {
                const std::string premier =
                    lireMotDePasse("Nouveau mot de passe (4 caracteres min.) : ");
                if (premier.size() < 4)
                {
                    std::cout << "Trop court.\n";
                    continue;
                }
                if (lireMotDePasse("Confirmez : ") != premier)
                {
                    std::cout << "Les deux saisies sont differentes.\n";
                    continue;
                }
                std::ofstream flux{fichier};
                flux << empreinte(premier) << '\n';
                flux.close();
                if (!flux)
                {
                    throw bib::ErreurBibliotheque{"Ecriture impossible"};
                }
                return true;
            }
        }

        std::ifstream flux{fichier};
        std::string attendu;
        flux >> attendu;

        for (int essai = 1; essai <= 3; ++essai)
        {
            if (empreinte(lireMotDePasse("Mot de passe : ")) == attendu)
            {
                return true;
            }
            std::cout << "Mot de passe incorrect (" << essai << "/3).\n";
        }
        return false;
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
        if (!verifierAcces())
        {
            std::cerr << "Acces refuse.\n";
            return EXIT_FAILURE;
        }

        bib::Usagers usagers = usagersDuCampus(campus);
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
            catch (const Annulation&)
            {
                std::cout << "Operation annulee.\n";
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
