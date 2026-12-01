# Operator Guide

## Overview

The Monitoring & Control System provides real-time visibility and automated control of sensors and outputs. This guide covers daily operations and common tasks.

## Accessing the System

### Web Dashboard

1. Open browser: `http://<beaglebone-ip>:8080`
2. Dashboard displays:
   - **Sensors**: Current readings, status (online/offline), last update time
   - **Alarms**: Active, acknowledged, and cleared alarms
   - **Outputs**: Current state (on/off), control buttons
   - **Diagnostics**: System health metrics, CPU/memory/disk usage

### Local Display (Touchscreen)

- 7-10" capacitive touchscreen
- Same data as web dashboard
- Completely offline (no internet required)
- Touch-friendly buttons and forms

## Sensor Management

### View Sensor Data

1. Navigate to **Sensors** tab on dashboard
2. Click sensor card to see:
   - Current value
   - Unit (°C, %, Pa, etc.)
   - Status: `ONLINE` (green) | `OFFLINE` (red) | `ERROR` (orange)
   - Last reading time
   - Min/max today

### Historical Data

1. Click **View Trends** on sensor card
2. Select time range: 1h, 6h, 24h, 7d, 30d
3. Chart shows sensor readings over time
4. Hover for exact values
5. Download as CSV for external analysis

### Troubleshoot Offline Sensor

1. Check physical connections (power, data cable)
2. Verify sensor type matches configuration
3. Wait 30 seconds for reconnect (3 consecutive failures = offline)
4. If still offline, check **Diagnostics** → **Health** for details
5. Contact administrator to reconfigure sensor

## Alarm Management

### Understand Alarm Status

| Status | Meaning | Action |
|--------|---------|--------|
| **ACTIVE** (red) | Alarm condition triggered | Requires acknowledgment |
| **ACKNOWLEDGED** | Operator aware of issue | Resolve root cause, clear when done |
| **CLEARED** | Issue resolved | Archived in history |

### Acknowledge Alarm

1. Click **Alarms** tab
2. Click red alarm banner
3. Click **Acknowledge** button
4. Enter optional note (e.g., "Contacted maintenance")
5. Alarm moves to **Acknowledged** list

### Clear Alarm

1. After issue is resolved
2. Find alarm in **Acknowledged** list
3. Click **Clear** button
4. Alarm moved to **History** (kept for compliance review)

### Alarm History

1. Click **Alarm History** tab
2. Filter by:
   - Date range
   - Severity (Critical, Warning, Info)
   - Source (sensor/rule name)
3. Each entry shows:
   - Raised time
   - Acknowledged time (if any)
   - Cleared time
   - Duration until resolution

## Output Control

### Toggle Output

1. Navigate to **Outputs** tab
2. Click output card
3. Click **On** or **Off** button
4. Status updates immediately
5. Confirmation message appears

### Emergency Stop

- **Automatic**: If system detects fault, outputs automatically move to safe state (defined by admin)
- **Manual**: Each output has manual off button (requires 2-second press to prevent accidents)

### View Output History

1. Click output card → **History**
2. See all state changes with timestamps
3. Verify who controlled it and when (for audit trail)

## System Health Monitoring

### Dashboard Diagnostics Widget

Shows real-time system status:
- **CPU Usage**: Green < 80%, Yellow 80-95%, Red > 95%
- **Memory**: Green < 400MB, Yellow 400-450MB, Red > 450MB
- **Disk**: Green < 80%, Yellow 80-95%, Red > 95%
- **Uptime**: Seconds since last restart
- **Thread Status**: Green dot for each thread (should see 7 green dots)
- **Event Queue**: Current depth / 10,000 max

### Interpret System State

| State | Meaning | Action |
|-------|---------|--------|
| **RUNNING** (green) | All systems normal | Continue operations |
| **WARNING** (yellow) | Resource threshold exceeded | Monitor closely |
| **DEGRADED** (orange) | Multiple issues detected | Contact administrator |
| **FAULT** (red) | Critical error detected | Restart required (auto-recovery attempted) |

