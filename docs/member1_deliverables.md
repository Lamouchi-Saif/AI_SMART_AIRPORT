# Member 1 — Core and Event Management

## Périmètre

M1 est responsable de l'architecture Core, du modèle commun, de l'Event Manager,
de l'Airport State Manager et du simulateur de scénarios. Les modules IA,
threads POSIX, synchronisation, ordonnancement et communication distribuée
restent sous la responsabilité des autres membres.

## Architecture et flux

Airport Event Sources -> Event Manager -> Airport State Manager.
Le State Manager expose un état consultable au Decision Engine. Le Decision
Engine recommande une porte ; le Resource Manager valide et protège la
réservation finale.

## Modèle d'état

- Flight : données de vol de base définies dans `common/airport_types.h`.
- AirportFlightState : données de vol + arrivée estimée + état actif.
- AirportGateState : porte + vol affecté.
- Occupancy : intervalle d'occupation.
- GateCompatibility : relation explicite vol/porte.

## Contrat de concurrence

`AirportState` n'est pas thread-safe. Toute lecture/écriture partagée depuis
plusieurs threads doit être protégée par le mécanisme décidé par M3/M4.
L'API de State Manager ne réserve pas de ressources de manière atomique et
ne remplace pas le Resource Manager.

## Contrat événementiel

L'Event Manager valide un événement puis appelle un handler synchrone unique.
Le handler State Manager applique les événements pris en charge. La V1 ne
fournit ni file asynchrone, ni persistance, ni garantie de livraison durable.

Événements actuellement pris en charge par le type partagé :
- FLIGHT_ARRIVED
- FLIGHT_DELAYED
- FLIGHT_CANCELLED
- GATE_UNAVAILABLE
- GATE_AVAILABLE
- GATE_ASSIGNMENT_REQUESTED

Les noms et payloads doivent être harmonisés avec le README et les autres
membres avant d'ajouter les événements GATE_OCCUPIED / GATE_RELEASED /
GATE_REASSIGNMENT_REQUEST.

## Règle de compatibilité

Une compatibilité est une relation entre un vol et une porte, pas une
propriété intrinsèque de la porte. En l'absence d'une relation explicite,
la porte est considérée incompatible.

## Occupation

Les intervalles sont semi-ouverts [start_time, end_time). Deux occupations
sur une même porte sont conflictuelles si :
`new.start < existing.end && existing.start < new.end`.

Cette vérification protège la cohérence des données en mode séquentiel.
En exécution concurrente, l'appel doit être protégé par le Resource Manager /
synchronisation M4 afin d'éviter une course entre vérification et insertion.

## Adaptateur Decision Engine

`decision_adapter.c` convertit le modèle commun vers `FlightRequest` et
`GateData`. `deadline_minutes` est fourni par l'appelant : il n'est pas
déduit arbitrairement des heures d'arrivée/départ. Les types GateStatus et
AirportGateStatus sont convertis explicitement.

## Temps

- `AirportEvent.timestamp` : temps civil/epoch pour dater l'événement.
- Mesure de latence et temps d'exécution : utiliser `clock_gettime(CLOCK_MONOTONIC)`
  dans les composants de mesure, hors de l'horodatage civil.

## Compilation et tests

Sous Linux/WSL avec GCC :
```
make clean
make test
```

Les tests vérifient le stockage de vols/portes, la compatibilité, les conflits
d'intervalles, l'application d'événements et le flux Simulator -> Event Manager
-> State Manager.

## Limites connues

- Stockage statique en mémoire, capacité bornée.
- Pas de persistance.
- Pas de déduplication d'event_id.
- Callback synchrone unique.
- Pas de verrou interne : synchronisation externe obligatoire.
- Le simulateur utilise un temps synthétique déterministe pour les tests.
- La réservation finale appartient au Resource Manager.
