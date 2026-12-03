// Dashboard functionality

document.addEventListener('DOMContentLoaded', async () => {
  console.log('Dashboard initializing...');

  // Initialize tabs
  setupTabs();

  // Load initial data
  await loadDashboard();

  // Setup auto-refresh
  setupAutoRefresh();

  // Setup WebSocket (optional, with fallback)
  await setupWebSocket();

  // Setup event listeners
  setupEventListeners();
});

function setupTabs() {
  const navLinks = document.querySelectorAll('.nav-link');
  navLinks.forEach(link => {
    link.addEventListener('click', (e) => {
      e.preventDefault();
      const targetId = link.getAttribute('href').substring(1);
      showTab(targetId);
    });
  });
}

function showTab(tabId) {
  // Hide all tabs
  document.querySelectorAll('.tab-content').forEach(tab => {
    tab.style.display = 'none';
  });

  // Remove active class from links
  document.querySelectorAll('.nav-link').forEach(link => {
    link.classList.remove('active');
  });

  // Show selected tab
  const tab = document.getElementById(tabId);
  if (tab) {
    tab.style.display = 'block';
  }

  // Add active class to link
  const link = document.querySelector(`[href="#${tabId}"]`);
  if (link) {
    link.classList.add('active');
  }

  // Load tab-specific data
  if (tabId === 'sensors') {
    loadSensorsTable();
  } else if (tabId === 'alarms') {
    loadAlarms();
  } else if (tabId === 'diagnostics') {
    loadDiagnostics();
  }
}

async function loadDashboard() {
  try {
    // Load sensors
    const sensorsResponse = await api.getSensors(1, 100);
    if (sensorsResponse.success) {
      displaySensorGrid(sensorsResponse.data.sensors);
      updateSensorCount(sensorsResponse.data.sensors.length);
    }

    // Load active alarms
    const alarmsResponse = await api.getActiveAlarms();
    if (alarmsResponse.success) {
      displayAlarms(alarmsResponse.data.alarms);
      updateAlarmCount(alarmsResponse.data.alarms.length);
    }

    // Load diagnostics
    const diagResponse = await api.getDiagnostics();
    if (diagResponse.success) {
      updateSystemStatus(diagResponse.data);
    }
  } catch (error) {
    console.error('Failed to load dashboard:', error);
    showError('Failed to load dashboard data');
  }
}

function displaySensorGrid(sensors) {
  const grid = document.getElementById('sensor-grid');
  if (sensors.length === 0) {
    grid.innerHTML = '<div class="col-12"><div class="alert alert-info">No sensors configured</div></div>';
    return;
  }

  grid.innerHTML = sensors.map(sensor => `
    <div class="col-md-6 col-lg-4 mb-3">
      <div class="card sensor-card">
        <div class="card-body">
          <h5 class="card-title">${sensor.name || 'Unknown'}</h5>
          <small class="text-muted">${sensor.type || 'N/A'}</small>
          <div class="sensor-status ${sensor.status || 'unknown'}">
            ${formatSensorValue(sensor)}
          </div>
          <div class="d-flex justify-content-between align-items-center">
            <small class="text-muted">
              <i class="bi bi-clock"></i> ${sensor.updated_at || 'N/A'}
            </small>
            <span class="badge bg-${getStatusColor(sensor.status)}">
              ${sensor.status || 'unknown'}
            </span>
          </div>
        </div>
      </div>
    </div>
  `).join('');
}

