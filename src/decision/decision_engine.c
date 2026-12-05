
#include "decision_engine.h"

#include <stdio.h>
#include <string.h>
#include <float.h>
#include <math.h>

#define AI_CONFIDENCE_THRESHOLD 0.60

static GateDecision create_decision(void)
{
    GateDecision decision = {0};

    decision.action = ACTION_REJECT;
    decision.priority = PRIORITY_LOW;
    decision.decision_score = DBL_MAX;

    snprintf(decision.reason, sizeof(decision.reason),
             "Decision not evaluated");

    return decision;
}

static Priority calculate_priority(FlightRequest flight)
{
    if (flight.is_critical || flight.deadline_minutes <= 5)
        return PRIORITY_CRITICAL;

    if (flight.deadline_minutes <= 15)
        return PRIORITY_HIGH;

    if (flight.deadline_minutes <= 30)
        return PRIORITY_MEDIUM;

    return PRIORITY_LOW;
}

static int find_prediction(
    const GatePrediction predictions[],
    int prediction_count,
    const char *gate_id
)
{
    int i;

    if (predictions == NULL || prediction_count <= 0)
        return -1;

    for (i = 0; i < prediction_count; i++) {
        if (strcmp(predictions[i].gate_id, gate_id) == 0)
            return i;
    }

    return -1;
}

static int valid_flight(FlightRequest flight)
{
    return flight.flight_id[0] != '\0'
        && flight.deadline_minutes >= 0
        && (flight.is_critical == 0 || flight.is_critical == 1);
}

static GateDecision evaluate(
    FlightRequest flight,
    const GateData gates[],
    int gate_count,
    const GatePrediction predictions[],
    int prediction_count,
    int use_ai
)
{
    GateDecision decision = create_decision();

    int i;
    int compatible_gate_found = 0;
    int available_gate_found = 0;
    int best_index = -1;

    double best_score = DBL_MAX;

    if (!valid_flight(flight) || gates == NULL || gate_count <= 0) {
        snprintf(decision.reason, sizeof(decision.reason),
                 "Invalid flight or gate data");
        return decision;
    }

    if (use_ai && prediction_count < 0) {
        snprintf(decision.reason, sizeof(decision.reason),
                 "Invalid prediction count");
        return decision;
    }

    if (use_ai && prediction_count > 0 && predictions == NULL) {
        snprintf(decision.reason, sizeof(decision.reason),
                 "Missing prediction data");
        return decision;
    }

    decision.priority = calculate_priority(flight);

    for (i = 0; i < gate_count; i++) {
        double score;
        int prediction_index = -1;
        int used_prediction = 0;

        if (gates[i].gate_id[0] == '\0')
            continue;

        if (!gates[i].is_compatible)
            continue;

        compatible_gate_found = 1;

        if (gates[i].status != GATE_AVAILABLE)
            continue;

        if (gates[i].estimated_occupancy_minutes < 0)
            continue;

        available_gate_found = 1;

        score = gates[i].estimated_occupancy_minutes;

        if (use_ai && predictions != NULL) {
            prediction_index = find_prediction(
                predictions,
                prediction_count,
                gates[i].gate_id
            );

            if (prediction_index >= 0) {
                const GatePrediction prediction =
                    predictions[prediction_index];

                if (prediction.confidence >= AI_CONFIDENCE_THRESHOLD
                    && prediction.confidence <= 1.0
                    && prediction.predicted_occupancy_minutes >= 0
                    && isfinite(prediction.inference_time_ms)
                    && prediction.inference_time_ms >= 0.0) {

                    score = prediction.predicted_occupancy_minutes;
                    used_prediction = 1;

                    decision.inference_time_ms +=
                        prediction.inference_time_ms;
                }
            }
        }

        if (score < best_score) {
            best_score = score;
            best_index = i;
            decision.used_ai = used_prediction;
        }
    }

    if (!compatible_gate_found) {
        decision.action = ACTION_REJECT;

        snprintf(decision.reason, sizeof(decision.reason),
                 "No compatible gate found");

        return decision;
    }

    if (!available_gate_found || best_index < 0) {
        decision.action = ACTION_WAIT;

        snprintf(decision.reason, sizeof(decision.reason),
                 "Waiting for a compatible gate");

        return decision;
    }

    if (flight.current_gate_id[0] == '\0')
        decision.action = ACTION_ASSIGN;
    else
        decision.action = ACTION_REASSIGN;

    snprintf(decision.selected_gate_id,
             sizeof(decision.selected_gate_id),
             "%s", gates[best_index].gate_id);

    decision.decision_score = best_score;

    snprintf(decision.reason, sizeof(decision.reason),
             decision.used_ai
                 ? "Selected using AI prediction"
                 : "Selected using fixed estimation");

    return decision;
}

GateDecision evaluate_gate_fixed(
    FlightRequest flight,
    const GateData gates[],
    int gate_count
)
{
    return evaluate(
        flight, gates, gate_count,
        NULL, 0, 0
    );
}

GateDecision evaluate_gate_ai(
    FlightRequest flight,
    const GateData gates[],
    int gate_count,
    const GatePrediction predictions[],
    int prediction_count
)
{
    return evaluate(
        flight, gates, gate_count,
        predictions, prediction_count, 1
    );
}

const char *priority_to_string(Priority priority)
{
    switch (priority) {
        case PRIORITY_LOW: return "LOW";
        case PRIORITY_MEDIUM: return "MEDIUM";
        case PRIORITY_HIGH: return "HIGH";
        case PRIORITY_CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

const char *action_to_string(DecisionAction action)
{
    switch (action) {
        case ACTION_ASSIGN: return "ASSIGN";
        case ACTION_REASSIGN: return "REASSIGN";
        case ACTION_WAIT: return "WAIT";
        case ACTION_REJECT: return "REJECT";
        default: return "UNKNOWN";
    }
}
