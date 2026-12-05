# AI Smart Airport

### Smart Gate Management — Intelligent Real-Time Airport Gate Allocation

## 1. Project Overview

**AI Smart Airport** is an intelligent real-time system designed to simulate and optimize the management of boarding gates in an international airport.

The project focuses on **Smart Gate Management**: monitoring boarding gate availability, assigning gates to incoming flights, detecting resource conflicts and automatically finding alternative gates when disruptions occur.

The system combines Artificial Intelligence with real-time computing, concurrent programming, synchronization mechanisms, scheduling algorithms and distributed communication.

Its main objective is to transform incoming airport events into intelligent and timely gate-allocation decisions while respecting real-time constraints and ensuring consistent resource management.

### Main capabilities

- Real-time monitoring of boarding gate availability.
- Flight-to-gate assignment and reassignment.
- Detection of unavailable or occupied gates.
- AI-based prediction of gate occupancy duration and future availability.
- Concurrent event processing using POSIX threads.
- Resource protection using semaphores and/or monitors.
- Real-time scheduling using RM, DM and EDF.
- AI-assisted operational prioritization.
- Distributed communication between system nodes.
- Performance evaluation under normal and overloaded conditions.

## 2. Selected Scenario: Smart Gate Management

The selected problem is the intelligent allocation and management of boarding gates.

The simulated airport initially contains three boarding gates:

- G12
- G15
- G18

Several flights require gate assignments. The system receives events describing flight requests, gate status changes and operational updates.

### Reference scenario

Flight TU701 is initially assigned to gate G12.

An unexpected event indicates that G12 has become unavailable. The system must:

1. Receive and timestamp the gate-unavailability event.
2. Update the airport's operational state.
3. Identify the flights affected by the event.
4. Retrieve the available gates.
5. Use the AI model to estimate relevant future gate occupancy information.
6. Evaluate alternative gates according to availability and compatibility constraints.
7. Reserve a suitable gate while protecting shared resources.
8. Publish the new assignment and notify the relevant components.

For example, if G12 becomes unavailable, the system may reassign TU701 to G18, provided that G18 is available and compatible with the flight.

### Core rules

- A gate cannot be assigned to two overlapping flights.
- An unavailable gate cannot receive a new assignment.
- A reassignment must preserve the consistency of the airport state.
- AI predictions assist the decision process but do not replace resource validation.
- Resource allocation must be protected against concurrent access.
- Decisions must be produced within defined real-time deadlines.

The initial simulation will use three gates and approximately three to five flights. The scenario can subsequently be extended to evaluate larger workloads.

## 3. Technical Scope

### 3.1 Real-Time Systems

- Identification of periodic, sporadic and aperiodic tasks.
- Definition of execution times, periods, deadlines and task criticality.
- Real-time monitoring of gate and flight events.
- Measurement of response times and deadline compliance.

### 3.2 Artificial Intelligence

The AI component will focus on predicting gate occupancy duration or estimating future gate availability.

Potential input features include:

- Flight identifier and operational characteristics.
- Current gate status.
- Estimated arrival time.
- Scheduled departure time.
- Historical or simulated gate occupancy duration.
- Relevant operational events.

The model will produce an occupancy-duration estimate or an availability-related prediction.

The project will evaluate:

- Dataset preparation or generation.
- Model training and evaluation.
- Prediction accuracy.
- Inference time.
- Integration of predictions into gate-allocation decisions.

### 3.3 Concurrent Programming

- POSIX thread creation and management.
- Concurrent processing of flight and gate events.
- Parallel monitoring and decision-making tasks.
- Coordination between concurrent components.

### 3.4 Synchronization

- Semaphores and/or monitors.
- Protection of shared gate states.
- Atomic gate reservation and release operations.
- Prevention of race conditions.
- Experimental comparison with and without synchronization.

### 3.5 Real-Time Scheduling

