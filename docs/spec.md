# Feature Specification: Monitoring & Control System

**Feature Branch**: `001-monitoring-control-system`

**Created**: 2026-11-11

**Status**: Draft

**Input**: User description: "BeagleBone Monitoring & Control System v1: a self-contained monitoring and control appliance that acquires sensor data, stores history, controls outputs manually and by rules, raises alarms, reports diagnostics, and presents synchronized information through a web interface and an embedded touch display plus a versioned programmatic interface. Source: Architecture & AI Implementation Specification v1.0."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Monitor live sensor data (Priority: P1)

An operator views current values and health status of every configured sensor on a dashboard, either at the
device's touch display or in a browser, and sees values refresh continuously without any manual action.

**Why this priority**: Continuous sensor visibility is the core value of the product; every other capability
builds on acquired, validated readings.

**Independent Test**: Register a sensor, let it be polled, and confirm its value, unit, status and last-update
time appear on the dashboard and update at the configured cadence.

**Acceptance Scenarios**:

1. **Given** an enabled sensor, **When** its polling interval elapses, **Then** a validated reading is captured,
   stored, and shown with its unit, status and last-update time.
2. **Given** a sensor that fails three consecutive polls, **When** the third failure occurs, **Then** the sensor
   is shown as offline, an alarm is raised, and a diagnostic event is recorded.
3. **Given** an offline sensor, **When** a poll succeeds, **Then** the sensor returns to online status.
4. **Given** a sensor returning invalid data, **When** validation fails, **Then** the sensor is shown in an error
   state and the bad value is not treated as a good reading.

---

### User Story 2 - Receive and manage alarms (Priority: P1)

An operator is notified when a sensor, communication path or system resource enters an abnormal condition,
acknowledges the alarm, and sees it clear once the condition is resolved.

**Why this priority**: Timely alarms are the primary safety and operations benefit of monitoring.

**Independent Test**: Push a sensor value past its threshold and confirm an active alarm appears, can be
acknowledged, and is cleared when the value returns to normal; verify history is retained.

**Acceptance Scenarios**:

1. **Given** a configured threshold, **When** a reading exceeds it, **Then** an active alarm with severity
   (critical, warning or info) is displayed and stored within 1 second.
2. **Given** an active alarm, **When** an operator acknowledges it, **Then** its state becomes acknowledged and
   the action is recorded.
3. **Given** an acknowledged alarm, **When** the triggering condition ends, **Then** the alarm is cleared and kept
   in alarm history.
4. **Given** a critical alarm, **When** it is raised, **Then** a prominent banner, popup and flashing indicator
   are shown and persist until the alarm is both acknowledged and its condition cleared.
5. **Given** heavy event load, **When** the system is under pressure, **Then** critical alarms are never lost.

---

### User Story 3 - Control outputs manually and automatically (Priority: P2)

An operator switches outputs (relays, LEDs, buzzers, motors, PWM outputs) on or off from either interface, and
an engineer defines rules that act on outputs automatically when a sensor crosses a threshold.

**Why this priority**: Control completes the monitoring-and-control promise, but depends on reliable sensor data
(Story 1) and alarms (Story 2).

**Independent Test**: Toggle an output manually and confirm the new state is applied, verified, stored and shown
everywhere; then create a rule and confirm the output changes when its condition is met.

**Acceptance Scenarios**:

1. **Given** an output that is off, **When** an operator turns it on, **Then** the output changes, its state is
   verified, stored, and displayed in both interfaces.
2. **Given** a rule "if sensor > limit then output ON", **When** a matching reading arrives, **Then** the output
   is turned on and a rule-executed event is recorded.
3. **Given** two rules that conflict on one output, **When** both match, **Then** the higher-priority rule wins;
   with equal priority the earlier-evaluated rule wins; and the conflict resolution is recorded.
4. **Given** a toggle rule, **When** it fires, **Then** an on output turns off and an off output turns on.
5. **Given** an invalid rule (unknown sensor or output, bad operator, action or priority), **When** it is saved
   or loaded, **Then** it is disabled automatically and a diagnostic warning is raised.
6. **Given** an output command that fails or cannot be verified, **When** the failure is detected, **Then** the
   output shows a fault state, an alarm is raised and an event is recorded.
