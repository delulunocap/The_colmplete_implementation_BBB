# Monitoring & Control System Constitution

**Feature**: BeagleBone Monitoring & Control System v1  
**Branch**: 001-monitoring-control-system  
**Purpose**: Establish non-negotiable architectural principles and development practices for a production-ready, unattended embedded monitoring appliance.

---

## Core Principles

### I. Strict Layering (Non-Negotiable)

The system is composed of exactly 7 layers with unidirectional dependencies: each layer depends only on layers below it, never upward or sideways.

**Layers** (bottom to top):
1. **Hardware** — Physical devices, sensors, actuators, GPIO/I2C/SPI/UART interfaces
2. **Drivers** — Device-specific communication (GPIO driver, I2C driver, SPI driver, UART driver, PWM driver)
3. **HAL** — Hardware Abstraction Layer (ISensorHal, IOutputHal interfaces; all hardware access via HAL, never directly from business logic)
4. **Repositories** — Data persistence (SQLite-only; single Database Thread writer; read-only connections elsewhere)
5. **Business Logic** — SensorManager, RuleEngine, event processing (no I/O, no database access)
6. **Services** — Domain logic (MonitoringService, AlarmService, ControlService, ConfigurationService, DiagnosticsService)
7. **Presentation** — API controllers, web UI, local display (Qt); REST endpoints, static assets, touch screens

**Enforcement**: CMake link rules prevent forbidden dependencies at build time. Compile failure = architectural violation (e.g., business cannot link database or drivers).

**Why This Matters**: Clear separation allows independent testing (mock HAL + mock database in unit tests), enables team parallelization, makes the system maintainable and upgradeable (swap HAL implementation without touching business logic).

---

### II. HAL Mandatory (Non-Negotiable)

**All hardware access must go through Hardware Abstraction Layer interfaces (ISensorHal, IOutputHal).** No business logic, service, or repository code may directly call GPIO, I2C, SPI, UART, or PWM functions.

**Implementation**:
- **ISensorHal**: Abstract interface for sensor read operations (implemented per sensor type: temperature, humidity, voltage, etc.)
- **IOutputHal**: Abstract interface for output control (setState, getState, verify)
- **HAL Factory**: Creates concrete HAL instances based on sensor/output type and connection interface
- **Mock HAL**: For unit tests (inject success/failure/timeout scenarios)
- **Real HAL Drivers**: In src/drivers/ (gpio, i2c, spi, uart, pwm)

**Safety Guarantee**: Output fail-safe to OFF on power loss; every command verified within 1 second; mismatches detected immediately.

