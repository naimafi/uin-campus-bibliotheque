#include "uincampus/bibliotheque/ouvrage.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace uin::bibliotheque
{
    namespace
    {
        // Vrai si chaque caractere est une lettre, un des signes permis,
        // ou (si chiffres vaut true) un chiffre. Les accents sont acceptes.
        bool seulement(const std::string& texte, const std::string& signes,
                       bool chiffres)
        {
            return std::ranges::all_of(texte, [&](unsigned char c)
            {
                return std::isalpha(c) || c >= 128
                    || (chiffres && std::isdigit(c))
                    || signes.find(static_cast<char>(c)) != std::string::npos;
            });
        }

        std::string minuscules(std::string texte)
        {
            std::ranges::transform(texte, texte.begin(), [](unsigned char c)
            {
                return static_cast<char>(std::tolower(c));
            });
            return texte;
        }
    }

    void verifierTexte(const std::string& texte, const std::string& champ)
    {
        if (texte.find_first_not_of(" \t") == std::string::npos ||
            texte.find_first_of(";\r\n") != std::string::npos)
        {
            throw std::invalid_argument(
                champ + " : obligatoire et sans point-virgule");
        }
    }

    Ouvrage::Ouvrage(std::string isbn, std::string titre, std::string auteurs,
                     int annee, std::string cote)
        : isbn_{std::move(isbn)}, titre_{std::move(titre)},
          auteurs_{std::move(auteurs)}, annee_{annee}, cote_{std::move(cote)}
    {
        verifierTexte(isbn_, "ISBN");
        verifierTexte(titre_, "Titre");
        verifierTexte(auteurs_, "Auteurs");
        verifierTexte(cote_, "Cote");

        if (isbn_.find_first_not_of("0123456789-X ") != std::string::npos)
        {
            throw std::invalid_argument("ISBN : chiffres et tirets seulement");
        }
        if (!seulement(auteurs_, " -'.,", false))
        {
            throw std::invalid_argument("Auteurs : pas de chiffres ni de symboles");
        }
        if (!seulement(cote_, " -./", true))
        {
            throw std::invalid_argument("Cote : lettres, chiffres, - . / seulement");
        }

        if (annee_ < 1400 || annee_ > 2100)
        {
            throw std::invalid_argument("Annee hors limites");
        }
    }

    bool Ouvrage::correspond(const std::string& recherche) const
    {
        const std::string r = minuscules(recherche);

        return minuscules(titre_).contains(r)
            || minuscules(auteurs_).contains(r)
            || minuscules(cote_).contains(r);
    }

    std::string libelle(Etat etat)
    {
        switch (etat)
        {
            case Etat::Disponible: return "disponible";
            case Etat::Emprunte: return "emprunte";
            case Etat::Perdu: return "perdu";
            case Etat::EnReparation: return "en reparation";
        }
        return "inconnu";
    }

    Exemplaire::Exemplaire(std::string inventaire, std::string isbn, Etat etat)
        : inventaire_{std::move(inventaire)}, isbn_{std::move(isbn)}, etat_{etat}
    {
        verifierTexte(inventaire_, "Numero d'inventaire");
        verifierTexte(isbn_, "ISBN");
    }
}
