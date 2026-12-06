# AI Smart Airport

### Smart Gate Management — Gestion intelligente et temps réel des portes d'embarquement

Projet du module **Systèmes Temps Réel** (INSAT, RT4, 2026–2027).

Le système simule un aéroport. Quand un vol est perturbé (retard, porte en panne), il lui trouve une porte d'embarquement en quelques millisecondes, en s'aidant d'une intelligence artificielle, et sans jamais attribuer la même porte à deux avions.

## Sommaire

1. [Le sujet en bref](#1-le-sujet-en-bref)
2. [Notre problématique](#2-notre-problématique)
3. [Vocabulaire](#3-vocabulaire)
4. [Architecture : trois nœuds](#4-architecture--trois-nœuds)
5. [Le projet étape par étape (M1 à M8)](#5-le-projet-étape-par-étape-m1-à-m8)
6. [Résultats principaux](#6-résultats-principaux)
7. [Organisation du dépôt et des branches](#7-organisation-du-dépôt-et-des-branches)
8. [Compiler et lancer](#8-compiler-et-lancer)
9. [Décisions techniques retenues](#9-décisions-techniques-retenues)
10. [Organisation de l'équipe](#10-organisation-de-léquipe)
11. [Livrables](#11-livrables)
12. [Règles de qualité et de collaboration](#12-règles-de-qualité-et-de-collaboration)
13. [Limites du prototype](#13-limites-du-prototype)
14. [Contexte académique](#14-contexte-académique)

---

## 1. Le sujet en bref

Le sujet demande un système intelligent temps réel qui assiste la gestion d'un aéroport simulé. Il combine deux mondes :

- **L'intelligence artificielle prédit.** Exemple : « 87 % de risque que les passagers ratent leur correspondance ». Une prédiction est une probabilité ; elle peut être fausse.
- **Le système temps réel garantit.** Les tâches s'exécutent dans leurs délais et les données partagées restent cohérentes, même si l'IA se trompe ou ne répond pas.

L'IA ne doit pas rester isolée : sa prédiction doit réellement changer une décision du système.

**Scénario imposé.** Le vol TU701 doit arriver à 10 h 20 à la porte G12, avec 240 passagers dont 35 en correspondance à 11 h 15. Le vol prend du retard, puis G12 devient indisponible, puis la file de sécurité s'allonge. Le système doit estimer le risque, trouver une autre porte, la réserver sans conflit et le faire dans les délais.

## 2. Notre problématique

Nous avons choisi le **Smart Gate Management** : décider quelle porte d'embarquement obtient un vol perturbé.

Trois règles ne doivent jamais être violées :

1. Une porte indisponible ne reçoit aucune affectation.
2. Une porte doit être compatible avec l'avion.
3. Une porte n'est jamais attribuée à deux vols dont les créneaux se chevauchent.

**L'aéroport simulé**

| Porte | Avions acceptés | Situation à 10 h 00 |
| --- | --- | --- |
| G12 | tous | réservée pour TU701 (10 h 20 – 11 h 20) |
| G15 | tous | occupée par TU650, gros-porteur, jusqu'à 10 h 30 selon le planning |
| G18 | tous | occupée par TU655 jusqu'à 10 h 40 selon le planning |
| G20, G22 | moyen-porteurs seulement | incompatibles avec TU701 |

## 3. Vocabulaire

| Mot | Sens |
| --- | --- |
| Temps réel | Répondre trop tard est aussi grave que répondre faux. |
| Échéance (deadline) | Heure limite avant laquelle un travail doit être terminé. |
| Thread | Un « travailleur » à l'intérieur d'un programme. Plusieurs threads travaillent en même temps. |
| Tâche | Un travail précis confié à un thread, avec une échéance. |
| Ressource partagée | Ce que plusieurs threads utilisent en même temps (ici, l'état des portes). |
| Événement | Une information qui arrive : vol retardé, porte en panne… |
| Nœud | Un programme séparé qui communique avec les autres par le réseau. |
| Milestone (M1…M8) | Une étape du projet définie par le sujet. |

## 4. Architecture : trois nœuds

| Nœud | Langage | Port | Rôle |
| --- | --- | --- | --- |
| **A — Airport Core** | C | 5001 | Reçoit les événements, détient l'état réel des vols et des portes. **Seul nœud autorisé à réserver une porte.** |
| **B — AI Service** | Python | 5002 | Charge deux modèles et répond aux demandes de prédiction. |
| **C — Decision & Scheduling** | C | 5003 | Demande les prédictions à B, choisit une porte, demande à A de la réserver. |

Les nœuds A et C portent ce qui doit être rapide et sûr. Le nœud B porte ce qui est utile mais incertain : s'il tombe en panne, A et C continuent sans lui.

**Trajet d'un événement** (exemple : « G12 indisponible » à 10 h 06)

```
Source ──EVENT──▶ A ──DECISION_REQUEST──▶ C ──PREDICT──▶ B
                  ▲                       │◀─PREDICTION──┘
                  │◀──────RESERVE─────────┘
                  └──RESERVE_RESULT──▶ C
```

1. La source envoie l'événement au nœud A.
2. A le valide et met l'état à jour : G12 passe à « indisponible ».
3. A identifie le vol touché (TU701) et demande une décision à C.
4. C interroge B : « quand G15 et G18 seront-elles libres ? quel est le risque ? »
5. B répond : G15 dans 45 min, G18 dans 34 min, risque 0,67.
6. C choisit G18 et envoie à A une liste ordonnée de candidates (G18, puis G15).
7. A revérifie tout sous verrou, réserve G18 et répond.

Temps total mesuré : 23 ms.

## 5. Le projet étape par étape (M1 à M8)

### M1 — Cadrage et architecture

Choix de la problématique, définition des entités (vols, portes, créneaux d'occupation, événements) et de l'architecture à trois nœuds ci-dessus.

### M2 — Données et modèles d'IA

Faute de données réelles, un générateur produit 8 000 situations simulées (80 % pour l'apprentissage, 20 % pour le test).

| Modèle | Question | Résultat sur les données de test |
| --- | --- | --- |
| Random Forest | Combien de temps la porte reste-t-elle occupée ? | Erreur moyenne de 3,5 min, contre 13,6 min pour l'estimation du planning |
| Régression logistique | Les passagers vont-ils rater leur correspondance ? | 95,2 % de bonnes réponses (AUC 0,991) |

Exemple : pour TU701 (retard de 20 min, file de 120 personnes), il manque environ 7 minutes aux passagers pour atteindre leur vol ; le modèle estime le risque à 0,87.

Une prédiction complète arrive en 6 à 22 ms.

### M3 — Tâches temps réel et threads POSIX

| Tâche | Rôle | Type | Période | Échéance | Criticité |
| --- | --- | --- | --- | --- | --- |
| T0 | Recevoir et appliquer un événement | apériodique | — | — | haute |
| T1 | Surveiller les vols | périodique | 100 ms | 100 ms | haute |
| T2 | Surveiller les portes et les files | périodique | 500 ms | 500 ms | moyenne |
| T3 | Demander une prédiction à l'IA | sporadique | — | 200 ms | faible |
| T4 | Choisir la porte | sporadique | — | 100 ms | haute |
| RES | Écrire la réservation | sporadique | — | — | haute |

- **Périodique** : se répète à intervalle fixe.
- **Sporadique** : déclenchée par un événement important.
- **Apériodique** : arrive sans régularité connue.

T3 n'est pas critique : sans réponse de l'IA au bout de 150 ms, T4 décide avec l'estimation du planning.

Résultat : même sur un seul cœur partagé avec trois programmes de calcul, T1, T2 et T4 ne manquent aucune échéance. Seule T3 en manque (8 sur 23).

### M4 — Synchronisation

**Le problème.** Deux threads lisent « G15 est libre » au même instant, puis l'attribuent tous les deux. Deux avions se retrouvent sur la même porte.

**La solution.** Un verrou : la vérification et l'écriture se font dans une même section protégée. Le deuxième thread attend, puis constate que G15 est prise et choisit G18.

| Outil | Principe | Utilisation dans le projet |
| --- | --- | --- |
| Mutex | Une seule clé, un thread à la fois | Protection de l'état des portes |
| Sémaphore | Compteur de places disponibles | Parc de 5 bus |
| Moniteur | Verrou + variable de condition | Resource Manager du nœud A, files du nœud C |

Résultat sur 5 000 essais par configuration :

| Variante | Doubles affectations |
| --- | --- |
| Sans synchronisation (fenêtre de 20 à 100 µs) | 99,7 à 100 % des essais |
| Mutex, sémaphores ou moniteur | 0 sur 90 000 essais |
| Bus sans protection | jusqu'à 15 bus utilisés pour 5 existants |
| Bus avec sémaphore compteur | jamais plus de 5 |

### M5 — Ordonnancement RM, DM et EDF

Un processeur ne fait qu'une chose à la fois ; il faut une règle pour choisir.

| Politique | Qui passe en premier ? |
| --- | --- |
| RM (Rate Monotonic) | La tâche à la période la plus courte |
| DM (Deadline Monotonic) | La tâche à l'échéance la plus courte |
| EDF (Earliest Deadline First) | Le travail dont l'échéance est la plus proche à cet instant |

- **Exemple du sujet** (T1 : 5 ms/20 ms, T2 : 10 ms/50 ms, T3 : 20 ms/100 ms). Temps de réponse calculés à la main : 5, 15 et 40 ms. Le simulateur trouve les mêmes valeurs, pour les trois politiques.
- **Alerte urgente** (rare mais à traiter en 10 ms). RM la fait passer en dernier : elle finit en 19 ms et manque son échéance. DM et EDF la traitent en 4 ms.
- **Surcharge.** Avec RM et DM, seule la tâche la moins prioritaire dépasse. Avec EDF, jusqu'à 87 % des travaux dépassent.

### M6 — Ordonnancement intelligent

Quand plusieurs demandes attendent, dans quel ordre les traiter ?

- **Priorité fixe** : une panne de porte passe d'abord ; sinon, ordre d'arrivée.
- **Priorité assistée par IA** : à classe égale, le vol au risque le plus élevé passe d'abord.

Résultat derrière une rafale de 12 demandes : la décision de TU701 (risque 0,91) arrive en **127 ms au lieu de 331 ms**. En contrepartie, les demandes peu risquées attendent plus (200 ms au lieu de 168 ms), et environ la moitié des décisions dépassent 100 ms dans les deux cas.

L'IA choisit qui attend ; elle ne supprime pas l'attente. Une priorité n'est pas une garantie.

### M7 — Distribution et communication

Les nœuds échangent des messages JSON, un par ligne, sur TCP. Chaque message porte :

| Champ | Contenu |
| --- | --- |
| `id` | Identifiant unique |
| `type` | `EVENT`, `DECISION_REQUEST`, `PREDICT`, `PREDICTION`, `RESERVE`, `RESERVE_RESULT`, `PING`, `PONG` |
| `origin` | Nœud émetteur |
| `ts_us` | Horodatage en microsecondes |
| `reply_to` | Identifiant de la demande à laquelle on répond |

Comportement si le service IA est défaillant :

| Situation | Délai | Porte de TU701 |
| --- | --- | --- |
| IA disponible | 7 à 23 ms | G18 (choix assisté par IA) |
| IA arrêtée | 0,4 à 2 ms | G15 (estimation du planning) |
| IA ralentie de 300 ms | 150 ms | G15 (estimation du planning) |

### M8 — Intégration et démonstration

| Heure | Événement | Réaction du système | Délai |
| --- | --- | --- | --- |
| 10 h 05 | TU701 retardé de 25 min | Risque 0,67 ; G12 conservée, créneau décalé à 10 h 45 | 21 ms |
| 10 h 06 | G12 indisponible | Réaffectation vers **G18** | 23 ms |
| 10 h 07 | File de sécurité : 150 personnes | Risque 0,98, vol marqué critique ; G18 conservée | 7 ms |

**Pourquoi G18 et non G15 ?** Le planning annonce G15 libre à 10 h 30. Le modèle prédit qu'elle sera encore occupée vers 10 h 51, alors que TU701 arrive à 10 h 45. C'est ici que l'IA change réellement la décision.

**Montée en charge**

| Événements envoyés d'un coup | 8 | 13 | 23 | 43 |
| --- | --- | --- | --- | --- |
| Délai moyen | 42 ms | 51 ms | 73 ms | 131 ms |
| Délai maximal | 76 ms | 89 ms | 129 ms | 243 ms |
| Échéances T3 manquées | 0 | 0 | 0 | 22 sur 129 |

Aucun événement n'est perdu, aucune porte n'est attribuée deux fois, et T1, T2, T4 respectent toujours leurs échéances.

## 6. Résultats principaux

| Volet | Résultat |
| --- | --- |
| IA | Durée d'occupation prédite à 3,5 min près (13,6 min pour le planning) |
| Threads POSIX | Aucune échéance manquée par les tâches critiques |
| Synchronisation | 0 conflit sur 90 000 essais, contre près de 100 % sans protection |
| RM / DM / EDF | Calculs à la main retrouvés par simulation |
| Ordonnancement intelligent | 127 ms au lieu de 331 ms pour le vol le plus risqué |
| Distribution | Repli automatique si l'IA est absente ou lente |
| Intégration | De l'événement à la décision réservée en 7 à 23 ms |

Machine de mesure : Intel Core i7-12650H, Linux, sans privilège temps réel. Le détail est dans le rapport (branche `rapport`).

## 7. Organisation du dépôt et des branches

### Les trois branches officielles

| Branche | Contenu | Fichier d'entrée |
| --- | --- | --- |
| `main` | Présentation du projet (ce document) | `README.md` |
| `dev` | Code source, modèles d'IA, données, tests, mesures | `README.md`, `docs/realtime_ai_integration.md` |
| `rapport` | Rapport technique en LaTeX et PDF compilé | `main.tex`, `main.pdf` |

Ces trois branches ont des contenus différents et ne sont pas destinées à être fusionnées entre elles.

### Les branches de travail

Une branche de travail est une copie temporaire sur laquelle un membre prépare une contribution. Elle est proposée par une *pull request*, fusionnée dans une branche officielle, puis **supprimée**. Tant qu'elle n'est pas supprimée, elle apparaît comme un doublon de la branche officielle, alors que son contenu y est déjà.

| Branche de travail | Fusionnée dans | État |
| --- | --- | --- |
| `feature/ghaith-rt-ai-integration` | `dev` (PR #2) | conservée ; contenu déjà dans `dev` |
| `rapport-ghaith` | `rapport` (PR #3) | supprimée après fusion |
| `feat/yassine-decision-engine` | `dev` (PR #1) | contenu déjà dans `dev` ; peut être supprimée par son auteur |
| `feature/member1-event-manager` | `dev` (via PR #2) | contenu déjà dans `dev` ; peut être supprimée par son auteur |

### Règles

- Le code va dans `dev`, le rapport dans `rapport`, la documentation générale dans `main`.
- Chaque contribution passe par une branche de travail et une pull request.
- Une branche de travail est supprimée dès qu'elle est fusionnée.

### Contenu de la branche `dev`

| Dossier | Contenu |
| --- | --- |
| `ai/` | Générateur de données, entraînement, modèles, service IA (nœud B) |
| `src/events/`, `src/state/` | Gestionnaire d'événements et état de l'aéroport |
| `src/decision/` | Moteur de décision |
| `src/resource/` | Resource Manager (réservation synchronisée) |
| `src/rt/`, `src/sched/` | Horloge, statistiques, simulateur RM/DM/EDF |
| `src/net/`, `src/core/` | Communication TCP/JSON, données du scénario |
| `apps/` | Nœuds A et C, source d'événements, expériences |
| `scenarios/` | Scénarios rejouables |
| `tests/` | Cinq programmes de test |
| `scripts/` | Lancement des scénarios et de la campagne de mesures |
| `reports/` | Mesures (`evidence/`) et figures (`figures/`) |

## 8. Compiler et lancer

Sur la branche `dev` :

```sh
git checkout dev
make all                 # compile dans build/
make test                # cinq programmes de test

python -m venv .venv
.venv/bin/pip install -r ai/requirements.txt

make demo PYTHON=.venv/bin/python           # démonstration sur les trois nœuds
make experiments PYTHON=.venv/bin/python    # toutes les mesures (environ 4 min)
```

Lancer un scénario avec des options :

```sh
PYTHON=.venv/bin/python scripts/run_scenario.sh sortie scenarios/professor_demo.txt
PYTHON=.venv/bin/python scripts/run_scenario.sh sortie scenarios/professor_demo.txt --no-ai      # IA arrêtée
PYTHON=.venv/bin/python scripts/run_scenario.sh sortie scenarios/professor_demo.txt --burst 40   # surcharge
```

Compiler le rapport, sur la branche `rapport` (XeLaTeX ou LuaLaTeX obligatoire) :

```sh
git checkout rapport
tectonic -X compile main.tex
```

## 9. Décisions techniques retenues

| Sujet | Décision |
| --- | --- |
| Protocole entre nœuds | TCP |
| Format des messages | JSON, un objet par ligne |
| Threads | Un thread par tâche (T0 à T4), deux threads pour T3 |
| Synchronisation | Moniteur (mutex + variable de condition) pour l'état, sémaphore compteur pour les bus |
| Paramètres des tâches | Voir le tableau de l'étape M3 |
| Modèles d'IA | Random Forest (durée d'occupation), régression logistique (risque) |
| Données | Générées par `ai/generate_dataset.py`, graine fixe |
| Repli sans IA | Budget de 150 ms, puis estimation du planning |

## 10. Organisation de l'équipe

**Équipe de 7 membres.**

| Membre | Responsabilité | Charge technique |
| --- | --- | ---: |
| Membre 1 — Lamouchi Seif, chef de projet | Architecture, gestion des événements et intégration | 15 % |
| Membre 2 | Intelligence artificielle et données | 15 % |
| Membre 3 | Threads POSIX et modélisation des tâches temps réel | 14 % |
| Membre 4 | Synchronisation et gestion des ressources | 14 % |
| Membre 5 | Ordonnancement RM, DM et EDF | 15 % |
| Membre 6 — ElJenzri Yassine | Décision assistée par IA et ordonnancement intelligent | 14 % |
| Membre 7 | Architecture distribuée et communication | 13 % |

### Responsabilités détaillées

**Membre 1 — Architecture et intégration**
- Définir l'architecture globale et les interfaces entre modules.
- Définir les entités de l'aéroport, les portes et la structure des événements.
- Concevoir et réaliser le gestionnaire d'événements.
- Réaliser l'acquisition des événements et la simulation du scénario.
- Coordonner l'intégration et la validation finale.

**Membre 2 — Intelligence artificielle**
- Préparer ou générer les données.
- Définir les entrées et sorties du modèle.
- Entraîner et évaluer le modèle.
- Réaliser l'interface d'inférence.
- Mesurer la précision et le temps d'inférence.

**Membre 3 — Tâches temps réel et POSIX**
- Définir le modèle de tâches.
- Réaliser les threads de surveillance et de traitement des événements.
- Définir périodes, temps d'exécution et échéances.
- Mesurer les temps d'exécution et le respect des échéances.

**Membre 4 — Synchronisation**
- Identifier les ressources partagées, en particulier les portes.
- Réaliser les sémaphores et/ou moniteurs.
- Protéger les sections critiques et la réservation des portes.
- Montrer les situations de concurrence et leur prévention.

**Membre 5 — Algorithmes d'ordonnancement**
- Réaliser RM, DM et EDF.
- Produire les diagrammes temporels.
- Analyser les dépassements d'échéance.
- Comparer les politiques sous différentes charges.

**Membre 6 — Décision intelligente**
- Intégrer les prédictions de l'IA dans l'affectation des portes.
- Réaliser la priorisation intelligente.
- Comparer priorités fixes et priorités assistées par IA.
- Préserver les garanties temps réel.

**Membre 7 — Communication distribuée**
- Concevoir l'architecture distribuée.
- Réaliser la communication entre nœuds.
- Définir le format des messages et les horodatages.
- Mesurer la latence et la cohérence.

### Répartition du rapport

Chaque membre rédige la partie du rapport correspondant à sa contribution technique.

| Membre | Partie du rapport |
| --- | --- |
| Membre 1 — Lamouchi Seif | Introduction, besoins, architecture et intégration |
| Membre 2 | Méthodologie IA, données et évaluation |
| Membre 3 | Modélisation des tâches temps réel et threads POSIX |
| Membre 4 | Synchronisation et gestion des ressources |
| Membre 5 | RM, DM, EDF et comparaison des performances |
| Membre 6 — ElJenzri Yassine | Décision assistée par IA et ordonnancement intelligent |
| Membre 7 | Architecture distribuée et communication |

L'intégration et la relecture finales du rapport sont une responsabilité partagée, coordonnée par le membre 1.

## 11. Livrables

- Code source complet et documenté.
- Modèles d'IA et générateur de données.
- Simulateur du scénario Smart Gate Management.
- Modèle de tâches temps réel.
- Mécanismes de synchronisation et expériences de concurrence.
- Simulation RM, DM et EDF.
- Module de décision et d'ordonnancement intelligent.
- Communication distribuée.
- Résultats expérimentaux et mesures de performance.
- Rapport technique complet en PDF, avec ses sources LaTeX.
- Démonstration de bout en bout.

## 12. Règles de qualité et de collaboration

1. Chaque module a une interface clairement définie.
2. Ne pas modifier le module d'un autre membre sans coordination.
3. Les messages de commit décrivent les changements réels.
4. Chaque module est accompagné de tests adaptés.
5. Les résultats mesurés doivent être reproductibles.
6. Un module n'est terminé que lorsqu'il est intégré et validé.
7. Les prédictions de l'IA ne contournent jamais la validation de disponibilité et de réservation.
8. Chaque membre doit comprendre l'architecture globale, pas seulement son module.

## 13. Limites du prototype

- **Données synthétiques.** Les modèles apprennent les règles du générateur ; leur précision sur un aéroport réel n'est pas établie.
- **Pas de garantie temps réel dur.** Les threads tournent sous l'ordonnanceur standard de Linux ; les échéances sont vérifiées par la mesure.
- **Une seule machine.** Les nœuds communiquent par TCP sur l'interface locale.
- **Décision non préemptive.** T4 traite une demande à la fois.
- **Panne du nœud A non traitée.** Il détient seul l'état.

## 14. Contexte académique

**Établissement :** Institut National des Sciences Appliquées et de Technologie (INSAT)
**Module :** Systèmes Temps Réel
**Niveau :** RT4
**Projet :** AI Smart Airport — Smart Gate Management
**Année universitaire :** 2026–2027

---

_AI Smart Airport — des décisions intelligentes, une gestion des portes en temps réel._
