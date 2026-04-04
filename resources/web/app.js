function createDefaultDashboardData() {
  return {
    stats: {
      hosts: 0,
      ports: 0,
      services: 0,
      lastData: "",
    },
    data: [],
    hosts: [],
    ports: [],
  };
}

let data = createDefaultDashboardData();

function normalizeDashboardPayload(payload) {
  if (!payload || typeof payload !== "object") {
    return createDefaultDashboardData();
  }

  const stats =
    payload.stats && typeof payload.stats === "object" ? payload.stats : {};

  return {
    stats: {
      hosts: Number.isFinite(stats.hosts) ? stats.hosts : 0,
      ports: Number.isFinite(stats.ports) ? stats.ports : 0,
      services: Number.isFinite(stats.services) ? stats.services : 0,
      lastData: typeof stats.lastData === "string" ? stats.lastData : "",
    },
    data: Array.isArray(payload.data) ? payload.data : [],
    hosts: Array.isArray(payload.hosts) ? payload.hosts : [],
    ports: Array.isArray(payload.ports) ? payload.ports : [],
  };
}

async function checkHealth() {
  try {
    const res = await fetch("/api/health");

    if (!res.ok) {
      showApiError(`Healthcheck failed: HTTP error (status ${res.status})`);
      return;
    }

    const payload = await res.json();
    renderHealthStatus(payload);
  } catch (error) {
    showApiError("Backend not reachable", error);
  }
}

function showApiError(message, error = null) {
  const statusEl = document.getElementById("status");
  const banner = document.getElementById("statusBanner");

  if (error) console.error(message, error);
  else console.error(message);

  if (statusEl) statusEl.textContent = "API Status: failed";

  if (banner) {
    banner.classList.remove("hidden");
    banner.className = "status-banner status-error";
    banner.textContent = message;
  }
}

function applyBannerStatus(banner, status, message) {
  if (status === "ok") {
    banner.className = "status-banner status-ok";
    banner.textContent = "System running normally";
    return;
  }

  if (status === "degraded") {
    banner.className = "status-banner status-degraded";
    banner.textContent = "Limited operation: " + message;
    return;
  }

  banner.className = "status-banner status-error";
  banner.textContent = "Error: " + message;
}

function renderHealthStatus(payload) {
  const statusEl = document.getElementById("status");
  const banner = document.getElementById("statusBanner");

  if (!statusEl || !banner) return;

  const safePayload = payload && typeof payload === "object" ? payload : {};
  const checks =
    safePayload.checks && typeof safePayload.checks === "object"
      ? safePayload.checks
      : {};
  const status =
    typeof safePayload.status === "string" ? safePayload.status : "unknown";
  const db = typeof checks.database === "string" ? checks.database : "unknown";
  const feature =
    typeof checks.feature === "string" ? checks.feature : "unknown";
  const message =
    typeof safePayload.message === "string" ? safePayload.message : "";

  statusEl.textContent = `API Status: ${status} | DB: ${db} | Feature: ${feature}`;
  banner.classList.remove("hidden");
  applyBannerStatus(banner, status, message);
}

async function loadDashboard() {
  try {
    const res = await fetch("/api/dashboard");

    if (!res.ok) {
      showApiError(`Failed to load dashboard data: HTTP ${res.status}`);
      return;
    }

    const payload = await res.json();

    data = normalizeDashboardPayload(payload);
    renderAll();
  } catch (error) {
    showApiError("Backend not reachable", error);
  }
}

function renderStats() {
  const hostCount = document.getElementById("hostCount");
  const portCount = document.getElementById("portCount");
  const serviceCount = document.getElementById("serviceCount");
  const lastData = document.getElementById("data");
  const stats = data.stats && typeof data.stats === "object" ? data.stats : {};

  if (hostCount) hostCount.textContent = stats.hosts ?? 0;
  if (portCount) portCount.textContent = stats.ports ?? 0;
  if (serviceCount) serviceCount.textContent = stats.services ?? 0;
  if (lastData) lastData.textContent = stats.lastData || "-";
}

function renderFeatures() {
  const featureList = document.getElementById("featureList");
  if (!featureList) return;

  const entries = Array.isArray(data.data) ? data.data : [];
  featureList.innerHTML = "";

  if (!entries.length) {
    featureList.innerHTML = `<div class="list-item"><span>No entries</span></div>`;
    return;
  }

  entries.forEach((feature) => {
    const row = document.createElement("div");
    row.className = "list-item";
    row.innerHTML = `
            <span>#${feature.id} - ${feature.target}</span>
            <span class="muted">${feature.status}</span>
        `;
    featureList.appendChild(row);
  });
}

function renderHosts() {
  const hostList = document.getElementById("hostList");
  if (!hostList) return;

  const hosts = Array.isArray(data.hosts) ? data.hosts : [];
  hostList.innerHTML = "";

  if (!hosts.length) {
    hostList.innerHTML = `<div class="list-item"><span>No entries</span></div>`;
    return;
  }

  hosts.forEach((host) => {
    const row = document.createElement("div");
    row.className = "list-item";
    row.innerHTML = `
            <span>${host.name || "-"}</span>
            <span class="muted">${host.ip || "-"}</span>
        `;
    hostList.appendChild(row);
  });
}

function renderPortsHeader(portTable) {
  if (!portTable) return;

  portTable.innerHTML = `
        <div class="table-row table-header">
            <span>Host</span>
            <span>Port</span>
            <span>Service</span>
        </div>
    `;
}

function appendPortRow(portTable, entry) {
  const row = document.createElement("div");
  row.className = "table-row";
  row.innerHTML = `
        <span>${entry.host || "-"}</span>
        <span>${entry.port ?? "-"}</span>
        <span>${entry.service || "-"}</span>
    `;
  portTable.appendChild(row);
}

function renderPorts() {
  const portTable = document.getElementById("portTable");
  if (!portTable) return;

  const ports = Array.isArray(data.ports) ? data.ports : [];
  renderPortsHeader(portTable);

  if (!ports.length) {
    const row = document.createElement("div");
    row.className = "table-row";
    row.innerHTML = `
            <span>-</span>
            <span>-</span>
            <span>No entries</span>
        `;
    portTable.appendChild(row);
    return;
  }

  ports.forEach((entry) => appendPortRow(portTable, entry));
}

function renderAll() {
  renderStats();
  renderFeatures();
  renderHosts();
  renderPorts();
}

function bindEvents() {
  const refreshBtn = document.getElementById("refreshBtn");
  const featureBtn = document.getElementById("featureBtn");

  if (refreshBtn) {
    refreshBtn.addEventListener("click", () => {
      loadDashboard();
    });
  }

  if (featureBtn) {
    featureBtn.addEventListener("click", () => {
      alert("Feature will be added later via API");
    });
  }
}

document.addEventListener("DOMContentLoaded", () => {
  renderAll();
  bindEvents();
  checkHealth();
  loadDashboard();
});
