#!/bin/bash
# Simple script to view application logs via serial or SSH

BOARD_TTY="${BOARD_TTY:-/dev/ttyUSB0}"
BOARD_BAUD="${BOARD_BAUD:-115200}"
BOARD_IP="${BOARD_IP:-192.168.1.100}"
METHOD="${1:-serial}"  # serial or ssh
LINES="${2:-50}"

# Colors
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'

separator() {
    echo -e "${BLUE}$(printf '=%.0s' {1..70})${NC}"
}

# View via serial
view_serial() {
    echo -e "${BLUE}Viewing logs via serial ($BOARD_TTY)${NC}"
    separator
    python3 "$(dirname "$0")/view-logs-serial.py" \
        --tty "$BOARD_TTY" \
        --baud "$BOARD_BAUD" \
        "$@"
}

# View via SSH
view_ssh() {
    echo -e "${BLUE}Viewing logs via SSH ($BOARD_IP)${NC}"
    separator

    case "$2" in
        follow)
            ssh root@"$BOARD_IP" "journalctl -u monitoring-system.service -f"
            ;;
        errors)
            ssh root@"$BOARD_IP" "journalctl -u monitoring-system.service | grep ERROR"
            ;;
        sensor)
            ssh root@"$BOARD_IP" "journalctl -u monitoring-system.service | grep -E 'BH1750|sensor|i2c|lux'"
            ;;
        *)
            ssh root@"$BOARD_IP" "journalctl -u monitoring-system.service -n $LINES"
            ;;
    esac
}

# Display usage
usage() {
    cat << EOF
View Application Logs

Usage: view-logs.sh [method] [lines] [options]

Methods:
  serial              View via serial connection (default)
  ssh                 View via SSH connection

Serial Options:
  --follow, -f        Stream logs in real-time
  --level LEVEL       Filter by level (ERROR, WARN, INFO, DEBUG)
  --filter TEXT       Filter by search term
  --sensor            Show sensor logs
  --status            Show service status
  --save FILE         Save logs to file

SSH Options:
  follow              Stream logs (journalctl -f)
  errors              Show only errors
  sensor              Show sensor logs

Environment Variables:
  BOARD_TTY           Serial device (default: /dev/ttyUSB0)
  BOARD_BAUD          Serial baud rate (default: 115200)
  BOARD_IP            Board IP address (default: 192.168.1.100)

Examples:
  # View last 50 lines via serial
  view-logs.sh serial

  # Stream logs via serial
  view-logs.sh serial 50 --follow

  # View errors only
  view-logs.sh serial 50 --level ERROR

  # View sensor logs
  view-logs.sh serial 50 --sensor

  # View via SSH
  view-logs.sh ssh follow

  # Save logs to file
  view-logs.sh serial 50 --save logs.txt

EOF
}

# Main
if [ "$METHOD" = "help" ] || [ "$METHOD" = "-h" ] || [ "$METHOD" = "--help" ]; then
    usage
elif [ "$METHOD" = "serial" ]; then
    # Remove 'serial' from arguments and pass rest to Python script
    shift
    view_serial "$@"
elif [ "$METHOD" = "ssh" ]; then
    # Remove 'ssh' from arguments and pass rest to view_ssh
    shift
    view_ssh "$@"
else
    # Default to serial if first arg looks like an option
    if [[ "$METHOD" == --* ]]; then
        view_serial "$@"
    else
        usage
        exit 1
    fi
fi
