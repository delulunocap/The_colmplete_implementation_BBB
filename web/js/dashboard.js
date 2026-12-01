// dashboard.js - Main dashboard controller
// Placeholder for Phase 3+ implementation

(function() {
  'use strict';

  // State manager
  const state = {
    sensors: [],
    alarms: [],
    outputs: [],
    systemState: 'initializing',
    lastUpdate: null,
    reconnectAttempts: 0,
    maxReconnectAttempts: 5
  };

  // API base URL
  const API_BASE = '/api/v1';
  const POLL_INTERVAL = 1000; // 1 second
  const WEBSOCKET_URL = `ws://${window.location.host}/api/v1/ws`;

  // Initialize dashboard
  function init() {
    console.log('Initializing dashboard...');

    // Try WebSocket first, fallback to polling
    if (window.WebSocket) {
      connectWebSocket();
    } else {
      startPolling();
    }

    // Setup event listeners
    setupEventListeners();

    // Initial data fetch
    fetchSystemState();
    fetchSensors();
    fetchAlarms();
    fetchOutputs();
  }

  // Connect to WebSocket
  function connectWebSocket() {
    console.log('Attempting WebSocket connection...');
    // Implementation in Phase 3 (US8)
  }

  // Fallback to polling
  function startPolling() {
    console.log('Starting polling mode (WebSocket unavailable)...');
    setInterval(() => {
      fetchSystemState();
      fetchSensors();
      fetchAlarms();
      fetchOutputs();
    }, POLL_INTERVAL);
  }

  // Fetch system state
  function fetchSystemState() {
    fetch(`${API_BASE}/diagnostics`)
      .then(response => response.json())
      .then(data => {
        if (data.success) {
          updateSystemState(data.data);
        }
      })
      .catch(error => console.error('Failed to fetch system state:', error));
  }

  // Fetch sensors
  function fetchSensors() {
    fetch(`${API_BASE}/sensors`)
      .then(response => response.json())
      .then(data => {
        if (data.success) {
          updateSensors(data.data);
        }
      })
      .catch(error => console.error('Failed to fetch sensors:', error));
  }

  // Fetch alarms
  function fetchAlarms() {
    fetch(`${API_BASE}/alarms`)
      .then(response => response.json())
      .then(data => {
        if (data.success) {
          updateAlarms(data.data);
        }
      })
      .catch(error => console.error('Failed to fetch alarms:', error));
  }

  // Fetch outputs
  function fetchOutputs() {
    fetch(`${API_BASE}/outputs`)
      .then(response => response.json())
      .then(data => {
        if (data.success) {
          updateOutputs(data.data);
        }
      })
      .catch(error => console.error('Failed to fetch outputs:', error));
  }

  // Update system state in UI
  function updateSystemState(systemState) {
    state.systemState = systemState;
    state.lastUpdate = new Date();

    // Update UI elements
    const badge = document.getElementById('system-state-badge');
    if (badge) {
      badge.textContent = systemState.state || 'Unknown';
      badge.className = `badge bg-${getStateColor(systemState.state)}`;
    }
  }

  // Update sensors in UI
  function updateSensors(sensors) {
    state.sensors = sensors;

    const container = document.getElementById('sensors-container');
    if (!container) return;

    if (sensors.length === 0) {
      container.innerHTML = '<p class="text-muted">No sensors registered</p>';
      return;
    }

    container.innerHTML = sensors.map(sensor => `
      <div class="col-md-4 col-lg-3">
        <div class="sensor-card ${sensor.status}">
          <div class="d-flex justify-content-between align-items-start mb-2">
            <h6 class="mb-0">${sensor.name}</h6>
            <span class="status-${sensor.status}">${sensor.status}</span>
          </div>
          <div>
            <span class="sensor-value">${sensor.value !== undefined ? sensor.value : '-'}</span>
            <span class="sensor-unit">${sensor.unit || ''}</span>
          </div>
          <div class="sensor-last-update">
            Updated: ${sensor.last_update || 'never'}
          </div>
        </div>
      </div>
    `).join('');
  }

  // Update alarms in UI
  function updateAlarms(alarms) {
    state.alarms = alarms;

    const tbody = document.getElementById('alarms-tbody');
    const banner = document.getElementById('alarm-banner');
    if (!tbody) return;

    // Update alarm count
    const count = document.getElementById('alarm-count');
    if (count) {
      count.textContent = alarms.filter(a => a.state === 'active').length;
    }

    // Show/hide banner if there are critical alarms
    const criticalAlarms = alarms.filter(a => a.severity === 'critical' && a.state === 'active');
    if (banner) {
      if (criticalAlarms.length > 0) {
        banner.classList.remove('d-none');
        document.getElementById('alarm-message').textContent = criticalAlarms[0].message;
      } else {
        banner.classList.add('d-none');
      }
    }

    // Update alarm table
    if (alarms.length === 0) {
      tbody.innerHTML = '<tr><td colspan="5" class="text-muted text-center">No active alarms</td></tr>';
      return;
    }

    tbody.innerHTML = alarms.map(alarm => `
      <tr class="alarm-${alarm.severity}">
        <td>${alarm.source_id}</td>
        <td><span class="badge bg-${alarm.severity === 'critical' ? 'danger' : alarm.severity === 'warning' ? 'warning' : 'info'}">${alarm.severity}</span></td>
        <td>${alarm.message}</td>
        <td><small>${new Date(alarm.raised_at).toLocaleTimeString()}</small></td>
        <td>
          ${alarm.state === 'active' ? `<button class="btn btn-sm btn-warning" onclick="acknowledgeAlarm('${alarm.id}')">Acknowledge</button>` : ''}
        </td>
      </tr>
    `).join('');
  }

  // Update outputs in UI
  function updateOutputs(outputs) {
    state.outputs = outputs;

    const container = document.getElementById('outputs-container');
    if (!container) return;

    if (outputs.length === 0) {
      container.innerHTML = '<p class="text-muted">No outputs registered</p>';
      return;
    }

    container.innerHTML = outputs.map(output => `
      <div class="col-md-4 col-lg-3">
        <div class="card mb-3">
          <div class="card-body">
            <h6>${output.name}</h6>
            <p class="text-muted small">${output.type}</p>
            <div class="btn-group w-100" role="group">
              <button class="btn btn-sm btn-${output.state === 'on' ? 'success' : 'outline-success'}" onclick="toggleOutput('${output.id}', 'on')">On</button>
              <button class="btn btn-sm btn-${output.state === 'off' ? 'danger' : 'outline-danger'}" onclick="toggleOutput('${output.id}', 'off')">Off</button>
            </div>
            ${output.state === 'fault' ? '<div class="alert alert-danger mt-2 mb-0">Fault</div>' : ''}
          </div>
        </div>
      </div>
    `).join('');
  }

  // Setup event listeners
  function setupEventListeners() {
    // Add any global event listeners here
  }

  // Helper function to get state color
  function getStateColor(state) {
    switch(state) {
      case 'running': return 'success';
      case 'warning': return 'warning';
      case 'degraded': return 'warning';
      case 'fault': return 'danger';
      default: return 'secondary';
    }
  }

  // Global functions for button onclick
  window.acknowledgeAlarm = function(alarmId) {
    fetch(`${API_BASE}/alarms/${alarmId}/acknowledge`, { method: 'PUT' })
      .then(response => response.json())
      .then(() => fetchAlarms())
      .catch(error => console.error('Failed to acknowledge alarm:', error));
  };

  window.toggleOutput = function(outputId, state) {
    fetch(`${API_BASE}/outputs/${outputId}/state`, {
      method: 'PUT',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ state })
    })
      .then(response => response.json())
      .then(() => fetchOutputs())
      .catch(error => console.error('Failed to toggle output:', error));
  };

  // Initialize when DOM is ready
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
