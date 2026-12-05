
#ifndef EVENT_MANAGER_H
#define EVENT_MANAGER_H

#include "event_types.h"

/* Résultats possibles des opérations de l'Event Manager */
typedef enum
{
    EVENT_MANAGER_OK = 0,
    EVENT_MANAGER_INVALID_ARGUMENT,
    EVENT_MANAGER_INVALID_EVENT,
    EVENT_MANAGER_DELIVERY_FAILED
} EventManagerStatus;

/*
 * Fonction appelée pour transmettre un événement
 * à un composant destinataire.
 *
 * Retour :
 *   0     : transmission réussie
 *   autre : échec de transmission
 */
typedef int (*EventHandler)(
    const AirportEvent *event,
    void *context);

/* Structure du gestionnaire d'événements */
typedef struct
{
    EventHandler handler;
    void *context;
} EventManager;

/* Initialise le gestionnaire */
EventManagerStatus event_manager_init(
    EventManager *manager,
    EventHandler handler,
    void *context);

/* Vérifie la validité d'un événement */
EventManagerStatus event_validate(
    const AirportEvent *event);

/* Valide puis transmet un événement */
EventManagerStatus event_manager_publish(
    EventManager *manager,
    const AirportEvent *event);

#endif
