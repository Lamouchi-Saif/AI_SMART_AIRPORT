# AI Smart Airport — Development Branch

## 1. Purpose

The `dev` branch contains the complete implementation of the AI Smart Airport project.

The selected application scenario is **Smart Gate Management**, an intelligent real-time boarding gate allocation system.

The application simulates airport events, monitors flight and gate states, predicts gate occupancy information, handles concurrent requests and produces gate-allocation or reassignment decisions.

This branch includes:

- Core application and event management.
- Smart Gate scenario simulation.
- AI model and inference interface.
- POSIX threads and real-time task execution.
- Synchronization and resource management.
- RM, DM and EDF scheduling.
- AI-assisted decision-making.
- Distributed communication.
- Unit, integration, concurrency and performance tests.

All application development must take place in this branch.

## 2. Selected Scenario and Functional Requirements

### 2.1 Airport Simulation

The initial simulation contains:

**Boarding gates**

- G12
- G15
- G18

**Flights**

- Three to five simulated flights initially.
- Each flight has an identifier, scheduled times, estimated arrival time and assigned gate.

The simulation must support the following events:

| Event                       | Description                           |
| --------------------------- | ------------------------------------- |
| `FLIGHT_GATE_REQUEST`       | A flight requests a gate assignment   |
| `GATE_UNAVAILABLE`          | A gate becomes unavailable            |
| `GATE_AVAILABLE`            | A gate becomes available              |
| `GATE_OCCUPIED`             | A gate becomes occupied               |
| `GATE_RELEASED`             | A flight releases its assigned gate   |
| `FLIGHT_DELAY`              | A flight's estimated schedule changes |
| `GATE_REASSIGNMENT_REQUEST` | A flight requires another gate        |
| `GATE_ASSIGNMENT_COMPLETED` | A gate assignment is confirmed        |

These event names are proposed identifiers. Their final representation must be agreed upon by the team.

### 2.2 Core Functional Requirements

The system must:

1. Receive and validate airport events.
2. Maintain a consistent representation of flights and gates.
3. Detect unavailable or occupied gates.
4. Identify flights affected by gate disruptions.
5. Find alternative gates satisfying assignment constraints.
6. Use AI predictions to support gate-allocation decisions.
7. Prevent conflicting gate reservations.
8. Publish assignment and reassignment decisions.
9. Record event timestamps and decision response times.

### 2.3 Core Resource Constraint

A gate must never be assigned to two flights during overlapping occupancy intervals.

Gate allocation and reassignment operations must therefore be synchronized.

AI predictions can assist the decision process, but the final assignment must always pass deterministic availability and compatibility checks.

## 3. Validated Distributed Software Architecture

The architecture consists of three logical deployment nodes.

### 3.1 Airport Core — C

Responsibilities:

- Event Manager
- Airport State Manager
- Resource Manager

This node handles airport events, maintains operational state
and protects shared gate resources.

### 3.2 AI Service — Python

Responsibilities:

- AI Predictor
- Dataset processing
- Model training and evaluation
- Prediction inference

The service estimates gate occupancy duration and future
availability.

It must return predictions within a defined response-time budget.

It cannot directly reserve or release gates.

### 3.3 Decision & Scheduling — C

Responsibilities:

- Decision Engine
- Real-Time Task Scheduler

The Decision Engine evaluates candidate gates using airport
state, operational constraints and AI predictions.

The Real-Time Task Scheduler manages the execution of
real-time tasks.

### 3.4 Functional Component Mapping

| Functional Component      | Deployment Node          | Technology      |
| ------------------------- | ------------------------ | --------------- |
| Airport Event Sources     | Airport Core / Simulator | C               |
| Event Manager             | Airport Core             | C               |
| Airport State Manager     | Airport Core             | C               |
| AI Predictor              | AI Service               | Python          |
| Decision Engine           | Decision & Scheduling    | C               |
| Resource Manager          | Airport Core             | C               |
| Notification & Monitoring | Cross-node / Monitoring  | To be specified |

The final placement of supporting simulation and monitoring
processes will be documented during implementation design.

## 4. Module Ownership

