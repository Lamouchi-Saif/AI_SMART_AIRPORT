# AI Smart Airport — Deliverables M1

Ce paquet contient une implémentation de référence du périmètre Member 1 :
modèle commun, Event Manager, Airport State Manager, adaptateur Decision
Engine, simulateur et tests.

## Pré-requis
- GCC compatible C11
- make
- libm (utilisée par le Decision Engine)

## Build
```
make clean
make test
```

## Contenu
- `src/common`: modèle de données partagé
- `src/events`: validation et distribution synchrone des événements
- `src/state`: état central des vols, portes, compatibilités et occupations
- `src/integration`: conversion vers les types du Decision Engine
- `src/simulator`: scénario déterministe
- `tests`: tests unitaires et d'intégration
- `docs`: contrats, architecture et limites

## Important
Ce paquet reprend les interfaces observées dans le dépôt au 5 décembre 2026.
Il constitue une proposition d'intégration M1, pas une modification du dépôt
GitHub. Vérifier les fichiers et convenir des changements partagés avec
l'équipe avant de remplacer les fichiers existants.

`AirportState` n'est pas thread-safe. La synchronisation et la réservation
concurrente sont déléguées à M3/M4 et au Resource Manager.