7. **Given** device start-up, **When** outputs initialize, **Then** all outputs are off.

---

### User Story 4 - Review historical trends and records (Priority: P2)

An operator reviews historical readings as trend charts over 1 hour to 30 days, and browses stored alarms and
events.

**Why this priority**: History supports troubleshooting and compliance with operating practice, but only
matters once data is being captured.

**Independent Test**: With stored readings, request trend ranges (1 h, 6 h, 24 h, 7 d, 30 d) and verify charts
render with zoom, pan and CSV export, and that alarm and event history is listed.

**Acceptance Scenarios**:

1. **Given** stored readings, **When** an operator selects a time range, **Then** a trend chart renders within
   2 seconds with zoom, pan and CSV data export (download raw readings for external analysis).
2. **Given** records older than their retention period, **When** the daily cleanup runs, **Then** expired
   readings (30 days), events (60 days) and alarms (90 days) are removed and newer records are untouched.
3. **Given** a large result set, **When** history is requested, **Then** it is returned in pages (default 100,
   maximum 1000 per page).

---

### User Story 5 - Diagnose system health (Priority: P2)

An operator or engineer checks device health: CPU, memory and disk utilization, event and database queue depth,
dropped events, and per-component liveness.

**Why this priority**: Diagnostics enable troubleshooting and early warning of degradation on an unattended
device.

**Independent Test**: Open the diagnostics view and confirm gauges, queue metrics and component status update,
and that crossing a warning or critical resource threshold changes the system state and raises alarms.

**Acceptance Scenarios**:

1. **Given** the device running, **When** diagnostics refresh (every 5 seconds), **Then** CPU, memory, disk,
   queue and component heartbeat data are current.
2. **Given** resource use above a warning threshold, **When** detected, **Then** the system shows a warning state.
3. **Given** a component with no heartbeat for 30 seconds, **When** detected, **Then** a diagnostic alarm is
   raised.
4. **Given** an overloaded event queue, **When** the limit is exceeded, **Then** a diagnostic warning is raised and
   the dropped-event count is visible.

---

### User Story 6 - Configure sensors, outputs, rules and settings (Priority: P3)

An administrator adds, edits, disables and removes sensors, outputs and rules, and changes thresholds,
retention, diagnostics and logging settings from either interface, with validation and immediate effect where
safe.

**Why this priority**: Runtime configuration reduces on-site engineering effort, but the system can run on
initial configuration alone.

**Independent Test**: Edit a threshold and a polling interval and confirm they apply immediately; change a
setting that needs a restart and confirm the user is told so.

**Acceptance Scenarios**:

1. **Given** a configuration change, **When** it is saved, **Then** it is validated, persisted, applied
   immediately (thresholds, rules, diagnostics) and announced to all interfaces.
2. **Given** a change to the data storage location or web port, **When** saved, **Then** the user is informed that
   a restart is required.
3. **Given** a new supported sensor type, **When** it is added by configuration plus its device support, **Then**
   no change is needed to the dashboards, alarm handling, rules, programmatic interface or stored data layout.
4. **Given** an invalid value, **When** submitted, **Then** it is rejected with a clear message and nothing is
   changed.

---

### User Story 7 - Reliable unattended operation and recovery (Priority: P1)

The device runs 24x7, starts itself on boot, keeps working without network connectivity, and restores its state
after a restart or temporary failure.

**Why this priority**: The product is an unattended appliance; availability and recovery are fundamental.

**Independent Test**: Reboot the device and unplug the network; confirm it starts within 30 seconds, restores
configuration, rules and data, and the local display and control continue to work.

**Acceptance Scenarios**:

1. **Given** device power-on, **When** the system starts, **Then** it loads configuration, becomes operational
   within 30 seconds and shows a splash then the dashboard on the local display.
2. **Given** a restart, **When** the system comes back, **Then** configuration, rules, alarms, readings and events
   are preserved.
3. **Given** network loss, **When** it occurs, **Then** the local display, monitoring and control continue.
4. **Given** one sensor failing to initialize at start-up, **When** start-up proceeds, **Then** the system
   continues in a degraded state rather than failing.
5. **Given** a critical failure (storage failure, hardware access failure, corrupted configuration), **When**
   detected, **Then** outputs are driven to a safe state, a critical alarm is raised and the system enters a
   fault state until manually restarted.
