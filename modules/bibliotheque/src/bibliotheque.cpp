#include "uincampus/bibliotheque/bibliotheque.hpp"

#include <algorithm>
#include <iterator>

namespace uin::bibliotheque
{
    void Bibliotheque::ajouterOuvrage(const Ouvrage& ouvrage)
    {
        if (!ouvrages_.try_emplace(ouvrage.isbn(), ouvrage).second)
        {
            throw ErreurBibliotheque{"ISBN deja present : " + ouvrage.isbn()};
        }
    }

    void Bibliotheque::ajouterExemplaire(const Exemplaire& e)
    {
        if (!ouvrages_.contains(e.isbn()))
        {
            throw ErreurBibliotheque{"Ouvrage inconnu : " + e.isbn()};
        }
        if (!exemplaires_.try_emplace(e.inventaire(), e).second)
        {
            throw ErreurBibliotheque{
                "Numero d'inventaire deja utilise : " + e.inventaire()};
        }
    }

    void Bibliotheque::emprunter(const std::string& inventaire,
        const std::string& usager, TypeUsager type, const Date& jour)
    {
        const auto it = exemplaires_.find(inventaire);

        if (it == exemplaires_.end() || it->second.etat() != Etat::Disponible)
        {
            throw ErreurBibliotheque{
                "Exemplaire inconnu ou indisponible : " + inventaire};
        }

        const auto enCours = std::ranges::count_if(emprunts_,
            [&](const Emprunt& e) { return e.usager == usager && !e.retour; });

        if (enCours >= regleDe(type)->quota())
        {
            throw ErreurBibliotheque{"Quota atteint pour " + usager};
        }

        // Un usager ne peut pas avoir deux copies du meme livre.
        for (const Emprunt& e : emprunts_)
        {
            if (e.usager == usager && !e.retour &&
                exemplaires_.at(e.inventaire).isbn() == it->second.isbn())
            {
                throw ErreurBibliotheque{
                    usager + " a deja un exemplaire de ce livre"};
            }
        }

        if (const auto fin = suspenduJusquau(usager); fin && jour < *fin)
        {
            throw ErreurBibliotheque{
                usager + " est suspendu jusqu'au " + fin->texte()};
        }

        emprunts_.push_back({inventaire, usager, type, jour});
        it->second.changerEtat(Etat::Emprunte);
    }

    int Bibliotheque::rendre(const std::string& inventaire, const Date& jour)
    {
        const auto it = std::ranges::find_if(emprunts_, [&](const Emprunt& e)
        {
            return e.inventaire == inventaire && !e.retour;
        });

        if (it == emprunts_.end())
        {
            throw ErreurBibliotheque{
                "Cet exemplaire n'est pas emprunte : " + inventaire};
        }
        if (jour < it->debut)
        {
            throw ErreurBibliotheque{"Retour anterieur a l'emprunt"};
        }

        it->retour = jour;
        exemplaires_.at(inventaire).changerEtat(Etat::Disponible);
        return it->joursDeRetard(jour);
    }

    void Bibliotheque::restaurer(const Emprunt& emprunt)
    {
        const auto it = exemplaires_.find(emprunt.inventaire);

        if (it == exemplaires_.end())
        {
            throw ErreurBibliotheque{
                "Exemplaire inconnu : " + emprunt.inventaire};
        }
        if (emprunt.retour && *emprunt.retour < emprunt.debut)
        {
            throw ErreurBibliotheque{"Retour anterieur a l'emprunt"};
        }
        if (!emprunt.retour && it->second.etat() != Etat::Disponible)
        {
            throw ErreurBibliotheque{
                "Pret en cours impossible : " + emprunt.inventaire};
        }

        emprunts_.push_back(emprunt);

        if (!emprunt.retour)
        {
            it->second.changerEtat(Etat::Emprunte);
        }
    }

    std::vector<const Ouvrage*> Bibliotheque::rechercher(
        const std::string& texte) const
    {
        std::vector<const Ouvrage*> trouves;

        for (const auto& [isbn, ouvrage] : ouvrages_)
        {
            if (ouvrage.correspond(texte))
            {
                trouves.push_back(&ouvrage);
            }
        }
        return trouves;
    }

    std::vector<Emprunt> Bibliotheque::retards(const Date& jour) const
    {
        std::vector<Emprunt> resultat;

        std::ranges::copy_if(emprunts_, std::back_inserter(resultat),
            [&](const Emprunt& e)
            {
                return !e.retour && e.joursDeRetard(jour) > 0;
            });
        return resultat;
    }

    std::optional<Date> Bibliotheque::suspenduJusquau(
        const std::string& usager) const
    {
        std::optional<Date> fin;

        for (const Emprunt& e : emprunts_)
        {
            if (e.usager != usager || !e.retour)
            {
                continue;
            }

            const int jours = e.joursDeRetard(*e.retour);

            if (jours > 0)
            {
                const Date candidate = e.retour->plusJours(jours);

                if (!fin || *fin < candidate)
                {
                    fin = candidate;
                }
            }
        }
        return fin;
    }

    int Bibliotheque::disponibles(const std::string& isbn) const
    {
        return static_cast<int>(std::ranges::count_if(exemplaires_,
            [&](const auto& paire)
            {
                return paire.second.isbn() == isbn
                    && paire.second.etat() == Etat::Disponible;
            }));
    }
}
