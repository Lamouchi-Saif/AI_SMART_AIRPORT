
#include "event_manager.h"

#include <string.h>

/*
 * Vérifie qu'un identifiant est non vide
 * et qu'il contient un caractère nul dans
 * la limite de sa capacité.
 */
static int is_valid_string(const char *value, size_t size)
{
    if (value == NULL || size == 0)
    {
        return 0;
    }

    const char *terminator = memchr(value, '\0', size);

    return terminator != NULL && terminator != value;
}

/* Validation d'un événement */
EventManagerStatus event_validate(const AirportEvent *event)
{
    if (event == NULL)
    {
        return EVENT_MANAGER_INVALID_ARGUMENT;
    }

    if (!is_valid_string(event->event_id, EVENT_ID_SIZE) ||
        !is_valid_string(event->source, EVENT_SOURCE_SIZE))
    {
        return EVENT_MANAGER_INVALID_EVENT;
    }

    if (event->timestamp <= 0)
    {
        return EVENT_MANAGER_INVALID_EVENT;
    }

    switch (event->type)
    {

    case EVENT_FLIGHT_ARRIVED:
    case EVENT_FLIGHT_CANCELLED:
    case EVENT_GATE_ASSIGNMENT_REQUESTED:

        if (!is_valid_string(
                event->flight_id,
                AIRPORT_FLIGHT_ID_SIZE))
        {
            return EVENT_MANAGER_INVALID_EVENT;
        }
        break;

    case EVENT_FLIGHT_DELAYED:

        if (!is_valid_string(
                event->flight_id,
                AIRPORT_FLIGHT_ID_SIZE) ||
            event->delay_minutes <= 0)
        {
            return EVENT_MANAGER_INVALID_EVENT;
        }
        break;

    case EVENT_GATE_UNAVAILABLE:
    case EVENT_GATE_AVAILABLE:

        if (!is_valid_string(
                event->gate_id,
                AIRPORT_GATE_ID_SIZE))
        {
            return EVENT_MANAGER_INVALID_EVENT;
        }
        break;

    default:
        return EVENT_MANAGER_INVALID_EVENT;
    }

    return EVENT_MANAGER_OK;
}

/* Initialisation du gestionnaire */
EventManagerStatus event_manager_init(
    EventManager *manager,
    EventHandler handler,
    void *context)
{
    if (manager == NULL || handler == NULL)
    {
        return EVENT_MANAGER_INVALID_ARGUMENT;
    }

    manager->handler = handler;
    manager->context = context;

    return EVENT_MANAGER_OK;
}

/* Validation et transmission d'un événement */
EventManagerStatus event_manager_publish(
    EventManager *manager,
    const AirportEvent *event)
{
    if (manager == NULL || manager->handler == NULL ||
        event == NULL)
    {
        return EVENT_MANAGER_INVALID_ARGUMENT;
    }

    EventManagerStatus validation_status = event_validate(event);

    if (validation_status != EVENT_MANAGER_OK)
    {
        return validation_status;
    }

    if (manager->handler(event, manager->context) != 0)
    {
        return EVENT_MANAGER_DELIVERY_FAILED;
    }

    return EVENT_MANAGER_OK;
}