- Rate Monotonic (RM).
- Deadline Monotonic (DM).
- Earliest Deadline First (EDF).
- Execution timeline analysis.
- Deadline verification under different workloads.

### 3.6 Intelligent Scheduling

- Use of AI predictions to influence operational priorities.
- Prioritization of urgent gate reassignment requests.
- Comparison between fixed-priority and AI-assisted decisions.
- Preservation of deterministic real-time constraints.

### 3.7 Distributed Architecture

- Distribution of processing between multiple nodes.
- TCP/UDP sockets or an equivalent communication mechanism.
- Event messages containing identifiers, types, origins and timestamps.
- Communication latency and consistency evaluation.

## 4. Validated Software Architecture

The project architecture v1.0 has been validated by the project
architecture lead. Team-wide approval remains pending.

### 4.1 Functional Components

The system is organized into seven functional components:

1. Airport Event Sources
2. Event Manager
3. Airport State Manager
4. AI Predictor
5. Decision Engine
6. Resource Manager
7. Notification & Monitoring

### 4.2 Distributed Deployment Architecture

The seven functional components are organized across three logical nodes:

| Node                  | Technology | Responsibilities                                       |
| --------------------- | ---------- | ------------------------------------------------------ |
| Airport Core          | C          | Event Manager, Airport State Manager, Resource Manager |
| AI Service            | Python     | AI Predictor and ML model                              |
| Decision & Scheduling | C          | Decision Engine and Real-Time Task Scheduler           |

Airport Event Sources and Notification & Monitoring are
functional components connected to the relevant nodes.

### 4.3 AI Responsibility

The AI model estimates gate occupancy duration and future gate
availability.

AI predictions support operational decisions but do not perform
gate reservations.

The Resource Manager remains responsible for deterministic
resource validation and synchronized reservation.

### 4.4 Architectural Constraints

- No overlapping occupancy intervals on the same gate.
- No reservation without resource validation.
- AI inference must not block the system indefinitely.
- A deterministic fallback must be available when AI inference
  is unavailable or exceeds its response-time budget.

### 4.5 Decisions Still Pending

The following implementation details remain open:

- Inter-node communication protocol.
- Message serialization format.
- POSIX thread allocation.
- Synchronization primitives.
- Real-time task parameters.
- AI model and dataset selection.

## 5. Project Milestones

| Milestone | Description                                              |
| --------- | -------------------------------------------------------- |
| M1        | Problem definition, Smart Gate scenario and architecture |
| M2        | Dataset and AI model                                     |
| M3        | Real-time modeling and POSIX threads                     |
| M4        | Semaphores, monitors and synchronization                 |
| M5        | RM, DM and EDF scheduling                                |
| M6        | AI-based intelligent scheduling                          |
| M7        | Distributed communication                                |
| M8        | Complete integration and load testing                    |
| Final     | Validation, performance measurements and demonstration   |

## 6. Repository Structure

This repository is organized into three branches:

| Branch    | Contents                                                                             |
| --------- | ------------------------------------------------------------------------------------ |
| `main`    | Project overview, selected scenario, architecture, team allocation and documentation |
| `dev`     | Application source code, AI model, data and tests                                    |
| `rapport` | Complete technical report written in LaTeX                                           |

### Branch workflow

- `main` is the reference branch for project documentation.
- `dev` is the development branch.
- `rapport` contains the report sources and compiled deliverables.
- Each member must work on the appropriate branch and follow the agreed interfaces.
- Integration changes must be reviewed before merging.

## 7. Team Organization

**Team size: 7 members .**

| Member                                  | Responsibility                                         | Technical workload |
| --------------------------------------- | ------------------------------------------------------ | -----------------: |
| Member 1 - Lamouchi Seif — Project Lead | Architecture, event management and integration         |                15% |
| Member 2                                | Artificial Intelligence and dataset                    |                15% |
| Member 3                                | POSIX threads and real-time task modeling              |                14% |
| Member 4                                | Synchronization and resource management                |                14% |
| Member 5                                | RM, DM and EDF scheduling                              |                15% |
| Member 6 - ElJenzri Yassine             | AI-assisted decision-making and intelligent scheduling |                14% |
| Member 7                                | Distributed architecture and communication             |                13% |

