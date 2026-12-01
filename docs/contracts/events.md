# Event Catalog & Payload Schemas

**Date**: 2026-11-30 | **Source**: [spec.md](../spec.md) | **Status**: Phase 1 Design

## Overview

Events are immutable audit-trail records published to the in-process FIFO Event Bus and persisted to SQLite. All events include standard metadata; payload schemas define event-specific details.

**Standard Event Metadata**:
```json
{
  "id": "UUID",
  "type": "EVENT_TYPE",
  "severity": "critical|warning|info",
  "source_id": "UUID (sensor, output, rule, or system)",
  "source_type": "sensor|output|rule|system|api|ui|database|hardware",
  "timestamp": "ISO8601",
  "details": { "event_specific_fields": "..." }
}
```

## Event Types by Domain

### System Lifecycle Events

**SYSTEM_START**
- Raised when application initialization completes and all components are operational
- Payload: `{ version: string, components_ready: int }`
- Severity: info

**SYSTEM_STOP**
- Raised during controlled shutdown
- Payload: `{ reason: string, pending_events: int }`
- Severity: info

**SYSTEM_FAULT**
- Raised on critical failure (database corruption, HAL init failure, storage unavailable)
- Payload: `{ error_message: string, component: string, recovery_action: string }`
- Severity: critical

---

### Sensor Events

**SENSOR_REGISTERED**
- Raised when administrator adds a new sensor
- Payload: `{ name: string, type: string, polling_interval_ms: int }`
- Severity: info

**SENSOR_REMOVED**
- Raised when sensor is deleted
- Payload: `{ name: string, reason: string }`
- Severity: info

**SENSOR_ENABLED**
- Raised when administrator enables a disabled sensor
- Payload: `{ name: string }`
- Severity: info

**SENSOR_DISABLED**
- Raised when administrator disables a sensor
- Payload: `{ name: string }`
- Severity: info

**SENSOR_ONLINE**
- Raised when a sensor transitions from offline/error to online after a successful read
- Payload: `{ name: string, previous_status: string, reading_value: float }`
- Severity: info

**SENSOR_OFFLINE**
- Raised when sensor fails 3 consecutive polls
- Payload: `{ name: string, consecutive_failures: int, last_error: string }`
- Severity: warning

**SENSOR_ERROR**
- Raised when a poll returns invalid/out-of-range data
- Payload: `{ name: string, raw_value: float, reason: string }`
- Severity: warning

**SENSOR_READING_CAPTURED**
- Raised for every successful reading (audit trail; can be frequent)
- Payload: `{ name: string, value: float, unit: string, quality: string }`
- Severity: info

---

### Output Events

**OUTPUT_REGISTERED**
- Raised when administrator adds a new output
- Payload: `{ name: string, type: string }`
- Severity: info

**OUTPUT_REMOVED**
- Raised when output is deleted
- Payload: `{ name: string }`
- Severity: info

**OUTPUT_ENABLED**
- Raised when administrator enables a disabled output
- Payload: `{ name: string }`
- Severity: info

**OUTPUT_DISABLED**
- Raised when administrator disables an output
- Payload: `{ name: string }`
- Severity: info

**OUTPUT_COMMANDED**
- Raised when manual command received (REST API or UI)
- Payload: `{ name: string, previous_state: string, commanded_state: string, source: string }`
- Severity: info

**OUTPUT_CHANGED**
- Raised when output state is verified as changed (command succeeded and verification passed)
- Payload: `{ name: string, previous_state: string, new_state: string, verification_time_ms: int }`
- Severity: info

**OUTPUT_FAULT**
- Raised when output command fails or state mismatch detected (critical safety event)
- Payload: `{ name: string, commanded_state: string, actual_state: string, error: string }`
- Severity: critical

**OUTPUT_SAFE_SHUTDOWN**
- Raised during emergency shutdown when all outputs driven to safe state
- Payload: `{ outputs_affected: int, safe_state: string }`
- Severity: warning

---

