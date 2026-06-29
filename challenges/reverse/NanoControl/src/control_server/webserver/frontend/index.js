const services = [
    {
        name: "dev_cred_access_control_server",
        meta: "public ingress :8080",
        status: "online",
        baseLoad: 18,
    },
    {
        name: "cred_access_control_client",
        meta: "net_m2_m3 bridge",
        status: "online",
        baseLoad: 34,
    },
    {
        name: "private_cred_access_control_server",
        meta: "internal auth relay",
        status: "online",
        baseLoad: 42,
    },
    {
        name: "nanocontrol_client",
        meta: "operator terminal",
        status: "online",
        baseLoad: 26,
    },
    {
        name: "nanocontrol_server",
        meta: "db linked service",
        status: "warn",
        baseLoad: 67,
    },
    {
        name: "control_server",
        meta: "infrastructure control",
        status: "isolated",
        baseLoad: 53,
    },
];


const servicesEl = document.querySelector("#services");
const terminalEl = document.querySelector("#terminal");
const consoleStateEl = document.querySelector("#console-state");
const logSourceButtonsEl = document.querySelector("#log-source-buttons");
const syncLabelEl = document.querySelector("#sync-label");
const hiveCountEl = document.querySelector("#hive-count");
const cpuValueEl = document.querySelector("#cpu-value");
const memValueEl = document.querySelector("#mem-value");
const netValueEl = document.querySelector("#net-value");
const simValueEl = document.querySelector("#sim-value");
const netBarEl = document.querySelector("#net-bar");
const simBarEl = document.querySelector("#sim-bar");
const cpuCanvas = document.querySelector("#cpu-chart");
const memCanvas = document.querySelector("#mem-chart");

let log_sources = [];
let tick = 0;
let _logs = []
let logs_state = {
    previous_command: "",
    command: "",
    rendered_index: 0,
}

function formatLogSourceLabel(source) {
    const words = source.replaceAll("_", " ").split(" ");
    const label = words.map((word) => `${word.charAt(0).toUpperCase()}${word.slice(1)}`).join(" ");
    return `${label} Logs`;
}

function renderLogSourceButtons() {
    logSourceButtonsEl.innerHTML = "";

    if (log_sources.length === 0) {
        const status = document.createElement("span");
        status.className = "command-empty";
        status.textContent = "No log sources available";
        logSourceButtonsEl.appendChild(status);
        return;
    }

    log_sources.forEach((source) => {
        const button = document.createElement("button");
        button.type = "button";
        button.dataset.command = source;
        button.textContent = formatLogSourceLabel(source);
        button.addEventListener("click", () => {
            consoleStateEl.textContent = "fetching";
            terminalEl.textContent = "";
            scrollTerminalToBottom();
            logs_state.command = source;
            logs_state.previous_command = "";
            logs_state.rendered_index = 0;
        });
        logSourceButtonsEl.appendChild(button);
    });
}

function scrollTerminalToBottom() {
    terminalEl.scrollTop = terminalEl.scrollHeight;
}

function mixColor(start, end, amount) {
    const ratio = Math.max(0, Math.min(1, amount));
    const color = start.map((channel, index) => Math.round(channel + (end[index] - channel) * ratio));
    return `rgb(${color[0]}, ${color[1]}, ${color[2]})`;
}

function colorForPercent(value) {
    if (value <= 0.5) {
        return mixColor([111, 226, 143], [233, 196, 106], value / 0.5);
    }

    return mixColor([233, 196, 106], [239, 111, 97], (value - 0.5) / 0.5);
}

function renderServices() {
    servicesEl.innerHTML = services
        .map((service, index) => {
            const drift = Math.round(Math.sin(tick / 4 + index) * 5);
            const load = Math.max(4, Math.min(96, service.baseLoad + drift));
            const stateClass = service.status === "warn" ? "warn" : service.status === "isolated" ? "danger" : "";

            return `
        <article class="service ${stateClass}">
          <span class="service-dot"></span>
          <span>
            <strong class="service-name">${service.name}</strong>
            <span class="service-meta">${service.meta}</span>
          </span>
          <strong class="service-load">${load}%</strong>
        </article>
      `;
        })
        .join("");
}

