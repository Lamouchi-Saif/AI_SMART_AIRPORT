# AI Smart Airport — Technical Report

## 1. Purpose

The `rapport` branch contains the complete LaTeX source code and compiled PDF of the AI Smart Airport technical report.

The report documents the project's objectives, architecture, technical implementation, experiments, performance evaluation and conclusions.

Every member is responsible for writing the chapter corresponding to their assigned technical contribution.

## 2. Proposed LaTeX Structure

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

## 3. Report Organization and Responsibilities

### Chapter 1 — Introduction

**Responsible: Member 1 - Lamouchi Seif**

Content:

- Project context.
- Problem statement.
- Project objectives.
- Scope and limitations.
- General presentation of AI Smart Airport.

### Chapter 2 — Requirements and System Architecture

**Responsible: Member 1 - Lamouchi Seif**

Content:

- Functional and non-functional requirements.
- Airport entities and resources.
- Reference scenario.
- System architecture.
- Module responsibilities.
- Event-processing workflow.

### Chapter 3 — Artificial Intelligence

**Responsible: Member 2**

Content:

- AI problem definition.
- Dataset description.
- Input and output variables.
- Data preparation and preprocessing.
- Model selection and training.
- Evaluation metrics.
- Prediction results and inference time.
- Limitations of the model.

### Chapter 4 — Real-Time Modeling and POSIX Threads

**Responsible: Member 3**

Content:

- Real-time system modeling.
- Periodic, sporadic and aperiodic tasks.
- Task parameters.
- Execution times and deadlines.
- Criticality levels.
- POSIX thread implementation.
- Timing measurements.

### Chapter 5 — Synchronization and Resource Management

**Responsible: Member 4**

Content:

- Shared resources.
- Concurrency problems.
- Critical sections.
- Semaphores and/or monitors.
- Resource allocation mechanisms.
- Race-condition demonstration.
- Experimental results with and without synchronization.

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

### Chapter 7 — AI-Based Intelligent Decision-Making

**Responsible: Member 6**

Content:

- Decision-making architecture.
- AI prediction integration.
- Priority assignment based on predicted risk.
- Fixed-priority versus AI-assisted execution.
- Response-time comparison.
- Preservation of real-time constraints.

### Chapter 8 — Distributed Architecture

**Responsible: Member 7**

Content:

- Distributed system architecture.
- Node responsibilities.
- Communication protocol.
- Message structure.
- TCP/UDP communication implementation.
- Timestamp and event management.
- Communication latency measurements.
- Distributed-system limitations.

### Chapter 9 — Integration and Experimental Evaluation

**Shared responsibility: All members**

Each member provides the experimental results for their module.

Content:

- Complete system integration.
- End-to-end scenario.
- Normal operating conditions.
- Overload scenarios.
- Performance measurements.
- Results analysis.
- Identified limitations.

Member 1 - Lamouchi Seif coordinates the integration of this chapter.

### Chapter 10 — Conclusion and Future Improvements

**Shared responsibility: All members**

Content:

- Project achievements.
- Main technical contributions.
- Challenges encountered.
- System limitations.
- Potential future improvements.

## 4. Writing Workload Distribution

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

## 5. LaTeX Integration Rules

### Main document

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

### Formatting conventions

1. Use consistent section and subsection numbering.
2. Use descriptive figure and table captions.
3. Reference figures and tables in the text.
4. Use consistent terminology throughout the report.
5. Avoid unexplained abbreviations.
6. Include references for external technical information.
7. Use actual experimental results.
8. Avoid duplicating explanations between chapters.

## 6. Report Quality Control

Before integrating a chapter, verify:

- Technical correctness.
- Clear explanations.
- Consistency with the source code.
- Correct figures and tables.
- Proper references.
- Consistent terminology.
- No compilation errors.

Each member reviews their own chapter, and another member reviews its technical accuracy.

## 7. Final Report Requirements

The final document should include:

- Official cover page.
- Table of contents.
- Introduction and problem statement.
- System requirements and architecture.
- AI model and evaluation.
- Real-time task modeling.
- POSIX implementation.
- Synchronization mechanisms.
- RM, DM and EDF analysis.
- Intelligent scheduling.
- Distributed architecture.
- Experimental evaluation.
- Conclusion and future improvements.
- Bibliography.
- Relevant appendices.

## 8. Git Workflow

- All LaTeX modifications must be committed to `rapport`.
- Each member should work on their assigned chapter.
- Coordinate changes to `main.tex` and common configuration files.
- Avoid modifying shared formatting settings without agreement.
- Compile the complete report before considering integration finished.
- Keep source files synchronized with the final implementation.

### Suggested commit messages

```text
docs: add introduction chapter
docs: add AI methodology chapter
docs: add POSIX implementation chapter
docs: add synchronization experiments
docs: add scheduling analysis
docs: add intelligent scheduling chapter
docs: add distributed architecture chapter
fix: correct LaTeX references
refactor: improve report formatting
build: update final report
```

## 9. Final Validation

The final report must accurately reflect the implemented system.

No feature should be described as implemented unless it exists and has been validated.

Experimental results must be traceable to the actual application, and estimated parameters must be clearly distinguished from measured values.

---

_Rapport branch — AI Smart Airport, INSAT Real-Time Systems Project._
