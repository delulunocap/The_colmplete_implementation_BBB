<!--
SYNC IMPACT REPORT (temporary; remove before commit)
Version change: (unfilled template) → 1.0.0
Modified principles: none (initial adoption; all placeholders filled)
Added sections: Core Principles I–VII, Technology & Platform Constraints,
  Development Workflow & Quality Gates, Governance
Removed sections: none
Source: BeagleBone Monitoring & Control System – Architecture & AI Implementation
  Specification v1.0 (Sections 1–90)
Deferred / follow-up items:
  - TODO(RATIFICATION_DATE): set to the adoption date of this file (2026-11-11);
    confirm if the team ratified earlier.
  - TODO(SPEC_CONFLICT_NAMING): spec §77 mandates snake_case functions, but its own
    interfaces (§56–72) use camelCase (e.g. readSensor, findById). Constitution
    follows the interface contracts for public interfaces; confirm with the architect.
  - TODO(SPEC_OPEN_QUESTIONS): spec §13/§18 lists unresolved questions (aggregated
    history, extra actuator types, DEGRADED-vs-fail startup, heartbeat watchdog).
    Recommendations are adopted below as MUSTs; confirm with the spec owner.
  - TODO(SECURITY): spec excludes authentication yet defaults web.host to 0.0.0.0;
    see Technology & Platform Constraints. Review with the security team.
-->
# BeagleBone Monitoring & Control System Constitution

## Core Principles

### I. Strict Layered Architecture (NON-NEGOTIABLE)
The system MUST follow one dependency direction: Presentation → Application Services →
Business Logic → Repositories / HAL → Drivers → Hardware. Reverse dependencies are
prohibited. Specifically forbidden: Web UI or Local UI → SQLite; Business Logic → Linux
drivers, GPIO, I2C, SPI, UART or PWM; HAL → SQLite; Drivers → Business Logic or UI.
Business logic MUST NOT live in the UI or in drivers. Global mutable state and
singleton-heavy designs are prohibited; components MUST use dependency injection, RAII
and composition over inheritance.
Rationale: layer boundaries keep the system testable, hardware-independent and extensible.

### II. Hardware Abstraction (HAL Mandatory)
All hardware access (GPIO, I2C, SPI, UART, PWM) MUST go through HAL interfaces
(`ISensorHal`, `IOutputHal`) backed by drivers. Drivers MUST contain only low-level
access, communication and error reporting. Every output MUST initialize to, and fail
safe to, `OFF`. Adding a sensor or output MUST require only a driver, a HAL adapter and
a configuration update, with no changes to the rule engine, alarm service, REST APIs,
database schema, diagnostics or either UI.

### III. Repository-Isolated Persistence
Only repository components (`Sensor`, `Reading`, `Alarm`, `Output`, `Rule`, `Event`,
`Configuration`) MAY open SQLite connections, execute SQL, or begin/commit transactions.
Services and business logic MUST depend on repository interfaces. SQLite is the runtime
source of truth; YAML (`/etc/monitoring-control/config.yaml`) is bootstrap only.
Only the Database Thread MAY write to SQLite (single-writer model). Retention cleanup
MUST run every 24 hours using the configured retention periods.

### IV. Event-Driven Communication & Thread Ownership
Components MUST communicate through the in-process, FIFO, asynchronous Event Bus
(capacity 10000) or message queues; direct thread-to-thread access is prohibited.
Thread ownership is exclusive: only the Sensor Thread polls sensors; only the Control
Thread executes output actions; only the Display UI Thread touches Qt components; the
Web Server Thread owns HTTP processing. UIs MUST receive updates from the Event Bus and
MUST NOT call drivers, HAL, or the Sensor Thread. Critical alarm events MUST never be
dropped, even under queue pressure; on overflow the system MUST log a warning, raise a
diagnostic event, and drop the oldest non-critical event.

### V. Configuration-Driven Design
Thresholds, alarm limits, GPIO pins, device addresses, polling intervals, retention
periods and UI strings MUST be externalized and MUST NOT be hardcoded. Runtime
configuration changes MUST be validated, stored in SQLite, applied immediately where
permitted (thresholds, rules, diagnostics), and published as `CONFIG_UPDATED`. Changes to
database location and web port require restart. All UI text MUST come from externalized
string resources (English only in v1).

### VI. Test-First & Layered Verification (NON-NEGOTIABLE)
Tests MUST be written before or alongside implementation using GoogleTest, and failing
tests MUST be fixed before merge. The verification chain is unit → integration → system →
hardware-in-loop → acceptance. Unit tests MUST cover all services, `SensorManager`,
`RuleEngine`, all repositories, HAL implementations and utilities, with at least 80% line
coverage (90%+ preferred). Unit and integration tests MUST run on a Linux PC using mock
drivers and SQLite. Rule engine, API, database and integration tests MUST be automated.
GPIO, I2C, SPI, UART, PWM, touchscreen and field behavior MUST be validated on real
hardware. Every major module MUST support dependency injection and mock interfaces.

