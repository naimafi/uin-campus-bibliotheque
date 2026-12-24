#include "uincampus/persistence.hpp"
#include "uincampus/erreurs.hpp"
#include "uincampus/evaluation.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <format>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

// Fichier de donnees : une ligne par objet, champs separes par ';'.
// Le premier champ indique le type de la ligne.
namespace uin
{
    namespace
    {
        namespace fs = std::filesystem;

        constexpr std::string_view identifiantFormat = "UINCAMPUS";

        using Champs = std::vector<std::string>;

        // ---------- Ecriture ----------

        void ecrireFichier(const fs::path& chemin, std::string_view contenu)
        {
            fs::path temporaire = chemin;
            temporaire += ".tmp";

            {
                std::ofstream flux{temporaire, std::ios::binary};

                if (!flux)
                {
                    throw ErreurFichier{std::format(
                        "Impossible de creer {}", temporaire.string()
                    )};
                }

                flux << contenu;
                flux.close();

                if (!flux)
                {
                    throw ErreurFichier{std::format(
                        "Echec de l'ecriture de {}", temporaire.string()
                    )};
                }
            }

            std::error_code ec;
            fs::rename(temporaire, chemin, ec);

            if (ec)
            {
                fs::remove(temporaire, ec);

                throw ErreurFichier{std::format(
                    "Impossible de remplacer {}", chemin.string()
                )};
            }
        }

        std::string_view versTexte(TypeEvaluation type)
        {
            switch (type)
            {
                case TypeEvaluation::ExamenSeul:
                    return "examen-seul";

                case TypeEvaluation::ControleContinuEtExamen:
                    return "controle-continu-examen";

                case TypeEvaluation::MoyenneDesDevoirs:
                    return "moyenne-devoirs";
            }

            return "inconnu";
        }

        TypeEvaluation typeDepuisTexte(std::string_view texte)
        {
            if (texte == "examen-seul")
            {
                return TypeEvaluation::ExamenSeul;
            }

            if (texte == "controle-continu-examen")
            {
                return TypeEvaluation::ControleContinuEtExamen;
            }

            if (texte == "moyenne-devoirs")
            {
                return TypeEvaluation::MoyenneDesDevoirs;
            }

            throw FormatInvalide{std::format(
                "Mode d'evaluation inconnu : {}", texte
            )};
        }

        // ---------- Outils CSV ----------

        std::string champCsv(std::string_view texte)
        {
            if (texte.find_first_of(";\"\r\n") == std::string_view::npos)
            {
                return std::string{texte};
            }

            std::string resultat{"\""};

            for (char c : texte)
            {
                if (c == '"')
                {
                    resultat += '"';
                }

                resultat += c;
            }

            resultat += '"';

            return resultat;
        }

        std::string reelCsv(double valeur)
        {
            std::string texte = std::format("{:.2f}", valeur);
            std::ranges::replace(texte, '.', ',');
            return texte;
        }

        // Decoupe une ligne en tenant compte des guillemets.
        Champs decouper(std::string_view ligne)
        {
            Champs champs(1);
            bool entreGuillemets{false};

            for (std::size_t i = 0; i < ligne.size(); ++i)
            {
                const char c = ligne[i];

                if (entreGuillemets)
                {
                    if (c != '"')
                    {
                        champs.back() += c;
                    }
                    else if (i + 1 < ligne.size() && ligne[i + 1] == '"')
                    {
                        champs.back() += '"';
                        ++i;
                    }
                    else
                    {
                        entreGuillemets = false;
                    }
                }
                else if (c == '"')
                {
                    entreGuillemets = true;
                }
                else if (c == ';')
                {
                    champs.emplace_back();
                }
                else
                {
                    champs.back() += c;
                }
            }

            if (entreGuillemets)
            {
                throw FormatInvalide{"guillemet non ferme"};
            }

            return champs;
        }

        template <typename T>
        T nombre(const std::string& texte)
        {
            T valeur{};
            const char* fin = texte.data() + texte.size();
            const auto [ptr, ec] = std::from_chars(texte.data(), fin, valeur);

            if (ec != std::errc{} || ptr != fin)
            {
                throw FormatInvalide{
                    std::format("nombre invalide : \"{}\"", texte)
                };
            }

            return valeur;
        }

