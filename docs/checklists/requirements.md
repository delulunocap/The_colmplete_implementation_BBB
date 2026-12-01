# Requirements Checklist

**Date**: 2026-11-11 | **Status**: Complete | **Spec Base**: v1.0

## Constitutional Principles (I–VII)

- [ ] **I. Strict Layering**: No forbidden cross-layer edges; enforced by CMake link rules
- [ ] **II. HAL Mandatory**: All hardware via ISensorHal/IOutputHal; outputs fail-safe OFF
- [ ] **III. Repository-Isolated**: Only repositories touch SQLite; one Database Thread writer
- [ ] **IV. Event-Driven**: FIFO Event Bus (10K slots); critical events never dropped; thread ownership
- [ ] **V. Configuration-Driven**: No hard-coded thresholds, pins, intervals, strings; YAML bootstrap + SQLite runtime
- [ ] **VI. Test-First**: Unit tests (GoogleTest, ≥80%); integration, system, HIL tests
- [ ] **VII. Reliability & Safe Failure**: Retry 3×1s; OFFLINE after 3 failures; DEGRADED on partial errors; heartbeat watchdog 30s

## User Stories (US1–US8)

### US1: Monitor Live Sensor Data
- [ ] Sensor registered via API or bootstrap
- [ ] Polled at configured interval (min 100 ms)
- [ ] Reading persisted within 1 second
- [ ] Dashboard displays: value, unit, status, last-update time
- [ ] 3-failure rule: OFFLINE after 3 consecutive failures
- [ ] Recovery: first successful read returns to ONLINE
- [ ] Invalid reading marked as ERROR, not stored as valid

### US2: Receive & Manage Alarms
- [ ] Threshold exceeded → alarm raised < 1 second
- [ ] State machine: ACTIVE → ACKNOWLEDGED → CLEARED
- [ ] Critical alarm: red banner, popup, flashing; persists until acknowledged AND cleared
- [ ] Under load: critical alarms never lost (guaranteed by Event Bus)
- [ ] Alarm history queryable with pagination

### US3: Control Outputs
- [ ] Manual toggle: state changes, verified, stored, displayed < 1 second
- [ ] Rule execution: sensor condition matches → output action ON/OFF/TOGGLE
- [ ] Rule conflicts: higher priority wins; ties broken by creation time
- [ ] Invalid rule: automatically disabled with diagnostic warning
- [ ] Command failure: OUTPUT_FAULT alarm raised; output enters FAULT state
- [ ] Startup: all outputs initialized to OFF and verified

### US4: Review Historical Trends
- [ ] Readings queryable by time range (from/to)
- [ ] Paginated results (default 100, max 1000)
- [ ] Charts: 1h, 6h, 24h, 7d, 30d
- [ ] Alarm & event history with timestamps and state transitions
- [ ] Retention cleanup: 30 days readings, 90 days events (configurable)

### US5: System Health & Diagnostics
- [ ] Diagnostics endpoint: CPU %, memory, disk, uptime, system state
- [ ] Thread heartbeat: 30-second watchdog; missing heartbeat → diagnostic alarm
- [ ] Startup timeout: 30s; exceed → FAULT and terminate (systemd restarts)

### US7: Reliability & Recovery
- [ ] Sensor failure: 3-failure rule with ~1 second retry window
- [ ] Offline sensor recovery: automatic on first successful read
- [ ] Output fault recovery: manual state command clears fault on success
- [ ] Partial startup failure: system enters DEGRADED (not FAULT)
- [ ] Database: single-writer model; no deadlocks

### US8: Local Display & Web UI Synchronization
- [ ] Both UIs read from event-fed ReadModel snapshot
- [ ] Update latency < 1 second
- [ ] Touch display: 44×44 px minimum targets; WCAG AA contrast; keyboard navigation
- [ ] Web UI: responsive, Bootstrap 5, Chart.js, latest 2 versions of Chrome/Edge/Firefox

## Technical Requirements

### Performance Targets (100 sensors)
- [ ] Dashboard load < 2 seconds
- [ ] Navigation < 500 ms
- [ ] UI refresh & sync ≤ 1 second
- [ ] Alarm generation & display < 1 second
- [ ] Sensor event < 500 ms
- [ ] Rule evaluation < 100 ms per event
- [ ] CPU < 50%, Memory < 500 MB
- [ ] Startup < 30 seconds

### Architecture
- [ ] Single C++20 process; 7 worker threads
- [ ] Strict layering: Presentation → Application → Business → Repositories/HAL → Drivers → Hardware
- [ ] Dependency injection; RAII; no singletons

### Database
- [ ] SQLite at `/var/lib/monitoring-control/system.db`
- [ ] Single-writer (Database Thread only); read-only connections for queries
- [ ] Automatic retention cleanup every 24 hours
- [ ] Indexes on (sensor_id), (created_at), (state), (enabled)

### Configuration
- [ ] Bootstrap: `/etc/monitoring-control/config.yaml` (immutable per deployment)
- [ ] Runtime: SQLite `configuration` table (mutable; hot reload)
- [ ] No hard-coded thresholds, pins, intervals, retention, UI strings
- [ ] String catalog: `strings.en.json` (supports future localization)

### REST API
- [ ] Base path: `/api/v1`
- [ ] Response envelope: `{ success, data, error: { code, message } }`
- [ ] HTTP status: 200, 201, 400, 404, 409, 500
- [ ] Pagination: pageSize (default 100, max 1000), pageNumber (default 1)
- [ ] Endpoints: /sensors, /sensors/{id}, /sensors/{id}/readings, /alarms, /alarms/{id}/acknowledge, /outputs, /outputs/{id}/state, /rules, /events, /diagnostics
- [ ] WebSocket optional (/ws); polling fallback always available

### Deployment
- [ ] Install: `/opt/monitoring-control/`
- [ ] Config: `/etc/monitoring-control/config.yaml`
- [ ] DB: `/var/lib/monitoring-control/system.db`
- [ ] Logs: `/var/log/monitoring-control/` (spdlog, rolling)
- [ ] Systemd unit: `monitoring-control.service` with `Restart=always`

### Testing
- [ ] Unit tests (GoogleTest): ≥80% line coverage; run on Linux PC
- [ ] Integration tests: sensor → rule → output; API → service → mock HAL
- [ ] System tests: TC-001–TC-012 end-to-end scenarios
- [ ] Hardware-in-loop: GPIO, I2C, SPI, UART, PWM, display on BeagleBone
- [ ] API contract: validated against openapi.yaml
- [ ] Load: 100 sensors at 1 Hz (100 events/sec) for 24h
- [ ] Stress: 200 sensors at 10 Hz (2K events/sec) until queue overflow
- [ ] Soak: 72h at normal load; monitor memory, DB, threads

## Out of Scope (v1)

- [ ] No authentication / authorization
- [ ] No cloud, MQTT, OPC-UA, Modbus
- [ ] No ML / predictive analytics
- [ ] No mobile apps, OTA updates, multi-node deployment
- [ ] No hard real-time processing
- [ ] Architecture must NOT preclude these in v2+

