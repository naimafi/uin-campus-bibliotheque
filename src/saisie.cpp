#include "uincampus/saisie.hpp"
#include "uincampus/erreurs.hpp"

#include <algorithm>
#include <format>
#include <iostream>
#include <sstream>

namespace uin
{
    namespace
    {
        std::string lireLigne(std::string_view invitation)
        {
            std::cout << invitation;

            std::string ligne;

            if (!std::getline(std::cin, ligne))
            {
                throw SaisieInterrompue{};
            }

            return ligne;
        }
    }

    std::optional<int> versEntier(std::string_view texte)
    {
        std::istringstream flux{std::string{texte}};

        int valeur{};
        char reste{};

        if (!(flux >> valeur) || (flux >> reste))
        {
            return std::nullopt;
        }

        return valeur;
    }

    std::expected<double, std::string> versReel(std::string_view texte)
    {
        std::string copie{texte};
        std::ranges::replace(copie, ',', '.');

        std::istringstream flux{copie};

        double valeur{};
        char reste{};

        if (!(flux >> valeur) || (flux >> reste))
        {
            return std::unexpected(std::format(
                "\"{}\" n'est pas un nombre (ex. 12.5 ou 12,5)", texte
            ));
        }

        return valeur;
    }

    std::string lireTexte(std::string_view invitation)
    {
        return lireLigne(invitation);
    }

    std::string lireTexteNonVide(std::string_view invitation)
    {
        while (true)
        {
            std::string ligne = lireLigne(invitation);

            if (ligne.find_first_not_of(" \t") != std::string::npos)
            {
                return ligne;
            }

            std::cout << "Ce champ est obligatoire.\n";
        }
    }

    int lireEntier(
        std::string_view invitation,
        int minimum,
        int maximum
    )
    {
        while (true)
        {
            const std::optional<int> valeur =
                versEntier(lireLigne(invitation));

            if (valeur && *valeur >= minimum && *valeur <= maximum)
            {
                return *valeur;
            }

            std::cout << std::format(
                "Saisie invalide. Entrez un entier entre {} et {}.\n",
                minimum, maximum
            );
        }
    }

    Note lireNote(std::string_view invitation)
    {
        while (true)
        {
            const std::expected<Note, std::string> note =
                versReel(lireLigne(invitation)).and_then(Note::essayer);

            if (note)
            {
                return *note;
            }

            std::cout << note.error() << '\n';
        }
    }
}