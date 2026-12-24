#pragma once

#include <stdexcept>

namespace uin
{
    // Base de toutes les erreurs metier de UIN-Campus.
    class ErreurUIN : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    // Donnee en conflit avec une donnee existante (matricule, UE en double).
    class ConflitDonnees final : public ErreurUIN
    {
    public:
        using ErreurUIN::ErreurUIN;
    };

    // Capacite maximale atteinte (effectif, numeros de matricule).
    class CapaciteAtteinte final : public ErreurUIN
    {
    public:
        using ErreurUIN::ErreurUIN;
    };

    // L'entree standard a ete fermee pendant une saisie.
    class SaisieInterrompue final : public ErreurUIN
    {
    public:
        SaisieInterrompue()
            : ErreurUIN{"Saisie interrompue : fin de l'entree"}
        {
        }
    };

    // Fichier de donnees illisible, incoherent ou de version inconnue.
    class FormatInvalide final : public ErreurUIN
    {
    public:
        using ErreurUIN::ErreurUIN;
    };

    // Echec d'une operation sur un fichier.
    class ErreurFichier final : public ErreurUIN
    {
    public:
        using ErreurUIN::ErreurUIN;
    };
}