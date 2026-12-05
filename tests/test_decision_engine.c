
#include <stdio.h>
#include <assert.h>
#include <string.h>

#include "../src/decision/decision_engine.h"

static void test_smart_gate_reassignment(void)
{
    FlightRequest flight = {
        .flight_id = "TU701",
        .current_gate_id = "G12",
        .deadline_minutes = 20,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_UNAVAILABLE, 1, 30},
        {"G15", GATE_AVAILABLE, 1, 20},
        {"G18", GATE_AVAILABLE, 1, 12}
    };

    GateDecision result =
        evaluate_gate_fixed(flight, gates, 3);

    assert(result.action == ACTION_REASSIGN);
    assert(strcmp(result.selected_gate_id, "G18") == 0);

    printf("Test smart gate reassignment: PASSED\n");
}

static void test_fixed_vs_ai(void)
{
    FlightRequest flight = {
        .flight_id = "TU701",
        .current_gate_id = "G12",
        .deadline_minutes = 20,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_UNAVAILABLE, 1, 30},
        {"G15", GATE_AVAILABLE, 1, 20},
        {"G18", GATE_AVAILABLE, 1, 12}
    };

    GatePrediction predictions[] = {
        {"G12", 30, 0.95, 1.0},
        {"G15", 5, 0.95, 1.5},
        {"G18", 15, 0.95, 1.2}
    };

    GateDecision fixed =
        evaluate_gate_fixed(flight, gates, 3);

    GateDecision intelligent =
        evaluate_gate_ai(flight, gates, 3, predictions, 3);

    assert(strcmp(fixed.selected_gate_id, "G18") == 0);
    assert(strcmp(intelligent.selected_gate_id, "G15") == 0);
    assert(intelligent.used_ai == 1);

    printf("Test fixed vs AI: PASSED\n");
}

static void test_ai_low_confidence_fallback(void)
{
    FlightRequest flight = {
        .flight_id = "TU701",
        .current_gate_id = "G12",
        .deadline_minutes = 20,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_UNAVAILABLE, 1, 30},
        {"G15", GATE_AVAILABLE, 1, 20},
        {"G18", GATE_AVAILABLE, 1, 12}
    };

    GatePrediction predictions[] = {
        {"G15", 2, 0.30, 1.5},
        {"G18", 15, 0.40, 1.2}
    };

    GateDecision result =
        evaluate_gate_ai(flight, gates, 3, predictions, 2);

    assert(strcmp(result.selected_gate_id, "G18") == 0);
    assert(result.used_ai == 0);

    printf("Test low AI confidence fallback: PASSED\n");
}

static void test_unavailable_gate_never_selected(void)
{
    FlightRequest flight = {
        .flight_id = "TU702",
        .current_gate_id = "",
        .deadline_minutes = 40,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_UNAVAILABLE, 1, 1},
        {"G15", GATE_AVAILABLE, 1, 15}
    };

    GatePrediction predictions[] = {
        {"G12", 1, 0.99, 1.0},
        {"G15", 15, 0.99, 1.0}
    };

    GateDecision result =
        evaluate_gate_ai(flight, gates, 2, predictions, 2);

    assert(result.action == ACTION_ASSIGN);
    assert(strcmp(result.selected_gate_id, "G15") == 0);

    printf("Test unavailable gate protection: PASSED\n");
}

static void test_wait_when_no_gate_available(void)
{
    FlightRequest flight = {
        .flight_id = "TU703",
        .current_gate_id = "",
        .deadline_minutes = 10,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_UNAVAILABLE, 1, 10},
        {"G15", GATE_UNAVAILABLE, 1, 20}
    };

    GateDecision result =
        evaluate_gate_fixed(flight, gates, 2);

    assert(result.action == ACTION_WAIT);
    assert(result.selected_gate_id[0] == '\0');

    printf("Test wait when no gate is available: PASSED\n");
}

