from __future__ import annotations

import json
import os
import threading
import time
from pathlib import Path
from typing import Generator

from flask import Flask, Response, render_template_string, stream_with_context

app = Flask(__name__)

KAFKA_BOOTSTRAP   = os.environ.get("KAFKA_BOOTSTRAP", "localhost:9092")
EXTERNAL_HOST     = os.environ.get("EXTERNAL_HOST", "localhost")
KAFKA_PORT        = os.environ.get("KAFKA_PORT", "19092")
SCHEMA_PORT       = os.environ.get("SCHEMA_PORT", "18081")
PLAYER_PASSWORD   = os.environ.get("PLAYER_PASSWORD", "camp2026")

# ── Lore drop (meta-track easter egg) ─────────────────────────────────────────
# Served at an unguessable path; the only pointer to it lives in a camp.broadcast
# message. Deliberately not referenced anywhere in the dashboard HTML.
# Single source of truth: lore.txt, shipped alongside app.py.
_LORE_TXT = (Path(__file__).resolve().parent / "lore.txt").read_text(encoding="utf-8")

# ── Shared state (single lock for consistency) ────────────────────────────────
_lock        = threading.Lock()
_state: dict[str, dict] = {}   # unit_id → latest record (rendered fields only)
_events: list[str] = []        # append-only JSON event log

# The dashboard renders selected fields only. Raw device messages carry extra
# metadata (e.g. WEATHER-STN-01's calibration_id) that is intentionally NOT
# forwarded to the browser — players must consume camp.iot.status from Kafka
# to see it.
_RENDER_FIELDS = (
    "unit", "ts", "status",
    "brightness", "water_temp_c", "soil_humidity", "temp_c", "state", "rssi",
)


def _process(record: dict) -> None:
    unit  = record.get("unit", "UNKNOWN")
    # Forward only the fields the UI renders — never the raw record.
    shown = {k: record[k] for k in _RENDER_FIELDS if k in record}
    ev    = json.dumps(shown)
    with _lock:
        _state[unit] = shown
        _events.append(ev)


def _kafka_worker() -> None:
    """Background daemon: consume camp.iot.status from offset 0, then stay live."""
    from kafka import KafkaConsumer  # type: ignore

    while True:
        try:
            consumer = KafkaConsumer(
                "camp.iot.status",
                bootstrap_servers=KAFKA_BOOTSTRAP,
                auto_offset_reset="earliest",
                enable_auto_commit=True,
                group_id="camp-dashboard",
                consumer_timeout_ms=3_000,
                value_deserializer=lambda v: json.loads(v.decode("utf-8", "replace")),
            )
            for msg in consumer:
                _process(msg.value)
            consumer.close()
        except Exception:
            pass
        time.sleep(4)


threading.Thread(target=_kafka_worker, daemon=True).start()

# ── Routes ────────────────────────────────────────────────────────────────────

