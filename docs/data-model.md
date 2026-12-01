# Data Model: Monitoring & Control System

**Date**: 2026-11-30 | **Spec Base**: [spec.md](spec.md) | **Status**: Phase 1 Design

## Overview

The data model defines nine core entities (Sensor, Reading, Alarm, Output, Rule, Event, Config, State, Threshold) with constraints, validation rules, and state transitions. All entities are persisted in SQLite3 and read via type-safe repositories. The model enforces constraints at both schema and application layers.

## Entities & Fields

### Sensor
- **id** (UUID, PK)
- **name** (string, 1–255, NOT NULL)
- **type** (enum: temperature, humidity, pressure, voltage, current, digital_input, analog_input, custom)
- **enabled** (bool, default true)
- **connection_interface** (enum: digital_io, i2c, spi, serial)
- **unit** (string, 1–50, NOT NULL)
- **polling_interval_ms** (int, ≥100, NOT NULL)
- **status** (enum: unknown, online, offline, error, disabled)
- **calibration_offset** (float, default 0.0)
- **location, description** (string, optional)
- **hal_device_address** (string, optional)
- **created_at, updated_at** (timestamp, NOT NULL)

**State Machine**: `unknown` → `online`|`error` ↔ `offline`; can transition to/from `disabled` at any state

---

### SensorReading
- **id** (UUID, PK)
- **sensor_id** (UUID, FK → Sensor)
- **timestamp** (timestamp, NOT NULL)
- **value** (float, NOT NULL) — after calibration offset
- **quality** (enum: good, stale, out_of_range, calibration_pending, default good)
- **raw_value** (float, optional)
- **created_at** (timestamp, NOT NULL)

**Retention**: Default 30 days; configurable. Immutable after insert. Triggers rule evaluation (< 100 ms).

---

### Alarm
- **id** (UUID, PK)
- **source_id** (UUID, NOT NULL) — sensor, output, or system component
- **source_type** (enum: sensor, output, system, communication, resource)
- **severity** (enum: critical, warning, info)
- **state** (enum: active, acknowledged, cleared)
- **message** (string, 1–1000, NOT NULL)
- **raised_at, acknowledged_at, cleared_at** (timestamp)
- **acknowledged_by** (string, optional)
- **created_at** (timestamp, NOT NULL)

**Lifecycle**: `active` → `acknowledged` → `cleared` (one-way). Critical alarms never dropped from event bus. Retention: 90 days after cleared.

---

### OutputDevice
- **id** (UUID, PK)
- **name** (string, 1–255, NOT NULL)
- **type** (enum: relay, digital_output, pwm_output, led, buzzer, motor)
- **enabled** (bool, default true)
- **state** (enum: unknown, off, on, fault, disabled)
- **connection_interface** (enum: digital_io, i2c, spi, serial)
- **safe_state** (enum: off, on; default off)
- **hal_device_address** (string, optional)
- **created_at, updated_at** (timestamp)

**Semantics**: Manual commands block 1 sec for verification; rule commands async. Verification mismatch → fault + alarm. All outputs OFF on boot; safe_state on shutdown.

---

### Rule
- **id** (UUID, PK)
- **name** (string, 1–255, optional)
- **enabled** (bool, default true)
- **sensor_id** (UUID, FK → Sensor)
- **operator** (enum: gt, lt, gte, lte, eq, ne)
- **threshold_value** (float)
- **output_id** (UUID, FK → OutputDevice)
- **action** (enum: on, off, toggle)
- **priority** (int, 1–1000, range checked)
- **created_at, updated_at** (timestamp)

**Validation**: Auto-disable if sensor/output missing or invalid. Evaluation on reading event only (< 100 ms). Conflict: highest priority wins; equal priority → earliest by event time.

---

### Event
- **id** (UUID, PK)
- **type** (string, NOT NULL) — enumerated event type (SYSTEM_*, SENSOR_*, OUTPUT_*, RULE_*, CONFIG_*, ALARM_*, DIAGNOSTIC_*)
- **severity** (enum: critical, warning, info, default info)
- **source_id** (UUID)
- **source_type** (enum: sensor, output, rule, system, api, ui, database, hardware)
- **timestamp** (timestamp, NOT NULL)
- **details** (JSON, optional)
- **created_at** (timestamp, NOT NULL)

**Retention**: 60 days. Immutable. Never dropped for critical events (bus: 10k slots, non-critical dropped oldest-first on overflow).

---

### ConfigurationSetting
- **key** (string, PK, 1–255)
- **value** (string, JSON-serialized)
- **data_type** (enum: string, integer, float, boolean, json)
- **requires_restart** (bool, default false)
- **default_value** (string)
- **description** (string, optional)
- **updated_at** (timestamp)
- **updated_by** (string, optional)

**Common Keys**: `retention_days_readings` (30), `retention_days_events` (60), `retention_days_alarms` (90), `web_port` (8080, restart), `logging_level` (info), `alarm_buzzer_enabled` (false).

---

### SystemState (Singleton)
- **id** (int, PK = 1)
- **state** (enum: initializing, loading_configuration, starting, ready, running, warning, degraded, fault)
- **state_updated_at** (timestamp)
- **cpu_percent, memory_mb, disk_mb_free** (float)
- **diagnostics_updated_at** (timestamp)
- **event_queue_depth, event_queue_max_depth, event_queue_dropped_count** (int)
- **component_heartbeats** (JSON map)

**State Transitions**: `initializing` → `loading_config` → `starting` → `ready` → `running` → (`warning` | `degraded` | `fault`). `warning` on resource threshold (CPU > 70%, mem > 60%, disk < 100 MB). `degraded` on sensor offline/output fault. `fault` on critical failure (storage, HAL, timeout > 30s); exits only by manual restart.

---

### Threshold (Implicit via Rules)
Single-sensor threshold alarms are defined entirely by Rule entities. No separate Threshold table required.

---

## Validation & Constraints

**Database Level**:
- Foreign key integrity on all `*_id` columns
- UUIDs unique, application-generated
- Timestamp check: `created_at` ≤ `updated_at`
- Enum validation via check constraints
- Priority range: 1–1000

**Application Level**:
1. Single Database Thread writer (enforced by thread model, not DB)
2. Event Bus: 10k-slot FIFO; critical never dropped
3. Read Model: REST API & Qt UI always read snapshot (event-fed, atomic updates), never directly from SQLite
4. YAML bootstrap immutable; runtime config in SQLite
5. Output verification: every command followed by read within 1 sec
6. Rule validation: auto-disable invalid rules; log warning
7. Alarm persistence: never discarded until retention expires
8. SystemState: singleton; transactional updates

---

## Schema Initialization

Migration `001_initial.sql` creates tables:
- `sensors`, `sensor_readings`, `alarms`, `outputs`, `rules`, `events`, `configuration_settings`, `system_state`
- Indexes: (sensor_id, timestamp) on readings; (state) on alarms; (source_id) on events
- Foreign keys with appropriate cascades
- Bootstrap default settings loaded at startup

Future schema changes via incremental migrations `002_*.sql`, `003_*.sql`, etc.

---

## References

- **Spec**: [spec.md](spec.md) — User stories, functional requirements, key entities
- **Plan**: [plan.md](plan.md) — Architecture, constitution checks, delivery phases
- **Research**: [research.md](research.md) — Design decisions (R-01 through R-15)
- **Contracts**: [contracts/](contracts/) — Interface specifications (OpenAPI, events, C++ contracts)
