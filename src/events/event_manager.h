#ifndef EVENT_MANAGER_H
#define EVENT_MANAGER_H

#include "event_types.h"

typedef enum {
    EVENT_MANAGER_OK = 0,
    EVENT_MANAGER_INVALID_ARGUMENT,
    EVENT_MANAGER_INVALID_EVENT,
    EVENT_MANAGER_DELIVERY_FAILED
} EventManagerStatus;

typedef int (*EventHandler)(const AirportEvent *event, void *context);

typedef struct {
    EventHandler handler;
    void *context;
} EventManager;

EventManagerStatus event_manager_init(EventManager *manager,
                                      EventHandler handler,
                                      void *context);
EventManagerStatus event_validate(const AirportEvent *event);
EventManagerStatus event_manager_publish(EventManager *manager,
                                          const AirportEvent *event);

#endif
