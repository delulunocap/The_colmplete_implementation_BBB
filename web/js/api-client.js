// API Client for REST calls to backend

class ApiClient {
  constructor(baseUrl = 'http://localhost:8080/api/v1') {
    this.baseUrl = baseUrl;
    this.timeout = 5000;
  }

  async request(endpoint, options = {}) {
    const url = `${this.baseUrl}${endpoint}`;
    const fetchOptions = {
      method: options.method || 'GET',
      headers: {
        'Content-Type': 'application/json',
        ...options.headers
      },
      timeout: this.timeout
    };

    if (options.body) {
      fetchOptions.body = JSON.stringify(options.body);
    }

    try {
      const response = await fetch(url, fetchOptions);
      const data = await response.json();

      if (!response.ok) {
        throw new Error(data.error?.message || `HTTP ${response.status}`);
      }

      return data;
    } catch (error) {
      console.error(`API request failed: ${endpoint}`, error);
      throw error;
    }
  }

  // Sensor endpoints
  async getSensors(page = 1, pageSize = 100) {
    return this.request(`/sensors?page=${page}&page_size=${pageSize}`);
  }

  async getSensor(sensorId) {
    return this.request(`/sensors/${sensorId}`);
  }

  async createSensor(sensor) {
    return this.request('/sensors', {
      method: 'POST',
      body: sensor
    });
  }

  async updateSensor(sensorId, sensor) {
    return this.request(`/sensors/${sensorId}`, {
      method: 'PUT',
      body: sensor
    });
  }

  async deleteSensor(sensorId) {
    return this.request(`/sensors/${sensorId}`, {
      method: 'DELETE'
    });
  }

  async getSensorReadings(sensorId, page = 1, pageSize = 100) {
    return this.request(`/sensors/${sensorId}/readings?page=${page}&page_size=${pageSize}`);
  }

  async exportSensorReadingsCSV(sensorId, fromTime, toTime) {
    return this.request(`/sensors/${sensorId}/readings?format=csv&from=${fromTime}&to=${toTime}`);
  }

  // Alarm endpoints
  async getAlarms(page = 1, pageSize = 100) {
    return this.request(`/alarms?page=${page}&page_size=${pageSize}`);
  }

  async getActiveAlarms() {
    return this.request('/alarms/active');
  }

  async getAlarm(alarmId) {
    return this.request(`/alarms/${alarmId}`);
  }

  async acknowledgeAlarm(alarmId, user = 'admin') {
    return this.request(`/alarms/${alarmId}/acknowledge`, {
      method: 'POST',
      body: { user }
    });
  }

  async clearAlarm(alarmId) {
    return this.request(`/alarms/${alarmId}/clear`, {
      method: 'POST'
    });
  }

  // Output endpoints
  async getOutputs() {
    return this.request('/outputs');
  }

  async getOutput(outputId) {
    return this.request(`/outputs/${outputId}`);
  }

  async sendOutputCommand(outputId, command) {
    return this.request(`/outputs/${outputId}/command`, {
      method: 'POST',
      body: { command }
    });
  }

  // Rule endpoints
  async getRules() {
    return this.request('/rules');
  }

  async getRule(ruleId) {
    return this.request(`/rules/${ruleId}`);
  }

  async createRule(rule) {
    return this.request('/rules', {
      method: 'POST',
      body: rule
    });
  }

  async updateRule(ruleId, rule) {
    return this.request(`/rules/${ruleId}`, {
      method: 'PUT',
      body: rule
    });
  }

  async deleteRule(ruleId) {
    return this.request(`/rules/${ruleId}`, {
      method: 'DELETE'
    });
  }

  // Event endpoints
  async getEvents(limit = 100) {
    return this.request(`/events?limit=${limit}`);
  }

  // Configuration endpoints
  async getConfiguration() {
    return this.request('/configuration');
  }

  async getConfigurationKey(key) {
    return this.request(`/configuration/${key}`);
  }

  async setConfiguration(key, value) {
    return this.request(`/configuration/${key}`, {
      method: 'PUT',
      body: { value }
    });
  }

  // Diagnostics endpoints
  async getDiagnostics() {
    return this.request('/diagnostics');
  }

  async getHealth() {
    return this.request('/diagnostics/health');
  }

  async getMetrics() {
    return this.request('/diagnostics/metrics');
  }
}

// Create global API client instance
const api = new ApiClient();

// WebSocket client for real-time updates
class WebSocketClient {
  constructor(url = 'ws://localhost:8080/ws') {
    this.url = url;
    this.ws = null;
    this.listeners = new Map();
    this.reconnectAttempts = 0;
    this.maxReconnectAttempts = 5;
  }

  connect() {
    return new Promise((resolve, reject) => {
      try {
        this.ws = new WebSocket(this.url);

        this.ws.onopen = () => {
          console.log('WebSocket connected');
          this.reconnectAttempts = 0;
          resolve();
        };

        this.ws.onmessage = (event) => {
          try {
            const data = JSON.parse(event.data);
            this.emit(data.type, data.payload);
          } catch (error) {
            console.error('WebSocket message parse error:', error);
          }
        };

        this.ws.onerror = (error) => {
          console.error('WebSocket error:', error);
          reject(error);
        };

        this.ws.onclose = () => {
          console.log('WebSocket closed');
          this.attemptReconnect();
        };
      } catch (error) {
        reject(error);
      }
    });
  }

  attemptReconnect() {
    if (this.reconnectAttempts < this.maxReconnectAttempts) {
      this.reconnectAttempts++;
      const delay = 1000 * this.reconnectAttempts;
      console.log(`WebSocket reconnecting in ${delay}ms...`);
      setTimeout(() => this.connect(), delay);
    }
  }

  disconnect() {
    if (this.ws) {
      this.ws.close();
    }
  }

  on(eventType, callback) {
    if (!this.listeners.has(eventType)) {
      this.listeners.set(eventType, []);
    }
    this.listeners.get(eventType).push(callback);
  }

  off(eventType, callback) {
    if (this.listeners.has(eventType)) {
      const callbacks = this.listeners.get(eventType);
      const index = callbacks.indexOf(callback);
      if (index > -1) {
        callbacks.splice(index, 1);
      }
    }
  }

  emit(eventType, data) {
    if (this.listeners.has(eventType)) {
      this.listeners.get(eventType).forEach(callback => {
        try {
          callback(data);
        } catch (error) {
          console.error(`Listener error for ${eventType}:`, error);
        }
      });
    }
  }

  send(type, payload) {
    if (this.ws && this.ws.readyState === WebSocket.OPEN) {
      this.ws.send(JSON.stringify({ type, payload }));
    }
  }
}

// Create global WebSocket client instance
const ws = new WebSocketClient();