function displayAlarms(alarms) {
  const list = document.getElementById('alarm-list');
  if (alarms.length === 0) {
    list.innerHTML = '<div class="alert alert-success">No active alarms</div>';
    return;
  }

  list.innerHTML = alarms.map(alarm => `
    <div class="alarm-item ${alarm.severity || 'info'}">
      <div class="d-flex justify-content-between align-items-start">
        <div>
          <strong>${alarm.message || 'Unknown alarm'}</strong>
          <small class="d-block text-muted">Raised: ${alarm.raised_at || 'N/A'}</small>
        </div>
        <div class="btn-group btn-group-sm" role="group">
          <button class="btn btn-outline-primary" onclick="acknowledgeAlarm('${alarm.id}')">
            <i class="bi bi-check"></i> Acknowledge
          </button>
          <button class="btn btn-outline-secondary" onclick="clearAlarm('${alarm.id}')">
            <i class="bi bi-x"></i> Clear
          </button>
        </div>
      </div>
    </div>
  `).join('');
}

async function loadSensorsTable() {
  try {
    const response = await api.getSensors(1, 100);
    if (response.success) {
      const table = document.getElementById('sensors-table');
      const sensors = response.data.sensors;

      table.innerHTML = `
        <div class="table-responsive">
          <table class="table table-hover">
            <thead>
              <tr>
                <th>Name</th>
                <th>Type</th>
                <th>Status</th>
                <th>Last Reading</th>
                <th>Actions</th>
              </tr>
            </thead>
            <tbody>
              ${sensors.map(s => `
                <tr>
                  <td>${s.name || 'Unknown'}</td>
                  <td>${s.type || 'N/A'}</td>
                  <td><span class="badge bg-${getStatusColor(s.status)}">${s.status || 'unknown'}</span></td>
                  <td>${s.updated_at || 'Never'}</td>
                  <td>
                    <button class="btn btn-sm btn-primary" onclick="editSensor('${s.id}')">
                      <i class="bi bi-pencil"></i>
                    </button>
                    <button class="btn btn-sm btn-danger" onclick="deleteSensor('${s.id}')">
                      <i class="bi bi-trash"></i>
                    </button>
                  </td>
                </tr>
              `).join('')}
            </tbody>
          </table>
        </div>
      `;
    }
  } catch (error) {
    console.error('Failed to load sensors table:', error);
    document.getElementById('sensors-table').innerHTML = '<div class="alert alert-danger">Failed to load sensors</div>';
  }
}

async function loadAlarms() {
  try {
    const activeResponse = await api.getActiveAlarms();
    const recentResponse = await api.getAlarms(1, 50);

    if (activeResponse.success) {
      document.getElementById('active-alarms-list').innerHTML = 
        activeResponse.data.alarms.length === 0 
          ? '<div class="alert alert-success">No active alarms</div>'
          : activeResponse.data.alarms.map(a => `
            <div class="alarm-item ${a.severity}">
              <strong>${a.message}</strong>
              <small class="d-block">Raised: ${a.raised_at}</small>
              <button class="btn btn-sm btn-primary mt-2" onclick="acknowledgeAlarm('${a.id}')">Acknowledge</button>
            </div>
          `).join('');
    }

    if (recentResponse.success) {
      document.getElementById('recent-alarms-list').innerHTML = 
        recentResponse.data.alarms.length === 0
          ? '<div class="alert alert-info">No recent alarms</div>'
          : recentResponse.data.alarms.map(a => `
            <div class="alarm-item ${a.severity}">
              <strong>${a.message}</strong>
              <small class="d-block">Raised: ${a.raised_at} | State: ${a.state}</small>
            </div>
          `).join('');
    }
  } catch (error) {
    console.error('Failed to load alarms:', error);
    showError('Failed to load alarms');
  }
}

async function loadDiagnostics() {
  try {
    const response = await api.getDiagnostics();
    if (response.success) {
      const data = response.data;
      updateProgressBar('diag-cpu-bar', data.cpu_percent, '%');
      updateProgressBar('diag-memory-bar', data.memory_mb / 500 * 100, '%'); // Assuming 500MB max
      updateProgressBar('diag-disk-bar', data.disk_percent, '%');
      updateProgressBar('diag-queue-bar', data.event_queue_depth / data.event_queue_max_depth * 100, '%');

      document.getElementById('diag-cpu').textContent = data.cpu_percent.toFixed(1) + '%';
      document.getElementById('diag-memory').textContent = data.memory_mb + ' MB';
      document.getElementById('diag-disk').textContent = data.disk_percent.toFixed(1) + '%';
      document.getElementById('diag-queue').textContent = data.event_queue_depth + ' / ' + data.event_queue_max_depth;
      document.getElementById('diag-dropped').textContent = data.event_queue_dropped_count;
    }
  } catch (error) {
    console.error('Failed to load diagnostics:', error);
  }
}

