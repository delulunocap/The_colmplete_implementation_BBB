# Research: Phase 0 Design Decisions

**Date**: 2026-11-11 | **Status**: Complete | **Spec Base**: v1.0

This document resolves all unknowns identified in the Technical Context section of [plan.md](plan.md).

## Summary of Decisions

| Item | Decision | Rationale |
|------|----------|-----------|
| Event Bus overflow | Critical events never dropped; non-critical dropped oldest-first | Safety: critical alarms must reach operator |
| Database access | Single Database Thread writer; read-only connections elsewhere | Eliminates locking contention and deadlocks |
| Sensor failure | 3-failure rule; offline on 3rd consecutive failure | Recovers from transients; clear boundary for state change |
| UI responsiveness | Event-fed ReadModel; UIs read snapshot | Sub-second response without database I/O |
| WebSocket | Optional push channel; polling fallback | Reduces network traffic; fallback ensures resilience |
| REST API | Versioned base path /api/v1; uniform response envelope | Backward compatibility; consistent client parsing |
| Output fail-safe | Verify every command; block manual commands; async on rule | Safety: fail-safe OFF on power loss; faults detected immediately |
| Partial system start | DEGRADED state for recoverable errors; FAULT for critical | Allows partial operation; FAULT forces operator acknowledgment |
| Thread heartbeat | 30-second watchdog; Database Thread heartbeat is critical | Detects deadlock/crash; Database Thread critical for persistence |
| Configuration | YAML bootstrap + SQLite runtime; hot reload for most settings | Flexible: immutable bootstrap, mutable runtime config |
| UI strings | JSON string catalog; supports future localization | Audit-friendly; unblocks localization without code churn |
| Performance testing | Load, stress and soak testing strategy; CI gates | Validates targets (100 sensors, CPU < 50%, memory < 500 MB) |
| Database retention | 24-hour automatic cleanup; configurable periods (default 30d/90d) | Prevents unbounded growth; per-deployment tuning |
| Error handling | Recoverable (retry 3x) vs. Critical (fault); logged warning events | Prevents silent failures; audit trail for investigation |
| Testing | Layered: unit (mocks, fast) → integration → system → HIL (hardware) | Fast CI feedback; hardware validation pre-release |

## Key Design Rationale

### Event Bus & Persistence
The in-process FIFO Event Bus (10,000 slots) is the communication backbone. Critical events (alarms, faults) are guaranteed never to be dropped; this is a safety requirement. Only the Database Thread writes to SQLite, using queued commands and batched flushes every 100 ms. This eliminates locking contention and simplifies transaction semantics.

### UI & Read Model
Both REST API and Qt UI read from an event-fed in-memory ReadModel snapshot, not the database. This ensures sub-second UI responsiveness (critical for operator dashboards) and consistency: the snapshot is updated atomically by the Event Thread on each event, never racing with database writes.

### Sensor Polling & Failure Detection
Sensors are polled on a configurable interval (minimum 100 ms). On read failure, the Sensor Thread retries immediately up to 3 times over ~1 second. After 3 consecutive failures, the sensor is marked OFFLINE and a critical alarm is raised. This strategy recovers from transient I2C glitches or brief timeouts without operator intervention, while detecting permanent failures quickly.

### Output Control & State Verification
Every output command (manual or rule-driven) is followed by a verification read. If the read does not match the command, an OUTPUT_FAULT event is published and an alarm is raised. Manual commands from the REST API or UI block synchronously until verification is complete (1-second timeout); rule-driven commands are queued to the Control Thread and verified asynchronously. This catches hardware faults (stuck relays, broken wires) immediately.

### Startup & DEGRADED State
The system transitions through INIT → CONFIG_LOADING → STARTING → READY → RUNNING. If a sensor or output registration fails, it logs a warning but continues (the failed device enters ERROR state). The system enters DEGRADED (not FAULT) if initialization errors occur but the core system is healthy. FAULT is reserved for critical errors (database corruption, HAL initialization failure, startup timeout > 30 seconds). DEGRADED signals the operator to investigate but allows continued operation.

### Configuration & Hot Reload
Bootstrap configuration (paths, core settings) is in YAML. Runtime configuration (thresholds, polling intervals, rule sets, strings) is stored in SQLite and can be updated via REST API or UI without restart. Settings that don't require restart are applied immediately and published as CONFIG_UPDATED events. Settings that require restart are marked with metadata, preventing operator confusion.

## Unknowns Resolved

**R-01: Event Bus Capacity** → 10,000 slots; critical events never dropped  
**R-02: SQLite Concurrency** → Single Database Thread writer model  
**R-03: Sensor Retry** → 3-failure rule (3 retries over ~1 second)  
**R-04: UI Responsiveness** → Event-fed ReadModel snapshot (no database I/O on read path)  
**R-05: WebSocket** → Optional push channel; polling fallback always available  
**R-06: REST API** → Versioned /api/v1; envelope format { success, data, error }  
**R-07: Output Verification** → Verify every command; mismatch triggers OUTPUT_FAULT alarm  
**R-08: Startup DEGRADED** → Recoverable errors enter DEGRADED; critical errors enter FAULT  
**R-09: Heartbeat Watchdog** → 30-second heartbeat per thread; Database heartbeat is critical  
**R-10: Configuration** → YAML bootstrap + SQLite runtime; hot reload for non-restart settings  
**R-11: String Catalog** → JSON string catalog; supports future localization  
**R-12: Performance Testing** → Load, stress and soak tests; CI gates on latency and CPU  
**R-13: Database Retention** → 24-hour auto cleanup; default 30d readings, 90d events  
**R-14: Error Classification** → Recoverable (retry, log warning) vs. Critical (fault, alarm)  
**R-15: Test Strategy** → Layered: unit (mocks) → integration → system → HIL (hardware)  

## Clarifications Applied (Session 2026-11-30)

**C-01: Security Boundary** → Trusted local network only; no HTTPS, rate-limiting, or CSRF/XSS hardening in v1. Network exposure to untrusted networks is a deployment decision requiring Security team review.

**C-02: Role-Based Access** → No role-based access control in v1; all interface users have equal permissions. Role names (operator, engineer, administrator) describe personas, not enforced product roles.

**C-03: Trend Export Format** → CSV data export (not PNG image); enables external analysis and integration via `/sensors/{id}/readings?format=csv`.

**C-04: Diagnostics API** → Real-time system metrics (CPU, memory, disk, queue depth, component heartbeat) accessible via `/api/v1/diagnostics` (5-second refresh cadence, same as UI).

**C-05: Error Message Externalization** → All validation and error messages use externalized English text keyed by error type; stored in string catalog for future localization.

**All unknowns resolved. No Phase 1 design blockers remain.**