| Module                    | Responsible              | Main deliverables                                                 |
| ------------------------- | ------------------------ | ----------------------------------------------------------------- |
| Core and event management | Member 1 - Lamouchi Seif | Architecture, event manager, airport state and scenario simulator |
| AI                        | Member 2                 | Dataset, trained model, inference interface                       |
| Real-time execution       | Member 3                 | POSIX threads, task definitions and timing measurements           |
| Synchronization           | Member 4                 | Semaphores, monitors and resource protection                      |
| Scheduling                | Member 5                 | RM, DM, EDF and execution timelines                               |
| Intelligent decisions     | Member 6                 | AI-based prioritization and decision engine                       |
| Distributed communication | Member 7                 | Nodes, message protocol, communication and latency tests          |

## 5. Module Interfaces and Integration

Modules must communicate through agreed interfaces instead of directly manipulating one another's internal implementation.

The following contracts must be defined before integration.

### 5.1 Core and Event Manager

Responsible for:

- Receiving or generating airport events.
- Validating event structure and content.
- Assigning event identifiers and timestamps.
- Dispatching events to relevant modules.
- Maintaining or updating the scenario state.
- Recording event-processing information.

The Event Manager must not directly implement the internal AI model or scheduling algorithms.

### 5.2 Airport State and Gate Model

The airport state must represent at least:

**Gate information**

- Gate identifier.
- Availability status.
- Current assigned flight, if any.
- Estimated occupancy interval.
- Compatibility constraints, if modeled.

**Flight information**

- Flight identifier.
- Scheduled arrival and departure times.
- Estimated arrival time.
- Current gate assignment.
- Assignment status.

All updates must preserve the consistency of shared state.

### 5.3 AI Interface

The selected AI problem is the prediction of gate occupancy duration or estimation of future gate availability.

The AI module must define:

- Input features.
- Model output.
- Prediction confidence or relevant evaluation information.
- Inference execution time.

The interface must allow the decision module to retrieve predictions without depending on the internal implementation of the model.

The AI module provides estimates; it does not directly reserve or release gates.

### 5.4 Real-Time Task Interface

Must define:

- Task identifier.
- Task type.
- Execution-time estimate.
- Period, when applicable.
- Deadline.
- Criticality.
- Activation conditions.

The task model must distinguish periodic, sporadic and aperiodic tasks.

### 5.5 Synchronization Interface

Must provide controlled access to shared airport resources.

In particular:

- Gate reservation must be protected.
- Gate release must be protected.
- Concurrent allocation requests must not produce duplicate assignments.
- Shared airport state must remain consistent.

The implementation must include an experiment demonstrating the allocation conflict without synchronization and its prevention with synchronization.

### 5.6 Scheduling Interface

Must support:

- Task registration.
- Scheduling policy selection.
- RM, DM and EDF scheduling.
- Execution-order decisions.
- Deadline monitoring.
- Scheduling statistics.

AI-assisted prioritization must remain distinguishable from the underlying real-time scheduling guarantees.

### 5.7 Decision Interface

The Decision Engine combines:

- Current airport state.
- Flight assignment requests.
- Gate availability.
- AI predictions.
- Operational constraints.
- Scheduling and priority information.

It produces a decision such as:

- Assign a gate.
- Reassign a flight.
- Reject an invalid assignment.
- Wait for a resource to become available.

The final decision must pass the resource validation and synchronization mechanisms.

### 5.8 Distributed Interface

Messages must contain at least:

- Message identifier.
- Event type.
- Origin.
- Timestamp.
- Relevant payload.

The message format must be documented and shared by all communicating nodes.

## 6. Inter-Node Communication Contract (Pending Design)

The three nodes must exchange structured messages.

The common message envelope is expected to contain:

- message_id
- event_id, when applicable
- message_type
- source_node
- timestamp
- payload

The following details remain to be specified:

- Communication protocol.
- Serialization format.
- Timeout and retry policies.
- Message ordering requirements.
- Error handling.
- AI service response-time budget.
- Deterministic fallback behavior.

These details must be agreed upon before distributed
communication implementation.

## 7. Expected Event-Processing Workflow

The expected logical workflow is:

