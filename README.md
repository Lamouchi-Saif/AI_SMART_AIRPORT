# AI Smart Airport

### Intelligent Real-Time Airport Traffic and Passenger Flow Management

## 1. Project Overview

**AI Smart Airport** is an intelligent real-time system designed to simulate and assist the management of an international airport.

The system processes events related to flights, aircraft, boarding gates, ground resources and passenger flows. It combines Artificial Intelligence with real-time computing, concurrent programming, synchronization, scheduling algorithms and distributed communication.

Its objective is to transform incoming airport events into timely, intelligent and executable decisions while respecting real-time constraints.

### Main capabilities

- Flight and passenger-flow monitoring.
- AI-based prediction and risk estimation.
- Concurrent processing using POSIX threads.
- Resource protection using semaphores and/or monitors.
- Real-time scheduling using RM, DM and EDF.
- AI-assisted operational prioritization.
- Distributed communication between system nodes.
- Performance evaluation and complete system validation.

## 2. Reference Scenario

The project uses the following illustrative scenario:

- Flight TU701 is scheduled to arrive at 10:20 at gate G12.
- At 10:05, a delay of 20 minutes is reported.
- The flight carries 240 passengers, including 35 passengers with connections at 11:15.
- At 10:10, gate G12 becomes unavailable.
- The security queue reaches 120 passengers.

The system must process these events concurrently, estimate the risk of missed connections, identify available resources and execute an appropriate decision within defined deadlines.

The scenario can be extended to simulate normal operations and overloaded situations.

## 3. Technical Scope

### 3.1 Real-Time Systems

- Identification of periodic, sporadic and aperiodic tasks.
- Definition of execution times, periods, deadlines and task criticality.
- Measurement of response times and deadline compliance.

### 3.2 Artificial Intelligence

- Dataset generation or preparation.
- Machine Learning or Deep Learning model development.
- Prediction of relevant airport situations.
- Measurement of model performance and inference time.
- Integration of predictions into operational decisions.

### 3.3 Concurrent Programming

- POSIX thread creation and management.
- Concurrent execution of airport monitoring and processing tasks.
- Communication and synchronization between tasks.

### 3.4 Synchronization

- Semaphores and/or monitors.
- Protection of shared airport resources.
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
- Comparison between fixed-priority and AI-assisted decisions.
- Preservation of deterministic real-time constraints.

### 3.7 Distributed Architecture

- Distribution of processing between multiple nodes.
- TCP/UDP sockets or an equivalent communication mechanism.
- Event messages containing identifiers, types, origins and timestamps.
- Communication latency and consistency evaluation.

## 4. Project Milestones

| Milestone | Description                                            |
| --------- | ------------------------------------------------------ |
| M1        | Problem definition, scenario and architecture          |
| M2        | Dataset and AI model                                   |
| M3        | Real-time modeling and POSIX threads                   |
| M4        | Semaphores, monitors and synchronization               |
| M5        | RM, DM and EDF scheduling                              |
| M6        | AI-based intelligent scheduling                        |
| M7        | Distributed communication                              |
| M8        | Complete integration and load testing                  |
| Final     | Validation, performance measurements and demonstration |

## 5. Repository Structure

This repository is organized into three branches:

| Branch    | Contents                                                             |
| --------- | -------------------------------------------------------------------- |
| `main`    | Project description, architecture, team allocation and documentation |
| `dev`     | Application source code, AI model, data and tests                    |
| `rapport` | Complete technical report written in LaTeX                           |

### Branch workflow

- `main` is the reference branch for project documentation.
- `dev` is the development branch.
- `rapport` contains the report sources and compiled deliverables.
- Changes must be committed to the appropriate branch.
- Integration changes must be reviewed before merging.
- All members must follow the agreed interfaces and coding conventions.

## 6. Team Organization

**Team size: 7 members (subject to professor approval).**

