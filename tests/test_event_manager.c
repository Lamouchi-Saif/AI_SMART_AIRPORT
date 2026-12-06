
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <time.h>

#include "../src/events/event_manager.h"

/* Compteur utilisé pour vérifier les transmissions */
typedef struct
{
    int call_count;
    int should_fail;
} HandlerContext;

/* Callback de test simulant un composant destinataire */
static int test_event_handler(
    const AirportEvent *event,
    void *context)
{
    HandlerContext *handler_context = context;

    assert(event != NULL);

    handler_context->call_count++;

    return handler_context->should_fail ? -1 : 0;
}

/* Création d'un événement valide */
static AirportEvent create_valid_event(void)
{
    AirportEvent event = {
        .event_id = "EVT001",
        .type = EVENT_FLIGHT_ARRIVED,
        .source = "FlightMonitor",
        .timestamp = time(NULL),
        .flight_id = "TU701",
        .gate_id = "",
        .delay_minutes = 0};

    return event;
}

/* Test d'un événement valide */
static void test_valid_event(void)
{
    AirportEvent event = create_valid_event();

    assert(event_validate(&event) == EVENT_MANAGER_OK);

    printf("Test valid event: PASSED\n");
}

/* Test d'un pointeur NULL */
static void test_null_event(void)
{
    assert(event_validate(NULL) == EVENT_MANAGER_INVALID_ARGUMENT);

    printf("Test null event: PASSED\n");
}

/* Test d'un identifiant d'événement manquant */
static void test_missing_event_id(void)
{
    AirportEvent event = create_valid_event();
    event.event_id[0] = '\0';

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test missing event ID: PASSED\n");
}

/* Test d'une source manquante */
static void test_missing_source(void)
{
    AirportEvent event = create_valid_event();
    event.source[0] = '\0';

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test missing source: PASSED\n");
}

/* Test d'un timestamp invalide */
static void test_invalid_timestamp(void)
{
    AirportEvent event = create_valid_event();
    event.timestamp = 0;

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test invalid timestamp: PASSED\n");
}

/* Test d'un vol sans identifiant */
static void test_missing_flight_id(void)
{
    AirportEvent event = create_valid_event();
    event.flight_id[0] = '\0';

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test missing flight ID: PASSED\n");
}

/* Test d'un retard valide */
static void test_valid_flight_delay(void)
{
    AirportEvent event = create_valid_event();

    event.type = EVENT_FLIGHT_DELAYED;
    event.delay_minutes = 20;

    assert(event_validate(&event) == EVENT_MANAGER_OK);

    printf("Test valid flight delay: PASSED\n");
}

/* Test d'un retard nul */
static void test_zero_flight_delay(void)
{
    AirportEvent event = create_valid_event();

    event.type = EVENT_FLIGHT_DELAYED;
    event.delay_minutes = 0;

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test zero flight delay: PASSED\n");
}

/* Test d'une porte sans identifiant */
static void test_missing_gate_id(void)
{
    AirportEvent event = create_valid_event();

    event.type = EVENT_GATE_UNAVAILABLE;
    event.gate_id[0] = '\0';

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test missing gate ID: PASSED\n");
}

/* Test d'un type d'événement inconnu */
static void test_unknown_event_type(void)
{
    AirportEvent event = create_valid_event();

    event.type = (AirportEventType)99;

    assert(event_validate(&event) == EVENT_MANAGER_INVALID_EVENT);

    printf("Test unknown event type: PASSED\n");
}

/* Test d'initialisation du gestionnaire */
static void test_event_manager_init(void)
{
    EventManager manager;
    HandlerContext context = {0, 0};

    assert(event_manager_init(
               &manager,
               test_event_handler,
               &context) == EVENT_MANAGER_OK);

    printf("Test event manager initialization: PASSED\n");
}

/* Test de publication réussie */
static void test_successful_publish(void)
{
    EventManager manager;
    HandlerContext context = {0, 0};

    AirportEvent event = create_valid_event();

    assert(event_manager_init(
               &manager,
               test_event_handler,
               &context) == EVENT_MANAGER_OK);

    assert(event_manager_publish(
               &manager,
               &event) == EVENT_MANAGER_OK);

    assert(context.call_count == 1);

    printf("Test successful publish: PASSED\n");
}

/* Un événement invalide ne doit pas être transmis */
static void test_invalid_event_not_published(void)
{
    EventManager manager;
    HandlerContext context = {0, 0};

    AirportEvent event = create_valid_event();
    event.flight_id[0] = '\0';

    event_manager_init(&manager, test_event_handler, &context);

    assert(event_manager_publish(
               &manager,
               &event) == EVENT_MANAGER_INVALID_EVENT);

    assert(context.call_count == 0);

    printf("Test invalid event not published: PASSED\n");
}

/* Test d'échec de transmission */
static void test_delivery_failure(void)
{
    EventManager manager;
    HandlerContext context = {0, 1};

    AirportEvent event = create_valid_event();

    event_manager_init(&manager, test_event_handler, &context);

    assert(event_manager_publish(
               &manager,
               &event) == EVENT_MANAGER_DELIVERY_FAILED);

    assert(context.call_count == 1);

    printf("Test delivery failure: PASSED\n");
}

int main(void)
{
    printf("===== EVENT MANAGER TESTS =====\n\n");

    test_valid_event();
    test_null_event();
    test_missing_event_id();
    test_missing_source();
    test_invalid_timestamp();
    test_missing_flight_id();
    test_valid_flight_delay();
    test_zero_flight_delay();
    test_missing_gate_id();
    test_unknown_event_type();
    test_event_manager_init();
    test_successful_publish();
    test_invalid_event_not_published();
    test_delivery_failure();

    printf("\n===== ALL TESTS PASSED =====\n");

    return 0;
}