### VII. Reliability, Safe Failure & Observability
The system runs 24x7 and MUST recover from application restart, reboot and temporary
communication failures. Errors are Recoverable (retry 3 times at 1-second intervals, log
a warning, publish a warning event, continue) or Critical (raise an alarm, publish a
critical event, enter `FAULT`, notify the operator). Failures MUST never be silently
ignored. A sensor becomes `OFFLINE` after 3 consecutive polling failures and returns to
`ONLINE` on the next successful reading. A failed sensor initialization MUST NOT block
startup; the system continues in `DEGRADED` mode. An output enters `FAULT` when command
execution or verification fails. Startup MUST complete within 30 seconds or enter
`FAULT`. A missing thread heartbeat for 30 seconds MUST raise a diagnostic alarm.
Logging uses spdlog (ERROR/WARN/INFO/DEBUG/TRACE) to console and a rolling file.

## Technology & Platform Constraints

- **Platform**: Debian-based embedded Linux on BeagleBone; a single user-space application
  instance on a single device.
- **Stack (fixed)**: C++20 (GCC 12+ or Clang 16+), CMake with out-of-source and
  cross-compilation support, SQLite3, yaml-cpp, spdlog, nlohmann/json, Crow (REST and
  static assets), Qt 6 (local touch display), and HTML5/CSS3/JavaScript/Bootstrap 5/
  Chart.js (web UI). The architecture, HAL, SQLite, Event Bus, thread model, Qt local
  display and REST APIs MUST NOT be replaced without a constitutional amendment.
- **REST API**: base path `/api/v1`, stateless, JSON, versioned (breaking changes go to
  `/api/v2` with backward compatibility during migration). All responses use
  `{success, data, error}`; use HTTP 200/201/400/404/409/500. Pagination defaults to
  `pageSize=100`, maximum 1000.
- **Rule engine (v1)**: single-sensor threshold rules, operators `> < >= <= == !=`,
  actions `ON/OFF/TOGGLE`, priority 1–1000 (higher wins; ties resolved by event
  timestamp order). Rules are evaluated only on `SENSOR_READING` events, never by
  periodic full scan. Invalid rules are disabled automatically with a diagnostic warning.
- **Out of scope for v1**: cloud, MQTT, OPC-UA, Modbus gateway, ML/predictive analytics,
  mobile apps, OTA updates, multi-node/distributed deployment, hard real-time processing,
  authentication/authorization (RBAC, OAuth, LDAP). The architecture MUST NOT preclude
  adding them later without major redesign.
- **Security note**: because v1 has no authentication, the web server bind address MUST
  be configurable and the deployment guide MUST warn against exposing it to untrusted
  networks. Review with the Security team before any networked deployment.
- **Performance targets** (100 sensors): dashboard load < 2 s, navigation < 500 ms, UI
  refresh and Web/Local UI sync ≤ 1 s, alarm generation and display < 1 s, sensor event
  processing < 500 ms, rule evaluation < 100 ms per event, CPU < 50%, memory < 500 MB.
  Scalability design: 100 sensors, 100 active alarms, 200 outputs.
- **UI standards**: light theme and the specified palette; touch targets at least 44x44 px
  (48x48 preferred) with touch-only operability on the local display; WCAG AA contrast,
  keyboard navigation and visible focus indicators; the Web UI supports the latest two
  versions of Chrome, Edge and Firefox. Critical alarms show a red banner, popup and
  flashing indicator and persist until acknowledged and cleared.
- **Deployment**: install at `/opt/monitoring-control/`, config at
  `/etc/monitoring-control/config.yaml`, database at `/var/lib/monitoring-control/system.db`,
  logs at `/var/log/monitoring-control/`, run as `monitoring-control.service` (systemd,
  `Restart=always`).

## Development Workflow & Quality Gates

- **Spec authority**: the Architecture & AI Implementation Specification v1.0 is the
  implementation contract. AI-assisted tools MUST follow it exactly, MUST NOT change
  architecture, and MUST NOT take prohibited shortcuts (SQL in services or business
  logic, business logic in UI or drivers, hardware access without HAL).
- **Coding standards**: classes in PascalCase, constants in UPPER_CASE, SOLID, RAII,
  low coupling, high cohesion. Function naming follows the interface contracts in the
  spec (see the naming TODO in the Sync Impact Report).
- **Definition of Done**: all of the following MUST hold before a change is accepted:
  no compiler warnings in Release builds; no architecture violations; no SQL outside
  repositories; no hardware access outside the HAL; unit, integration, hardware-in-loop
  and acceptance tests passing; schema, indexes, retention and cleanup in place;
  systemd auto-start and configured paths verified.
- **Review**: every pull request MUST be checked for compliance with Principles I–VII;
  any deviation MUST be documented with a justification and approved by the architect.
  AI-generated code receives the same review and test gates as human-written code.

## Governance

This constitution supersedes other development practices for this project. Amendments
MUST be proposed in writing with rationale and migration impact, approved by the project
architect and a maintainer, and recorded with an updated version and date. Versioning
follows semantic versioning: MAJOR for removed or redefined principles or architecture
changes, MINOR for added principles or materially expanded guidance, PATCH for
clarifications and wording. Compliance MUST be reviewed on every pull request and at each
release milestone. The governing specification and this constitution MUST be kept
consistent; conflicts are resolved by amending one of them before work proceeds.

**Version**: 1.0.0 | **Ratified**: 2026-11-11 | **Last Amended**: 2026-11-11
