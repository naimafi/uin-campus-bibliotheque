# UIN-Campus : module Bibliothèque

Ce module gère la bibliothèque universitaire : ouvrages, exemplaires, emprunts, retours et retards. Il s’appuie sur UIN-Campus (le socle) sans modifier ses classes.

## Équipe

- Naïma : règles d’emprunt, emprunts et retours
- Latifa : sauvegarde, menu et tests
- Sakina : dates, ouvrages et emplaires

## Prérequis

CMake 3.25 ou plus, Ninja, et un compilateur C++23 (GCC 13 ou plus).

## Construction

Toutes les commandes se tapent à la racine du projet.

Windows (MSYS2) :

```powershell
cmake --preset debug
cmake --build --preset debug
```

Linux :

```bash
cmake -S . -B build/debug -G Ninja
cmake --build build/debug
```

## Utilisation

Sous Windows, écrire `\` au lieu de `/` et ajouter `.exe` au nom du programme.

1. Créer les étudiants et le responsable, si `donnees.csv` n’existe pas :
   `./build/debug/uin-campus --donnees donnees.csv`
2. Lancer la bibliothèque :
   `./build/debug/modules/bibliotheque/uin-bibliotheque`

Options : `--campus FICHIER` (par défaut `donnees.csv`), `--donnees FICHIER` (par défaut `bibliotheque.csv`), `--aide`, `--version`.

## Menu

| Choix | Action |
|---|---|
| 1 | Ajouter un ouvrage (la fiche du livre) |
| 2 | Ajouter un exemplaire (une copie) |
| 3 | Emprunter un ou plusieurs livres |
| 4 | Rendre un livre |
| 5 | Rechercher par titre, auteur ou cote |
| 6 | Afficher le catalogue |
| 7 | Afficher les retards |
| 8 | Exporter le catalogue dans `catalogue.csv` |
| 0 | Quitter |

## Règles d’emprunt

| Usager | Livres en même temps | Durée |
|---|---|---|
| Étudiant | 3 | 14 jours |
| Enseignant | 8 | 30 jours |

Un jour de retard donne un jour de suspension, à partir de la date du retour.

## Fichiers de données

| Fichier | Contenu |
|---|---|
| `donnees.csv` | Données du campus (lues, jamais modifiées par la bibliothèque) |
| `bibliotheque.csv` | Ouvrages, exemplaires et emprunts |
| `catalogue.csv` | Export pour un tableur |

## Vérification

`./build/debug/modules/bibliotheque/verification-bibliotheque` doit afficher sept lignes `[OK]`.

## Limites connues

- Un seul enseignant est connu : le responsable du campus (`ENS-001`).
- Pas de réservation, de prolongation ni d’annulation.