function drawGauge(canvas, value) {
    const ctx = canvas.getContext("2d");
    const size = canvas.width;
    const center = size / 2;
    const radius = center - 14;
    const levelColor = colorForPercent(value);

    ctx.clearRect(0, 0, size, size);
    ctx.lineWidth = 12;
    ctx.lineCap = "round";
    ctx.strokeStyle = "#353526";
    ctx.beginPath();
    ctx.arc(center, center, radius, Math.PI * 0.78, Math.PI * 2.22);
    ctx.stroke();

    ctx.strokeStyle = levelColor;
    ctx.beginPath();
    ctx.arc(center, center, radius, Math.PI * 0.78, Math.PI * (0.78 + 1.44 * value));
    ctx.stroke();

    return levelColor;
}

function updateTelemetry() {
    const cpu = 0.82 + Math.sin(tick / 5) * 0.035;
    const mem = 0.64 + Math.cos(tick / 6) * 0.045;
    const net = 120 + Math.round(Math.sin(tick / 3) * 9);
    const netPercent = Math.min(1, net / 150);
    const simPercent = 1 - 0.9999;
    const hives = 944493 + Math.round(Math.sin(tick / 8) * 11);

    hiveCountEl.textContent = String(hives);
    cpuValueEl.textContent = `${(cpu * 100).toFixed(1)}%`;
    memValueEl.textContent = `${Math.round(512 + Math.cos(tick / 5) * 8)} GB`;
    netValueEl.textContent = `${net} Gbps`;
    simValueEl.textContent = "0.01%";
    netBarEl.style.width = `${netPercent * 100}%`;
    simBarEl.style.width = `${simPercent * 100}%`;
    netValueEl.style.color = colorForPercent(netPercent);
    simValueEl.style.color = colorForPercent(simPercent);

    cpuValueEl.style.color = drawGauge(cpuCanvas, cpu);
    memValueEl.style.color = drawGauge(memCanvas, mem);

    update_logs();
}

async function update_logs() {
    await fetch_logs(logs_state.command);
    if (logs_state.command !== logs_state.previous_command) {
        _logs.forEach((line) => {
            const logLine = document.createElement("div");
            logLine.textContent = line;
            terminalEl.appendChild(logLine);
        });
        logs_state.rendered_index = _logs.length;
        logs_state.previous_command = logs_state.command;
        scrollTerminalToBottom();
    }

    if (logs_state.rendered_index < _logs.length) {
        for (let i = logs_state.rendered_index; i < _logs.length; i++) {
            const logLine = document.createElement("div");
            logLine.textContent = _logs[i];
            terminalEl.appendChild(logLine);
        }
        logs_state.rendered_index = _logs.length;
        scrollTerminalToBottom();
    }
    consoleStateEl.textContent = "STANDBY";
}

async function fetch_logs(command) {
    if (!command) {
        _logs = ["No log source selected"];
        return;
    }
    if (!log_sources.includes(command)) {
        _logs = [`Invalid log source: ${command}`];
        return;
    }
    const response = await fetch(`/api/logs/${encodeURIComponent(command)}`, { method: "get" });
    if (!response.ok) {
        _logs = [`Error fetching logs: ${response.statusText}`];
        return;
    }
    const logs = await response.json();
    if (!logs.success) {
        _logs = [`Error fetching logs: ${logs.error}`];
        return;
    }
    if (!Array.isArray(logs["data"])) {
        _logs = [`Unexpected response format`];
        return;
    }
    if (command !== logs_state.command) {
        logs_state.rendered_index = 0;
        logs_state.previous_command = command;
        logs_state.command = command;
    }
    if (logs["data"].length === 0) {
        _logs = ["No logs available for this source"];
        return;
    }
    _logs = logs["data"];
}

async function fetch_log_sources() {
    const response = await fetch(`/api/logs/sources`, { method: "get" });
    if (!response.ok) {
        log_sources = [];
        renderLogSourceButtons();
        return;
    }
    const sources = await response.json();
    if (!sources.success) {
        log_sources = [];
        renderLogSourceButtons();
        return;
    }
    log_sources = Array.isArray(sources["data"]) ? sources["data"] : [];
    logs_state.command = log_sources[0] || "";
    logs_state.previous_command = "";
    logs_state.rendered_index = 0;
    terminalEl.textContent = "";
    scrollTerminalToBottom();
    renderLogSourceButtons();
}

async function initDashboard() {
    renderServices();
    await fetch_log_sources();
    updateTelemetry();

    window.setInterval(() => {
        tick += 1;
        syncLabelEl.textContent = `SYNC ${(tick / 10).toFixed(1)}s`;
        renderServices();
        updateTelemetry();
    }, 1000);
}

initDashboard();