6. **Given** a controlled shutdown request, **When** it is processed, **Then** pending events and data are saved
   before exit.

---

### User Story 8 - Consistent experience across web and local display (Priority: P2)

An operator sees identical sensor values, statuses, alarms, output states, system state and diagnostics on the
browser and the touch display, within one second of any change.

**Why this priority**: Two interfaces that disagree undermine trust in the data.

**Independent Test**: Change an output, raise an alarm and update a sensor; confirm both interfaces reflect each
within 1 second.

**Acceptance Scenarios**:

1. **Given** both interfaces open, **When** any operational data changes, **Then** both show the change within
   1 second.
2. **Given** the touch display, **When** used without a keyboard or mouse, **Then** every screen (dashboard,
   sensor monitoring, alarms, output control, diagnostics, configuration) is fully operable by touch.

---

### Edge Cases

- Sensor returns a value outside its valid range, a stale value, or no response (timeout).
- Calibration offset applied to a reading, and reading validity ("quality") reported with it.
- Event queue reaches its limit: oldest non-critical events dropped; critical alarm events never dropped.
- Storage becomes unavailable while running: persistence stops, a critical alarm is raised, display keeps
  updating where possible.
- Two rules target one output with equal priority, or a rule references a sensor or output later removed.
- Power loss mid-operation: committed data survives, outputs come up off.
- 100 sensors, 100 active alarms and 100,000 historical records on the interfaces at once.
- A sensor or output is disabled by an administrator while rules reference it.
- Configuration changes arriving while the system is in a warning, degraded or fault state.
- Web page opened with a browser or screen size below the supported minimum.

## Requirements *(mandatory)*

### Functional Requirements

**Sensor monitoring**

- **FR-001**: System MUST let administrators register, configure, enable, disable and remove sensors with an
  identifier, name, type, connection interface, unit and polling interval.
- **FR-002**: System MUST support temperature, humidity, pressure, voltage, current, digital input, analog input
  and custom sensor types, connected over digital I/O, I2C, SPI or serial links.
- **FR-003**: System MUST poll each enabled sensor at its configured interval, validate each reading, apply any
  calibration offset, and record a quality indicator with the value and timestamp.
- **FR-004**: System MUST track sensor status (unknown, online, offline, error, disabled): offline after 3
  consecutive polling failures, back online after the next successful reading, error on invalid data.
- **FR-005**: System MUST retry recoverable failures 3 times at 1-second intervals before declaring failure.

**Outputs and control**

- **FR-006**: System MUST support relay, digital output, PWM output, LED, buzzer and motor outputs with states
  unknown, off, on, fault and disabled.
- **FR-007**: Users MUST be able to switch outputs on and off manually from both interfaces and the programmatic
  interface.
- **FR-008**: System MUST verify each commanded output state, and on failure mark the output as fault, raise an
  alarm and record an event.
- **FR-009**: System MUST initialize all outputs to off at start-up and drive them to off in emergency shutdown.

**Rules**

- **FR-010**: System MUST support single-sensor threshold rules with comparisons (greater than, less than, greater
  or equal, less or equal, equal, not equal) that command an output on, off or toggle.
- **FR-011**: Each rule MUST carry a priority from 1 to 1000 (higher wins); equal priorities resolve in favor of
  the earliest-evaluated rule by event time order; every conflict resolution MUST be recorded as an event.
- **FR-012**: System MUST evaluate rules only when a new sensor reading arrives, never by periodic scanning, and
  complete evaluation within 100 ms per reading.
- **FR-013**: System MUST validate each rule (sensor exists, output exists, operator, action, priority) before
  activation and automatically disable invalid rules with a diagnostic warning.
- **FR-014**: System MUST record rule-executed, rule-failed and conflict-resolved events.

**Alarms and events**

- **FR-015**: System MUST generate threshold, communication and diagnostic alarms with severity critical, warning
  or info, and state active, acknowledged or cleared.
- **FR-016**: Users MUST be able to acknowledge alarms, filter and search them, and view alarm history.
- **FR-017**: System MUST raise and display an alarm within 1 second of the triggering condition.
- **FR-018**: System MUST present critical alarms with a red banner, popup and flashing indicator that persist
  until acknowledged and cleared, with an optional configurable local buzzer (off by default).
