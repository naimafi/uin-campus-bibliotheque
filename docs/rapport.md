# Rapport : module Bibliothèque de UIN-Campus

Université Islamique du Niger, Bachelor 2, Programmation orientée objet en C++, 2026-2027
Enseignant : Mohamed Moubarak Samsoudine Boureima

**Équipe :** Ibrahim Harouna Naïma, Mounkaila Moumouni Latifatou

## 1. Introduction

UIN-Campus est le système de gestion académique construit pendant le cours. Notre projet (sujet 1) lui ajoute une bibliothèque universitaire. Elle prête des livres aux étudiants et aux enseignants. Un même livre peut exister en plusieurs copies.

Objectifs : enregistrer les livres et leurs copies, gérer les emprunts et les retours, repérer les retards, rechercher un livre et conserver les données dans des fichiers.

## 2. Ce que nous avons réalisé

Nous visons le niveau de base du cahier des charges.

| Exigence | Réalisation |
|---|---|
| BIB-01 Ouvrages et exemplaires | Menus 1 et 2, avec l’état de chaque copie |
| BIB-02 Emprunt et retour | Menus 3 et 4, par matricule ou identifiant |
| BIB-03 Règles par usager | Étudiant : 3 livres, 14 jours. Enseignant : 8 livres, 30 jours |
| BIB-04 Retards et pénalités | Menu 7 ; un jour de suspension par jour de retard |
| BIB-05 Recherche | Par titre, auteur ou cote |

Non réalisé : réservation, prolongation, statistiques, lettres de relance, annulation.

## 3. Analyse

L’utilisateur du programme est le bibliothécaire. Les usagers sont les étudiants et le responsable, lus dans les données du campus. La bibliothèque accepte les usagers enregistrés dans ces données.

Scénario normal : ajouter un livre, ajouter ses copies, enregistrer un emprunt, puis le retour.

Règles métier :

- Une copie appartient à un livre qui existe déjà.
- Une copie empruntée ne peut pas être empruntée une deuxième fois.
- Un usager ne dépasse pas sa limite de livres.
- Un retour en retard entraîne une suspension.
- Un retour ne peut pas précéder l’emprunt.

## 4. Conception

### Diagramme de classes

```mermaid
classDiagram
  class Bibliotheque {
    +ajouterOuvrage()
    +ajouterExemplaire()
    +emprunter()
    +rendre()
    +rechercher()
    +retards()
  }
  class Ouvrage {
    -isbn_
    -titre_
    -auteurs_
    -annee_
    -cote_
    +correspond()
  }
  class Exemplaire {
    -inventaire_
    -isbn_
    -etat_
    +changerEtat()
  }
  class Emprunt {
    +inventaire
    +usager
    +debut
    +retour
    +echeance()
    +joursDeRetard()
  }
  class Date {
    -jour_
    +plusJours()
    +joursDepuis()
  }
  class RegleEmprunt {
    <<abstract>>
    +quota()
    +dureeJours()
  }
  Bibliotheque *-- Ouvrage
  Bibliotheque *-- Exemplaire
  Bibliotheque *-- Emprunt
  Exemplaire --> Ouvrage : ISBN
  Emprunt --> Exemplaire : inventaire
  Emprunt *-- Date
  Emprunt ..> RegleEmprunt
  RegleEmprunt <|-- RegleEtudiant
  RegleEmprunt <|-- RegleEnseignant
```

### Classes

| Classe | Rôle | Ce qui est toujours vrai (invariant) |
|---|---|---|
| `Date` | Une date que l’on compare et affiche | La date est valide |
| `Ouvrage` | La fiche d’un livre | Les champs sont remplis et bien formés |
| `Exemplaire` | Une copie d’un livre | Numéro et ISBN remplis |
| `Emprunt` | Un prêt | Cohérence contrôlée par la bibliothèque |
| `Bibliotheque` | Garde les livres et les prêts | Numéros uniques ; une copie est empruntée seulement si un prêt est en cours |
| `RegleEmprunt` | Limite et durée d’emprunt | Valeurs fixes |

### Choix de conception

- **Composition :** `Bibliotheque` contient ses objets, sans `new` ni `delete`.
- **Identifiants :** les objets sont liés par l’ISBN, le numéro d’inventaire et le matricule.
- **Héritage et polymorphisme :** `RegleEtudiant` et `RegleEnseignant` héritent de la classe abstraite `RegleEmprunt`.
- **Erreurs :** `ErreurBibliotheque` pour les règles, `std::invalid_argument` pour une donnée mal écrite, `std::optional` pour une absence. Un emprunt refusé ne change rien.

### Sauvegarde

Les données sont dans `bibliotheque.csv`. Le programme écrit d’abord un fichier temporaire, puis le renomme. Au chargement, une donnée incorrecte est refusée avec le fichier, la ligne et la cause.

```text
BIBLIOTHEQUE;1
OUVRAGE;111;L’Enfant noir;Camara Laye;1953;INF-1
EXEMPLAIRE;E1;111;0
EMPRUNT;E1;UIN-2025-001;2026-12-24;
```

La première ligne donne la version du format. Un emprunt sans date de retour est en cours. Le catalogue peut aussi être exporté pour un tableur.

## 5. Réalisation

Le module est dans `modules/bibliotheque`. Il contient la bibliothèque `uincampus_bibliotheque`, l’application `uin-bibliotheque` et un programme de vérification. Aucune classe du socle n’a été modifiée pour le module ; une ligne a été ajoutée au `CMakeLists.txt` principal.

| Membre | Partie |
|---|---|
| Ibrahim Harouna Naïma | Emprunts, retours, Dates et ouvrages ; envoi des premiers fichiers |
| Mounkaila Moumouni Latifatou | Envoi de la sauvegarde, du menu, des tests, du journal et du rapport |

Difficultés : apprendre Git, ranger les fichiers au bon endroit, compiler sous Windows et sous Linux.

## 6. Tests

Le programme de vérification exécute sept cas :

1. emprunt au-delà de la limite, refusé ;
2. retour d’un livre non emprunté, refusé ;
3. retour le jour limite, sans pénalité ;
4. retour le lendemain, un jour de suspension ;
5. recherche par auteur ;
6. sauvegarde puis relecture ;
7. usager inconnu, refusé au chargement.

Le projet a été compilé sous Windows et sous Linux. Nous avons aussi essayé le menu à la main.

## 7. Bilan et perspectives

Le socle fonctionnel du sujet est réalisé. Les données de UIN-Campus contiennent un seul enseignant, le responsable pédagogique : c’est donc le seul enseignant qui peut emprunter. Autres limites : pas de réservation ni de prolongation, et le programme vérifie la forme des données mais pas leur vérité.

Améliorations possibles : enregistrer plusieurs enseignants dans UIN-Campus, réservations, statistiques et tests automatisés.

## 8. Déclaration d’usage d’un outil d’assistance

Assistant Claude (Anthropic) : aide à l’écriture du code et aux explications.
