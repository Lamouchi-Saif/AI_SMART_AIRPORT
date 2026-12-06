# Contrats d'intégration M1

## Vers M2 — AI Predictor
M1 expose les données de vol, les portes, leur statut, la compatibilité et les
intervalles d'occupation. M1 ne connaît pas le format interne du modèle.
M2 doit documenter ses features, sorties, confiance et temps d'inférence.

## Vers M3/M4 — Threads et synchronisation
Le State Manager est une API de données séquentielle non thread-safe.
M3/M4 doivent définir les primitives de synchronisation et les règles de
verrouillage. Éviter les callbacks qui réentrent dans le State Manager sous
un verrou déjà détenu.

## Vers M5 — Scheduler
Les timestamps événementiels ne constituent pas des mesures WCET.
Les mesures d'exécution doivent utiliser CLOCK_MONOTONIC. Le scheduler gère
ses tâches et échéances ; le Core fournit les événements et données.

## Vers M6 — Decision Engine
L'adaptateur fournit FlightRequest et GateData. Le deadline_minutes doit
venir d'une politique opérationnelle explicite. Le Decision Engine ne réserve
pas la porte.

## Vers M7 — Communication distribuée
L'enveloppe réseau devra ajouter message_id, source_node, message_type,
timestamp et payload. Ne pas sérialiser directement les structs C en binaire
sur le réseau : padding, endianness et ABI ne sont pas garantis. Choisir un
format explicite (JSON ou protocole binaire versionné).

## Vers Resource Manager
Le Resource Manager est l'autorité de réservation. Il doit revalider statut,
compatibilité et chevauchement d'intervalles dans une section critique.
Le State Manager ne constitue pas une garantie de réservation atomique.
