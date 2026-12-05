# AI Smart Airport — Development Branch

## 1. Purpose

The `dev` branch contains the complete implementation of the AI Smart Airport project.

It includes the real-time application, concurrent processing modules, AI model, synchronization mechanisms, scheduling algorithms, distributed communication and tests.

All application development must take place in this branch.

## 2. Development Objectives

The application must demonstrate:

- Airport event acquisition and processing.
- AI-based prediction and estimation.
- Concurrent execution using POSIX threads.
- Synchronization of shared resources.
- RM, DM and EDF scheduling.
- AI-assisted intelligent prioritization.
- Distributed communication.
- End-to-end operation under normal and overloaded conditions.

## 3. Proposed Module Organization

The following is the proposed logical structure. The final directory names and technology choices should be agreed upon during architecture design.

```text
dev/
│
├── README.md
│
├── src/
│   ├── core/
│   │   ├── main
│   │   ├── airport_state
│   │   ├── event_manager
│   │   └── scenario_simulator
│   │
│   ├── ai/
│   │   ├── dataset/
│   │   ├── models/
│   │   ├── training/
│   │   └── inference/
│   │
│   ├── realtime/
│   │   ├── task_model
│   │   ├── flight_monitor
│   │   ├── passenger_monitor
│   │   └── task_execution
│   │
│   ├── synchronization/
│   │   ├── resource_manager
│   │   ├── semaphores
│   │   └── monitors
│   │
│   ├── scheduler/
│   │   ├── rm
│   │   ├── dm
│   │   ├── edf
│   │   └── intelligent_scheduler
│   │
│   ├── decision/
│   │   └── decision_engine
│   │
│   └── distributed/
│       ├── node_manager
│       ├── message_protocol
│       └── communication
│
├── data/
│   ├── raw/
│   ├── processed/
│   └── generated/
│
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── concurrency/
│   ├── scheduling/
│   └── performance/
│
├── docs/
│   ├── architecture/
│   └── interfaces/
│
└── scripts/
```

_This is a logical proposal, not a requirement to use a particular programming language or framework._

## 4. Module Ownership

| Module                    | Responsible              | Main deliverables                                        |
| ------------------------- | ------------------------ | -------------------------------------------------------- |
| Core and event management | Member 1 - Lamouchi Seif | Architecture, event manager, scenario simulator          |
| AI                        | Member 2                 | Dataset, trained model, inference interface              |
| Real-time execution       | Member 3                 | POSIX threads, task definitions, timing measurements     |
| Synchronization           | Member 4                 | Semaphores, monitors, resource protection                |
| Scheduling                | Member 5                 | RM, DM, EDF, execution timelines                         |
| Intelligent decisions     | Member 6                 | AI-based prioritization and decision engine              |
| Distributed communication | Member 7                 | Nodes, message protocol, communication and latency tests |

## 5. Module Interfaces and Integration

Modules must communicate through agreed interfaces instead of directly manipulating one another's internal implementation.

The following contracts must be defined before integration.

### Core and Event Manager

Responsible for:

- Creating and dispatching airport events.
- Maintaining the scenario state.
- Providing event data to the relevant modules.

### AI Interface

Must accept the required input features and return:

- Prediction result.
- Risk or confidence score, where applicable.
- Inference execution time.

### Real-Time Task Interface

Must define:

- Task identifier.
- Task type.
- Execution-time estimate.
- Period, when applicable.
- Deadline.
- Criticality.
- Activation conditions.

### Synchronization Interface

Must provide controlled access to shared airport resources and prevent conflicting allocations.

### Scheduling Interface

Must support:

- Task registration.
- Scheduling policy selection.
- Execution-order decisions.
- Deadline monitoring.
- Scheduling statistics.

### Decision Interface

Must combine operational state and AI predictions to generate decisions without violating established real-time constraints.

### Distributed Interface

Messages must contain at least:

- Message identifier.
- Event type.
- Origin.
- Timestamp.
- Relevant payload.

## 6. Development Milestones

| Stage | Expected implementation                           |
| ----- | ------------------------------------------------- |
| M1    | Basic scenario, airport entities and architecture |
| M2    | Dataset and working AI model                      |
| M3    | Concurrent tasks and POSIX threads                |
| M4    | Synchronization and resource protection           |
| M5    | RM, DM and EDF                                    |
| M6    | AI-assisted intelligent scheduling                |
| M7    | Distributed nodes and communication               |
| M8    | Complete integration and load testing             |

## 7. Testing Requirements

### Unit testing

Each member must validate their module independently.

### Concurrency testing

Demonstrate simultaneous events and verify that shared resources are protected.

### Scheduling testing

Evaluate execution timelines, deadlines and behavior under increased workloads.

### AI testing

Evaluate model performance, inference time and prediction reliability.

### Distributed testing

Measure communication latency and test message exchange between nodes.

### Integration testing

Execute a complete scenario involving:

1. Flight delay notification.
2. Gate unavailability.
3. Passenger congestion.
4. AI prediction.
5. Concurrent processing.
6. Resource allocation with synchronization.
7. Scheduling and intelligent prioritization.
8. Final operational decision.

## 8. Performance Measurements

The application should collect measurable results, including:

- Task execution time.
- Response time.
- Deadline misses.
- AI inference time.
- Model evaluation metrics.
- Communication latency.
- Number of processed events.
- Resource allocation conflicts.
- System behavior under increased load.

Measurements must be based on actual experiments and clearly distinguish estimated values from observed values.

## 9. Git Workflow

### Branch policy

- `main`: project documentation and official project overview.
- `dev`: source code and technical implementation.
- `rapport`: LaTeX report.

### Recommended commit convention

```text
feat: add flight monitoring module
feat: implement AI prediction interface
fix: prevent concurrent gate allocation
test: add synchronization tests
perf: measure EDF scheduling response time
docs: update module interface documentation
refactor: improve event processing
```

### Integration rules

1. Each member develops their assigned module.
2. Changes must be committed to `dev`.
3. Coordinate modifications to shared interfaces.
4. Test changes before integrating them.
5. Avoid committing generated binaries and temporary files.
6. Keep the development branch buildable whenever possible.

## 10. Definition of Done

A module is considered complete when:

- Its implementation is available.
- Its interface is documented.
- Its tests pass.
- Its behavior is demonstrated.
- Its performance measurements are recorded where applicable.
- Its report section is prepared.
- It works with the integrated application.

**Important:** Every member remains responsible for integrating and validating their own contribution. Integration must not become the sole responsibility of the project lead.

---

_Development branch — AI Smart Airport, INSAT Real-Time Systems Project._