### Critical Alerts

**If you see any of these, contact administrator immediately:**
- System State = **FAULT**
- CPU usage > 95% for 2+ minutes
- Memory usage > 450 MB
- Thread count < 7 (indicates thread crashed)
- Event queue at 10,000 (events being dropped)

## Daily Operations Checklist

### Morning Startup

- [ ] Verify system online (dashboard accessible)
- [ ] Check **Diagnostics** → System State = **RUNNING**
- [ ] Review overnight alarms (if any)
- [ ] Visually inspect physical sensor installations

### During Operations

- [ ] Monitor active alarms (address within 1 hour of acknowledgment)
- [ ] Check sensor readings are updating (last-update time < 2 min)
- [ ] Verify output states match expectations

### Evening/Shutdown

- [ ] Acknowledge any pending alarms
- [ ] Review diagnostics for trending issues
- [ ] Note any offline sensors for follow-up
- [ ] Clean up old historical data (> 30 days auto-deleted)

## Common Tasks

### Export Sensor Data

```
1. Click Sensor → View Trends
2. Select date range
3. Click "Download CSV"
4. Open in Excel or Python
```

### Change Polling Interval

**Note**: Requires administrator access

1. Go to **Configuration** → **System Settings**
2. Change **Polling Interval**: 100-60000 ms
3. Click **Save**
4. Effect visible on next poll cycle (< 10 seconds)

### View Application Logs

**On Web Dashboard**:
- Navigate to **Diagnostics** → **System Logs**
- Filter by severity: DEBUG, INFO, WARNING, ERROR

**On Command Line** (admin only):
```bash
sudo journalctl -u monitoring-control -n 100 -f
```

## Troubleshooting

### Sensor Not Updating

**Problem**: Sensor reading stuck on old value

**Solution**:
1. Click sensor → check **Status**
2. If status = **OFFLINE**, wait 30+ seconds (reconnect timer)
3. If still offline, check physical connections
4. If online but not updating:
   - Polling interval may be too long (ask admin)
   - Sensor may be responding slowly (check with vendor)
   - Contact administrator if issue persists

### Alarm Won't Acknowledge

**Problem**: "Acknowledge" button grayed out

**Solution**:
1. Refresh page (F5)
2. If still grayed out, alarm may have auto-cleared
3. Check **Alarm History** to verify
4. Contact administrator if issue persists

### Touchscreen Unresponsive

**Problem**: Local display not responding to touches

**Solution**:
1. Wait 10 seconds (UI may be processing)
2. Tap screen again
3. If still unresponsive, restart system (contact administrator)

### Web Dashboard Slow

**Problem**: Dashboard takes >2 seconds to load

**Solution**:
1. Clear browser cache (Ctrl+Shift+Delete)
2. Reload page (F5)
3. Try different browser
4. Contact administrator if issue persists

## Safety & Best Practices

**DO:**
- ✅ Acknowledge alarms within 1 hour
- ✅ Document manual output changes with notes
- ✅ Report sensor issues to administrator
- ✅ Keep browser/display firmware updated
- ✅ Follow site-specific safety procedures

**DON'T:**
- ❌ Change system settings without authorization
- ❌ Ignore critical alarms or red diagnostics
- ❌ Modify sensor connections while powered on
- ❌ Remove system from network without notifying administrator
- ❌ Share web dashboard URL with unauthorized users

## Support

For issues not covered in this guide:
1. Check **Diagnostics** → **System Logs** for error messages
2. Document the issue with timestamps
3. Contact your system administrator
4. Provide: (1) exact error message, (2) when it occurred, (3) steps to reproduce

---

**Last Updated**: 2026-12-01  
**Version**: 1.0.0  
**For questions**: Contact your site administrator
