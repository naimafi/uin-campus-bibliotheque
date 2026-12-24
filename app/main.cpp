#include "uincampus/uincampus.hpp"

#include <cstdlib>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
    enum class Suite
    {
        Continuer,
        Terminer,
        Erreur
    };

    struct Options
    {
        Suite suite{Suite::Continuer};
        std::optional<std::filesystem::path> donnees;
        std::optional<std::filesystem::path> exportCsv;
    };

    void afficherAide()
    {
        std::cout
            << "Usage : uin-campus [--version] [--aide]\n"
            << "        [--donnees FICHIER.json] [--export-csv FICHIER.csv]\n"
            << "  --donnees     charge le fichier s'il existe, sinon saisie ;\n"
            << "                sauvegarde dans ce fichier a la fin\n"
            << "  --export-csv  exporte les notes pour un tableur\n";
    }

    [[nodiscard]] Options traiterOptions(std::span<char*> arguments)
    {
        Options options;

        for (std::size_t i = 1; i < arguments.size(); ++i)
        {
            const std::string_view option = arguments[i];

            if (option == "--version")
            {
                std::cout << uin::version() << '\n';
                options.suite = Suite::Terminer;
                return options;
            }

            if (option == "--aide")
            {
                afficherAide();
                options.suite = Suite::Terminer;
                return options;
            }

            if (option == "--donnees" || option == "--export-csv")
            {
                if (i + 1 >= arguments.size())
                {
                    std::cerr << std::format(
                        "L'option {} attend un chemin de fichier\n", option
                    );
                    options.suite = Suite::Erreur;
                    return options;
                }

                std::filesystem::path chemin{arguments[++i]};

                (option == "--donnees" ? options.donnees : options.exportCsv) =
                    std::move(chemin);

                continue;
            }

            std::cerr << std::format("Option inconnue : {}\n", option);
            afficherAide();
            options.suite = Suite::Erreur;
            return options;
        }

        return options;
    }

    // Lecture d'un caractere UTF-8.
    [[nodiscard]] bool lireCodePoint(
        const std::string& texte,
        std::size_t& position,
        unsigned int& code
    )
    {
        if (position >= texte.size())
        {
            return false;
        }

        const auto premier =
            static_cast<unsigned char>(texte[position]);

        std::size_t longueur = 0;

        if (premier < 0x80)
        {
            code = premier;
            longueur = 1;
        }
        else if ((premier & 0xE0) == 0xC0)
        {
            code = premier & 0x1F;
            longueur = 2;
        }
        else if ((premier & 0xF0) == 0xE0)
        {
            code = premier & 0x0F;
            longueur = 3;
        }
        else if ((premier & 0xF8) == 0xF0)
        {
            code = premier & 0x07;
            longueur = 4;
        }
        else
        {
            return false;
        }

        if (position + longueur > texte.size())
        {
            return false;
        }

        for (std::size_t i = 1; i < longueur; ++i)
        {
            const auto octet =
                static_cast<unsigned char>(texte[position + i]);

            if ((octet & 0xC0) != 0x80)
            {
                return false;
            }

            code = (code << 6) | (octet & 0x3F);
        }

        position += longueur;

        return true;
    }

    // Verification des lettres.
    [[nodiscard]] bool estLettre(unsigned int c)
    {
        if (c == 0x00D7 || c == 0x00F7)
        {
            return false;
        }

        return
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= 0x00C0 && c <= 0x02AF) ||
            (c >= 0x1E00 && c <= 0x1EFF);
    }

    // Verification du nom et du prenom.
    [[nodiscard]] bool nomValide(const std::string& valeur)
    {
        bool contientLettre = false;
        std::size_t position = 0;

        while (position < valeur.size())
        {
            unsigned int c{};

            if (!lireCodePoint(valeur, position, c))
            {
                return false;
            }

            if (estLettre(c))
            {
                contientLettre = true;
                continue;
            }

            if (c == ' ' || c == '-' || c == '\'')
            {
                continue;
            }

            return false;
        }

        return contientLettre;
    }

    // Verification de la specialite.
    // Lettres et chiffres autorises, avec au moins une lettre.
    [[nodiscard]] bool specialiteValide(const std::string& valeur)
    {
        bool contientLettre = false;
        std::size_t position = 0;

        while (position < valeur.size())
        {
            unsigned int c{};

            if (!lireCodePoint(valeur, position, c))
            {
                return false;
            }

            if (estLettre(c))
            {
                contientLettre = true;
                continue;
            }

            if ((c >= '0' && c <= '9') ||
                c == ' ' || c == '+' || c == '-' ||
                c == '\'')
            {
                continue;
            }

            return false;
        }

        return contientLettre;
    }

    // Verification de la fonction administrative.
    // Meme regle que les noms : aucun chiffre.
    [[nodiscard]] bool fonctionValide(const std::string& valeur)
    {
        return nomValide(valeur);
    }

    // Saisie d'un nom ou prenom valide.
    [[nodiscard]] std::string saisirNom(std::string_view message)
    {
        while (true)
        {
            std::string valeur =
                uin::lireTexteNonVide(message);

            if (nomValide(valeur))
            {
                return valeur;
            }

            std::cout
                << "Erreur : utilisez uniquement des lettres, "
                << "des espaces, des tirets ou des apostrophes.\n";
        }
    }

    // Saisie d'une specialite valide.
    [[nodiscard]] std::string saisirSpecialite(
        std::string_view message
    )
    {
        while (true)
        {
            std::string valeur =
                uin::lireTexteNonVide(message);

            if (specialiteValide(valeur))
            {
                return valeur;
            }

            std::cout
                << "Erreur : la specialite doit contenir au moins "
                << "une lettre. Lettres, chiffres, espaces, "
                << "+ et - autorises.\n";
        }
    }

    // Saisie d'une fonction valide.
    [[nodiscard]] std::string saisirFonction(
        std::string_view message
    )
    {
        while (true)
        {
            std::string valeur =
                uin::lireTexteNonVide(message);

            if (fonctionValide(valeur))
            {
                return valeur;
            }

            std::cout
                << "Erreur : la fonction ne doit contenir "
                << "aucun chiffre ni symbole interdit.\n";
        }
    }

    // Saisie de l'etat civil.
    [[nodiscard]] uin::EtatCivil saisirEtatCivil()
    {
        return {
            .nom = saisirNom(" Nom : "),
            .prenom = saisirNom(" Prenom : ")
        };
    }

    // Choix du mode d'evaluation.
    [[nodiscard]] std::unique_ptr<uin::ModeEvaluation>
    saisirModeEvaluation()
    {
        std::cout
            << "\nMode d'evaluation :\n"
            << "1. Examen seul\n"
            << "2. Controle continu + examen\n"
            << "3. Moyenne de devoirs\n";

        uin::ParametresEvaluation p;

        switch (uin::lireEntier(" Choix (1 a 3) : ", 1, 3))
        {
            case 1:
                p.type = uin::TypeEvaluation::ExamenSeul;
                break;

            case 2:
                p.type = uin::TypeEvaluation::ControleContinuEtExamen;
                p.poidsControleContinu = uin::lireEntier(
                    " Poids du controle continu en % (10 a 90) : ", 10, 90
                ) / 100.0;
                break;

            default:
                p.type = uin::TypeEvaluation::MoyenneDesDevoirs;
                p.nombreDevoirs = uin::lireEntier(
                    " Nombre de devoirs (2 a 10) : ", 2, 10
                );
                break;
        }

        return uin::creerModeEvaluation(p);
    }

    // Saisie d'une UE.
    [[nodiscard]] uin::UE saisirUE(int numero)
    {
        std::cout << std::format("\nUE {}\n", numero);

        std::string code =
            uin::lireTexteNonVide(" Code : ");

        std::string intitule =
            uin::lireTexteNonVide(" Intitule : ");

        const int credits =
            uin::lireEntier(
                " Credits (1 a 30) : ",
                1,
                30
            );

        const int coefficient =
            uin::lireEntier(
                " Coefficient (1 a 10, 0 = egal aux credits) : ",
                0,
                10
            );

        auto evaluation = saisirModeEvaluation();

        return uin::UE{
            std::move(code),
            std::move(intitule),
            credits,
            static_cast<double>(coefficient == 0 ? credits : coefficient),
            std::move(evaluation)
        };
    }

    // Saisie des notes et calcul de la note finale.
    [[nodiscard]] uin::Note saisirNoteFinale(const uin::UE& ue)
    {
        const uin::ModeEvaluation& evaluation = ue.evaluation();

        std::vector<uin::Note> epreuves;
        epreuves.reserve(evaluation.nombreEpreuves());

        for (std::size_t k = 0; k < evaluation.nombreEpreuves(); ++k)
        {
            const std::string invitation = std::format(
                " {} - {} : ",
                ue.code(),
                evaluation.libelleEpreuve(k)
            );

            epreuves.emplace_back(uin::lireNote(invitation));
        }

        return ue.noteFinale(epreuves);
    }

    // Matricule saisi ou attribue automatiquement.
    [[nodiscard]] uin::Matricule saisirMatricule(
        uin::Matricule::Generateur& generateur
    )
    {
        while (true)
        {
            const std::string saisie = uin::lireTexte(
                " Matricule (Entree = attribution automatique) : "
            );

            if (saisie.empty())
            {
                uin::Matricule attribue = generateur.suivant();
                std::cout << std::format(
                    " -> matricule attribue : {}\n", attribue
                );
                return attribue;
            }

            if (uin::Matricule::estValide(saisie))
            {
                return uin::Matricule{saisie};
            }

            std::cout << std::format(
                " Format attendu : {0}-AAAA-NNN (ex. {0}-2026-001)\n",
                uin::Matricule::prefixe
            );
        }
    }

    // Saisie du grade de l'enseignant.
    [[nodiscard]] uin::Grade saisirGrade()
    {
        std::cout
            << "\nGrades disponibles :\n"
            << "1. Assistant\n"
            << "2. Maitre-assistant\n"
            << "3. Maitre de conferences\n"
            << "4. Professeur\n";

        return static_cast<uin::Grade>(
            uin::lireEntier(" Grade (1 a 4) : ", 1, 4) - 1
        );
    }

    // Affichage d'un signataire.
    void afficherSignataire(
        std::string_view role,
        const uin::Personne& personne
    )
    {
        std::cout << std::format(
            "{:<26}{} ({})\n",
            role,
            personne.nomComplet(),
            personne.statut()
        );
    }

    // Affichage du releve de notes.
    void afficherReleve(
        const uin::Etudiant& etudiant,
        const uin::Enseignant& responsable,
        const uin::Administratif& agent
    )
    {
        std::cout << std::format(
            "\n{:=<72}\n",
            ""
        );

        std::cout << std::format(
            "Releve de notes - {} ({})\n",
            etudiant.nomComplet(),
            etudiant.matricule()
        );

        std::cout << std::format(
            "{:=<72}\n",
            ""
        );

        std::cout << std::format(
            "{:<8} {:<30} {:>5} {:>8} {:>6} {}\n",
            "Code",
            "Intitule",
            "Coef",
            "Credits",
            "Note",
            "Statut"
        );

        std::cout << std::format(
            "{:-<72}\n",
            ""
        );

        for (const auto& [ue, note] : etudiant.resultats())
        {
            std::cout << std::format(
                "{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}\n",
                ue->code(),
                ue->intitule(),
                ue->coefficient(),
                ue->credits(),
                note,
                note.estValidante()
                    ? "Validee"
                    : "Non validee"
            );
        }

        std::cout << std::format(
            "{:-<72}\n",
            ""
        );

        if (etudiant.aDesResultats())
        {
            std::cout << std::format(
                "Moyenne : {:.2f}   Credits : {} / {}   Mention : {}\n",
                uin::arrondir(etudiant.moyenne()),
                etudiant.creditsObtenus(),
                etudiant.creditsInscrits(),
                etudiant.mention()
            );

            const uin::ResultatUE& meilleur = etudiant.meilleurResultat();

            std::cout << std::format(
                "Meilleur resultat : {} ({:.2f})\n",
                meilleur.ue->code(),
                meilleur.note
            );
        }

        std::cout << std::format(
            "{:-<72}\n",
            ""
        );

        afficherSignataire(
            "Visa du responsable :",
            responsable
        );

        afficherSignataire(
            "Etabli par :",
            agent
        );
    }

    // Affichage de l'annuaire polymorphe.
    void afficherAnnuaire(
        std::span<const uin::Personne* const> personnes
    )
    {
        std::cout << std::format(
            "\n{:=<64}\n",
            ""
        );

        std::cout << std::format(
            "Annuaire ({} personnes)\n",
            personnes.size()
        );

        std::cout << std::format(
            "{:=<64}\n",
            ""
        );

        for (const uin::Personne* personne : personnes)
        {
            std::cout << std::format(
                "{:<30}{}\n",
                personne->statut(),
                personne->nomComplet()
            );
        }
    }

    void afficherClassement(const uin::Promotion& promotion)
    {
        std::cout << std::format("\n{:=<64}\n", "");
        std::cout << std::format(
            "Classement - {} ({} etudiant(s))\n",
            promotion.nom(),
            promotion.effectif()
        );
        std::cout << std::format("{:=<64}\n", "");

        for (const auto& [rang, etudiant] : promotion.classement())
        {
            std::cout << std::format(
                "{:>3}. {:<32} {:>6.2f} {}\n",
                rang,
                etudiant->nomComplet(),
                uin::arrondir(etudiant->moyenne()),
                etudiant->mention()
            );
        }
    }

    void afficherStatistiquesParUE(
        const uin::Promotion& promotion,
        const uin::Semestre& semestre
    )
    {
        for (const auto& ue : semestre.ues())
        {
            std::vector<double> notes;

            for (const uin::Etudiant& e : promotion.etudiants())
            {
                for (const auto& resultat : e.resultats())
                {
                    if (resultat.ue->code() == ue->code())
                    {
                        notes.push_back(resultat.note.valeur());
                    }
                }
            }

            if (!notes.empty())
            {
                uin::afficherStatistiques(
                    ue->intitule(),
                    uin::calculerStatistiques(notes),
                    static_cast<int>(notes.size())
                );
            }
        }
    }

    [[nodiscard]] uin::DonneesUIN saisirDonnees()
    {
        // 1. Semestre et UE.
        uin::Semestre semestre{
            uin::lireTexteNonVide("Semestre (ex. B2 Informatique S3) : ")
        };

        const int nbUE = uin::lireEntier(
            "Nombre d'UE du semestre (1 a 30) : ", 1, 30
        );

        for (int i = 1; i <= nbUE; ++i)
        {
            try
            {
                semestre.ajouterUE(saisirUE(i));
            }
            catch (const uin::ConflitDonnees& e)
            {
                std::cerr << std::format("{} - UE ignoree\n", e.what());
            }
        }

        std::cout << std::format(
            "\nPROGRAMME - {} ({} credits)\n",
            semestre.libelle(),
            semestre.totalCredits()
        );

        for (const auto& ue : semestre.ues())
        {
            std::cout << std::format(
                " {:<8} {:<30} {:>2} cr. {}\n",
                ue->code(),
                ue->intitule(),
                ue->credits(),
                ue->evaluation().description()
            );
        }

        // 2. Promotion et etudiants.
        uin::Promotion promotion{
            uin::lireTexteNonVide("\nNom de la promotion : ")
        };

        const int annee = uin::lireEntier(
            "Annee d'inscription (2000 a 2100) : ", 2000, 2100
        );

        uin::Matricule::Generateur generateur{annee};

        const int nbEtudiants = uin::lireEntier(
            "Nombre d'etudiants (1 a 200) : ", 1, 200
        );

        for (int i = 1; i <= nbEtudiants; ++i)
        {
            std::cout << std::format("\nETUDIANT {}\n", i);

            uin::Etudiant etudiant{{
                .matricule = saisirMatricule(generateur),
                .nom = saisirNom(" Nom : "),
                .prenom = saisirNom(" Prenom : ")
            }};

            for (const auto& ue : semestre.ues())
            {
                etudiant.enregistrerResultat(ue, saisirNoteFinale(*ue));
            }

            const uin::Matricule matricule = etudiant.matricule();

            try
            {
                promotion.inscrire(std::move(etudiant));
                generateur.tenirCompte(matricule);
            }
            catch (const uin::ConflitDonnees& e)
            {
                std::cerr << std::format("{} - etudiant ignore\n", e.what());
            }
        }

        // 3. Responsable pedagogique.
        std::cout << "\nRESPONSABLE PEDAGOGIQUE\n";

        uin::EtatCivil etatCivilResponsable = saisirEtatCivil();
        const uin::Grade grade = saisirGrade();

        uin::Enseignant responsable{
            std::move(etatCivilResponsable),
            grade,
            saisirSpecialite(" Specialite : ")
        };

        // 4. Agent de scolarite.
        std::cout << "\nAGENT DE SCOLARITE\n";

        uin::Administratif agent{
            saisirEtatCivil(),
            "Scolarite",
            saisirFonction(" Fonction : ")
        };

        return uin::DonneesUIN{
            .semestre = std::move(semestre),
            .promotion = std::move(promotion),
            .responsable = std::move(responsable),
            .agent = std::move(agent),
            .generateur = generateur
        };
    }

    void afficherRapports(const uin::DonneesUIN& d)
    {
        for (const uin::Etudiant& e : d.promotion.etudiants())
        {
            afficherReleve(e, d.responsable, d.agent);
        }

        afficherClassement(d.promotion);
        afficherStatistiquesParUE(d.promotion, d.semestre);

        std::vector<const uin::Personne*> annuaire{
            &d.responsable,
            &d.agent
        };

        for (const uin::Etudiant& e : d.promotion.etudiants())
        {
            annuaire.push_back(&e);
        }

        afficherAnnuaire(annuaire);
    }
}

