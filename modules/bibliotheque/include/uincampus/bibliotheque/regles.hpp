#pragma once

#include <memory>
#include <string>

namespace uin::bibliotheque
{
    enum class TypeUsager { Etudiant, Enseignant };

    // Classe abstraite : les droits d'emprunt d'un type d'usager.
    class RegleEmprunt
    {
    public:
        virtual ~RegleEmprunt() = default;
        [[nodiscard]] virtual int quota() const = 0;
        [[nodiscard]] virtual int dureeJours() const = 0;
    };

    // Etudiant : 3 ouvrages pendant 14 jours.
    class RegleEtudiant final : public RegleEmprunt
    {
    public:
        [[nodiscard]] int quota() const override { return 3; }
        [[nodiscard]] int dureeJours() const override { return 14; }
    };

    // Enseignant : 8 ouvrages pendant 30 jours.
    class RegleEnseignant final : public RegleEmprunt
    {
    public:
        [[nodiscard]] int quota() const override { return 8; }
        [[nodiscard]] int dureeJours() const override { return 30; }
    };

    [[nodiscard]] inline std::unique_ptr<RegleEmprunt> regleDe(TypeUsager type)
    {
        if (type == TypeUsager::Etudiant)
        {
            return std::make_unique<RegleEtudiant>();
        }
        return std::make_unique<RegleEnseignant>();
    }
}
