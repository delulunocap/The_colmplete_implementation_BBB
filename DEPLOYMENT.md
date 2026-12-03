# BeagleBone Deployment Guide

Complete end-to-end deployment of monitoring-control system to BeagleBone Black.

## 📋 Prerequisites

- BeagleBone board connected to network
- BeagleBone has SSH access (default: root@board-ip)
- `/opt` directory exists on board (or sufficient /home space)
- Build completed: `./scripts/build-for-beaglebone.sh`
- Deployment package created: `monitoring-control-beaglebone.tar.gz`

## 🚀 Deployment Pipeline

### Step 1: Build ARM Binary

```bash
cd /home/delvin/the_new_project
./scripts/build-for-beaglebone.sh
```

**Output**: `monitoring-control-beaglebone.tar.gz`

✅ Automatically:
- Discovers board specs over /dev/ttyUSB0
- Generates optimal compiler flags
- Cross-compiles for ARM Cortex-A8
- Verifies binary architecture
- Creates deployment package

---

### Step 2: Deploy to Board

```bash
./scripts/deploy-to-beaglebone.sh 192.168.1.100
```

Replace `192.168.1.100` with your BeagleBone's IP address.

**What it does**:
- ✅ Validates deployment package
- ✅ Transfers package via SCP
- ✅ Extracts to `/opt/monitoring-control`
- ✅ Installs systemd service
- ✅ Starts application
- ✅ Enables auto-start on boot

**Output**: Service running and ready to use

---

### Step 3: Validate Deployment

```bash
./scripts/validate-deployment.sh 192.168.1.100
```

**Checks**:
- ✅ SSH connectivity
- ✅ Installation directory
- ✅ Binary executable
- ✅ Systemd service enabled
- ✅ Service running
- ✅ Web API on port 8080
- ✅ Database initialized
- ✅ Disk space adequate
- ✅ Memory available
- ✅ Network connectivity
- ✅ System time synced

**Output**: 
- 🟢 Green: All checks passed
- 🔴 Red: Issues detected (see troubleshooting)
- 🟡 Yellow: Warnings (may be expected)

---

### Step 4: Test Application

```bash
./scripts/test-application.sh 192.168.1.100 8080
```

**Tests**:
- ✅ API health endpoint
- ✅ Dashboard access
- ✅ Sensor CRUD operations
- ✅ Alarm operations
- ✅ Configuration access
- ✅ Diagnostics/metrics
- ✅ API latency
- ✅ CPU/memory usage
- ✅ Database connectivity
- ✅ Event logging

**Output**: 
- 🟢 All tests passed → Application fully operational
- 🔴 Some tests failed → Check logs and troubleshoot
- 🟡 Some pending → Wait for initialization, retry

---

## 📱 Access Application

Once deployed and tested:

**Web Dashboard**:
```
http://192.168.1.100:8080/
```

**SSH Access**:
```bash
ssh root@192.168.1.100
```

**View Real-time Logs**:
```bash
ssh root@192.168.1.100
journalctl -u monitoring-control -f
```

**Check Service Status**:
```bash
ssh root@192.168.1.100
systemctl status monitoring-control
```

---

## 🔧 Service Management

### Start Service
```bash
ssh root@192.168.1.100 systemctl start monitoring-control
```

### Stop Service
```bash
ssh root@192.168.1.100 systemctl stop monitoring-control
```

### Restart Service
```bash
ssh root@192.168.1.100 systemctl restart monitoring-control
```

### View Status
```bash
ssh root@192.168.1.100 systemctl status monitoring-control
```

### Enable Auto-start
```bash
ssh root@192.168.1.100 systemctl enable monitoring-control
```

### Disable Auto-start
```bash
ssh root@192.168.1.100 systemctl disable monitoring-control
```

---

## 🐛 Troubleshooting

### Service won't start

**Check logs**:
```bash
ssh root@192.168.1.100 journalctl -u monitoring-control -n 20
```

**Common causes**:
- Port 8080 already in use: `ss -tlnp | grep 8080`
- Database permission issue: `ls -la /opt/monitoring-control/`
- Insufficient memory: `free -h`

### Application not responding on port 8080

**Verify port is open**:
```bash
ssh root@192.168.1.100 netstat -tlnp | grep 8080
```

**Check firewall** (if applicable):
```bash
ssh root@192.168.1.100 ufw status
```

**Test localhost**:
```bash
ssh root@192.168.1.100 curl -v http://localhost:8080/
```

### SSH connection refused

**Verify network**:
```bash
ping 192.168.1.100
```