static void test_reject_incompatible_gates(void)
{
    FlightRequest flight = {
        .flight_id = "TU704",
        .current_gate_id = "",
        .deadline_minutes = 30,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_AVAILABLE, 0, 10},
        {"G15", GATE_AVAILABLE, 0, 15}
    };

    GateDecision result =
        evaluate_gate_fixed(flight, gates, 2);

    assert(result.action == ACTION_REJECT);

    printf("Test incompatible gates rejection: PASSED\n");
}

static void test_critical_priority(void)
{
    FlightRequest flight = {
        .flight_id = "TU705",
        .current_gate_id = "",
        .deadline_minutes = 4,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G18", GATE_AVAILABLE, 1, 10}
    };

    GateDecision result =
        evaluate_gate_fixed(flight, gates, 1);

    assert(result.priority == PRIORITY_CRITICAL);

    printf("Test critical priority: PASSED\n");
}

static void test_prediction_count(void)
{
    FlightRequest flight = {
        .flight_id = "TU706",
        .current_gate_id = "",
        .deadline_minutes = 40,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G15", GATE_AVAILABLE, 1, 20},
        {"G18", GATE_AVAILABLE, 1, 12}
    };

    GatePrediction predictions[] = {
        {"G15", 5, 0.95, 1.0}
    };

    GateDecision result =
        evaluate_gate_ai(flight, gates, 2, predictions, 1);

    assert(result.action == ACTION_ASSIGN);
    assert(strcmp(result.selected_gate_id, "G15") == 0);
    assert(result.used_ai == 1);

    printf("Test prediction count: PASSED\n");
}

static void test_unavailable_gate_with_high_ai_confidence(void)
{
    FlightRequest flight = {
        .flight_id = "TU707",
        .current_gate_id = "",
        .deadline_minutes = 40,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G12", GATE_UNAVAILABLE, 1, 20},
        {"G18", GATE_AVAILABLE, 1, 15}
    };

    GatePrediction predictions[] = {
        {"G12", 1, 0.99, 1.0},
        {"G18", 15, 0.99, 1.0}
    };

    GateDecision result =
        evaluate_gate_ai(flight, gates, 2, predictions, 2);

    assert(strcmp(result.selected_gate_id, "G18") == 0);

    printf("Test unavailable gate with high AI confidence: PASSED\n");
}

static void test_missing_predictions(void)
{
    FlightRequest flight = {
        .flight_id = "TU708",
        .current_gate_id = "",
        .deadline_minutes = 40,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G15", GATE_AVAILABLE, 1, 20},
        {"G18", GATE_AVAILABLE, 1, 12}
    };

    GateDecision result =
        evaluate_gate_ai(flight, gates, 2, NULL, 0);

    assert(strcmp(result.selected_gate_id, "G18") == 0);
    assert(result.used_ai == 0);

    printf("Test missing predictions fallback: PASSED\n");
}

static void test_invalid_prediction_count(void)
{
    FlightRequest flight = {
        .flight_id = "TU709",
        .current_gate_id = "",
        .deadline_minutes = 40,
        .is_critical = 0
    };

    GateData gates[] = {
        {"G18", GATE_AVAILABLE, 1, 12}
    };

    GateDecision result =
        evaluate_gate_ai(flight, gates, 1, NULL, -1);

    assert(result.action == ACTION_REJECT);

    printf("Test invalid prediction count: PASSED\n");
}

int main(void)
{
    printf("===== SMART GATE DECISION ENGINE TESTS =====\n\n");

    test_smart_gate_reassignment();
    test_fixed_vs_ai();
    test_ai_low_confidence_fallback();
    test_unavailable_gate_never_selected();
    test_wait_when_no_gate_available();
    test_reject_incompatible_gates();
    test_critical_priority();
    test_prediction_count();
    test_unavailable_gate_with_high_ai_confidence();
    test_missing_predictions();
    test_invalid_prediction_count();

    printf("\n===== ALL TESTS PASSED =====\n");

    return 0;
}