// Programme principal.
int main(int argc, char* argv[])
{
    try
    {
        const Options options = traiterOptions(
            std::span{argv, static_cast<std::size_t>(argc)}
        );

        if (options.suite == Suite::Terminer)
        {
            return EXIT_SUCCESS;
        }

        if (options.suite == Suite::Erreur)
        {
            return EXIT_FAILURE;
        }

        std::cout << std::format(
            "UIN-Campus {} - Gestion academique\n\n",
            uin::version()
        );

        const bool fichierExistant =
            options.donnees && std::filesystem::exists(*options.donnees);

        uin::DonneesUIN donnees =
            fichierExistant ? uin::charger(*options.donnees)
                            : saisirDonnees();

        if (fichierExistant)
        {
            std::cout << std::format(
                "Donnees chargees depuis {}\n", options.donnees->string()
            );
        }

        afficherRapports(donnees);

        if (options.donnees)
        {
            uin::sauvegarder(donnees, *options.donnees);
            std::cout << std::format(
                "\nDonnees sauvegardees dans {}\n", options.donnees->string()
            );
        }

        if (options.exportCsv)
        {
            uin::exporterNotesCsv(donnees.promotion, *options.exportCsv);
            std::cout << std::format(
                "Notes exportees dans {}\n", options.exportCsv->string()
            );
        }
    }
    catch (const uin::SaisieInterrompue& e)
    {
        std::cerr << std::format("\n{}\n", e.what());
        return 2;
    }
    catch (const uin::ErreurUIN& e)
    {
        std::cerr << std::format("Erreur : {}\n", e.what());
        return EXIT_FAILURE;
    }
    catch (const std::exception& e)
    {
        std::cerr << std::format("Erreur inattendue : {}\n", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}