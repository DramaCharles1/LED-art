<!--
Sync Impact Report
- Version change: 1.0.0 -> 1.1.0
- Modified principles:
	- I. Simulation Fidelity First -> I. HUB75 Fidelity and Hardware Parity
	- II. Graphics and Animation Experimentation -> II. C++-Driven Creative Iteration
	- III. Testing Is Non-Negotiable -> III. Testing Is Non-Negotiable
	- IV. Documentation as Product Surface -> IV. Documentation as Product Surface
	- V. Maintainable Engineering Quality -> V. Maintainable Engineering Quality
- Added sections:
	- None
- Removed sections:
	- None
- Follow-up TODOs:
	- None
-->

# LED Art Constitution

## Core Principles

### I. HUB75 Fidelity and Hardware Parity
The application MUST model HUB75 LED-board behavior with hardware-relevant accuracy, including
panel scan behavior, frame timing, color depth handling, and refresh constraints that affect visual
output. Any intentional simulator simplification MUST be documented with rationale and an explicit
statement of expected divergence from physical boards.
Rationale: A simulator is only useful when output characteristics are trustworthy for deployment.

### II. C++-Driven Creative Iteration
Users MUST be able to experiment with graphics and animations by compiling and running C++
application code in the simulator. The same application-level code path MUST compile and run on
supported LED controller boards with adapter boundaries limited to platform integration concerns
(for example, drivers, timing backends, and board I/O glue).
Rationale: Creative work is transferable only when simulator and hardware share the same logic.

### III. Testing Is Non-Negotiable
All production code MUST be covered by automated tests at the appropriate level:
unit tests for rendering/math logic, integration tests for simulator/runtime pipelines, platform
parity tests validating consistent behavior across simulator and controller targets, and regression
tests for previously fixed defects. New features and bug fixes MUST include tests in the same
change set, and merges MUST be blocked on passing CI.
Rationale: Visual systems are sensitive to regressions that are costly to detect manually.

### IV. Documentation as Product Surface
User-facing and developer-facing documentation MUST be updated with every behavior or API change.
At minimum, changes MUST include usage notes, constraints, and examples for new capabilities.
Architecture, cross-target build instructions, and testing conventions MUST be documented and
discoverable in-repo.
Rationale: Strong documentation is required for adoption, maintainability, and contributor velocity.

### V. Maintainable Engineering Quality
Code MUST prioritize clarity, modular design, explicit interfaces, and reviewability. Complex logic
MUST include concise rationale comments where intent is not obvious. Static analysis and formatting
checks MUST pass in CI for both simulator and controller-board build targets, and unresolved
warnings in touched code MUST be addressed or explicitly justified in review.
Rationale: High-quality code reduces defect rate and keeps experimentation fast over time.

## Product and Technical Constraints

The system MUST support HUB75 experimentation workflows that map to real deployment contexts,
including configurable panel chains, board dimensions, frame timing controls, and hardware-oriented
output integration points.

The architecture MUST separate rendering/application logic from platform adapters so the same C++
application code compiles for simulator and controller targets without behavior forks in core logic.

Any third-party dependency added for rendering, animation, toolchains, or embedded interfaces MUST
include a documented justification, maintenance assessment, and target-compatibility notes.

## Delivery Workflow and Quality Gates

All work MUST begin from an agreed specification that defines user value, acceptance criteria, and
test expectations.

Pull requests MUST include:
- linked specification or issue context,
- test evidence (automated test updates and results),
- documentation updates or an explicit statement that no docs changes are required,
- confirmation that simulator and controller build paths were validated for affected code.

Code review MUST verify compliance with Core Principles, especially simulation fidelity and testing
coverage expectations.

Release candidates MUST include a verification checklist against representative HUB75 animation and
graphics scenarios to prevent visual regressions and simulator/hardware drift.

## Governance

This constitution is the highest-priority project governance document for engineering execution.
In case of conflict, this constitution takes precedence over ad-hoc practices.

Amendments require:
- a written proposal describing the change, rationale, and impact,
- approval by project maintainers,
- migration notes when existing workflows are affected.

Versioning policy for this constitution MUST follow semantic versioning:
- MAJOR for backward-incompatible governance changes or principle removals/redefinitions,
- MINOR for new principles/sections or materially expanded guidance,
- PATCH for clarifications and non-semantic wording improvements.

Compliance reviews MUST occur during pull request review and before release tagging. Repeated
non-compliance MUST result in corrective actions documented in project tracking.

**Version**: 1.1.0 | **Ratified**: 2026-12-02 | **Last Amended**: 2026-12-02
