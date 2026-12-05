
#ifndef DECISION_ENGINE_H
#define DECISION_ENGINE_H

#define GATE_ID_SIZE 8
#define FLIGHT_ID_SIZE 16
#define DECISION_REASON_SIZE 128

typedef enum {
    GATE_UNAVAILABLE = 0,
    GATE_AVAILABLE = 1
} GateStatus;

typedef enum {
    PRIORITY_LOW = 1,
    PRIORITY_MEDIUM = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_CRITICAL = 4
} Priority;

typedef enum {
    ACTION_ASSIGN,
    ACTION_REASSIGN,
    ACTION_WAIT,
    ACTION_REJECT
} DecisionAction;

typedef struct {
    char flight_id[FLIGHT_ID_SIZE];
    char current_gate_id[GATE_ID_SIZE];
    int deadline_minutes;
    int is_critical;
} FlightRequest;

typedef struct {
    char gate_id[GATE_ID_SIZE];
    GateStatus status;
    int is_compatible;
    int estimated_occupancy_minutes;
} GateData;

typedef struct {
    char gate_id[GATE_ID_SIZE];
    int predicted_occupancy_minutes;
    double confidence;
    double inference_time_ms;
} GatePrediction;

typedef struct {
    DecisionAction action;
    Priority priority;
    char selected_gate_id[GATE_ID_SIZE];
    double decision_score;
    double inference_time_ms;
    int used_ai;
    char reason[DECISION_REASON_SIZE];
} GateDecision;

GateDecision evaluate_gate_fixed(
    FlightRequest flight,
    const GateData gates[],
    int gate_count
);

GateDecision evaluate_gate_ai(
    FlightRequest flight,
    const GateData gates[],
    int gate_count,
    const GatePrediction predictions[],
    int prediction_count
);

const char *priority_to_string(Priority priority);
const char *action_to_string(DecisionAction action);

#endif