        void verifierTaille(const Champs& champs, std::size_t attendue)
        {
            if (champs.size() != attendue)
            {
                throw FormatInvalide{std::format(
                    "ligne {} : {} champs au lieu de {}",
                    champs.front(), champs.size(), attendue
                )};
            }
        }

        // ---------- Lecture ----------

        // Objets en cours de construction pendant la lecture.
        struct Lecture
        {
            std::optional<Semestre> semestre;
            std::optional<Promotion> promotion;
            std::optional<Etudiant> etudiant;
            std::optional<Enseignant> responsable;
            std::optional<Administratif> agent;
            std::optional<Matricule::Generateur> generateur;

            // Inscrit l'etudiant dont on vient de lire les notes.
            void terminerEtudiant()
            {
                if (etudiant)
                {
                    promotion->inscrire(std::move(*etudiant));
                    etudiant.reset();
                }
            }
        };

        void lireUE(const Champs& c, Lecture& lecture)
        {
            verifierTaille(c, 7);

            ParametresEvaluation p{.type = typeDepuisTexte(c[5])};

            if (p.type == TypeEvaluation::ControleContinuEtExamen)
            {
                p.poidsControleContinu = nombre<double>(c[6]);
            }

            if (p.type == TypeEvaluation::MoyenneDesDevoirs)
            {
                p.nombreDevoirs = nombre<int>(c[6]);
            }

            lecture.semestre.value().ajouterUE(UE{
                c[1],
                c[2],
                nombre<int>(c[3]),
                nombre<double>(c[4]),
                creerModeEvaluation(p)
            });
        }

        void lireLigne(const Champs& c, Lecture& lecture)
        {
            const std::string& type = c.front();

            if (type == "SEMESTRE")
            {
                verifierTaille(c, 2);
                lecture.semestre.emplace(c[1]);
            }
            else if (type == "UE" && lecture.semestre)
            {
                lireUE(c, lecture);
            }
            else if (type == "PROMOTION")
            {
                verifierTaille(c, 2);
                lecture.promotion.emplace(c[1]);
            }
            else if (type == "ETUDIANT" && lecture.promotion)
            {
                verifierTaille(c, 4);
                lecture.terminerEtudiant();
                lecture.etudiant.emplace(Identite{
                    .matricule = Matricule{c[1]},
                    .nom = c[2],
                    .prenom = c[3]
                });
            }
            else if (type == "NOTE" && lecture.etudiant && lecture.semestre)
            {
                verifierTaille(c, 3);
                auto ue = lecture.semestre->chercher(c[1]);

                if (!ue)
                {
                    throw FormatInvalide{
                        std::format("UE inconnue : {}", c[1])
                    };
                }

                lecture.etudiant->enregistrerResultat(
                    std::move(ue),
                    Note{nombre<double>(c[2])}
                );
            }
            else if (type == "RESPONSABLE")
            {
                verifierTaille(c, 5);
                const int grade = nombre<int>(c[3]);

                if (grade < 0 ||
                    grade > std::to_underlying(Grade::Professeur))
                {
                    throw FormatInvalide{
                        std::format("Grade inconnu : {}", grade)
                    };
                }

                lecture.responsable.emplace(
                    EtatCivil{.nom = c[1], .prenom = c[2]},
                    static_cast<Grade>(grade),
                    c[4]
                );
            }
            else if (type == "AGENT")
            {
                verifierTaille(c, 5);
                lecture.agent.emplace(
                    EtatCivil{.nom = c[1], .prenom = c[2]},
                    c[3],
                    c[4]
                );
            }
            else if (type == "GENERATEUR")
            {
                verifierTaille(c, 3);
                lecture.generateur.emplace(
                    nombre<int>(c[1]),
                    nombre<int>(c[2])
                );
            }
            else
            {
                throw FormatInvalide{
                    std::format("ligne inattendue : {}", type)
                };
            }
        }
    }

    // ---------- Interface publique ----------