DASHBOARD_HTML = """\
<!doctype html>
<html lang="fr">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Camp DCI — IoT Ops</title>
  <!-- Kafka broker  : {{ broker_host }}:{{ kafka_port }}                       -->
  <!-- Schema Registry: http://{{ broker_host }}:{{ schema_port }}              -->
  <!-- Topic         : camp.iot.status                                          -->
  <!-- Accès technicien: utilisateur=player  mot de passe={{ player_password }} -->
  <!-- Note: this dashboard renders selected fields only — raw messages contain -->
  <!--       additional device metadata not shown here.                         -->
  <style>
    :root {
      --bg:       #080e1a;
      --surface:  #0d1825;
      --surface2: #112030;
      --border:   #1e3d5f;
      --text:     #a8cce0;
      --bright:   #d4eaf7;
      --dim:      #4a6a88;
      --accent:   #00b4d8;
      --green:    #00e676;
      --yellow:   #ffc107;
      --red:      #ff5252;
      --blue:     #40c4ff;
      --orange:   #ff9800;
      --nano-bg:  rgba(255,160,0,.07);
      --nano-bd:  #5a3a10;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      background: var(--bg);
      color: var(--text);
      font-family: 'Courier New', 'Consolas', monospace;
      font-size: 13px;
      min-height: 100vh;
      display: flex;
      flex-direction: column;
    }

    /* ── Header ── */
    .hdr {
      background: var(--surface);
      border-bottom: 1px solid var(--border);
      padding: 10px 20px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      flex-wrap: wrap;
      gap: 8px;
      flex-shrink: 0;
    }
    .hdr-title { font-size: 1.05rem; color: var(--accent); letter-spacing: .05em; }
    .hdr-sub   { font-size: .72rem; color: var(--dim); margin-top: 2px; }
    .hdr-right { text-align: right; font-size: .72rem; color: var(--dim); }
    .hdr-right a { color: var(--accent); text-decoration: none; }
    .hdr-right a:hover { text-decoration: underline; }
    .live-badge {
      display: inline-flex; align-items: center; gap: 5px;
      background: rgba(0,230,118,.1);
      border: 1px solid rgba(0,230,118,.3);
      border-radius: 4px;
      padding: 2px 8px;
      font-size: .68rem;
      color: var(--green);
      margin-bottom: 4px;
    }

    /* ── Main ── */
    .main  { flex: 1 1 auto; display: flex; flex-direction: column; overflow: hidden; }
    .devs  { flex: 1 1 auto; overflow-y: auto; padding: 14px 16px; }
    .sec-label {
      font-size: .68rem; color: var(--dim);
      text-transform: uppercase; letter-spacing: .1em;
      margin-bottom: 10px;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fill, minmax(185px, 1fr));
      gap: 10px;
    }
    .no-devs {
      grid-column: 1 / -1;
      text-align: center;
      color: var(--dim);
      padding: 50px;
    }

    /* ── Device card ── */
    .card {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 11px 12px;
      transition: border-color .25s;
    }
    .card.nano { background: var(--nano-bg); border-color: var(--nano-bd); }
    .card:hover { border-color: var(--accent); }
    .card-top {
      display: flex;
      align-items: center;
      justify-content: space-between;
      margin-bottom: 7px;
    }
    .led-row { display: flex; align-items: center; gap: 6px; }
    .led {
      width: 9px; height: 9px; border-radius: 50%; flex-shrink: 0;
    }
    .g { background: var(--green);  box-shadow: 0 0 5px var(--green);  animation: p 2.0s ease-in-out infinite; }
    .y { background: var(--yellow); box-shadow: 0 0 5px var(--yellow); animation: p 0.9s ease-in-out infinite; }
    .r { background: var(--red);    box-shadow: 0 0 5px var(--red);    animation: p 0.4s ease-in-out infinite; }
    .b { background: var(--blue);   box-shadow: 0 0 5px var(--blue);   animation: p 2.5s ease-in-out infinite; }
    .o { background: var(--orange); box-shadow: 0 0 5px var(--orange); animation: p 0.7s ease-in-out infinite; }
    .d { background: var(--dim); }
    @keyframes p { 0%,100% { opacity: 1; } 50% { opacity: .2; } }

    .badge { font-size: .63rem; color: var(--dim); text-transform: uppercase; letter-spacing: .04em; }
    .icon  { font-size: 1.25rem; line-height: 1; }
    .unit-id { font-size: .77rem; color: var(--bright); font-weight: bold; word-break: break-all; margin-bottom: 3px; }
    .unit-id.nano { color: var(--orange); }
    .metric { font-size: .71rem; color: var(--dim); margin-top: 3px; }
    .metric span { color: var(--text); }
    .age { font-size: .63rem; color: var(--dim); margin-top: 6px; text-align: right; }

    /* ── Live feed ── */
    .feed {
      flex: 0 0 auto;
      border-top: 1px solid var(--border);
      background: var(--surface);
      max-height: 200px;
      display: flex;
      flex-direction: column;
      flex-shrink: 0;
    }
    .feed-hdr {
      padding: 5px 14px;
      font-size: .68rem;
      color: var(--dim);
      letter-spacing: .1em;
      text-transform: uppercase;
      border-bottom: 1px solid var(--border);
      display: flex;
      align-items: center;
      gap: 7px;
      flex-shrink: 0;
    }
    .feed-hdr code { font-size: .7rem; color: var(--accent); }
    .feed-body { overflow-y: auto; flex: 1 1 auto; }
    .row {
      padding: 2px 14px;
      font-size: .7rem;
      color: var(--dim);
      display: grid;
      grid-template-columns: 70px 155px 80px 1fr;
      gap: 8px;
      border-bottom: 1px solid rgba(30,61,95,.25);
      animation: fi .25s ease;
    }
    .row:hover { background: var(--surface2); }
    @keyframes fi { from { opacity: 0; transform: translateY(-3px); } to { opacity: 1; } }
    .ts    { color: #2a5a8a; }
    .uname { color: var(--text); }
    .uname.nano { color: var(--orange); }
    .sok   { color: var(--green); }
    .swarn { color: var(--yellow); }
    .serr  { color: var(--red); }
    .mval  { font-size: .67rem; }

    /* ── Live dot ── */
    .dot {
      display: inline-block;
      width: 6px; height: 6px; border-radius: 50%;
      background: var(--green);
      animation: blink 1.2s infinite;
    }
    @keyframes blink { 0%,100% { opacity: 1; } 50% { opacity: .15; } }
  </style>
</head>
<body>
  <header class="hdr">
    <div>
      <div class="hdr-title">🏕&nbsp;Camp DCI &mdash; Surveillance IoT</div>
      <div class="hdr-sub">Tableau de bord des équipements connectés</div>
    </div>
    <div class="hdr-right">
      <div class="live-badge"><span class="dot"></span>&nbsp;EN DIRECT</div>
      Kafka&nbsp;: <strong id="broker-addr">…</strong><br>
      Schema Registry&nbsp;: <a id="sr-link" href="#" target="_blank">…</a>
    </div>
  </header>

  <div class="main">
    <div class="devs">
      <div class="sec-label">
        Appareils connectés &mdash; <span id="cnt">0</span> détectés
      </div>
      <div class="grid" id="grid">
        <div class="no-devs" id="no-devs">
          Connexion au broker en cours&hellip;
        </div>
      </div>
    </div>

    <div class="feed">
      <div class="feed-hdr">
        <span class="dot" style="width:5px;height:5px;"></span>
        Flux en direct &mdash; topic&nbsp;: <code>camp.iot.status</code>
      </div>
      <div class="feed-body" id="feed-body"></div>
    </div>
  </div>

  <script>
    /* Connection info — visible in page source */
    const BROKER_HOST = "{{ broker_host }}";
    const KAFKA_PORT  = "{{ kafka_port }}";
    const SCHEMA_PORT = "{{ schema_port }}";

    document.getElementById('broker-addr').textContent =
      BROKER_HOST + ':' + KAFKA_PORT;
    const srUrl = 'http://' + BROKER_HOST + ':' + SCHEMA_PORT;
    const srEl  = document.getElementById('sr-link');
    srEl.textContent = srUrl;
    srEl.href = srUrl + '/subjects';

    /* ── Helpers ── */
    const ICONS = {
      'LAMP':        '💡',
      'POOL':        '🌊',
      'IRRIGATION':  '🚿',
      'WEATHER':     '📡',
      'ACCESS-GATE': '🔒',
      'NB-':         '⚠',
    };
    function getIcon(u) {
      for (const [pfx, ico] of Object.entries(ICONS))
        if (u.startsWith(pfx)) return ico;
      return '❓';
    }
    function isNano(u) { return u.startsWith('NB-'); }

    function ledClass(s) {
      switch (s) {
        case 'OK':       return 'g';
        case 'STANDBY':  return 'b';
        case 'LOW_BATT': return 'y';
        case 'OFFLINE':  return 'r';
        case 'ACTIVE':   return 'o';
        case 'ARMED':    return 'r';
        default:         return 'd';
      }
    }
    function statusClass(s) {
      if (['OK','STANDBY'].includes(s))              return 'sok';
      if (['ACTIVE','LOW_BATT','WARN'].includes(s))  return 'swarn';
      return 'serr';
    }
    function metric(r) {
      if (r.brightness    != null) return ['luminosité', r.brightness + '%'];
      if (r.water_temp_c  != null) return ['eau', r.water_temp_c + '°C'];
      if (r.soil_humidity != null) return ['humidité', r.soil_humidity + '%'];
      if (r.temp_c        != null) return ['temp', r.temp_c + '°C'];
      if (r.state         != null) return ['état', r.state];
      if (r.rssi          != null) return ['rssi', r.rssi + ' dBm'];
      return null;
    }
    function fmtTs(ts) {
      if (!ts) return '--:--:--';
      return new Date(ts * 1000).toLocaleTimeString('fr-CA', {hour12: false});
    }

    /* ── State ── */
    const devices = {};   // unit → { cardEl, ts }
    const grid    = document.getElementById('grid');
    const noDevs  = document.getElementById('no-devs');
    const cntEl   = document.getElementById('cnt');
    const feedBody= document.getElementById('feed-body');

    function ensureCard(unit) {
      if (devices[unit]) return devices[unit].cardEl;
      noDevs.style.display = 'none';
      const card = document.createElement('div');
      card.className = 'card' + (isNano(unit) ? ' nano' : '');
      card.innerHTML = `
        <div class="card-top">
          <div class="led-row">
            <div class="led d" id="led-${unit}"></div>
            <span class="badge" id="bdg-${unit}">—</span>
          </div>
          <div class="icon">${getIcon(unit)}</div>
        </div>
        <div class="unit-id${isNano(unit) ? ' nano' : ''}">${unit}</div>
        <div class="metric" id="mtr-${unit}"></div>
        <div class="age"    id="age-${unit}"></div>
      `;
      grid.appendChild(card);
      devices[unit] = { cardEl: card, ts: Date.now() };
      cntEl.textContent = Object.keys(devices).length;
      return card;
    }

    function updateCard(r) {
      const unit = r.unit || 'UNKNOWN';
      ensureCard(unit);
      devices[unit].ts = Date.now();

      const led  = document.getElementById('led-' + unit);
      const bdg  = document.getElementById('bdg-' + unit);
      const mtr  = document.getElementById('mtr-' + unit);
      const age  = document.getElementById('age-' + unit);
      const m    = metric(r);

      if (led) led.className = 'led ' + ledClass(r.status);
      if (bdg) bdg.textContent = r.status || '?';
      if (mtr && m) mtr.innerHTML = m[0] + ': <span>' + m[1] + '</span>';
      if (age) age.textContent = 'màj ' + fmtTs(r.ts);
    }

    function addFeedRow(r) {
      const unit = r.unit || 'UNKNOWN';
      const m    = metric(r);
      const nano = isNano(unit);
      const row  = document.createElement('div');
      row.className = 'row';
      row.innerHTML = `
        <span class="ts">${fmtTs(r.ts)}</span>
        <span class="uname${nano ? ' nano' : ''}">${unit}</span>
        <span class="${statusClass(r.status)}">${r.status || '?'}</span>
        <span class="mval">${m ? m[0] + ':' + m[1] : ''}</span>
      `;
      feedBody.prepend(row);
      while (feedBody.children.length > 35)
        feedBody.removeChild(feedBody.lastChild);
    }

    /* Age refresh */
    setInterval(() => {
      const now = Date.now();
      for (const [unit, d] of Object.entries(devices)) {
        const el = document.getElementById('age-' + unit);
        if (!el || !d.ts) continue;
        const s = Math.round((now - d.ts) / 1000);
        el.textContent = s < 60  ? 'màj il y a ' + s + 's'
                       : s < 3600 ? 'màj il y a ' + Math.round(s/60) + 'min'
                       :             'màj il y a ' + Math.round(s/3600) + 'h';
      }
    }, 5_000);

    /* ── SSE ── */
    const es = new EventSource('/events');
    es.addEventListener('device', e => {
      try {
        const r = JSON.parse(e.data);
        updateCard(r);
        addFeedRow(r);
      } catch (_) {}
    });
  </script>
</body>
</html>
"""


