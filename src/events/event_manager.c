#include "event_manager.h"
#include <string.h>

static int valid_string(const char *s, size_t n)
{
    const char *end;
    if (s == NULL || n == 0) return 0;
    end = (const char *)memchr(s, '\0', n);
    return end != NULL && end != s;
}

EventManagerStatus event_validate(const AirportEvent *e)
{
    if (e == NULL) return EVENT_MANAGER_INVALID_ARGUMENT;
    if (!valid_string(e->event_id, EVENT_ID_SIZE) ||
        !valid_string(e->source, EVENT_SOURCE_SIZE) ||
        e->timestamp <= 0)
        return EVENT_MANAGER_INVALID_EVENT;

    switch (e->type) {
    case EVENT_FLIGHT_ARRIVED:
    case EVENT_FLIGHT_CANCELLED:
    case EVENT_GATE_ASSIGNMENT_REQUESTED:
        return valid_string(e->flight_id, AIRPORT_FLIGHT_ID_SIZE)
            ? EVENT_MANAGER_OK : EVENT_MANAGER_INVALID_EVENT;
    case EVENT_FLIGHT_DELAYED:
        return valid_string(e->flight_id, AIRPORT_FLIGHT_ID_SIZE) &&
               e->delay_minutes > 0
            ? EVENT_MANAGER_OK : EVENT_MANAGER_INVALID_EVENT;
    case EVENT_GATE_UNAVAILABLE:
    case EVENT_GATE_AVAILABLE:
        return valid_string(e->gate_id, AIRPORT_GATE_ID_SIZE)
            ? EVENT_MANAGER_OK : EVENT_MANAGER_INVALID_EVENT;
    default:
        return EVENT_MANAGER_INVALID_EVENT;
    }
}

EventManagerStatus event_manager_init(EventManager *m,
                                      EventHandler handler,
                                      void *context)
{
    if (m == NULL || handler == NULL) return EVENT_MANAGER_INVALID_ARGUMENT;
    m->handler = handler;
    m->context = context;
    return EVENT_MANAGER_OK;
}

EventManagerStatus event_manager_publish(EventManager *m,
                                          const AirportEvent *e)
{
    EventManagerStatus st;
    if (m == NULL || m->handler == NULL || e == NULL)
        return EVENT_MANAGER_INVALID_ARGUMENT;
    st = event_validate(e);
    if (st != EVENT_MANAGER_OK) return st;
    return m->handler(e, m->context) == 0
        ? EVENT_MANAGER_OK : EVENT_MANAGER_DELIVERY_FAILED;
}
