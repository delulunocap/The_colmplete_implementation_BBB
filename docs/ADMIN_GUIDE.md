# Administrator Guide

## Overview

This guide covers system administration tasks: configuration, sensor/output/rule management, threshold tuning, diagnostics interpretation, and backup/restore procedures.

## Configuration Management

### Access Configuration Panel

```
Web Dashboard → Configuration
Local Display → Configuration tab
```

### Sensor Configuration

#### Add Sensor

1. Click **Add Sensor** button
2. Fill form:
   - **Name**: 1-255 characters (e.g., "Lobby Temperature")
   - **Type**: Select from dropdown
     - TEMPERATURE, HUMIDITY, PRESSURE
     - LIGHT, MOTION, PROXIMITY, CUSTOM
   - **Unit**: Display unit (e.g., "°C", "%RH", "Pa")
   - **Polling Interval**: 100-60000 ms (default 1000)
   - **Connection Interface**: GPIO, I2C, SPI, UART, PWM
     - Admin must configure HAL address separately via CLI
3. Click **Create**
4. Sensor appears on dashboard (initially OFFLINE until first reading)

#### Update Sensor

1. Click sensor card → **Edit**
2. Modify:
   - Name (always allowed)
   - Polling interval (immediate effect)
   - Connection interface
3. Click **Save**
4. Changes take effect next poll cycle

#### Delete Sensor

1. Click sensor card → **Delete**
2. Confirm deletion (this cascades: deletes readings, disables rules)
3. Sensor disappears from dashboard
4. Historical data archived for compliance (30-day retention)

### Output Configuration

#### Add Output

1. Click **Add Output** button
2. Fill form:
   - **Name**: 1-255 characters (e.g., "HVAC Compressor")
   - **Type**: RELAY, DIGITAL_OUTPUT, PWM_OUTPUT, LED, BUZZER, MOTOR
   - **Safe State**: OFF, ON, or DISABLED (state if system faults)
   - **Connection Interface**: GPIO, I2C, SPI, UART, PWM
3. Click **Create**
4. Output appears with state = UNKNOWN (querying HAL)

#### Update Output

1. Click output card → **Edit**
2. Modify name or connection details
3. Click **Save**

#### Delete Output

1. Click output card → **Delete**
2. Confirm deletion
3. Any rules targeting this output are **auto-disabled** with warning

### Rule Management

#### Add Rule

1. Click **Add Rule** button
2. Fill form:
   - **Name** (optional): "High temp alert", "Low humidity warning"
   - **Sensor**: Select from dropdown
   - **Operator**: GT, LT, GTE, LTE, EQ, NE
   - **Threshold**: -1000 to 1000 (units depend on sensor type)
   - **Output**: Select from dropdown (target for action)
   - **Action**: ON, OFF, TOGGLE
   - **Priority**: 1-10 (higher = evaluated first; ties broken by creation time)
3. Click **Create**
4. Rule appears in list (initially ENABLED)

#### Understand Rule Evaluation

- Rules evaluated every 100 ms (configurable)
- For each sensor reading:
  1. All matching rules sorted by priority (descending)
  2. First matching rule triggers
  3. Output executes action
  4. Event logged
- Example: Temp sensor reads 25°C
  - Rule A: Temp > 24°C → Turn ON HVAC (priority 5) ✅ Matches #1
  - Rule B: Temp > 26°C → Raise CRITICAL alarm (priority 10) ✗ No match
  - Only Rule A executes

#### Update Rule

1. Click rule card → **Edit**
2. Modify priority (immediate effect)
3. Cannot change sensor/operator/threshold without recreating rule
4. Click **Save**

#### Delete Rule

1. Click rule card → **Delete**
2. Confirm deletion
3. Output no longer triggers for this rule

#### Disable Rule Without Deleting

1. Click rule card → **Disable**
2. Rule still exists in database, but not evaluated
3. Click **Enable** to re-activate

### System Settings

#### Polling & Performance