**Check SSH is running**:
```bash
# From board console
systemctl status ssh
```

**Default credentials**:
- User: `root`
- Password: usually blank or `beaglebone`

### High CPU or memory usage

**Check process details**:
```bash
ssh root@192.168.1.100 ps aux | grep monitoring-control
```

**Monitor in real-time**:
```bash
ssh root@192.168.1.100 top
```

**Causes**:
- Too many sensors polling frequently
- Large dataset accumulation
- Memory leak (restart service)

---

## 📊 Performance Monitoring

**System resources**:
```bash
ssh root@192.168.1.100 "free -h && df -h && ps aux | grep monitoring"
```

**API latency**:
```bash
time curl http://192.168.1.100:8080/api/health
```

**Database size**:
```bash
ssh root@192.168.1.100 du -sh /opt/monitoring-control/data/
```

**Service uptime**:
```bash
ssh root@192.168.1.100 systemctl status monitoring-control | grep "Active"
```

---

## 🔄 Redeployment

To update with a new build:

1. **Build new binary**:
```bash
./scripts/build-for-beaglebone.sh
```

2. **Stop current service**:
```bash
ssh root@192.168.1.100 systemctl stop monitoring-control
```

3. **Redeploy**:
```bash
./scripts/deploy-to-beaglebone.sh 192.168.1.100
```

4. **Validate**:
```bash
./scripts/validate-deployment.sh 192.168.1.100
./scripts/test-application.sh 192.168.1.100
```

---

## 📈 Performance Targets

| Metric | Target | How to Verify |
|--------|--------|---------------|
| Dashboard Load | < 2 seconds | Access http://board:8080 |
| API Latency | < 100 ms | `time curl http://board:8080/api/health` |
| Startup Time | < 30 seconds | Check systemd timing |
| CPU @ 100 sensors | < 50% | `ps aux` or `top` |
| Memory @ 100 sensors | < 500 MB | `free -h` |
| Idle CPU | < 5% | `ps aux` when no active operations |

---

## 🛡️ Security Notes

**Default security posture**:
- No authentication required (local network only)
- HTTP not HTTPS (suitable for local networks)
- Root access to board assumed

**For production deployment**:
1. Change default root password
2. Configure SSH key-based auth
3. Set up HTTPS with self-signed cert
4. Restrict network access with firewall
5. Enable systemd hardening options

---

## 📝 Configuration

**Config file location**:
```
/etc/monitoring-control/config.yaml
```

**Edit configuration**:
```bash
ssh root@192.168.1.100 nano /etc/monitoring-control/config.yaml
systemctl restart monitoring-control
```

**Common settings**:
- `polling_interval_ms`: Sensor polling frequency
- `thread_pool_size`: Should match board CPU count (1 for Cortex-A8)
- `port`: HTTP port (default 8080)
- `database_path`: SQLite database location

---

## 🚨 Emergency Operations

**Hard restart**:
```bash
ssh root@192.168.1.100 "systemctl stop monitoring-control && sleep 2 && systemctl start monitoring-control"
```

**Clear database** (WARNING: loses all data):
```bash
ssh root@192.168.1.100 "systemctl stop monitoring-control && rm -f /opt/monitoring-control/data/monitoring.db && systemctl start monitoring-control"
```

**Uninstall**:
```bash
ssh root@192.168.1.100 "systemctl stop monitoring-control && systemctl disable monitoring-control && rm -rf /opt/monitoring-control && rm /etc/systemd/system/monitoring-control.service && systemctl daemon-reload"
```

---

## 📚 Additional Resources

- **Build Guide**: `docs/BEAGLEBONE_BUILD_GUIDE.md`
- **Quick Reference**: `docs/BEAGLEBONE_QUICK_REF.md`
- **Processor Specs**: `docs/PROCESSOR_REQUIREMENTS.md`
- **Serial Discovery**: `docs/SERIAL_DISCOVERY_GUIDE.md`

---

## ✅ Deployment Checklist

- [ ] ARM binary built successfully
- [ ] Deployment package created
- [ ] BeagleBone network accessible
- [ ] SSH credentials ready
- [ ] Deploy script executed
- [ ] Deployment validation passed
- [ ] Application tests passed
- [ ] Dashboard accessible
- [ ] Service auto-start enabled
- [ ] Logs being captured
- [ ] Configuration reviewed
- [ ] Performance targets verified
- [ ] Team notified of deployment

---

**Status**: ✅ Ready for Production  
**Last Updated**: 2026-12-03  
**Target Board**: BeagleBone Black (ARM Cortex-A8)
