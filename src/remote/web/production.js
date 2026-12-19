(() => {
  "use strict";

  /** Polling curto: cues + cronómetro + mensagens sem F5. */
  const POLL_MS = 500;
  const OFFLINE_MS = 2500;
  /**
   * Página de produção: aviso visual começa ~10 s antes do fim.
   * Três fases (classes CSS ending-warn-30/10/5): âmbar → âmbar rápido → vermelho.
   */
  const WARN_SEC = { warn30: 10, warn10: 6, warn5: 3 };

  function fmtSec(sec) {
    const n = Number(sec);
    if (!Number.isFinite(n) || n < 0) return "—";
    const s = Math.floor(n);
    const m = Math.floor(s / 60);
    const h = Math.floor(m / 60);
    const mm = m % 60;
    const ss = s % 60;
    if (h > 0)
      return String(h) + ":" + String(mm).padStart(2, "0") + ":" + String(ss).padStart(2, "0");
    return String(mm).padStart(2, "0") + ":" + String(ss).padStart(2, "0");
  }

  function cueTitle(cue) {
    if (!cue || !cue.present) return "—";
    const num = cue.number ? String(cue.number) : "";
    const name = cue.name ? String(cue.name) : "";
    const type = cue.type ? String(cue.type) : "";
    const head = [num, name].filter(Boolean).join(" — ") || "—";
    return type ? head + " · " + type : head;
  }

  function nextEtaText(next) {
    if (!next || !next.present) return "Sem cue preparada";
    const mode = String(next.startsMode || "unknown");
    if (mode === "countdown" && Number.isFinite(Number(next.startsInSec)))
      return "Arranca em " + fmtSec(next.startsInSec);
    if (mode === "manual")
      return "Ao GO (manual)";
    return "Momento de entrada: —";
  }

  /**
   * Nível de aviso de fim — espelha remainingWarnLevel() do CueDeck:
   * só arma se o limiar for estritamente inferior à duração do clip;
   * pausa / loop / sem remaining → sem aviso.
   */
  function endingWarnLevel(current) {
    if (!current || !current.present || !current.playing || current.paused)
      return "";
    const remaining = Number(current.remainingSec);
    const duration = Number(current.durationSec);
    if (!Number.isFinite(remaining) || remaining < 0)
      return "";
    if (current.loop)
      return "";
    const armed = (thr) =>
      Number.isFinite(duration) && thr > 0 && thr < duration && remaining <= thr;
    if (armed(WARN_SEC.warn5)) return "ending-warn-5";
    if (armed(WARN_SEC.warn10)) return "ending-warn-10";
    if (armed(WARN_SEC.warn30)) return "ending-warn-30";
    return "";
  }

  function setEndingWarnClass(el, level) {
    if (!el) return;
    el.classList.remove("ending-warn", "ending-warn-30", "ending-warn-10", "ending-warn-5");
    if (!level) return;
    el.classList.add("ending-warn", level);
  }

  const els = {
    conn: document.getElementById("connPill"),
    project: document.getElementById("projectName"),
    mode: document.getElementById("modeBadge"),
    stopwatch: document.getElementById("stopwatch"),
    pageMessage: document.getElementById("pageMessage"),
    endingBanner: document.getElementById("endingWarnBanner"),
    cardCurrent: document.getElementById("cardCurrent"),
    currentLabel: document.getElementById("currentLabel"),
    currentTimes: document.getElementById("currentTimes"),
    nextLabel: document.getElementById("nextLabel"),
    nextEta: document.getElementById("nextEta"),
    cueCount: document.getElementById("cueCount"),
    cueList: document.getElementById("cueList"),
    foot: document.getElementById("footStatus"),
  };

  const state = {
    online: false,
    lastOkAt: 0,
    snap: null,
    prefsRevision: -1,
    pollAbort: null,
    pollTimer: null,
  };

  function setConn(ok, label) {
    state.online = ok;
    els.conn.textContent = ok ? "● Ligado" : "● Offline";
    els.conn.className = "conn " + (ok ? "ok" : "bad");
    if (label) els.foot.textContent = label;
  }

  function render() {
    const snap = state.snap;
    if (!snap) return;

    els.project.textContent = snap.projectName || "—";
    const mode = String(snap.mode || "");
    els.mode.textContent = mode === "espetaculo" ? "Espetáculo" : (mode === "ensaio" ? "Ensaio" : "—");
    const clockText = String(snap.showStopwatch || "").trim();
    const clockActive = !!snap.showStopwatchActive && clockText !== "";
    if (els.stopwatch) {
      els.stopwatch.textContent = clockActive ? clockText : "0:00";
      els.stopwatch.classList.toggle("is-live", clockActive);
      els.stopwatch.classList.toggle("is-idle", !clockActive);
    }

    const pageMsg = String(snap.pageMessage || "").trim();
    if (els.pageMessage) {
      if (pageMsg) {
        els.pageMessage.hidden = false;
        els.pageMessage.textContent = pageMsg;
      } else {
        els.pageMessage.hidden = true;
        els.pageMessage.textContent = "";
      }
    }

    const current = snap.current || {};
    const warnLevel = endingWarnLevel(current);
    setEndingWarnClass(els.cardCurrent, warnLevel);
    setEndingWarnClass(els.currentTimes, warnLevel);

    const endingMsg = String(snap.endingWarnMessage || "").trim()
      || "A terminar · próxima a seguir";
    if (els.endingBanner) {
      if (warnLevel) {
        els.endingBanner.hidden = false;
        els.endingBanner.textContent = endingMsg;
        setEndingWarnClass(els.endingBanner, warnLevel);
      } else {
        els.endingBanner.hidden = true;
        els.endingBanner.textContent = "";
        setEndingWarnClass(els.endingBanner, "");
      }
    }

    els.currentLabel.textContent = cueTitle(current);
    if (current.present) {
      const parts = [];
      if (current.playing || current.paused)
        parts.push((current.paused ? "Pausa · " : "") + fmtSec(current.elapsedSec) + " / " + fmtSec(current.durationSec));
      else if (Number.isFinite(Number(current.durationSec)))
        parts.push("Duração " + fmtSec(current.durationSec));
      if (Number.isFinite(Number(current.remainingSec)) && (current.playing || current.paused))
        parts.push("resta " + fmtSec(current.remainingSec));
      els.currentTimes.textContent = parts.join(" · ") || "—";
    } else {
      els.currentTimes.textContent = "Nenhuma cue a tocar";
    }

    const next = snap.next || {};
    els.nextLabel.textContent = cueTitle(next);
    els.nextEta.textContent = nextEtaText(next);
    els.nextEta.className = "cue-eta" + (next.startsMode === "countdown" ? " countdown" : "");

    const cues = Array.isArray(snap.cues) ? snap.cues : [];
    els.cueCount.textContent = "(" + (snap.totalCues != null ? snap.totalCues : cues.length) + ")";
    const currentId = current.present ? String(current.id || "") : "";
    const nextId = next.present ? String(next.id || "") : "";

    const frag = document.createDocumentFragment();
    cues.forEach((cue) => {
      const row = document.createElement("div");
      row.className = "cue-row";
      row.setAttribute("role", "listitem");
      const id = String(cue.id || "");
      if (id && id === currentId) {
        row.classList.add("is-current");
        setEndingWarnClass(row, warnLevel);
      }
      if (id && id === nextId) row.classList.add("is-next");
      if (cue.eligible === false) row.classList.add("is-disabled");

      const num = document.createElement("div");
      num.className = "cue-num";
      num.textContent = cue.number != null && String(cue.number) !== "" ? String(cue.number) : "—";

      const name = document.createElement("div");
      name.className = "cue-name";
      const type = cue.type ? " · " + String(cue.type) : "";
      name.textContent = (cue.name != null ? String(cue.name) : "—") + type;

      const dur = document.createElement("div");
      dur.className = "cue-dur";
      dur.textContent = fmtSec(cue.durationSec);

      row.appendChild(num);
      row.appendChild(name);
      row.appendChild(dur);
      frag.appendChild(row);
    });
    els.cueList.replaceChildren(frag);

    if (snap.panicked)
      els.foot.textContent = "Pânico activo";
    else if (snap.generalPause)
      els.foot.textContent = "Pausa geral";
    else if (snap.status)
      els.foot.textContent = String(snap.status);
    else
      els.foot.textContent = "Ao vivo";
  }

  async function poll() {
    if (state.pollAbort) state.pollAbort.abort();
    const ac = new AbortController();
    state.pollAbort = ac;
    try {
      const res = await fetch("/api/production", {
        method: "GET",
        cache: "no-store",
        signal: ac.signal,
        headers: { Accept: "application/json" },
      });
      if (!res.ok) throw new Error("HTTP " + res.status);
      const json = await res.json();
      state.snap = json;
      const prefRev = Number(json.prefsRevision);
      if (Number.isFinite(prefRev) && prefRev !== state.prefsRevision)
        state.prefsRevision = prefRev;
      state.lastOkAt = Date.now();
      setConn(true, "Ao vivo");
      render();
    } catch (err) {
      if (err && err.name === "AbortError") return;
      const stale = Date.now() - state.lastOkAt > OFFLINE_MS;
      if (stale) setConn(false, "Ligação perdida · a tentar…");
    }
  }

  function start() {
    poll();
    state.pollTimer = window.setInterval(poll, POLL_MS);
  }

  start();
})();