- **FR-019**: System MUST never drop critical alarm events, even when the event queue is full; when it overflows,
  it MUST log a warning, raise a diagnostic event and discard the oldest non-critical event.
- **FR-020**: System MUST record events for system start and stop, configuration updates, sensor and output
  changes, alarms and rule activity, with unique identifier, type, time, source and details.

**Data and retention**

- **FR-021**: System MUST persist sensors, readings, alarms, events, outputs, rules and configuration across
  restarts.
- **FR-022**: System MUST apply configurable retention (defaults: readings 30 days, events 60 days, alarms 90
  days) and run automatic cleanup every 24 hours.
- **FR-023**: Initial settings MUST come from a bootstrap file; once running, the persisted configuration is
  authoritative.

**Diagnostics and system state**

- **FR-024**: System MUST monitor and display CPU, memory and disk utilization, event and database queue depth,
  maximum depth and dropped events, and component heartbeat status, refreshed every 5 seconds.
- **FR-025**: System MUST maintain an overall state (initializing, loading configuration, starting, ready,
  running, warning, degraded, fault): warning on resource thresholds, degraded on sensor offline, output failure
  or partial service failure, fault on storage failure, hardware access failure or corrupt configuration;
  fault exits only on manual restart.
- **FR-026**: System MUST raise a diagnostic alarm when a component shows no heartbeat for 30 seconds.
- **FR-027**: System MUST continue to start in degraded state if an individual sensor fails to initialize, and
  MUST enter fault state if start-up exceeds 30 seconds.
- **FR-028**: System MUST never silently ignore a failure: every failure is logged, and critical failures raise
  an alarm and notify the operator.

**Interfaces**

- **FR-029**: System MUST provide a browser-based interface and a touch local display with identical operational
  data, kept synchronized within 1 second.
- **FR-030**: Both interfaces MUST provide dashboard (header, system status, sensor summary, sensor cards, active
  alarms, outputs, recent events), sensor monitoring, alarms, output control, diagnostics, configuration and
  sensor management screens, plus historical trend charts (1 h, 6 h, 24 h, 7 d, 30 d) with zoom, pan and CSV data export.
- **FR-031**: Local display MUST show a 3-second splash screen (name, version, progress) at power-on and be fully
  operable by touch with targets of at least 44x44 px (48x48 preferred).
- **FR-032**: Interfaces MUST use externalized English display text and a light theme with consistent status
  colors, meet WCAG AA contrast, and support keyboard navigation with visible focus.
- **FR-033**: Browser interface MUST work on the latest two versions of Chrome, Edge and Firefox at 1366x768 or
  larger; local display MUST work at 800x480 or larger.
- **FR-034**: System MUST expose all monitoring, control, alarm, rule, diagnostics, system and configuration
  functions through a versioned, stateless programmatic interface with a uniform success/error response format,
  standard status semantics, pagination (default 100, maximum 1000) and backward compatibility across versions.
  Real-time system metrics (CPU, memory, disk, queue depth, component heartbeat) MUST be accessible via
  `/api/v1/diagnostics` with 5-second refresh cadence matching the UI.
- **FR-035**: Configuration changes MUST be validated, persisted, applied immediately where safe and announced
  to all interfaces; changes to data location or web port MUST indicate that a restart is required. All validation
  rejection messages MUST use externalized English text keyed by error type (e.g., "Sensor offline", "Rule condition invalid").

**Extensibility, configuration and operations**

- **FR-036**: Thresholds, alarm limits, pin assignments, device addresses, polling intervals, retention periods
  and display text MUST be configurable, not fixed in the product.
- **FR-037**: Adding a new sensor type or output type MUST require only device support plus configuration, with
  no change to dashboards, alarm handling, rules, programmatic interface, stored data layout or diagnostics.
- **FR-038**: System MUST start automatically on boot and restart itself within 5 seconds if the application
  stops unexpectedly.
- **FR-039**: System MUST write operational logs at selectable levels (error, warning, info, debug, trace) to
  console and rotating files.
- **FR-040**: System MUST support a controlled shutdown that saves pending events and data before exit.