    void sauvegarder(
        const DonneesUIN& donnees,
        const std::filesystem::path& chemin
    )
    {
        std::string contenu = std::format(
            "{};{}\n", identifiantFormat, versionFormat
        );

        contenu += std::format(
            "SEMESTRE;{}\n", champCsv(donnees.semestre.libelle())
        );

        for (const auto& ue : donnees.semestre.ues())
        {
            const ParametresEvaluation p = ue->evaluation().parametres();

            const std::string parametre =
                p.type == TypeEvaluation::ControleContinuEtExamen
                    ? std::format("{}", p.poidsControleContinu)
                    : std::format("{}", p.nombreDevoirs);

            contenu += std::format(
                "UE;{};{};{};{};{};{}\n",
                champCsv(ue->code()),
                champCsv(ue->intitule()),
                ue->credits(),
                ue->coefficient(),
                versTexte(p.type),
                parametre
            );
        }

        contenu += std::format(
            "PROMOTION;{}\n", champCsv(donnees.promotion.nom())
        );

        for (const Etudiant& e : donnees.promotion.etudiants())
        {
            contenu += std::format(
                "ETUDIANT;{};{};{}\n",
                champCsv(e.matricule().texte()),
                champCsv(e.nom()),
                champCsv(e.prenom())
            );

            for (const auto& [ue, note] : e.resultats())
            {
                contenu += std::format(
                    "NOTE;{};{}\n", champCsv(ue->code()), note.valeur()
                );
            }
        }

        const Enseignant& r = donnees.responsable;

        contenu += std::format(
            "RESPONSABLE;{};{};{};{}\n",
            champCsv(r.nom()),
            champCsv(r.prenom()),
            std::to_underlying(r.grade()),
            champCsv(r.specialite())
        );

        const Administratif& a = donnees.agent;

        contenu += std::format(
            "AGENT;{};{};{};{}\n",
            champCsv(a.nom()),
            champCsv(a.prenom()),
            champCsv(a.service()),
            champCsv(a.fonction())
        );

        contenu += std::format(
            "GENERATEUR;{};{}\n",
            donnees.generateur.annee(),
            donnees.generateur.dernierNumero()
        );

        ecrireFichier(chemin, contenu);
    }

    DonneesUIN charger(const std::filesystem::path& chemin)
    {
        std::ifstream flux{chemin};

        if (!flux)
        {
            throw FormatInvalide{std::format(
                "Impossible d'ouvrir {}", chemin.string()
            )};
        }

        Lecture lecture;
        std::string ligne;
        int numero{0};

        try
        {
            while (std::getline(flux, ligne))
            {
                ++numero;

                if (!ligne.empty() && ligne.back() == '\r')
                {
                    ligne.pop_back();
                }

                if (numero == 1)
                {
                    if (ligne != std::format(
                            "{};{}", identifiantFormat, versionFormat))
                    {
                        throw FormatInvalide{
                            "ce n'est pas un fichier UIN-Campus (version 1)"
                        };
                    }
                }
                else if (!ligne.empty())
                {
                    lireLigne(decouper(ligne), lecture);
                }
            }

            lecture.terminerEtudiant();
        }
        catch (const std::exception& e)
        {
            throw FormatInvalide{std::format(
                "{}, ligne {} : {}", chemin.string(), numero, e.what()
            )};
        }

        if (!lecture.semestre || !lecture.promotion || !lecture.responsable ||
            !lecture.agent || !lecture.generateur)
        {
            throw FormatInvalide{std::format(
                "{} : fichier incomplet", chemin.string()
            )};
        }

        const Matricule::Generateur& generateur = *lecture.generateur;

        const bool incoherent = std::ranges::any_of(
            lecture.promotion->etudiants(),
            [&generateur](const Etudiant& e)
            {
                return e.matricule().annee() == generateur.annee()
                    && e.matricule().numero() > generateur.dernierNumero();
            }
        );

        if (incoherent)
        {
            throw FormatInvalide{
                "Generateur de matricules en retard sur les etudiants"
            };
        }

        return DonneesUIN{
            .semestre = std::move(*lecture.semestre),
            .promotion = std::move(*lecture.promotion),
            .responsable = std::move(*lecture.responsable),
            .agent = std::move(*lecture.agent),
            .generateur = generateur
        };
    }

    void exporterNotesCsv(
        const Promotion& promotion,
        const std::filesystem::path& chemin
    )
    {
        std::string contenu{"\xEF\xBB\xBF"};
        contenu += "matricule;nom;prenom;ue;note\n";

        for (const Etudiant& e : promotion.etudiants())
        {
            for (const auto& [ue, note] : e.resultats())
            {
                contenu += std::format(
                    "{};{};{};{};{}\n",
                    champCsv(e.matricule().texte()),
                    champCsv(e.nom()),
                    champCsv(e.prenom()),
                    champCsv(ue->code()),
                    reelCsv(note.valeur())
                );
            }
        }

        ecrireFichier(chemin, contenu);
    }
}
