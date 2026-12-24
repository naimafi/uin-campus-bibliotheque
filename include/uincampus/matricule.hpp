#pragma once

#include <compare>
#include <format>
#include <iosfwd>
#include <string>
#include <string_view>

namespace uin
{
    // Matricule au format UIN-AAAA-NNN (ex. UIN-2026-001).
    class Matricule
    {
    public:
        class Generateur; // classe imbriquee

        static constexpr std::string_view prefixe = "UIN";
        static constexpr int numeroMax = 999;

        // Leve std::invalid_argument si le format est invalide.
        explicit Matricule(std::string texte);

        [[nodiscard]] static bool estValide(std::string_view texte);

        [[nodiscard]] const std::string& texte() const
        {
            return texte_;
        }

        [[nodiscard]] int annee() const;
        [[nodiscard]] int numero() const;

        friend auto operator<=>(const Matricule&, const Matricule&) = default;
        friend bool operator==(const Matricule&, const Matricule&) = default;

        friend bool operator==(const Matricule& m, std::string_view texte)
        {
            return m.texte_ == texte;
        }

        friend std::ostream& operator<<(std::ostream& flux, const Matricule& m);

    private:
        std::string texte_;
    };

    class Matricule::Generateur
    {
    public:
        explicit Generateur(int annee, int dernierNumero = 0);

        // Garantie forte. Leve CapaciteAtteinte si les numeros sont epuises.
        [[nodiscard]] Matricule suivant();

        // Avance la numerotation apres un matricule saisi a la main,
        // pour ne pas l'attribuer une deuxieme fois.
        void tenirCompte(const Matricule& matricule);

        [[nodiscard]] int annee() const
        {
            return annee_;
        }

        [[nodiscard]] int dernierNumero() const
        {
            return dernierNumero_;
        }

    private:
        int annee_;
        int dernierNumero_;
    };
}

template <>
struct std::formatter<uin::Matricule>
    : std::formatter<std::string_view>
{
    auto format(const uin::Matricule& m, std::format_context& ctx) const
    {
        return std::formatter<std::string_view>::format(m.texte(), ctx);
    }
};