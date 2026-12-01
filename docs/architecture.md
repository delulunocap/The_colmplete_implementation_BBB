# Architecture: Monitoring & Control System

Derived from source specification Sections 5–18, 29–31, 53, 86 and the project constitution (Principles I–VII).

## 1. System context

```text
Operator ──► Web Browser ──HTTP──┐
Operator ──► Touch Display ──────┤
                                 ▼
                 ┌────────────────────────────────┐
                 │ Monitoring & Control App       │
                 │ (single process, BeagleBone)   │
                 └───────┬───────────────┬────────┘
                         ▼               ▼
                      SQLite       Sensors / Actuators
                                  (GPIO, I2C, SPI, UART, PWM)
```

## 2. Layers and allowed dependencies

```text
┌───────────────────────────────────────────────────────────┐
│ Presentation   api/ web/ display/           (REST, Qt)    │
├───────────────────────────────────────────────────────────┤
│ Application    services/ application/ (ReadModel, State)  │
├───────────────────────────────────────────────────────────┤
│ Business       business/ (SensorManager, RuleEngine)      │
├──────────────────────────────┬────────────────────────────┤
│ repositories/ ──► database/  │ hal/                       │
│  (only SQLite access)        │ (ISensorHal, IOutputHal)   │
├──────────────────────────────┴────────────────────────────┤
│ Drivers        drivers/ (gpio, i2c, spi, uart, pwm)       │
├───────────────────────────────────────────────────────────┤
│ Hardware       sensors, actuators, display                │
└───────────────────────────────────────────────────────────┘
common/ (types, Event Bus, queues), models/, config/ are shared leaf libraries with no upward dependencies.
```

Forbidden edges (enforced by CMake link rules and by a CI include-check script):

| From | To | Why |
|------|----|-----|
| api, web, display | database, repositories (SQL), hal, drivers | UI must use services and the ReadModel only |
| business, services | database, drivers, gpio/i2c/spi/uart/pwm headers | Hardware via HAL; persistence via repository interfaces |
| hal | database, repositories | HAL has no persistence |
| drivers | business, services, display, api | Drivers hold no business or UI logic |

Dependency injection: `main/` constructs concrete repositories, HAL adapters, services and UIs and passes
interfaces to constructors. No singletons and no global mutable state.

## 3. Component responsibilities

| Component | Responsibility |
|-----------|----------------|
| SensorManager | Register sensors, poll through `ISensorHal`, validate, apply calibration, track status (3-failure rule), publish `SENSOR_*` events |
| RuleEngine | Load enabled rules, evaluate on `SENSOR_READING`, apply priority and conflict resolution, publish actions and `RULE_*` events |
| AlarmService | Create/acknowledge/clear alarms, enforce lifecycle, publish `ALARM_*` events |
| ControlService | Validate commands, execute through `IOutputHal` on the Control Thread, verify state, publish `OUTPUT_*` events |
| MonitoringService | Provide sensors, readings, history (with downsampling) and status |
| ConfigurationService | Validate, persist, publish `CONFIG_UPDATED`, apply hot-reloadable settings |
| DiagnosticsService | CPU, memory, disk, thread heartbeat, queue metrics, health |
| StateManager | System state machine and transitions (section 6) |
| ReadModel | Event-fed in-memory snapshot read by REST and Qt |
| EventBus | In-process FIFO, 10000 slots, critical events never dropped |
| Repositories (7) | Sole owners of SQL, connections and transactions |

## 4. Thread and ownership model

| Thread | Owns | Must not |
|--------|------|----------|
| Main | Startup and shutdown orchestration, signal handling | Do work after startup other than supervision |
| Sensor | All sensor polling, validation, calibration, health | Write SQLite; touch outputs |
| Event | Event Bus dispatch, FIFO ordering, statistics | Block on slow subscribers (subscribers have bounded queues) |
| Database | All SQLite writes, retention cleanup (every 24 h), write queue | Run business logic |
| Control | All output actions, verification, fault handling | Poll sensors |
| Diagnostics | Metrics every 5 s, heartbeat watchdog | Access hardware |
| Web Server | All HTTP handling (Crow worker pool inside this owner) | Call HAL, drivers or the Sensor Thread |
| Display UI | The Qt event loop and every widget update | Run blocking work; receive direct calls from other threads |

Rules: threads communicate only through the Event Bus and message queues; Qt receives events through queued
signals so widgets are touched only on the Display thread; Crow handlers read the ReadModel and call services,
and mutating requests become commands on the owning thread's queue.

```text
Sensor Thread ──► SensorManager ──► Event Bus ─┬──► Database Thread ──► Repositories ──► SQLite
                                               ├──► AlarmService/StateManager
                                               ├──► RuleEngine ──► Control Thread ──► IOutputHal
                                               └──► ReadModel ─┬─► REST/WebSocket (Web UI)
                                                               └─► Qt models (Local UI)
```

## 5. Key runtime sequences

### 5.1 Reading → rule → output