### Individual responsibilities

**Member 1 - Lamouchi Seif — Architecture and Integration**

- Define the global architecture and module interfaces.
- Define airport entities, gate resources and event structures.
- Design and implement the event-management component.
- Implement event acquisition and scenario simulation.
- Coordinate system integration and final validation.

**Member 2 — Artificial Intelligence**

- Prepare or generate the dataset.
- Define model inputs and outputs.
- Train and evaluate the AI model.
- Implement the inference interface.
- Measure prediction performance and inference time.

**Member 3 — Real-Time Tasks and POSIX**

- Define the real-time task model.
- Implement monitoring and event-processing threads.
- Define periods, execution times and deadlines.
- Measure execution times and deadline compliance.

**Member 4 — Synchronization**

- Identify shared resources, especially boarding gates.
- Implement semaphores and/or monitors.
- Protect critical sections and gate reservation operations.
- Demonstrate race conditions and their prevention.

**Member 5 — Scheduling Algorithms**

- Implement RM, DM and EDF.
- Generate execution timelines.
- Analyze deadline violations.
- Compare scheduling behavior under different workloads.

**Member 6 - ElJenzri Yassine — Intelligent Decision-Making**

- Integrate AI predictions into gate-allocation decisions.
- Implement intelligent operational prioritization.
- Compare fixed and AI-assisted priorities.
- Preserve real-time guarantees.

**Member 7 — Distributed Communication**

- Design the distributed architecture.
- Implement inter-node communication.
- Define message formats and timestamps.
- Measure communication latency and consistency.

## 8. Report Distribution

Every member is responsible for writing the report section corresponding to their technical contribution.

| Member                      | Report contribution                                      |
| --------------------------- | -------------------------------------------------------- |
| Member 1 - Lamouchi Seif    | Introduction, requirements, architecture and integration |
| Member 2                    | AI methodology, dataset and evaluation                   |
| Member 3                    | Real-time task modeling and POSIX threads                |
| Member 4                    | Synchronization and resource management                  |
| Member 5                    | RM, DM, EDF and performance comparison                   |
| Member 6 - ElJenzri Yassine | AI-based decision-making and intelligent scheduling      |
| Member 7                    | Distributed architecture and communication               |

All members must provide technical explanations, implementation evidence, diagrams where relevant and experimental results.

The final report integration and review are shared responsibilities, with Member 1 coordinating the compilation.

## 9. Expected Deliverables

- Complete documented source code.
- AI model and associated dataset or data generator.
- Smart Gate Management scenario simulator.
- Real-time task model.
- Synchronization mechanisms and concurrency experiments.
- RM, DM and EDF implementation or simulation.
- Intelligent scheduling and decision-making module.
- Distributed communication implementation.
- Experimental results and performance measurements.
- Complete technical report in PDF and LaTeX source.
- Final end-to-end demonstration.

## 10. Quality and Collaboration Rules

1. Every module must have a clearly defined interface.
2. Avoid modifying another member's module without coordination.
3. Commit messages must describe the actual changes.
4. Each module must include appropriate tests.
5. Measured results must be reproducible.
6. No module is considered complete until it is integrated and validated.
7. AI predictions must not bypass gate availability and reservation validation.
8. Each member must understand the overall architecture, not only their own module.

## 11. Academic Context

**Institution:** Institut National des Sciences Appliquées et de Technologie (INSAT)  
**Course:** Systèmes Temps-Réel  
**Academic level:** RT4  
**Project:** AI Smart Airport — Smart Gate Management  
**Academic year:** 2026–2027

---

_AI Smart Airport — Intelligent decisions, real-time gate management._
