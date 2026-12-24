#include "uincampus/bibliotheque/persistance.hpp"

#include <format>
#include <fstream>
#include <sstream>
#include <vector>

namespace uin::bibliotheque
{
    namespace
    {
        const std::string entete = "BIBLIOTHEQUE;1";

        void ecrire(const std::filesystem::path& chemin,
                    const std::string& contenu)
        {
            auto temporaire = chemin;
            temporaire += ".tmp";
            {
                std::ofstream flux{temporaire};
                flux << contenu;
                flux.close();
                if (!flux)
                {
                    throw ErreurBibliotheque{
                        "Ecriture impossible : " + chemin.string()};
                }
            }
            std::filesystem::rename(temporaire, chemin);
        }

        std::vector<std::string> decouper(const std::string& ligne)
        {
            std::vector<std::string> champs;
            std::istringstream flux{ligne};
            std::string champ;

            while (std::getline(flux, champ, ';'))
            {
                champs.push_back(champ);
            }
            if (!ligne.empty() && ligne.back() == ';')
            {
                champs.emplace_back();
            }
            return champs;
        }

        // Un fichier ecrit sous Windows garde un '\r' quand on le lit sous Linux.
        bool lireSansRetour(std::istream& flux, std::string& ligne)
        {
            if (!std::getline(flux, ligne))
            {
                return false;
            }
            if (!ligne.empty() && ligne.back() == '\r')
            {
                ligne.pop_back();
            }
            return true;
        }

        void lireLigne(const std::vector<std::string>& c,
                       Bibliotheque& biblio, const Usagers& usagers)
        {
            if (c.at(0) == "OUVRAGE" && c.size() == 6)
            {
                biblio.ajouterOuvrage(
                    {c[1], c[2], c[3], std::stoi(c[4]), c[5]});
            }
            else if (c.at(0) == "EXEMPLAIRE" && c.size() == 4)
            {
                const int etat = std::stoi(c[3]);
                if (etat != 0 && etat != 2 && etat != 3)
                {
                    throw ErreurBibliotheque{"Etat invalide"};
                }
                biblio.ajouterExemplaire(
                    {c[1], c[2], static_cast<Etat>(etat)});
            }
            else if (c.at(0) == "EMPRUNT" && c.size() == 5)
            {
                const auto usager = usagers.find(c[2]);
                if (usager == usagers.end())
                {
                    throw ErreurBibliotheque{"Usager inconnu : " + c[2]};
                }
                Emprunt e{c[1], c[2], usager->second, Date{c[3]}};
                if (!c[4].empty())
                {
                    e.retour = Date{c[4]};
                }
                biblio.restaurer(e);
            }
            else
            {
                throw ErreurBibliotheque{"Ligne inattendue"};
            }
        }
    }

    void sauvegarder(const Bibliotheque& biblio,
                     const std::filesystem::path& chemin)
    {
        std::string s = entete + "\n";

        for (const auto& [isbn, o] : biblio.ouvrages())
        {
            s += std::format("OUVRAGE;{};{};{};{};{}\n", isbn, o.titre(),
                             o.auteurs(), o.annee(), o.cote());
        }
        for (const auto& [numero, e] : biblio.exemplaires())
        {
            // "Emprunte" est deduit des prets au chargement.
            const Etat etat =
                e.etat() == Etat::Emprunte ? Etat::Disponible : e.etat();

            s += std::format("EXEMPLAIRE;{};{};{}\n", numero, e.isbn(),
                             static_cast<int>(etat));
        }
        for (const Emprunt& e : biblio.emprunts())
        {
            s += std::format("EMPRUNT;{};{};{};{}\n", e.inventaire, e.usager,
                             e.debut.texte(),
                             e.retour ? e.retour->texte() : "");
        }
        ecrire(chemin, s);
    }

    Bibliotheque charger(const std::filesystem::path& chemin,
                         const Usagers& usagers)
    {
        std::ifstream flux{chemin};
        std::string ligne;
        int numero{1};

        if (!lireSansRetour(flux, ligne) || ligne != entete)
        {
            throw ErreurBibliotheque{
                chemin.string() + " : fichier de bibliotheque non reconnu"};
        }

        Bibliotheque biblio;
        try
        {
            while (lireSansRetour(flux, ligne))
            {
                ++numero;
                if (!ligne.empty())
                {
                    lireLigne(decouper(ligne), biblio, usagers);
                }
            }
        }
        catch (const std::exception& e)
        {
            throw ErreurBibliotheque{std::format(
                "{}, ligne {} : {}", chemin.string(), numero, e.what())};
        }
        return biblio;
    }

    void exporterCatalogue(const Bibliotheque& biblio,
                           const std::filesystem::path& chemin)
    {
        std::string s = "\xEF\xBB\xBF" "ISBN;Titre;Auteurs;Annee;Cote;Disponibles\n";

        for (const auto& [isbn, o] : biblio.ouvrages())
        {
            s += std::format("{};{};{};{};{};{}\n", isbn, o.titre(),
                o.auteurs(), o.annee(), o.cote(), biblio.disponibles(isbn));
        }
        ecrire(chemin, s);
    }
}