### Rule Events

**RULE_REGISTERED**
- Raised when administrator creates a new rule
- Payload: `{ name: string, sensor_name: string, operator: string, threshold: float, output_name: string, action: string, priority: int }`
- Severity: info

**RULE_REMOVED**
- Raised when rule is deleted
- Payload: `{ name: string, reason: string }`
- Severity: info

**RULE_ENABLED**
- Raised when administrator enables a disabled rule
- Payload: `{ name: string }`
- Severity: info

**RULE_DISABLED**
- Raised when administrator disables a rule or system auto-disables due to validation failure
- Payload: `{ name: string, reason: string }`
- Severity: info

**RULE_EXECUTED**
- Raised when rule condition matches and output command is sent
- Payload: `{ rule_name: string, sensor_value: float, operator: string, threshold: float, action: string }`
- Severity: info

**RULE_FAILED**
- Raised when rule condition matches but output command fails
- Payload: `{ rule_name: string, action_intended: string, error: string }`
- Severity: warning

**CONFLICT_RESOLVED**
- Raised when multiple rules match one reading and target the same output (FR-011)
- Payload: `{ output_name: string, winning_rule_id: UUID, winning_priority: int, losing_rule_id: UUID, losing_priority: int }`
- Severity: info

---

### Configuration Events

**CONFIG_UPDATED**
- Raised when a setting is changed and applied (may require restart)
- Payload: `{ key: string, old_value: string, new_value: string, requires_restart: boolean }`
- Severity: info

**CONFIG_RESTART_REQUIRED**
- Raised when setting is changed that requires application restart
- Payload: `{ setting_name: string, reason: string, restart_recommended_time: string }`
- Severity: warning

---

### Alarm Events

**ALARM_RAISED**
- Raised when an alarm condition is detected (threshold crossed, fault detected, etc.)
- Payload: `{ message: string, severity: string, source_type: string }`
- Severity: matches alarm severity (critical, warning, or info)

**ALARM_ACKNOWLEDGED**
- Raised when operator acknowledges an alarm
- Payload: `{ alarm_message: string, acknowledged_by: string }`
- Severity: info

**ALARM_CLEARED**
- Raised when alarm condition is resolved
- Payload: `{ alarm_message: string, duration_seconds: int }`
- Severity: info

---

### Diagnostic Events

**DIAGNOSTIC_WARNING**
- Raised when resource threshold is crossed (CPU, memory, disk, event queue)
- Payload: `{ resource: string, usage_percent: float, threshold_percent: float, recommendation: string }`
- Severity: warning

**DIAGNOSTIC_HEARTBEAT_LOST**
- Raised when a component (thread, service) misses 30-second heartbeat deadline
- Payload: `{ component_name: string, last_heartbeat_ago_seconds: int, severity: string }`
- Severity: critical

---

## Event Bus Guarantees

1. **Ordering**: Events published to the bus in order; consumed in FIFO order per subscriber
2. **Capacity**: 10,000-slot circular buffer; critical events never dropped
3. **Overflow**: On overflow (non-critical queue full), oldest non-critical event is dropped and `event_queue_dropped_count` incremented
4. **Persistence**: All events persisted to SQLite by Database Thread (asynchronous, within 100 ms)
5. **Retention**: Events retained for 60 days by default (configurable)
6. **Immutability**: Events are never modified or deleted (except by retention policy cleanup)

---

## Payload Size & Encoding

- All payloads are JSON-serialized and stored as TEXT in SQLite
- Maximum payload size: 64 KB (enforced by application)
- Numeric precision: floats as double (IEEE 754), integers as 64-bit signed
- Timestamps: ISO8601 format with millisecond precision
- Strings: UTF-8 encoded

---

## References

- **Spec Events**: [spec.md](../spec.md) FR-020 (event recording requirements)
- **Data Model**: [data-model.md](../data-model.md#event) (Event entity schema)
- **Research Decisions**: [research.md](../research.md) (R-01: Event Bus overflow strategy)