```text
Airport Event Source
        |
        v
    Event Manager
        |
        v
    Airport State
        |
        +----------------------+
        |                      |
        v                      v
   AI Predictor          Real-Time Tasks
        |                      |
        v                      v
   AI Prediction        Task Scheduling
        |                      |
        +----------+-----------+
                   |
                   v
             Decision Engine
                   |
                   v
          Resource Synchronization
                   |
                   v
           Gate Assignment
                   |
                   v
          Distributed Notification
                   |
                   v
             System Output
```

This represents the logical processing flow. The final implementation may distribute components across threads or processes.

## 7. Development Milestones

| Stage | Expected implementation                                |
| ----- | ------------------------------------------------------ |
| M1    | Smart Gate scenario, airport entities and architecture |
| M2    | Dataset and working AI model                           |
| M3    | Concurrent tasks and POSIX threads                     |
| M4    | Synchronization and resource protection                |
| M5    | RM, DM and EDF                                         |
| M6    | AI-assisted intelligent scheduling                     |
| M7    | Distributed nodes and communication                    |
| M8    | Complete integration and load testing                  |

## 8. Testing Requirements

### Unit Testing

Each member must validate their module independently.

Examples:

- Event validation.
- Gate-state updates.
- AI prediction interface.
- Gate availability checks.
- Scheduling policy behavior.

### Concurrency Testing

Simulate multiple flights requesting gates simultaneously.

Verify that:

- Two flights cannot reserve the same gate concurrently.
- Gate status is updated consistently.
- Synchronization prevents race conditions.

### Scheduling Testing

Evaluate:

- Task execution timelines.
- Deadline compliance.
- Response times.
- Behavior under increased workloads.

### AI Testing

Evaluate:

- Dataset quality.
- Model performance.
- Prediction accuracy.
- Inference time.
- Usefulness of predictions in gate-allocation decisions.

### Distributed Testing

Measure:

- Message transmission time.
- Communication latency.
- Event delivery behavior.
- State consistency between nodes.

### Integration Testing

Execute a complete scenario involving:

1. Flight gate request.
2. Gate-unavailability notification.
3. Event processing.
4. AI occupancy prediction.
5. Alternative gate evaluation.
6. Concurrent resource reservation.
7. Scheduling and intelligent prioritization.
8. Final gate reassignment.
9. Distributed notification.

## 9. Performance Measurements

The application should collect measurable results, including:

- Event-processing time.
- Task execution time.
- Response time.
- Deadline misses.
- AI inference time.
- Model evaluation metrics.
- Communication latency.
- Number of processed events.
- Gate allocation conflicts.
- Number of successful reassignments.
- System behavior under increased load.

Measurements must be based on actual experiments and clearly distinguish estimated values from observed values.

## 10. Git Workflow

### Branch Policy

- `main`: project documentation and official project overview.
- `dev`: source code and technical implementation.
- `rapport`: LaTeX report.

### Recommended Commit Convention

```text
feat: add airport event manager
feat: implement gate monitoring
feat: add gate assignment logic
feat: implement AI occupancy prediction interface
fix: prevent concurrent gate allocation
test: add synchronization tests
test: add gate reassignment scenarios
perf: measure EDF scheduling response time
docs: update module interface documentation
refactor: improve event processing
```

### Integration Rules

1. Each member develops their assigned module.
2. Each member should work on a dedicated feature branch created from `dev`.
3. Changes must be pushed and submitted through a pull request targeting `dev`.
4. Coordinate modifications to shared interfaces.
5. Test changes before integrating them.
6. Avoid committing generated binaries and temporary files.
7. Keep the development branch buildable whenever possible.

## 11. Definition of Done

A module is considered complete when:

- Its implementation is available.
- Its interface is documented.
- Its tests pass.
- Its behavior is demonstrated.
- Its performance measurements are recorded where applicable.
- Its report section is prepared.
- It works with the integrated application.
- The module respects the validated three-node architecture.
- Its interfaces are documented and agreed upon.
- Its integration does not bypass Resource Manager validation.
- Its failure behavior and timing constraints are tested where applicable.

Every member remains responsible for integrating and validating their own contribution. Integration must not become the sole responsibility of the project lead.

---

_Development branch — AI Smart Airport, Smart Gate Management._
