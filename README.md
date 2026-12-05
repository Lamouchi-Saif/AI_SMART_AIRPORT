# AI Smart Airport — Technical Report

## 1. Purpose

The `rapport` branch contains the complete LaTeX source code and compiled PDF of the AI Smart Airport technical report.

The report documents the design, implementation and evaluation of the selected scenario: **Smart Gate Management**.

The project focuses on intelligent real-time boarding gate allocation, including gate monitoring, flight assignment, disruption handling, AI-based occupancy prediction, synchronization and scheduling.

Every member is responsible for writing the chapter corresponding to their assigned technical contribution.

The report must describe the actual implemented system and its experimentally validated results.

## 2. Selected Scenario: Smart Gate Management

The project simulates an airport with multiple boarding gates and flights requiring gate assignments.

The initial simulation contains three gates:

- G12
- G15
- G18

The system receives flight requests and gate-status events, maintains the airport state and determines suitable gate assignments.

### Reference scenario

Flight TU701 is initially assigned to G12.

An event indicates that G12 has become unavailable.

The system must:

1. Receive and timestamp the event.
2. Update the airport state.
3. Identify the affected flight.
4. Evaluate available alternative gates.
5. Use the AI model to estimate occupancy duration or future gate availability.
6. Select a suitable alternative.
7. Protect the reservation operation using synchronization.
8. Publish the final assignment.

The central resource constraint is that a gate cannot be assigned to two flights during overlapping occupancy intervals.

AI predictions assist the decision process, while deterministic validation and synchronization mechanisms ensure that resource allocation remains consistent.

## 3. Proposed LaTeX Structure

```text
rapport/
│
├── README.md
├── main.tex
│
├── chapters/
│   ├── 01_introduction.tex
│   ├── 02_requirements_architecture.tex
│   ├── 03_artificial_intelligence.tex
│   ├── 04_realtime_tasks_posix.tex
│   ├── 05_synchronization.tex
│   ├── 06_scheduling_algorithms.tex
│   ├── 07_intelligent_decision.tex
│   ├── 08_distributed_architecture.tex
│   ├── 09_integration_experiments.tex
│   └── 10_conclusion.tex
│
├── figures/
│   ├── architecture/
│   ├── ai/
│   ├── synchronization/
│   ├── scheduling/
│   └── distributed/
│
├── tables/
│
├── bibliography/
│   └── references.bib
│
├── assets/
│
└── output/
    └── report.pdf
```

## 4. Report Organization and Responsibilities

### Chapter 1 — Introduction

**Responsible: Member 1 - Lamouchi Seif**

Content:

- Project context.
- Problem statement.
- Motivation for intelligent gate management.
- Project objectives.
- Scope and limitations.
- General presentation of AI Smart Airport.

### Chapter 2 — Requirements and System Architecture

**Responsible: Member 1 - Lamouchi Seif**

Content:

- Functional and non-functional requirements.
- Smart Gate Management scenario.
- Airport entities and resources.
- Flight and gate data models.
- Event types and event-processing workflow.
- System architecture.
- Module responsibilities and interfaces.
- Gate assignment and reassignment process.
- Resource allocation constraints.

#### Validated Software Architecture

The proposed software architecture is organized into seven
functional components distributed across three logical nodes.

The Airport Core, implemented in C, is responsible for event
management, airport state management and resource management.

The AI Service, implemented in Python, performs occupancy-duration
and future-availability prediction.

The Decision & Scheduling node, implemented in C, evaluates
gate-allocation alternatives and manages real-time task scheduling.

The AI model provides probabilistic estimates. It does not
directly allocate or reserve airport resources.

The Resource Manager performs the final resource validation
and synchronized reservation.

This separation preserves the distinction between
AI-assisted decision-making and deterministic resource control.

### Chapter 3 — Artificial Intelligence

**Responsible: Member 2**

Content:

- AI problem definition.
- Gate occupancy prediction or future availability estimation.
- Dataset description.
- Input and output variables.
- Data preparation and preprocessing.
- Model selection and training.
- Evaluation metrics.
- Prediction results.
- Inference time.
- Limitations of the model.

The chapter must explain how the AI output contributes to the gate-allocation decision.

### Chapter 4 — Real-Time Modeling and POSIX Threads

**Responsible: Member 3**

Content:

- Real-time system modeling.
- Periodic, sporadic and aperiodic tasks.
- Task parameters.
- Execution times and deadlines.
- Criticality levels.
- Gate and flight monitoring tasks.
- POSIX thread implementation.
- Concurrent event processing.
- Timing measurements.

### Chapter 5 — Synchronization and Resource Management

**Responsible: Member 4**

Content:

- Shared resources.
- Gate reservation and release operations.
- Concurrency problems.
- Critical sections.
- Semaphores and/or monitors.
- Resource allocation mechanisms.
- Race-condition demonstration.
- Experimental results with and without synchronization.

The chapter must demonstrate why two concurrent requests cannot be allowed to reserve the same gate.

### Chapter 6 — Real-Time Scheduling Algorithms

**Responsible: Member 5**

Content:

- Scheduling problem definition.
- Rate Monotonic (RM).
- Deadline Monotonic (DM).
- Earliest Deadline First (EDF).
- Task execution diagrams.
- Deadline verification.
- Comparison of scheduling algorithms.
- Evaluation under increased workloads.

The selected scenario should be used to illustrate representative monitoring, event-processing and gate-assignment tasks.

### Chapter 7 — AI-Based Intelligent Decision-Making

**Responsible: Member 6**

Content:

- Decision-making architecture.
- AI prediction integration.
- Gate reassignment decisions.
- Operational priority assignment.
- Comparison between fixed and AI-assisted priorities.
- Response-time comparison.
- Preservation of real-time constraints.

The chapter must clearly distinguish AI-based estimates from deterministic resource validation and real-time scheduling guarantees.

### Chapter 8 — Distributed Architecture

**Responsible: Member 7**

Content:

- Distributed system architecture.
- Node responsibilities.
- Communication protocol.
- Message structure.
- TCP/UDP communication implementation.
- Timestamp and event management.
- Gate-state and assignment information exchange.
- Communication latency measurements.
- Distributed-system limitations.

### Chapter 9 — Integration and Experimental Evaluation

**Shared responsibility: All members**

Each member provides the experimental results for their module.

Content:

- Complete system integration.
- End-to-end Smart Gate scenario.
- Normal operating conditions.
- Gate-unavailability scenarios.
- Simultaneous gate-allocation requests.
- Overload scenarios.
- AI prediction evaluation.
- Synchronization experiments.
- Scheduling comparison.
- Distributed communication measurements.
- Performance analysis.
- Identified limitations.

Member 1 coordinates the integration of this chapter.

### Chapter 10 — Conclusion and Future Improvements

**Shared responsibility: All members**

Content:

- Project achievements.
- Main technical contributions.
- Challenges encountered.
- System limitations.
- Potential future improvements.

## 5. Writing Workload Distribution

| Member                   | Chapters | Writing responsibility                      |
| ------------------------ | -------- | ------------------------------------------- |
| Member 1 - Lamouchi Seif | 1, 2     | Introduction, requirements and architecture |
| Member 2                 | 3        | AI methodology and evaluation               |
| Member 3                 | 4        | Real-time modeling and POSIX                |
| Member 4                 | 5        | Synchronization                             |
| Member 5                 | 6        | Scheduling algorithms                       |
| Member 6                 | 7        | Intelligent decision-making                 |
| Member 7                 | 8        | Distributed architecture                    |

Chapters 9 and 10 are shared contributions.

Each member must submit:

- Complete LaTeX source for their chapter.
- Relevant figures and diagrams.
- Tables containing actual experimental results.
- References for external sources.
- Explanations of implementation decisions.
- A short list of technical limitations.

