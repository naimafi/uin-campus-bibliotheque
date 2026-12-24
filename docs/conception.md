# Dossier de conception : module Bibliothèque

## Périmètre

Socle fonctionnel BIB-01 à BIB-05 : ouvrages et exemplaires, emprunts et retours, règles par type d’usager, retards et suspensions, recherche.

## Diagramme de classes

```mermaid
classDiagram
  class Date {
    -sys_days jour_
    +aujourdHui() Date
    +texte() string
    +plusJours(jours) Date
    +joursDepuis(autre) int
  }
  class Ouvrage {
    -string isbn_
    -string titre_
    -string auteurs_
    -int annee_
    -string cote_
    +correspond(recherche) bool
  }
  class Exemplaire {
    -string inventaire_
    -string isbn_
    -Etat etat_
    +changerEtat(etat)
  }
  class Etat {
    <<enumeration>>
    Disponible
    Emprunte
    Perdu
    EnReparation
  }
  class Emprunt {
    <<struct>>
    +string inventaire
    +string usager
    +TypeUsager type
    +Date debut
    +optional~Date~ retour
    +echeance() Date
    +joursDeRetard(jour) int
  }
  class Bibliotheque {
    -map ouvrages_
    -map exemplaires_
    -vector emprunts_
    +ajouterOuvrage(ouvrage)
    +ajouterExemplaire(exemplaire)
    +emprunter(inventaire, usager, type, jour)
    +rendre(inventaire, jour) int
    +restaurer(emprunt)
    +rechercher(texte) vector
    +retards(jour) vector
    +suspenduJusquau(usager) optional
    +disponibles(isbn) int
  }
  class RegleEmprunt {
    <<abstract>>
    +quota() int
    +dureeJours() int
  }
  class RegleEtudiant
  class RegleEnseignant
  class ErreurBibliotheque
  class ErreurUIN {
    <<socle>>
  }

  Bibliotheque *-- "0..*" Ouvrage
  Bibliotheque *-- "0..*" Exemplaire
  Bibliotheque *-- "0..*" Emprunt
  Exemplaire --> Ouvrage : ISBN
  Exemplaire --> Etat
  Emprunt --> Exemplaire : inventaire
  Emprunt *-- Date
  Emprunt ..> RegleEmprunt
  RegleEmprunt <|-- RegleEtudiant
  RegleEmprunt <|-- RegleEnseignant
  ErreurUIN <|-- ErreurBibliotheque
```

## Responsabilités et invariants

| Classe | Rôle | Invariant |
|---|---|---|
| `Date` | Objet valeur, comparable et affichable | La date est toujours valide |
| `Ouvrage` | La fiche d’un livre | Champs obligatoires remplis, formats contrôlés, année de 1400 à 2100 |
| `Exemplaire` | Une copie d’un livre | Numéro d’inventaire et ISBN remplis |
| `Emprunt` | Un prêt | Cohérence vérifiée par `Bibliotheque` |
| `Bibliotheque` | Gère le catalogue et les prêts | ISBN et inventaires uniques ; exemplaire emprunté si et seulement si un prêt est en cours |
| `RegleEmprunt` | Quota et durée selon l’usager | Valeurs fixes |

## Relations et choix

- La composition (`Bibliotheque` contient ses objets par valeur) évite la gestion manuelle de la mémoire.
- Les liens entre objets passent par des identifiants : ISBN, inventaire, matricule.
- La hiérarchie `RegleEmprunt` permet d’ajouter un type d’usager avec de nouvelles règles.
- Les usagers viennent de UIN-Campus : matricule pour un étudiant, `ENS-001` pour le responsable.

## Persistance

La sauvegarde écrit un fichier temporaire puis le renomme. Exemple de `bibliotheque.csv` :

```text
BIBLIOTHEQUE;1
OUVRAGE;111;L’Enfant noir;Camara Laye;1953;INF-1
EXEMPLAIRE;E1;111;0
EMPRUNT;E1;UIN-2025-001;2026-12-24;
```

## Tests prévus

Quota dépassé, retour d’un livre non emprunté, rendu à l’échéance et le lendemain, recherche, aller-retour par fichier, usager inconnu.
