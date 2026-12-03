# Quick Deployment - 3 Commands

## Full Deployment Pipeline

```bash
# 1. BUILD (5-10 minutes)
./scripts/build-for-beaglebone.sh

# 2. DEPLOY (1-2 minutes)
./scripts/deploy-to-beaglebone.sh 192.168.1.100

# 3. VALIDATE (30 seconds)
./scripts/validate-deployment.sh 192.168.1.100
./scripts/test-application.sh 192.168.1.100
```

## Then Access

🌐 **Web Dashboard**: http://192.168.1.100:8080/

📋 **System Status**: 
```bash
ssh root@192.168.1.100 systemctl status monitoring-control
```

📊 **Real-time Logs**:
```bash
ssh root@192.168.1.100 journalctl -u monitoring-control -f
```

## What You Get

✅ Complete monitoring system running on BeagleBone  
✅ ARM-optimized binary (Cortex-A8, NEON support)  
✅ Web dashboard on port 8080  
✅ Automatic systemd service management  
✅ Auto-start on boot  
✅ SQLite database for persistence  

## Full Documentation

See `DEPLOYMENT.md` for:
- Detailed step-by-step guide
- Troubleshooting
- Service management
- Performance monitoring
- Advanced configuration

---

**Replace 192.168.1.100 with your BeagleBone's IP address**