| Setting | Range | Impact | Notes |
|---------|-------|--------|-------|
| `polling_interval_ms` | 100-60000 | Sensor latency vs CPU | Lower = more real-time, higher CPU |
| `rule_eval_interval_ms` | 50-1000 | Control latency | 100 ms is good default |

#### Data Retention

| Setting | Range | Notes |
|---------|-------|-------|
| `retention_readings_days` | 1-3650 | Auto-delete readings older than N days |
| `retention_alarms_days` | 1-3650 | Keep alarm records for compliance |
| `retention_events_days` | 1-3650 | Keep event log for audit trail |

#### Logging

| Setting | Options | Usage |
|---------|---------|-------|
| `logging_level` | DEBUG, INFO, WARNING, ERROR | DEBUG for troubleshooting, INFO for production |

#### Thresholds

| Setting | Range | Description |
|---------|-------|-------------|
| `cpu_threshold_warning` | 1-100 | % CPU triggers WARNING state |
| `cpu_threshold_critical` | 1-100 | % CPU triggers FAULT recovery |
| `memory_threshold_warning_mb` | 1-1000 | MB memory triggers warning |
| `memory_threshold_critical_mb` | 1-1000 | MB memory triggers fault |

### Apply Settings

1. Modify value in Configuration UI
2. Click **Save**
3. Response indicates:
   - `"success": true` → Immediate effect
   - `"requiresRestart": true` → Need system restart
   - Error message if validation fails

---

## Diagnostics & Troubleshooting

### System Health Indicators

Access: **Diagnostics** tab on dashboard

#### Metrics Explained

- **CPU %**: Current CPU usage. Yellow > 80%, Red > 95%
  - Typical at 100 sensors, 1 Hz: 40-50%
  - If > 70%: reduce polling_interval_ms or sensor count
  
- **Memory MB**: RAM currently in use. Yellow > 400 MB, Red > 450 MB
  - Typical at 100 sensors: 100-150 MB
  - If growing over time: potential memory leak (contact dev)

- **Disk %**: Storage used. Yellow > 80%, Red > 95%
  - Depends on retention_days × sensor count × 1 KB per reading
  - 100 sensors, 30 days: ~3 GB
  - If > 80%: reduce retention or add storage

- **Uptime**: Seconds since last restart
  - Resets on restart or crash recovery
  - If < 1 hour: system may be unstable (check logs)

- **Thread Status**: 7 dots (should all be green)
  - Red dot = thread not responding
  - If any red: restart system; contact support if persists

- **Event Queue**: Current / Max (should be < 5000)
  - Tracks internal event buffer (critical for reliability)
  - If > 9000: system overloaded, may drop non-critical events
  - Action: restart, reduce polling_interval, or add hardware

#### System States

| State | CPU | Memory | Thread | Queue | Recovery |
|-------|-----|--------|--------|-------|-----------|
| **RUNNING** | < 80% | < 400 MB | All green | < 5000 | No action needed |
| **WARNING** | 80-95% | 400-450 MB | All green | 5000-9000 | Monitor closely |
| **DEGRADED** | > 95% | > 450 MB | Any red | 9000+ | Restart recommended |
| **FAULT** | — | — | — | — | Auto-restart in 30 sec |

### View Logs

#### Web Dashboard

1. Go to **Diagnostics** → **System Logs**
2. Filter by level: DEBUG, INFO, WARNING, ERROR
3. Newest entries at top
4. Each log includes: timestamp, source, severity, message

#### Command Line (SSH)

```bash
# Last 50 lines
sudo journalctl -u monitoring-control -n 50

# Real-time stream
sudo journalctl -u monitoring-control -f

# Specific time range
sudo journalctl -u monitoring-control --since "2 hours ago"

# High severity only
sudo journalctl -u monitoring-control -p err
```

### Common Issues & Resolution

#### High CPU Usage (> 80%)

**Diagnostic**: Check **Diagnostics** → CPU %

**Root Causes**:
1. Too many sensors with low polling interval
2. Too many rules evaluating on each reading
3. Memory pressure (page faulting)

**Resolution**:
1. Increase `polling_interval_ms` (every doubling = ~50% CPU reduction)
2. Disable unused sensors
3. Reduce rule priority complexity
4. If memory > 450 MB: restart system