## 6. LaTeX Integration Rules

### Main Document

`main.tex` must include all chapters using `\input{}` or `\include{}`.

Example:

```latex
\documentclass[12pt,a4paper]{report}

% Packages and common configuration
\usepackage[utf8]{inputenc}
\usepackage[T1]{fontenc}
\usepackage{graphicx}
\usepackage{float}
\usepackage{amsmath}
\usepackage{booktabs}
\usepackage{hyperref}
\usepackage{listings}

\begin{document}

\tableofcontents

\input{chapters/01_introduction}
\input{chapters/02_requirements_architecture}
\input{chapters/03_artificial_intelligence}
\input{chapters/04_realtime_tasks_posix}
\input{chapters/05_synchronization}
\input{chapters/06_scheduling_algorithms}
\input{chapters/07_intelligent_decision}
\input{chapters/08_distributed_architecture}
\input{chapters/09_integration_experiments}
\input{chapters/10_conclusion}

\bibliographystyle{plain}
\bibliography{bibliography/references}

\end{document}
```

This is a starting template. The final document configuration, cover page and bibliography style must be agreed upon by the team.

### Formatting Conventions

1. Use consistent section and subsection numbering.
2. Use descriptive figure and table captions.
3. Reference figures and tables in the text.
4. Use consistent terminology throughout the report.
5. Avoid unexplained abbreviations.
6. Include references for external technical information.
7. Use actual experimental results.
8. Avoid duplicating explanations between chapters.
9. Clearly distinguish design proposals from implemented features.
10. Clearly distinguish estimated parameters from measured results.
11. Clearly identify the validation status of architectural
    and implementation decisions.
12. Distinguish proposed designs, validated designs and
    experimentally implemented features.

## 7. Report Quality Control

Before integrating a chapter, verify:

- Technical correctness.
- Clear explanations.
- Consistency with the source code.
- Correct figures and tables.
- Proper references.
- Consistent terminology.
- No compilation errors.
- Experimental results are traceable to actual tests.

Each member reviews their own chapter, and another member reviews its technical accuracy.

## 8. Final Report Requirements

The final document should include:

- Official cover page.
- Table of contents.
- Introduction and problem statement.
- Smart Gate Management scenario.
- System requirements and architecture.
- AI model and evaluation.
- Real-time task modeling.
- POSIX implementation.
- Synchronization mechanisms.
- RM, DM and EDF analysis.
- Intelligent decision-making.
- Distributed architecture.
- Experimental evaluation.
- Conclusion and future improvements.
- Bibliography.
- Relevant appendices.

## 9. Git Workflow

- All LaTeX modifications must be committed to `rapport`.
- Each member should work on their assigned chapter.
- Coordinate changes to `main.tex` and common configuration files.
- Avoid modifying shared formatting settings without agreement.
- Compile the complete report before considering integration finished.
- Keep source files synchronized with the final implementation.

### Suggested Commit Messages

```text
docs: add introduction chapter
docs: add Smart Gate architecture chapter
docs: add AI occupancy prediction chapter
docs: add POSIX implementation chapter
docs: add synchronization experiments
docs: add scheduling analysis
docs: add intelligent scheduling chapter
docs: add distributed architecture chapter
fix: correct LaTeX references
refactor: improve report formatting
build: update final report
```

## 10. Final Validation

The final report must accurately reflect the implemented system.

No feature should be described as implemented unless it exists and has been validated.

Experimental results must be traceable to the actual application, and estimated parameters must be clearly distinguished from measured values.

The final demonstration should show the complete processing chain:

1. A flight requests a boarding gate.
2. A gate becomes unavailable.
3. The system processes the event.
4. The AI estimates gate occupancy information.
5. The decision module evaluates alternative gates.
6. Synchronization protects the reservation.
7. The scheduler manages task execution.
8. The system publishes the final gate assignment.

---

_Rapport branch — AI Smart Airport, Smart Gate Management._