**Why This Matters**: Testability without hardware. Swappable implementations (mock for testing, real for production). Safety isolation (hardware failures confined to HAL, don't crash business logic).

---

### III. Repository-Isolated Persistence (Non-Negotiable)

**Only repository layer touches SQLite. Single Database Thread is the only writer.** All reads go through repository interfaces; no direct SQL queries elsewhere. No ORM (use prepared statements for safety).

**Concurrency Model**:
- **Database Thread**: Sole writer to SQLite; processes queued commands from other threads (batched every 100 ms)
- **Read-Only Connections**: One per repository client (services, API controllers); handle concurrent reads without locking
- **Command Queue**: Other threads queue database operations (insert readings, persist alarms, update config) to Database Thread via event bus
- **Transactions**: Database Thread manages transaction boundaries (batch commits every 100 ms)

**Benefits**: Eliminates locking contention, deadlocks, and transaction conflicts. Guarantees data consistency. Simplifies testing (mock repository in services).

**Why This Matters**: Embedded systems cannot afford contention on the main write thread. Single writer = simple concurrency model = no bugs.

---

### IV. Event Bus & Thread Ownership (Non-Negotiable)

**7 worker threads, one per duty; thread ownership is exclusive and enforced by the event bus.**

**Threads**:
1. **Sensor Thread** — Poll sensors at configured intervals; call SensorManager.poll()
2. **Database Thread** — Sole writer to SQLite; consume database command queue
3. **Event Thread** — Publish events to subscribers; update ReadModel snapshot (atomic)
4. **Control Thread** — Execute output commands from RuleEngine; verify outputs
5. **Alarm Thread** — Consume alarm events; persist to database; update ReadModel
6. **API Thread** — HTTP server (Crow); handle REST requests
7. **Display Thread** — Qt local display; render UI from ReadModel snapshot

**Event Bus** (src/common/event_bus.hpp):
- In-process FIFO, 10,000 slot capacity, thread-safe publish/subscribe
- **Critical Event Guarantee**: Critical events (alarms, faults) are NEVER dropped, even on queue overflow. Non-critical events dropped oldest-first if queue full.
- Type-erased event storage (std::any or similar)
- **Logging**: Log every critical event drop, raise diagnostic alarm

**Why This Matters**: Clear ownership eliminates race conditions. Event-driven architecture scales to handle 100+ sensors + rules without spinning threads. Critical events guaranteed delivery = safety.

---

### V. Configuration-Driven (Non-Negotiable)

**No hard-coded thresholds, polling intervals, pin assignments, database paths, strings, or retention periods. All tunables come from configuration.**

**Configuration Sources** (priority):
1. **Runtime Config** (SQLite): Live, mutable, hot-reloadable. Source of truth for operational settings (thresholds, intervals, strings, logging level)
2. **Bootstrap Config** (YAML): Immutable per deployment, loaded once at startup (/etc/monitoring-control/config.yaml). Contains paths, core settings, sensor/output/rule definitions
3. **Defaults**: Fallback if config key missing (polling interval = 1000 ms, retention = 30 days, etc.)

**String Catalog** (strings.en.json):
- All UI text, error messages, alarm messages externalized to JSON file
- Keys: Hierarchical (e.g., dashboard.sensor.offline, alarm.critical.raised)
- Supports future localization without code changes
- API error messages also use string keys

**Hot Reload**:
- Settings that don't require restart (thresholds, polling intervals, retention, logging level, strings) apply immediately, published as ConfigUpdated events
- Settings that require restart (web port, database path, logging directory) marked with metadata; UI warns user
- Database thread safely applies configuration changes without race conditions

**Why This Matters**: Runtime tunability without rebuild/redeploy. Operators can adjust thresholds on-the-fly. Localization ready. Audit trail (all config changes logged).

---

### VI. Test-First (Non-Negotiable)

**Tests written and approved by user/architect BEFORE implementation. Red-Green-Refactor cycle.**

**Test Layers**:
1. **Unit Tests** (GoogleTest, ≥80% coverage): Mock HAL + repositories; test individual components (SensorManager, RuleEngine, AlarmService, etc.). Fast CI feedback (< 2 minutes).
2. **Integration Tests**: sensor → HAL → database → service → API → UI. Test real component interactions. CI step (< 10 minutes).
3. **System Tests** (TC-001–TC-012): End-to-end scenarios (startup, restart, sensor failure, alarm, rule execution, offline operation). Slower but comprehensive.
4. **Hardware-in-Loop (HIL)**: On BeagleBone target; test real GPIO, I2C, SPI, UART, PWM, touch display. Pre-release validation.
5. **API Contract Tests**: Validate every endpoint against openapi.yaml spec.
6. **Performance Tests**: Load (100 sensors, 1 Hz), stress (200 sensors, 10 Hz), soak (72 hours at normal load).

**CI Gates**:
- Build must succeed for all layers
- Unit tests must pass with ≥80% coverage
- Integration tests must pass
- API contract tests must pass
- Code must not introduce performance regressions (CPU < 50%, memory < 500 MB @ 100 sensors)
- No critical events dropped (track via Event Bus debug counters)

**Why This Matters**: Embedded systems cannot be patched easily; correctness first. Mocks enable testing without hardware. Performance gates prevent degradation. Safety-critical (alarms guaranteed, outputs fail-safe) requires pre-release validation.

---

### VII. Reliability & Safe Failure (Non-Negotiable)

**System must run 24x7 unattended. Recovery is automatic where safe; manual intervention required only for critical failures.**

**Sensor Failure**:
- Retry up to 3 times over ~1 second on recoverable failures (transient I2C glitches, timeouts)
- After 3 consecutive failures → mark OFFLINE, raise critical alarm, record diagnostic event
- Recovery: Next successful read returns to ONLINE
- Status states: unknown → online|error ↔ offline; can disable/enable at any state

**Output Failure**:
- Every output command followed by immediate verification read (1-second timeout)
- Mismatch (command didn't work) → mark OUTPUT_FAULT, raise alarm, record event
- Manual commands block synchronously (1-second timeout); return error on timeout/mismatch
- Rule commands queued async; on failure, skip output, log event
- Safe state: All outputs initialized OFF on boot; driven to safe_state on shutdown

**System States**:
- **INITIALIZING** → Load config, initialize HAL, start threads
- **LOADING_CONFIG** → Load runtime configuration from database
- **STARTING** → Register sensors/outputs/rules; begin polling
- **READY** → Waiting for first sensor reading
- **RUNNING** → Operational; monitoring and control active
- **WARNING** → Resource threshold exceeded (CPU > 70%, memory > 60%, disk < 100 MB); continue operating, warn operator
- **DEGRADED** → Partial failure (sensor offline, output fault, non-critical thread hung); continue with reduced functionality
- **FAULT** → Critical failure (database corrupt, HAL critical error, startup timeout > 30 seconds, Database Thread hung); stop polling and control; show fault banner; recovery = manual restart only

**Data Persistence**:
- Sensor definitions, rules, thresholds, strings persisted in SQLite (source of truth after startup)
- Readings immutable after insert; queried for history/trends
- Alarms, events retained per configurable policy (default: readings 30 days, events 60 days, alarms 90 days)
- Automatic cleanup every 24 hours (configurable)
- Database consistency checked on startup; rebuild indexes if corrupted

**Network Loss**:
- Local display (Qt) continues rendering from in-memory ReadModel (no database I/O on UI render path)
- Sensor polling continues
- Output commands from touch interface work locally (persisted to database)
- REST API and web UI unavailable until network returns

**Graceful Shutdown**:
- Signal handling (SIGTERM, SIGINT) triggers orderly shutdown
- Stop polling sensors → flush pending events → flush database writes → close HAL connections → signal exit
- No data loss on clean shutdown (compare flushed counts vs. expected)

**Why This Matters**: Appliance must work unattended. Operator cannot be on-site 24x7. Automatic recovery for transients. Manual recovery only for catastrophic failures. No silent data loss.

---

## Constraints & Non-Negotiables

### Performance Targets (Design-time)

Must meet these targets or project fails validation:

- **Dashboard load**: < 2 seconds (SC-001)
- **UI navigation**: < 500 ms between screens (SC-001)
- **UI synchronization**: < 1 second between web and local display (SC-002)
- **Alarm raise & display**: < 1 second from threshold to UI (SC-003)
- **Startup**: < 30 seconds from power-on to RUNNING state (SC-004)
- **Sensor event processing**: < 500 ms from reading to database to ReadModel to UI (SC-008)
- **Rule evaluation**: < 100 ms per reading (SC-008)
- **Resource usage @ 100 sensors**: CPU < 50%, memory < 500 MB (SC-007)
- **System availability**: 99% uptime over verification period (SC-009)

**Verification**: Load, stress, and soak tests in CI; performance regressions block merge.

### Security Posture (v1)

- **No authentication/authorization in v1** (all users with interface access have full control)
- **Trusted local network only** (no HTTPS, rate-limiting, or CSRF/XSS hardening in v1)
- **Network exposure to untrusted networks requires Security team review** (future versions may add auth + HTTPS)
- **Input validation**: All API inputs validated (string length, enum values, numeric ranges, SQL injection prevention via prepared statements)
- **Error messages**: Externalized, don't leak system internals (database paths, internal IDs, etc.)
- **Logs**: No credential logging (passwords, tokens in config must never be logged)

**Why This Design**: Embedded appliance on private local network doesn't need auth overhead. Network exposure deferred to v2 (can be added without architecture change).

### Technology Stack (Fixed for v1)

Non-negotiable technology choices (changing these requires constitution amendment + re-architecture):

| Component | Technology | Rationale |
|-----------|-----------|-----------|
| Language | C++20 | Performance, embedded, real-time capable; GCC 12+ or Clang 16+ |
| Build System | CMake 3.20+ | Layer dependency enforcement, cross-compilation toolchain support |
| Database | SQLite3 | File-based, single-process, no server, embedded, transactional, recoverable |
| Event Bus | In-process, custom | No external message broker; deterministic latency; thread-safe |
| REST API | Crow | Header-only, fast, minimal dependencies; serves static assets |
| Web UI | HTML5 + Bootstrap 5 + Chart.js | Responsive, works on latest 2 versions of Chrome/Edge/Firefox; 1366×768+ |
| Local Display | Qt 6 | Touch-friendly, works at 800×480+; available on embedded Linux |
| Testing | GoogleTest + GoogleMock | Mocks for HAL/repositories; fast unit testing; CI-friendly |
| Logging | spdlog | Structured, rotating file output, selectable levels, minimal overhead |
| Config Parser | yaml-cpp | Immutable bootstrap configuration |
| JSON | nlohmann/json | Type-safe JSON parsing/serialization for API + config |
| Target OS | Debian-based embedded Linux (BeagleBone) | ARM cross-compilation supported |

**Rationale**: All choices prioritize embedded real-time performance, testability, and minimal external dependencies. Changes require amendment.

---

## Development Workflow & Quality Gates

### Code Review Requirements

- **Mandatory**: All code review before merge (at minimum, 1 reviewer who understands the layer being changed)
- **Constitution Check**: Reviewer verifies no layer dependency violations, test coverage, performance impact
- **Approval Criteria**:
  - Code follows strict layering principle
  - No hardcoded values (all tunables externalized)
  - HAL-only hardware access
  - Repository-only database access
  - Tests pass (unit + integration)
  - Performance targets met (no CPU regression @ 100 sensors)
  - Critical events never dropped (track in test)
  - No silent failures (all errors logged + alarmed)

### Commits & Branches

- **Branch Naming**: 001-monitoring-control-system (feature branch per spec)
- **Commit Message Format**: "What" and "why", not "how" or reference spec/issue (belongs in PR description)
- **Commits**: Atomic (one task per commit, or logical group). Testable state after each commit.
- **Example**: "Implement SensorManager state machine for poll retry logic" (not "Add code to src/business/sensor_manager.cpp")

### Merge Requirements

- ✅ All CI checks pass (build, unit tests ≥80% coverage, integration tests, API contract tests)
- ✅ No performance regressions (CPU < 50%, memory < 500 MB @ 100 sensors)
- ✅ No critical events dropped
- ✅ Code review approved (minimum 1 reviewer)
- ✅ Constitution compliance verified (no layer violations, all principles upheld)

### Documentation Requirements

- **Public APIs**: Doxygen comments (function signature, parameters, return value, example usage)
- **Layer Documentation**: Each layer has README explaining role, key components, threading model, testing strategy
- **Architecture Decisions**: Recorded in research.md (decision, rationale, alternatives considered)
- **Configuration Guide**: Document all configurable settings (defaults, constraints, impact)
- **Deployment Guide**: Install, configure, start, troubleshoot on BeagleBone target

---

## Governance

### Constitution Supersedes All Other Practices

This constitution is **the law of the land**. If a practice conflicts with a core principle, the principle wins.

### Amendments Require Formal Process

- **Proposal**: Document rationale (why current principle insufficient, what problem it solves, what risks it introduces)
- **Approval**: Architect + team lead + at least one other engineer
- **Migration Plan**: How existing code adapts to new principle (or grandfather clause if inapplicable)
- **Record**: Amendment logged with version bump, date, and approvers

### Exceptions Require Written Justification

- If a task violates a principle (e.g., must hardcode a constant, must add cross-layer dependency), document exception in task notes
- Justify why principle cannot be followed (e.g., "safety requirement overrides performance constraint")
- Assign follow-up task to restore compliance

### Non-Negotiable = No Exceptions

Principles marked **(Non-Negotiable)** have zero exceptions. No task, no deadline, no stakeholder request overrides them:
- Strict layering
- HAL mandatory
- Repository-isolated persistence
- Event bus & thread ownership
- Configuration-driven
- Test-first
- Reliability & safe failure

**Rationale**: These are safety + architecture foundations. Violating them cascades into months of technical debt.

---

## References

- **Specification**: docs/spec.md (8 user stories, 40 functional requirements, 12 success criteria)
- **Implementation Plan**: docs/plan.md (7 delivery phases, task breakdown)
- **Data Model**: docs/data-model.md (8 entities, state machines, validation constraints)
- **Architecture**: docs/architecture.md (layer diagram, thread responsibilities, sequences)
- **Research Decisions**: docs/research.md (15 design decisions + rationale)
- **API Contracts**: docs/contracts/openapi.yaml (REST endpoints, response format)
- **Task Breakdown**: docs/tasks.md (192 atomic tasks organized by user story)
- **Checklists**: docs/checklists/requirements.md (128 requirement verification items)

---

**Version**: 1.0.0 | **Ratified**: 2026-11-30 | **Last Amended**: 2026-11-30  
**Authored**: Speckit planning process | **Approved by**: Project architect + team