### Key Entities

- **Sensor**: A measuring device with identifier, name, type, connection interface, unit, polling interval,
  enabled flag, status and creation time; has many readings; may have location, description and calibration
  offset.
- **Sensor Reading**: One captured measurement with sensor, timestamp, value and quality.
- **Alarm**: An abnormal condition with severity, message, source, state and time; has a lifecycle from active to
  acknowledged to cleared.
- **Output Device**: A controllable actuator with identifier, name, type, state and enabled flag.
- **Rule**: An automation with identifier, enabled flag, priority, a sensor condition (operator, value) and an
  output action (on, off, toggle).
- **Event**: A record of something that happened, with identifier, type, time, source and details.
- **Configuration Setting**: A named setting with value and update time.
- **System State**: The overall health of the device (see FR-025), with resource and queue metrics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The dashboard loads in under 2 seconds and moving between screens takes under 500 ms.
- **SC-002**: Operators see sensor, alarm, output and system-state changes on both interfaces within 1 second.
- **SC-003**: Alarms are generated and displayed within 1 second of the triggering condition, and no critical
  alarm is lost in any test run, including under event overload.
- **SC-004**: The device is fully operational within 30 seconds of power-on and resumes with all configuration,
  rules and stored data intact after any restart.
- **SC-005**: Monitoring, control and the local display keep working with the network disconnected.
- **SC-006**: A deployment of 100 sensors, 100 active alarms and 100,000 historical records stays responsive; a
  design target of 200 outputs and verification up to 200 sensors is met.
- **SC-007**: With 100 sensors in normal operation, CPU stays below 50% and memory below 500 MB.
- **SC-008**: A sensor reading is processed (validated, shared, displayed) within 500 ms and a rule decision is
  made within 100 ms of reading arrival.
- **SC-009**: Availability of at least 99% for a properly configured deployment over the verification period.
- **SC-010**: Adding a new sensor type needs no changes to alarms, rules, interfaces or stored data layout, as
  shown by a verification exercise.
- **SC-011**: 100% of the acceptance scenarios and system test cases (startup, acquisition, sensor failure,
  alarm generation, rule execution, output control, toggle, restart recovery, both interfaces, network loss,
  synchronization) pass on the target hardware.
- **SC-012**: A trained operator can touch-operate every local screen, acknowledge an alarm and switch an output
  without a keyboard or mouse.

## Clarifications

### Session 2026-11-30

- Q: What is the intended security boundary for the web interface? → A: Trusted local network only; all security review is a deployment concern.
- Q: Should operator/engineer/administrator roles have distinct permissions? → A: No role-based access in v1; all interface users have full functions.
- Q: What text should appear for sensor/rule/output failures in the UI? → A: Externalized English error messages keyed by error type.
- Q: Should system metrics be exposed via the programmatic API? → A: Yes, via `/api/v1/diagnostics` with real-time CPU, memory, disk, queue metrics.
- Q: What format for trend chart exports? → A: CSV data export only (enables external analysis and integration).

## Assumptions

- Target users are on-site operators, engineers and administrators; one device and one application instance per
  deployment. All users with interface access have equal permissions (no role-based access control).
- The device has a capacitive touch display (7"–10", 800x480 minimum, 1280x800 target) and standard sensor and
  actuator connections; browsers connect over a trusted local network.
- Version 1 assumes a trusted local network with no HTTPS, rate-limiting, or CSRF/XSS hardening; network exposure
  to untrusted networks is a deployment decision requiring security review with the Security team before proceeding.
- Single-sensor threshold rules only; multi-sensor, scheduled and advanced rules are future scope.
- English is the only supported language; all text is externalized to allow later localization.
- Sensor history is kept as raw readings with the stated retention; aggregated history is not required for v1.
- Out of scope for v1: cloud connectivity, MQTT, OPC-UA, Modbus gateway, machine learning or predictive
  analytics, mobile applications, over-the-air updates, multi-node or distributed deployment, hard real-time
  processing, and authentication, role-based access, OAuth and directory integration.
- Architecture, technology stack, layering, threading and data layout are governed by the project constitution
  and are addressed in the implementation plan, not this specification.
- Requirements derive from the Architecture & AI Implementation Specification v1.0 (Sections 1–90).