@app.route("/")
def index() -> str:
    return render_template_string(
        DASHBOARD_HTML,
        broker_host=EXTERNAL_HOST,
        kafka_port=KAFKA_PORT,
        schema_port=SCHEMA_PORT,
        player_password=PLAYER_PASSWORD,
    )


@app.route("/health")
def health():
    return {"ok": True}


@app.route("/assets/d6391ddfc7fb8be8e0962a3f48abc36e/2e4a57e510f005b14dae84721481540d/lore.txt")
def _lore() -> Response:
    return Response(_LORE_TXT, mimetype="text/plain; charset=utf-8")


@app.route("/events")
def events() -> Response:
    def generate() -> Generator[str, None, None]:
        # Atomically snapshot current state + cursor position so no event slips through
        with _lock:
            snap   = list(_state.values())
            cursor = len(_events)

        for r in snap:
            yield f"event: device\ndata: {json.dumps(r)}\n\n"

        while True:
            with _lock:
                batch = _events[cursor:]
            if batch:
                for ev in batch:
                    cursor += 1
                    yield f"event: device\ndata: {ev}\n\n"
            else:
                # Heartbeat — keeps the connection alive through proxies
                yield ": keep-alive\n\n"
            time.sleep(0.4)

    return Response(
        stream_with_context(generate()),
        content_type="text/event-stream",
        headers={"Cache-Control": "no-cache", "X-Accel-Buffering": "no"},
    )


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=8080, threaded=True)