#### Memory Leak (Memory growing over time)

**Diagnostic**: Monitor memory over 24+ hours

**Solution**:
1. Restart system (clears memory)
2. Document issue with:
   - Exact sensor count + polling interval
   - Time to memory exhaustion
   - Current memory usage
3. Report to development team

#### Sensor Offline (Status = OFFLINE)

**Diagnostic**: 
1. Check sensor physical connection
2. Verify sensor type matches configuration
3. Check HAL device address (config)

**Resolution**:
1. Restart sensor hardware (power cycle)
2. Verify HAL address: `sudo i2cdetect -y -r 1` (for I2C)
3. Wait 30+ seconds (3-failure rule)
4. If still offline, disable sensor and use manual input

#### Database Locked (Cannot write readings)

**Diagnostic**: Check logs for SQLite "database is locked" error

**Root Cause**: Concurrent access or crashed process holding lock

**Resolution**:
```bash
# Stop service
sudo systemctl stop monitoring-control

# Remove lock file
sudo rm /var/lib/monitoring/system.db-wal
sudo rm /var/lib/monitoring/system.db-shm

# Start service
sudo systemctl start monitoring-control
```

---

## Backup & Restore

### Automated Backup (Recommended)

Already configured in systemd:
- Daily backup at 02:00 AM
- Keeps last 7 backups
- Stored in `/var/lib/monitoring/backups/`

### Manual Backup

```bash
sqlite3 /var/lib/monitoring/system.db ".backup '/var/lib/monitoring/backups/backup-manual.db'"
```

### Restore from Backup

```bash
sudo systemctl stop monitoring-control
sudo cp /var/lib/monitoring/backups/backup-YYYYMMDD.db /var/lib/monitoring/system.db
sudo systemctl start monitoring-control
```

### Database Maintenance

Periodically optimize database (reduces size):

```bash
sqlite3 /var/lib/monitoring/system.db "VACUUM;"
```

---

## Security Best Practices

### Network Security

- **Local Network Only**: Deploy on trusted LAN
- **Firewall Rules**: Restrict port 8080 to authorized users/subnets
  ```bash
  sudo ufw allow from 192.168.1.0/24 to any port 8080
  sudo ufw enable
  ```
- **Enable HTTPS**: For production, enable TLS in config (requires certificate)

### Access Control

- Change default web port if deploying multiple instances
- Monitor active sessions (track who accessed dashboard)
- Disable unused sensor inputs after installation
- Document all configuration changes

### Audit & Compliance

- Logs automatically retained per `retention_events_days`
- Export logs quarterly: **Diagnostics** → **Export Logs**
- Review alarm history monthly for safety trends
- Archive database backups for compliance (1+ year)

---

## Performance Tuning

### For 100 Sensors @ 1 Hz

**Baseline**: 50% CPU, 150 MB memory

**To Reduce CPU**:
1. Increase polling_interval to 2000 ms (25% CPU)
2. Reduce rule count
3. Disable diagnostics interval (every 5 sec)

**To Reduce Memory**:
1. Reduce retention from 30 to 7 days
2. Enable data compression in future versions

### For Large Installations (500+ sensors)

- Upgrade to 1 GB RAM
- Use external database server (future enhancement)
- Monitor with external tool: Prometheus, Grafana
- Consider load balancing across multiple BeagleBone units

---

## Support & Escalation

### Level 1: Self-Service

1. Check logs for error messages
2. Verify sensor connections
3. Restart system
4. Clear browser cache

### Level 2: Contact Support

Provide:
- System logs (last 100 lines from **Diagnostics**)
- Sensor count + polling interval
- Last 24 hours of diagnostics metrics
- Exact error message observed
- Steps to reproduce

### Level 3: Escalation

If issue persists:
1. Enable DEBUG logging
2. Reproduce issue with logging enabled
3. Export database backup
4. Contact development team with all above

---

**Last Updated**: 2026-12-01  
**Version**: 1.0.0  
**Support Email**: monitoring-support@example.com
