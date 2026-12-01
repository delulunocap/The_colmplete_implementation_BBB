-- 001_initial.sql - Database schema for Monitoring & Control System
-- SQLite3 database schema with 8 tables, indexes, and constraints

-- Sensor table
CREATE TABLE IF NOT EXISTS sensors (
  id TEXT PRIMARY KEY,
  name TEXT NOT NULL CHECK(length(name) >= 1 AND length(name) <= 255),
  type TEXT NOT NULL CHECK(type IN ('temperature', 'humidity', 'pressure', 'voltage', 'current', 'digital_input', 'analog_input', 'custom')),
  unit TEXT NOT NULL CHECK(length(unit) >= 1 AND length(unit) <= 50),
  connection_interface TEXT NOT NULL CHECK(connection_interface IN ('digital_io', 'i2c', 'spi', 'serial')),
  polling_interval_ms INTEGER NOT NULL CHECK(polling_interval_ms >= 100),
  status TEXT NOT NULL DEFAULT 'unknown' CHECK(status IN ('unknown', 'online', 'offline', 'error', 'disabled')),
  enabled INTEGER NOT NULL DEFAULT 1,
  calibration_offset REAL DEFAULT 0.0,
  location TEXT,
  description TEXT,
  hal_device_address TEXT,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_sensors_enabled ON sensors(enabled);
CREATE INDEX idx_sensors_status ON sensors(status);

-- SensorReading table
CREATE TABLE IF NOT EXISTS sensor_readings (
  id TEXT PRIMARY KEY,
  sensor_id TEXT NOT NULL,
  timestamp TIMESTAMP NOT NULL,
  value REAL NOT NULL,
  raw_value REAL,
  quality TEXT NOT NULL DEFAULT 'good' CHECK(quality IN ('good', 'stale', 'out_of_range', 'calibration_pending')),
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY(sensor_id) REFERENCES sensors(id) ON DELETE CASCADE
);

CREATE INDEX idx_readings_sensor_time ON sensor_readings(sensor_id, timestamp);
CREATE INDEX idx_readings_created_at ON sensor_readings(created_at);

-- Alarm table
CREATE TABLE IF NOT EXISTS alarms (
  id TEXT PRIMARY KEY,
  source_id TEXT NOT NULL,
  source_type TEXT NOT NULL CHECK(source_type IN ('sensor', 'output', 'system', 'communication', 'resource')),
  severity TEXT NOT NULL CHECK(severity IN ('critical', 'warning', 'info')),
  state TEXT NOT NULL DEFAULT 'active' CHECK(state IN ('active', 'acknowledged', 'cleared')),
  message TEXT NOT NULL CHECK(length(message) >= 1 AND length(message) <= 1000),
  raised_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  acknowledged_at TIMESTAMP,
  acknowledged_by TEXT,
  cleared_at TIMESTAMP,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_alarms_state ON alarms(state);
CREATE INDEX idx_alarms_severity ON alarms(severity);
CREATE INDEX idx_alarms_source ON alarms(source_id, source_type);
CREATE INDEX idx_alarms_created_at ON alarms(created_at);

-- OutputDevice table
CREATE TABLE IF NOT EXISTS outputs (
  id TEXT PRIMARY KEY,
  name TEXT NOT NULL CHECK(length(name) >= 1 AND length(name) <= 255),
  type TEXT NOT NULL CHECK(type IN ('relay', 'digital_output', 'pwm_output', 'led', 'buzzer', 'motor')),
  state TEXT NOT NULL DEFAULT 'unknown' CHECK(state IN ('unknown', 'off', 'on', 'fault', 'disabled')),
  enabled INTEGER NOT NULL DEFAULT 1,
  connection_interface TEXT NOT NULL CHECK(connection_interface IN ('digital_io', 'i2c', 'spi', 'serial')),
  safe_state TEXT NOT NULL DEFAULT 'off' CHECK(safe_state IN ('off', 'on')),
  hal_device_address TEXT,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_outputs_enabled ON outputs(enabled);
CREATE INDEX idx_outputs_state ON outputs(state);

-- Rule table
CREATE TABLE IF NOT EXISTS rules (
  id TEXT PRIMARY KEY,
  name TEXT CHECK(length(name) <= 255),
  enabled INTEGER NOT NULL DEFAULT 1,
  sensor_id TEXT NOT NULL,
  operator TEXT NOT NULL CHECK(operator IN ('gt', 'lt', 'gte', 'lte', 'eq', 'ne')),
  threshold_value REAL NOT NULL,
  output_id TEXT NOT NULL,
  action TEXT NOT NULL CHECK(action IN ('on', 'off', 'toggle')),
  priority INTEGER NOT NULL DEFAULT 500 CHECK(priority >= 1 AND priority <= 1000),
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY(sensor_id) REFERENCES sensors(id) ON DELETE CASCADE,
  FOREIGN KEY(output_id) REFERENCES outputs(id) ON DELETE CASCADE
);

CREATE INDEX idx_rules_enabled ON rules(enabled);
CREATE INDEX idx_rules_sensor ON rules(sensor_id);
CREATE INDEX idx_rules_output ON rules(output_id);
CREATE INDEX idx_rules_priority ON rules(priority DESC);

-- Event table
CREATE TABLE IF NOT EXISTS events (
  id TEXT PRIMARY KEY,
  type TEXT NOT NULL,
  source TEXT NOT NULL,
  timestamp TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  details TEXT,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_events_type ON events(type);
CREATE INDEX idx_events_source ON events(source);
CREATE INDEX idx_events_timestamp ON events(timestamp DESC);
CREATE INDEX idx_events_created_at ON events(created_at);

-- ConfigurationSetting table
CREATE TABLE IF NOT EXISTS configuration_settings (
  id TEXT PRIMARY KEY,
  key TEXT UNIQUE NOT NULL,
  value TEXT NOT NULL,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_config_key ON configuration_settings(key);

-- SystemState table
CREATE TABLE IF NOT EXISTS system_state (
  id TEXT PRIMARY KEY DEFAULT 'system-state-singleton',
  state TEXT NOT NULL DEFAULT 'initializing' CHECK(state IN ('initializing', 'loading_config', 'starting', 'ready', 'running', 'warning', 'degraded', 'fault')),
  cpu_percent REAL DEFAULT 0.0,
  memory_mb INTEGER DEFAULT 0,
  disk_percent REAL DEFAULT 0.0,
  event_queue_depth INTEGER DEFAULT 0,
  event_queue_max_depth INTEGER DEFAULT 10000,
  event_queue_dropped_count INTEGER DEFAULT 0,
  component_heartbeats TEXT,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_state_updated_at ON system_state(updated_at);

-- Initial configuration data (defaults)
INSERT OR IGNORE INTO configuration_settings (id, key, value) VALUES
  ('cfg-retention-readings', 'retention_readings_days', '30'),
  ('cfg-retention-events', 'retention_events_days', '60'),
  ('cfg-retention-alarms', 'retention_alarms_days', '90'),
  ('cfg-logging-level', 'logging_level', 'info'),
  ('cfg-poll-interval-min', 'sensor_poll_interval_min_ms', '100'),
  ('cfg-poll-interval-default', 'sensor_poll_interval_default_ms', '1000'),
  ('cfg-retry-count', 'sensor_retry_count', '3'),
  ('cfg-offline-threshold', 'sensor_offline_threshold_failures', '3'),
  ('cfg-output-verify-timeout', 'output_verify_timeout_ms', '1000'),
  ('cfg-heartbeat-timeout', 'heartbeat_timeout_ms', '30000'),
  ('cfg-startup-timeout', 'startup_timeout_seconds', '30');

-- Initial system state (singleton)
INSERT OR IGNORE INTO system_state (id, state) VALUES ('system-state-singleton', 'initializing');
