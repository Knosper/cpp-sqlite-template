function normalizeDashboardPayload(payload) {
  const safePayload = payload && typeof payload === "object" ? payload : {};
  const stats =
    safePayload.stats && typeof safePayload.stats === "object"
      ? safePayload.stats
      : {};

  return {
    stats: {
      hosts: Number.isFinite(stats.hosts) ? stats.hosts : 0,
      ports: Number.isFinite(stats.ports) ? stats.ports : 0,
      services: Number.isFinite(stats.services) ? stats.services : 0,
      lastData: typeof stats.lastData === "string" ? stats.lastData : "",
    },
    data: Array.isArray(safePayload.data) ? safePayload.data : [],
    hosts: Array.isArray(safePayload.hosts) ? safePayload.hosts : [],
    ports: Array.isArray(safePayload.ports) ? safePayload.ports : [],
  };
}

let data = normalizeDashboardPayload(null);

// Fetches JSON from url. Returns the payload, or null after reporting the
// failure via showApiError (httpErrorMessage(status) for non-2xx responses).
async function fetchJson(url, httpErrorMessage) {
  try {
    const res = await fetch(url);
    if (!res.ok) {
      showApiError(httpErrorMessage(res.status));
      return null;
    }
    return await res.json();
  } catch (error) {
    showApiError("Backend not reachable", error);
    return null;
  }
}

async function checkHealth() {
  const payload = await fetchJson(
    "/api/health",
    (status) => `Healthcheck failed: HTTP error (status ${status})`,
  );
  if (payload) renderHealthStatus(payload);
}

function showApiError(message, error = null) {
  const statusEl = document.getElementById("status");
  const banner = document.getElementById("statusBanner");

  if (error) console.error(message, error);
  else console.error(message);

  if (statusEl) statusEl.textContent = "API Status: failed";

  if (banner) {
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
  applyBannerStatus(banner, status, message);
}

async function loadDashboard() {
  const payload = await fetchJson(
    "/api/dashboard",
    (status) => `Failed to load dashboard data: HTTP ${status}`,
  );
  if (!payload) return;

  data = normalizeDashboardPayload(payload);
  renderAll();
}

function renderStats() {
  const { stats } = data;
  const fields = {
    hostCount: stats.hosts,
    portCount: stats.ports,
    serviceCount: stats.services,
    data: stats.lastData || "-",
  };

  Object.entries(fields).forEach(([id, value]) => {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  });
}

// Appends one row of <span> cells to container. Cells are set via textContent,
// so API values are never parsed as HTML.
function appendRow(container, rowClass, cells) {
  const row = document.createElement("div");
  row.className = rowClass;
  cells.forEach(([text, cellClass]) => {
    const span = document.createElement("span");
    if (cellClass) span.className = cellClass;
    span.textContent = text;
    row.appendChild(span);
  });
  container.appendChild(row);
}

// Fills the element with the given id: optional header row, then one row per
// item (toCells(item) -> [[text, className?], ...]), or emptyCells if no items.
function renderList(id, items, { rowClass, header, emptyCells, toCells }) {
  const container = document.getElementById(id);
  if (!container) return;

  container.replaceChildren();
  if (header) appendRow(container, `${rowClass} table-header`, header);

  if (!items.length) {
    appendRow(container, rowClass, emptyCells);
    return;
  }
  items.forEach((item) => appendRow(container, rowClass, toCells(item)));
}

function renderFeatures() {
  renderList("featureList", data.data, {
    rowClass: "list-item",
    emptyCells: [["No entries"]],
    toCells: (feature) => [
      [`#${feature.id} - ${feature.target}`],
      [feature.status, "muted"],
    ],
  });
}

function renderHosts() {
  renderList("hostList", data.hosts, {
    rowClass: "list-item",
    emptyCells: [["No entries"]],
    toCells: (host) => [[host.name || "-"], [host.ip || "-", "muted"]],
  });
}

function renderPorts() {
  renderList("portTable", data.ports, {
    rowClass: "table-row",
    header: [["Host"], ["Port"], ["Service"]],
    emptyCells: [["-"], ["-"], ["No entries"]],
    toCells: (entry) => [
      [entry.host || "-"],
      [entry.port ?? "-"],
      [entry.service || "-"],
    ],
  });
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