```text
Sensor Thread: poll via ISensorHal ─► validate + calibrate ─► publish SENSOR_READING
Event Thread: dispatch FIFO to subscribers
  ├─ Database Thread: persist reading
  ├─ AlarmService: compare thresholds ─► ALARM_RAISED (critical never dropped)
  ├─ ReadModel: update snapshot ─► UIs refresh (≤ 1 s)
  └─ RuleEngine: find matching rules ─► sort by priority ─► resolve conflicts
       ─► publish RULE_EXECUTED / RULE_CONFLICT_RESOLVED ─► command to Control Thread
Control Thread: IOutputHal.setState ─► verify ─► OUTPUT_CHANGED (or OUTPUT_FAULT + alarm)
Database Thread: persist output state and events
```

### 5.2 Startup (≤ 30 s, else FAULT)

```text
INIT ─► load YAML ─► init logging ─► init database + migrate ─► load runtime configuration
CONFIG_LOADING
 ─► init HAL ─► init drivers ─► register sensors (failure ⇒ mark ERROR, continue DEGRADED)
 ─► register outputs (force OFF) ─► load rules (validate; invalid ⇒ disable + warning)
STARTING
 ─► start Event Bus ─► start worker threads ─► start web server ─► start local display (3 s splash)
 ─► publish APPLICATION_STARTED ─► READY ─► RUNNING
```

### 5.3 Controlled shutdown

```text
Request ─► stop web server ─► stop display ─► stop Sensor thread ─► stop Control thread
 ─► stop Diagnostics thread ─► flush event queue ─► flush database queue
 ─► publish APPLICATION_STOPPED ─► shutdown HAL ─► exit
```

Emergency shutdown (database corruption, fatal configuration error, critical failure): drive all outputs to
OFF, log the failure, enter FAULT, terminate; systemd restarts the service after 5 s. FAULT exits only through
a manual restart per the spec; the supervisor restart is the manual-restart path for an unattended device and
is called out as a decision for the spec owner (the restart policy is `Restart=always`).

## 6. State machines

### 6.1 System state

```text
INIT ─► CONFIG_LOADING ─► STARTING ─► READY ─► RUNNING
RUNNING ─► WARNING   (CPU, memory or disk warning threshold)
RUNNING ─► DEGRADED  (sensor offline, output failure, partial service failure, missed heartbeat)
RUNNING ─► FAULT     (database failure, HAL failure, configuration corruption, startup timeout)
WARNING/DEGRADED ─► RUNNING when the cause clears
FAULT ─► STARTING     (manual restart only)
```

When multiple conditions apply, severity wins: FAULT > DEGRADED > WARNING > RUNNING.

### 6.2 Sensor state

```text
UNKNOWN ─► ONLINE
ONLINE ─► OFFLINE   (3 consecutive polling failures)
ONLINE ─► ERROR     (invalid data)
ONLINE/OFFLINE/ERROR ─► DISABLED (administrator action)
OFFLINE/ERROR ─► ONLINE (next successful reading)
DISABLED ─► UNKNOWN (re-enabled; re-initialized)
```

### 6.3 Alarm state

```text
ACTIVE ─► ACKNOWLEDGED ─► CLEARED
ACTIVE ─► CLEARED   (condition ended before acknowledgement; remains visible if critical until acknowledged)
```

A critical alarm stays visible until it is both acknowledged and its condition is cleared.

### 6.4 Output state

```text
UNKNOWN ─► OFF ◄─► ON
OFF/ON ─► FAULT (command failure or verification failure)
FAULT ─► OFF (successful reset command)
any ─► DISABLED (administrator) ; DISABLED ─► OFF (re-enabled)
```

All outputs initialize to OFF, and OFF is the safe state.

## 7. Error handling model

| Class | Examples | Behavior |
|-------|----------|----------|
| Recoverable | sensor timeout, temporary comms failure, invalid reading, temporary queue overload | retry 3x at 1 s, log WARN, publish warning event, continue |
| Critical | database failure, HAL failure, configuration corruption, init failure | raise alarm, publish critical event, enter FAULT, notify operator, outputs to safe state |

No failure is silently ignored. Database failure: stop persistence, keep display updating from the ReadModel
where possible, raise a critical alarm.

## 8. Event bus summary

In-process, asynchronous, FIFO, queue-based, no persistence, 10000 capacity. Overflow: log warning, raise
diagnostic event, drop the oldest non-critical event. Critical alarm events are never dropped (research R-08).
Full catalog and payloads: [contracts/events.md](contracts/events.md).

## 9. Deployment view

| Item | Path / value |
|------|--------------|
| Install | `/opt/monitoring-control/` (binary `bin/app`, `web/`) |
| Bootstrap config | `/etc/monitoring-control/config.yaml` |
| Database | `/var/lib/monitoring-control/system.db` |
| Logs | `/var/log/monitoring-control/` (rolling) |
| Service | `monitoring-control.service`, `Restart=always`, `RestartSec=5`, `WantedBy=multi-user.target` |
| Web | HTTP on `web.port` (default 8080); `web.host` configurable (research R-15) |

## 10. Extensibility seams

- New sensor: add a driver, an `ISensorHal` adapter registered in the HAL factory, and a configuration entry.
  No change to rules, alarms, REST, schema, diagnostics or either UI (sensor type and unit are data).
- New output: driver, `IOutputHal` adapter, configuration.
- New widget: consumes services/ReadModel only.
- Future features (authentication, MQTT, cloud, OPC-UA, multi-sensor and scheduled rules) attach as new
  Presentation or Application modules; the REST `/api/v2` path and the Event Bus subscriber model are the
  extension points.