function updateSystemStatus(data) {
  document.getElementById('cpu-usage').textContent = (data.cpu_percent || 0).toFixed(1) + '%';
  document.getElementById('memory-usage').textContent = (data.memory_mb || 0) + ' MB';
}

function updateSensorCount(count) {
  document.getElementById('sensor-count').textContent = count;
}

function updateAlarmCount(count) {
  document.getElementById('alarm-count').textContent = count;
}

function updateProgressBar(elementId, value, suffix = '') {
  const bar = document.getElementById(elementId);
  if (bar) {
    bar.style.width = Math.min(value, 100) + '%';
    if (value > 70) {
      bar.classList.add('bg-warning');
    } else if (value > 90) {
      bar.classList.add('bg-danger');
    }
  }
}

function getStatusColor(status) {
  const colorMap = {
    'online': 'success',
    'offline': 'danger',
    'error': 'warning',
    'unknown': 'secondary'
  };
  return colorMap[status] || 'secondary';
}

function formatSensorValue(sensor) {
  // Placeholder - would show actual sensor value from latest reading
  return `${sensor.last_value || '--'} ${sensor.unit || ''}`;
}

async function acknowledgeAlarm(alarmId) {
  try {
    await api.acknowledgeAlarm(alarmId, 'admin');
    showSuccess('Alarm acknowledged');
    loadDashboard();
  } catch (error) {
    showError('Failed to acknowledge alarm');
  }
}

async function clearAlarm(alarmId) {
  try {
    await api.clearAlarm(alarmId);
    showSuccess('Alarm cleared');
    loadDashboard();
  } catch (error) {
    showError('Failed to clear alarm');
  }
}

async function deleteSensor(sensorId) {
  if (confirm('Delete this sensor?')) {
    try {
      await api.deleteSensor(sensorId);
      showSuccess('Sensor deleted');
      loadSensorsTable();
    } catch (error) {
      showError('Failed to delete sensor');
    }
  }
}

function setupAutoRefresh() {
  document.getElementById('refresh-btn').addEventListener('click', loadDashboard);
  // Auto-refresh every 10 seconds
  setInterval(loadDashboard, 10000);
}

async function setupWebSocket() {
  try {
    await ws.connect();
    
    ws.on('sensor_reading', (data) => {
      console.log('New sensor reading:', data);
      loadDashboard();
    });

    ws.on('alarm_raised', (data) => {
      console.log('New alarm:', data);
      loadDashboard();
    });
  } catch (error) {
    console.log('WebSocket unavailable, using polling', error);
  }
}

function setupEventListeners() {
  document.getElementById('sensorForm').addEventListener('submit', async (e) => {
    e.preventDefault();
    try {
      const sensor = {
        name: document.getElementById('sensorName').value,
        type: document.getElementById('sensorType').value,
        unit: document.getElementById('sensorUnit').value,
        polling_interval_ms: parseInt(document.getElementById('sensorInterval').value)
      };
      await api.createSensor(sensor);
      showSuccess('Sensor created');
      document.getElementById('sensorForm').reset();
      new bootstrap.Modal(document.getElementById('sensorModal')).hide();
      loadSensorsTable();
    } catch (error) {
      showError('Failed to create sensor');
    }
  });
}

function showSuccess(message) {
  console.log('Success:', message);
  // TODO: Show toast notification
}

function showError(message) {
  console.error('Error:', message);
  // TODO: Show toast notification
}
