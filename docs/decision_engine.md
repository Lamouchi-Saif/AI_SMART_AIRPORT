# Smart Gate Decision Engine

## 1. Purpose

The Decision Engine evaluates flight gate requests and recommends a suitable
gate assignment or reassignment.

It supports two decision modes:

- Fixed mode: uses the estimated occupancy duration provided by the airport state.
- AI-assisted mode: uses valid AI occupancy predictions when available.

The engine does not reserve gates or modify the shared airport state.
The final reservation must be validated and protected by the synchronization
and resource-management module.

## 2. Interface

Main header:

`src/decision/decision_engine.h`

Implementation:

`src/decision/decision_engine.c`

Main functions:

- `evaluate_gate_fixed(...)`
- `evaluate_gate_ai(...)`

Both functions return a `GateDecision` structure.

## 3. Input Data

### FlightRequest

Contains:

- `flight_id`: flight identifier.
- `current_gate_id`: currently assigned gate, or an empty string.
- `deadline_minutes`: remaining time before the operational deadline.
- `is_critical`: indicates whether the flight is operationally critical.

### GateData

Contains:

- `gate_id`: gate identifier.
- `status`: available or unavailable.
- `is_compatible`: indicates whether the gate can serve the flight.
- `estimated_occupancy_minutes`: fixed occupancy estimate.

### GatePrediction

Contains:

- `gate_id`: identifier of the predicted gate.
- `predicted_occupancy_minutes`: AI-predicted occupancy duration.
- `confidence`: prediction confidence.
- `inference_time_ms`: inference execution time in milliseconds.

## 4. Decision Logic

The engine first validates the flight and gate input data.

It then considers only gates that:

1. Have a valid identifier.
2. Are compatible with the flight.
3. Are marked as available.
4. Have a non-negative estimated occupancy duration.

Unavailable and incompatible gates are never selected.

Among eligible gates, the engine selects the gate with the lowest
occupancy score. If scores are equal, the first eligible gate in the input
array is retained.

## 5. Fixed and AI-Assisted Modes

### Fixed mode

`evaluate_gate_fixed()` uses `estimated_occupancy_minutes` as the score.

### AI-assisted mode

`evaluate_gate_ai()` looks for a prediction matching each eligible gate.

A prediction is accepted only when:

- Confidence is at least 0.60 and no greater than 1.0.
- Predicted occupancy is non-negative.
- Inference time is finite and non-negative.

If a prediction is missing or invalid, the engine falls back to the
fixed occupancy estimate for that gate.

The `used_ai` output indicates whether the selected gate's score came
from an accepted AI prediction.

The `inference_time_ms` output accumulates the accepted inference times
for eligible gates evaluated during the decision.

## 6. Operational Priority

The engine assigns a priority according to the remaining deadline:

| Condition | Priority |
| --- | --- |
| Critical flight or deadline <= 5 minutes | CRITICAL |
| Deadline <= 15 minutes | HIGH |
| Deadline <= 30 minutes | MEDIUM |
| Otherwise | LOW |

This priority is an operational decision attribute.
It does not replace the RM, DM or EDF real-time scheduling algorithms.

## 7. Decision Outputs

The engine can return:

- `ACTION_ASSIGN`: a gate is selected for a flight without a current gate.
- `ACTION_REASSIGN`: a gate is selected for a flight with a current gate.
- `ACTION_WAIT`: no compatible available gate can currently be selected.
- `ACTION_REJECT`: invalid flight/gate input or no compatible gate exists.

The result also contains the selected gate, priority, decision score,
AI usage information, inference time and a textual reason.

## 8. Synchronization Boundary

The Decision Engine only evaluates and recommends a gate.

Before an assignment is committed, the resource-management module must
revalidate gate availability and compatibility while holding the required
synchronization protection.

This prevents two concurrent requests from reserving the same gate.

## 9. Tests

The independent unit tests are located in:

`tests/test_decision_engine.c`

The current test suite covers:

- Smart gate reassignment.
- Fixed versus AI-assisted selection.
- Low-confidence AI fallback.
- Unavailable gate protection.
- Waiting when no gate is available.
- Rejection when no compatible gate exists.
- Critical priority.
- Partial prediction lists.
- Missing predictions.
- Invalid prediction count.

Evidence is stored in:

`reports/evidence/`

The current tests use controlled prediction data. They validate the
decision logic, not integration with the trained AI model.
