let data = {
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

  const status = payload.status || "unknown";
  const db = payload.checks?.database || "unknown";
  const feature = payload.checks?.feature || "unknown";
  const message = payload.message || "";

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

    data = payload;
    renderAll();
  } catch (error) {
    showApiError("Backend not reachable", error);
  }
}

function renderStats() {
  document.getElementById("hostCount").textContent = data.stats.hosts ?? 0;
  document.getElementById("portCount").textContent = data.stats.ports ?? 0;
  document.getElementById("serviceCount").textContent =
    data.stats.services ?? 0;
  document.getElementById("data").textContent = data.stats.lastData || "-";
}

function renderFeatures() {
  const featureList = document.getElementById("featureList");
  featureList.innerHTML = "";

  if (!data.data.length) {
    featureList.innerHTML = `<div class="list-item"><span>No entries</span></div>`;
    return;
  }

  data.data.forEach((feature) => {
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
  hostList.innerHTML = "";

  if (!data.hosts.length) {
    hostList.innerHTML = `<div class="list-item"><span>No entries</span></div>`;
    return;
  }

  data.hosts.forEach((host) => {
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
  renderPortsHeader(portTable);

  if (!data.ports.length) {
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

  data.ports.forEach((entry) => appendPortRow(portTable, entry));
}

function renderAll() {
  renderStats();
  renderFeatures();
  renderHosts();
  renderPorts();
}

function bindEvents() {
  document.getElementById("refreshBtn").addEventListener("click", () => {
    loadDashboard();
  });

  document.getElementById("featureBtn").addEventListener("click", () => {
    alert("Feature will be added later via API");
  });
}

document.addEventListener("DOMContentLoaded", () => {
  renderAll();
  bindEvents();
  checkHealth();
  loadDashboard();
});