| Member                                 | Responsibility                                         | Technical workload |
| -------------------------------------- | ------------------------------------------------------ | -----------------: |
| Member 1 - Lamouchi Seif — Project Lead | Architecture, event management and integration         |                15% |
| Member 2                               | Artificial Intelligence and dataset                    |                15% |
| Member 3                               | POSIX threads and real-time task modeling              |                14% |
| Member 4                               | Synchronization and resource management                |                14% |
| Member 5                               | RM, DM and EDF scheduling                              |                15% |
| Member 6 - ElJenzri Yassine            | AI-assisted decision-making and intelligent scheduling |                14% |
| Member 7                               | Distributed architecture and communication             |                13% |

### Individual responsibilities

**Member 1 - Lamouchi Seif — Architecture and Integration**

- Define the global architecture and interfaces.
- Design airport entities and event structures.
- Implement event acquisition and scenario simulation.
- Coordinate integration and maintain the main application entry point.
- Coordinate final validation.

**Member 2 — Artificial Intelligence**

- Prepare or generate the dataset.
- Define model inputs and outputs.
- Train and evaluate the AI model.
- Implement the inference interface.
- Measure accuracy and inference time.

**Member 3 — Real-Time Tasks and POSIX**

- Define the real-time task model.
- Implement monitoring and event-processing threads.
- Define periods, execution times and deadlines.
- Measure execution times and deadline compliance.

**Member 4 — Synchronization**

- Identify shared resources.
- Implement semaphores and/or monitors.
- Protect critical sections.
- Demonstrate race conditions and their prevention.

**Member 5 — Scheduling Algorithms**

- Implement RM, DM and EDF.
- Generate execution timelines.
- Analyze deadline violations.
- Compare scheduling behavior under different workloads.

**Member 6 - ElJenzri Yassine — Intelligent Decision-Making**

- Integrate AI predictions into operational decisions.
- Implement intelligent prioritization.
- Compare fixed and AI-assisted priorities.
- Preserve real-time guarantees.

**Member 7 — Distributed Communication**

- Design the distributed architecture.
- Implement inter-node communication.
- Define message formats and timestamps.
- Measure communication latency and consistency.

## 7. Report Distribution

Every member is responsible for writing the report section associated with their technical contribution.

| Member                   | Report contribution                                      |
| ------------------------ | -------------------------------------------------------- |
| Member 1 - Lamouchi Seif | Introduction, requirements, architecture and integration |
| Member 2                 | AI methodology, dataset and evaluation                   |
| Member 3                 | Real-time task modeling and POSIX threads                |
| Member 4                 | Synchronization and resource management                  |
| Member 5                 | RM, DM, EDF and performance comparison                   |
| Member 6 - ElJenzri Yassine | AI-based decision-making and intelligent scheduling      |
| Member 7                 | Distributed architecture and communication               |

All members must provide technical explanations, implementation evidence, diagrams where relevant and experimental results.

The final report integration and review are shared responsibilities, with Member 1 - Lamouchi Seif coordinating the compilation.

## 8. Expected Deliverables

- Complete documented source code.
- AI model and associated dataset or data generator.
- Real-time task model.
- Synchronization mechanisms and concurrency experiments.
- RM, DM and EDF implementation or simulation.
- Intelligent scheduling and decision-making module.
- Distributed communication implementation.
- Experimental results and performance measurements.
- Complete technical report in PDF and LaTeX source.
- Final end-to-end demonstration.

## 9. Quality and Collaboration Rules

1. Every module must have a clearly defined interface.
2. Avoid modifying another member's module without coordination.
3. Commit messages must describe the actual changes.
4. Each module must include appropriate tests.
5. Measured results must be reproducible.
6. No module is considered complete until it is integrated and validated.
7. Each member must understand the overall architecture, not only their own module.

## 10. Academic Context

**Institution:** Institut National des Sciences Appliquées et de Technologie (INSAT)  
**Course:** Systèmes Temps-Réel  
**Academic level:** RT4  
**Project:** AI Smart Airport  
**Academic year:** 2026–2027

---

_AI Smart Airport — Intelligent decisions, real-time execution._
