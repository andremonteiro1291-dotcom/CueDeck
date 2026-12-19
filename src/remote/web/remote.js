(() => {
  "use strict";

  const POLL_MS = 750;
  const OFFLINE_MS = 2500;
  const RECONNECT_MAX_MS = 5000;
  const GAIN_MIN = -60;
  const GAIN_MAX = 12;
  const GAIN_RATE_MS = 100;
  const WARN_SEC = [30, 10, 5];

  const icons = {
    play: "M6 4L20 12 6 20Z",
    pause: "M8 5V19M16 5V19",
    stop: "M5 5H19V19H5Z",
    list: "M3 5H21M3 12H21M3 19H21",
    mix: "M5 3V21M12 3V21M19 3V21M2 9H8M9 15H15M16 6H22",
    alert: "M12 3L22 20H2Z",
  };

  function svg(name, filled) {
    const el = document.createElementNS("http://www.w3.org/2000/svg", "svg");
    el.setAttribute("viewBox", "0 0 24 24");
    el.setAttribute("aria-hidden", "true");
    const p = document.createElementNS("http://www.w3.org/2000/svg", "path");
    p.setAttribute("d", icons[name]);
    if (filled || name === "play" || name === "stop" || name === "alert") {
      p.setAttribute("fill", "currentColor");
    } else {
      p.setAttribute("fill", "none");
      p.setAttribute("stroke", "currentColor");
      p.setAttribute("stroke-width", "2.3");
      p.setAttribute("stroke-linecap", "round");
      p.setAttribute("stroke-linejoin", "round");
    }
    el.appendChild(p);
    if (name === "alert") {
      const a = document.createElementNS("http://www.w3.org/2000/svg", "path");
      a.setAttribute("d", "M12 9v4M12 16v.2");
      a.setAttribute("fill", "none");
      a.setAttribute("stroke", "currentColor");
      a.setAttribute("stroke-width", "2.3");
      a.setAttribute("stroke-linecap", "round");
      el.appendChild(a);
    }
    return el;
  }

  function fmtSec(sec) {
    const n = Number(sec);
    if (!Number.isFinite(n) || n < 0) return "—";
    const s = Math.floor(n);
    const m = Math.floor(s / 60);
    const r = s % 60;
    return String(m).padStart(2, "0") + ":" + String(r).padStart(2, "0");
  }

  function clampGain(v) {
    if (!Number.isFinite(v)) return null;
    return Math.min(GAIN_MAX, Math.max(GAIN_MIN, v));
  }

  /** Aceita "−3,5" / "-3.5" / "+1" → número ou null. */
  function parseGainText(raw) {
    if (raw == null) return null;
    let t = String(raw).trim().replace(/\s+/g, "");
    t = t.replace(/,/g, ".").replace(/[−–—]/g, "-");
    t = t.replace(/dB$/i, "");
    if (t === "" || t === "-" || t === "+" || t === ".") return null;
    const n = Number(t);
    return Number.isFinite(n) ? n : null;
  }

  function uuid() {
    if (crypto && crypto.randomUUID) return crypto.randomUUID();
    return "c" + Date.now().toString(36) + Math.random().toString(36).slice(2, 10);
  }

  const state = {
    tab: 0,
    online: false,
    lastOkAt: 0,
    snap: null,
    catalog: [],
    catalogRevision: -1,
    localCueSel: null,
    goPending: false,
    lastGoAt: 0,
    uncertain: "",
    sessionId: null,
    pollTimer: null,
    pollAbort: null,
    pollGen: 0,
    reconnectMs: 750,
    gainUnlocked: false,
    gainGesture: Object.create(null),
    gainLastSent: Object.create(null),
    /** Rascunho de texto por bus enquanto o campo dB está focado. */
    gainTyped: Object.create(null),
    mixPage: 0,
    voiceClock: Object.create(null),
    listScroll: 0,
    reducedMotion: matchMedia("(prefers-reduced-motion: reduce)").matches,
  };

  const els = {
    app: document.getElementById("app"),
    main: document.getElementById("main"),
    conn: document.getElementById("connPill"),
    lost: document.getElementById("lostBanner"),
    project: document.getElementById("projectName"),
    mode: document.getElementById("modeBadge"),
    stopwatch: document.getElementById("stopwatch"),
    foot: document.getElementById("footStatus"),
    panic: document.getElementById("btnPanic"),
    tabsD: document.getElementById("tabsDesktop"),
    tabsM: document.getElementById("tabsMobile"),
  };

  function setOnline(ok) {
    state.online = ok;
    els.conn.textContent = ok ? "● Ligado" : "● Sem ligação";
    els.conn.classList.toggle("off", !ok);
    els.lost.hidden = ok;
    els.app.classList.toggle("offline", !ok);
  }

  function modeLabel(mode) {
    if (mode === "espetaculo") return "ESPETÁCULO";
    if (mode === "ensaio") return "ENSAIO";
    return "—";
  }

  function transitionLabel(t) {
    const v = String(t || "").toLowerCase();
    if (v === "manual" || v === "") return "GO manual";
    if (v === "autocontinue") return "Continue";
    if (v === "autofollow") return "Follow";
    if (v === "time") return "TIME";
    return t || "—";
  }

  function warnClass(remaining) {
    if (!Number.isFinite(remaining)) return "";
    if (remaining <= 5) return "warn";
    if (remaining <= 10) return "warn";
    if (remaining <= 30) return "warn";
    return "";
  }

  function effectiveVoiceTimes(v, now) {
    const id = v.instanceId || v.cueId || "";
    const clock = state.voiceClock[id];
    let elapsed = Number(v.elapsedSec);
    let remaining = Number(v.remainingSec);
    const duration = Number(v.durationSec);
    const playing = !!v.playing && !v.paused;
    if (playing && clock && state.online && !document.hidden) {
      const dt = (now - clock.at) / 1000;
      elapsed = clock.elapsed + dt;
      if (v.loop && Number.isFinite(duration) && duration > 0) {
        elapsed = elapsed % duration;
        remaining = duration - elapsed;
      } else if (Number.isFinite(remaining)) {
        remaining = Math.max(0, clock.remaining - dt);
        elapsed = Number.isFinite(duration) && duration > 0
          ? Math.min(duration, duration - remaining)
          : elapsed;
        if (remaining <= 0) {
          remaining = 0;
          if (Number.isFinite(duration)) elapsed = duration;
        }
      }
    }
    return { elapsed, remaining, duration };
  }

  function syncVoiceClocks(voices, now) {
    const next = Object.create(null);
    (voices || []).forEach((v) => {
      const id = v.instanceId || v.cueId || "";
      if (!id) return;
      if (v.playing && !v.paused && state.online) {
        next[id] = {
          at: now,
          elapsed: Number(v.elapsedSec) || 0,
          remaining: Number(v.remainingSec),
        };
      }
    });
    state.voiceClock = next;
  }

  async function apiGet(path) {
    const ctrl = new AbortController();
    const t = setTimeout(() => ctrl.abort(), 2000);
    try {
      const res = await fetch(path, { cache: "no-store", signal: ctrl.signal });
      return res;
    } finally {
      clearTimeout(t);
    }
  }

  async function postCommand(command, extra) {
    if (!state.online && command !== "panic") {
      state.uncertain = "Sem ligação — usa o PC.";
      render();
      return null;
    }
    const body = Object.assign({ command }, extra || {});
    if (!body.commandId) body.commandId = uuid();
    if (state.snap) {
      if (body.expectedStandbyId == null && state.snap.standby && state.snap.standby.id)
        body.expectedStandbyId = state.snap.standby.id;
      if (body.expectedStandbyRevision == null && state.snap.standbyRevision != null)
        body.expectedStandbyRevision = state.snap.standbyRevision;
    }
    try {
      const res = await fetch("api/command", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(body),
        cache: "no-store",
      });
      let data = {};
      try { data = await res.json(); } catch (_) {}
      if (!res.ok || data.ok === false) {
        state.uncertain = data.error || ("Erro " + res.status);
        await refreshNow();
        return data;
      }
      state.uncertain = "";
      await refreshNow();
      return data;
    } catch (e) {
      state.uncertain = "Resultado incerto — a consultar o estado…";
      setOnline(false);
      await refreshNow();
      return null;
    }
  }

  function buildTabs(host) {
    host.textContent = "";
    ["Operação", "Cues", "Mixer", "Pads"].forEach((label, i) => {
      const b = document.createElement("button");
      b.type = "button";
      b.className = state.tab === i ? "on" : "";
      b.appendChild(svg(["play", "list", "mix", "list"][i], i === 0));
      b.appendChild(document.createTextNode(label));
      b.addEventListener("click", () => {
        state.tab = i;
        render();
        window.scrollTo(0, 0);
      });
      host.appendChild(b);
    });
  }

  function renderPads(host) {
    const pads = (state.snap && Array.isArray(state.snap.pads)) ? state.snap.pads : [];
    const panel = document.createElement("section");
    panel.className = "panel pads-panel";
    const h = document.createElement("h3");
    h.textContent = "PADS";
    panel.appendChild(h);
    if (!pads.length) {
      const empty = document.createElement("p");
      empty.className = "muted";
      empty.textContent = "Sem pads nesta página.";
      panel.appendChild(empty);
      host.appendChild(panel);
      return;
    }
    const grid = document.createElement("div");
    grid.className = "pads-grid";
    pads.forEach((p) => {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "pad-btn" + (p.playing ? " playing" : "") + (p.hasMedia ? "" : " empty");
      btn.disabled = !state.online || !p.hasMedia;
      const num = document.createElement("span");
      num.className = "pad-num";
      num.textContent = String(p.number != null ? p.number : "—");
      const name = document.createElement("span");
      name.className = "pad-name";
      name.textContent = p.name || ("Pad " + num.textContent);
      btn.appendChild(num);
      btn.appendChild(name);
      const fire = () => {
        if (!state.online || !p.hasMedia) return;
        postCommand("trigger_pad", { padNumber: Number(p.number) || 0 });
      };
      btn.addEventListener("click", fire);
      btn.addEventListener("pointerdown", (ev) => {
        if (String(p.mode || "") !== "WhileHeld") return;
        ev.preventDefault();
        fire();
      });
      btn.addEventListener("pointerup", () => {
        if (String(p.mode || "") !== "WhileHeld") return;
        postCommand("release_pad", { padNumber: Number(p.number) || 0 });
      });
      btn.addEventListener("pointercancel", () => {
        if (String(p.mode || "") !== "WhileHeld") return;
        postCommand("release_pad", { padNumber: Number(p.number) || 0 });
      });
      grid.appendChild(btn);
    });
    panel.appendChild(grid);
    host.appendChild(panel);
  }

  function renderHeader() {
    const s = state.snap;
    els.project.textContent = (s && s.projectName) || "—";
    els.mode.textContent = modeLabel(s && s.mode);
    els.stopwatch.textContent = (s && s.showStopwatch) || "—";
    els.foot.textContent = state.online
      ? (s && s.status ? String(s.status) : "Ligado ao PC")
      : "Último estado · comandos bloqueados";
    buildTabs(els.tabsD);
    buildTabs(els.tabsM);
  }

  function renderNextCard(host) {
    const s = state.snap || {};
    const st = s.standby || {};
    const eligible = st.eligible !== false && !!st.id;
    const panel = document.createElement("section");
    panel.className = "panel next";

    const head = document.createElement("div");
    head.className = "row";
    const h3 = document.createElement("h3");
    h3.textContent = "PRÓXIMA · " + (st.number || "—");
    const dur = document.createElement("h3");
    dur.textContent = st.durationSec != null && Number.isFinite(Number(st.durationSec))
      ? fmtSec(st.durationSec) : "";
    head.appendChild(h3);
    head.appendChild(dur);

    const title = document.createElement("div");
    title.className = "next-title";
    title.textContent = st.name || (st.id ? "—" : "Fim da lista");

    const sub = document.createElement("div");
    sub.className = "next-sub";
    sub.textContent = transitionLabel(st.transition);

    const go = document.createElement("button");
    go.type = "button";
    go.className = "go";
    go.appendChild(svg("play", true));
    go.appendChild(document.createTextNode("GO"));
    go.disabled = !state.online || !eligible || state.goPending || !!s.panicked;
    go.addEventListener("click", onGoClick);

    panel.appendChild(head);
    panel.appendChild(title);
    panel.appendChild(sub);
    panel.appendChild(go);

    if (state.uncertain) {
      const u = document.createElement("p");
      u.className = "uncertain";
      u.textContent = state.uncertain;
      panel.appendChild(u);
    }
    host.appendChild(panel);
  }

  function onGoClick(ev) {
    ev.preventDefault();
    if (state.goPending) return;
    const now = performance.now();
    if (now - state.lastGoAt < 400) return;
    state.goPending = true;
    state.lastGoAt = now;
    render();
    postCommand("go", { commandId: uuid() }).finally(() => {
      state.goPending = false;
      render();
    });
  }

  function renderTransport(host) {
    const s = state.snap || {};
    const paused = !!s.generalPause;
    const row = document.createElement("div");
    row.className = "actions";

    const pause = document.createElement("button");
    pause.type = "button";
    pause.disabled = !state.online || !!s.panicked;
    pause.appendChild(svg(paused ? "play" : "pause"));
    pause.appendChild(document.createTextNode(paused ? "Retomar" : "Pausa geral"));
    pause.addEventListener("click", () => {
      postCommand(paused ? "resume" : "pause");
    });

    const stop = document.createElement("button");
    stop.type = "button";
    stop.disabled = !state.online;
    stop.appendChild(svg("stop", true));
    stop.appendChild(document.createTextNode("Parar tudo"));
    stop.addEventListener("click", () => postCommand("stop"));

    row.appendChild(pause);
    row.appendChild(stop);
    host.appendChild(row);
  }

  function renderVoices(host) {
    const s = state.snap || {};
    const voices = s.voices || [];
    const now = performance.now();
    const panel = document.createElement("section");
    panel.className = "panel";

    const head = document.createElement("div");
    head.className = "row voices-head";
    const h3 = document.createElement("h3");
    let title = "EM REPRODUÇÃO";
    if (!state.online) title = "ÚLTIMO ESTADO";
    else if (s.generalPause) title = "EM PAUSA";
    h3.textContent = title + " · " + voices.length;
    const hRight = document.createElement("h3");
    hRight.textContent = "RESTANTE";
    head.appendChild(h3);
    head.appendChild(hRight);
    panel.appendChild(head);

    const scroll = document.createElement("div");
    scroll.className = "voices-scroll";
    if (!voices.length) {
      const empty = document.createElement("div");
      empty.className = "empty";
      empty.textContent = "Nenhuma voz activa.";
      scroll.appendChild(empty);
    } else {
      voices.forEach((v) => {
        const times = effectiveVoiceTimes(v, now);
        const w = warnClass(times.remaining);
        const row = document.createElement("div");
        row.className = "voice";

        const top = document.createElement("div");
        top.className = "row";
        const name = document.createElement("strong");
        const num = document.createElement("span");
        num.className = "num";
        const label = String(v.label || "");
        const m = label.match(/^(\S+)\s+[—\-]\s+(.+)$/) || label.match(/^(\d+)\s+(.+)$/);
        if (m) {
          num.textContent = m[1];
          name.appendChild(num);
          name.appendChild(document.createTextNode(m[2]));
        } else {
          name.textContent = label || v.cueId || "—";
        }
        if (v.paused) {
          const tag = document.createElement("span");
          tag.className = "flag";
          tag.textContent = "PAUSA";
          name.appendChild(tag);
        }
        const rem = document.createElement("span");
        rem.className = "time" + (w ? " warn" : "");
        if (v.loop && !Number.isFinite(times.remaining)) {
          rem.textContent = "∞";
        } else if (v.loop && Number.isFinite(times.duration) && times.duration > 0) {
          rem.textContent = "∞ " + fmtSec(times.elapsed);
        } else {
          rem.textContent = "−" + fmtSec(times.remaining);
        }
        top.appendChild(name);
        top.appendChild(rem);

        const track = document.createElement("div");
        track.className = "track" + (w ? " warn" : "");
        const bar = document.createElement("div");
        let pct = 0;
        if (Number.isFinite(times.duration) && times.duration > 0 && Number.isFinite(times.elapsed))
          pct = Math.max(0, Math.min(100, (times.elapsed / times.duration) * 100));
        else if (Number.isFinite(v.progress))
          pct = Math.max(0, Math.min(100, Number(v.progress) * 100));
        bar.style.width = pct.toFixed(2) + "%";
        track.appendChild(bar);

        const sub = document.createElement("div");
        sub.className = "sub";
        const left = document.createElement("span");
        left.textContent = fmtSec(times.elapsed) + " decorrido";
        const right = document.createElement("span");
        right.textContent = v.loop ? "∞" : fmtSec(times.duration);
        sub.appendChild(left);
        sub.appendChild(right);

        row.appendChild(top);
        row.appendChild(track);
        row.appendChild(sub);
        scroll.appendChild(row);
      });
    }
    panel.appendChild(scroll);
    host.appendChild(panel);
  }

  function renderCueList(host, opts) {
    const s = state.snap || {};
    const standbyId = s.standby && s.standby.id;
    const playingIds = new Set((s.voices || []).map((v) => v.cueId).filter(Boolean));
    const cues = state.catalog.length ? state.catalog : (s.cues || []);

    const panel = document.createElement("section");
    panel.className = "panel list-panel";
    const head = document.createElement("div");
    head.className = "row";
    const h3 = document.createElement("h3");
    h3.textContent = "LISTA DE CUES";
    const count = document.createElement("h3");
    count.textContent = String(cues.length).padStart(2, "0");
    head.appendChild(h3);
    head.appendChild(count);
    panel.appendChild(head);

    if (opts && opts.withPrepare) {
      const tools = document.createElement("div");
      tools.className = "cue-toolbar";
      const prep = document.createElement("button");
      prep.type = "button";
      prep.textContent = "Preparar";
      prep.disabled = !state.online || !state.localCueSel;
      prep.addEventListener("click", () => {
        if (!state.localCueSel) return;
        postCommand("prepare_cue", { cueId: state.localCueSel });
      });
      const back = document.createElement("button");
      back.type = "button";
      back.textContent = "Voltar à próxima";
      back.addEventListener("click", () => {
        const el = panel.querySelector(".cue.standby");
        if (el) el.scrollIntoView({ block: "center", behavior: state.reducedMotion ? "auto" : "smooth" });
      });
      tools.appendChild(prep);
      tools.appendChild(back);
      panel.appendChild(tools);
    }

    const list = document.createElement("div");
    list.className = "cue-list";
    list.addEventListener("scroll", () => { state.listScroll = list.scrollTop; }, { passive: true });

    cues.forEach((c) => {
      const b = document.createElement("button");
      b.type = "button";
      b.className = "cue";
      if (c.id === standbyId) b.classList.add("standby");
      if (c.id === state.localCueSel) b.classList.add("local-sel");
      b.disabled = !state.online;

      const num = document.createElement("span");
      num.className = "num";
      num.textContent = c.number || "—";
      const name = document.createElement("span");
      name.className = "name";
      name.textContent = c.name || "—";
      b.appendChild(num);
      b.appendChild(name);

      if (c.id === standbyId) {
        const flag = document.createElement("span");
        flag.className = "flag";
        flag.textContent = "PRÓXIMA";
        b.appendChild(flag);
      } else if (playingIds.has(c.id)) {
        const ico = document.createElement("span");
        ico.className = "playing-ico";
        ico.appendChild(svg("play", true));
        b.appendChild(ico);
      }

      const dur = document.createElement("span");
      dur.className = "dur";
      dur.textContent = c.durationSec != null && Number.isFinite(Number(c.durationSec))
        ? fmtSec(c.durationSec) : "—";
      b.appendChild(dur);

      b.addEventListener("click", () => {
        // Toque só selecciona localmente — nunca GO.
        state.localCueSel = c.id;
        render();
      });
      list.appendChild(b);
    });

    panel.appendChild(list);
    host.appendChild(panel);
    requestAnimationFrame(() => { list.scrollTop = state.listScroll; });
  }

  function renderMixer(host) {
    const s = state.snap || {};
    const buses = s.buses || [];
    const perPage = window.matchMedia("(min-width: 851px)").matches ? 4 : 2;
    const pages = Math.max(1, Math.ceil(buses.length / perPage));
    if (state.mixPage >= pages) state.mixPage = pages - 1;
    const start = state.mixPage * perPage;
    const slice = buses.slice(start, start + perPage);

    const lock = document.createElement("button");
    lock.type = "button";
    lock.className = "mix-lock" + (state.gainUnlocked ? " unlocked" : "");
    lock.disabled = !state.online;
    lock.textContent = state.gainUnlocked
      ? "Ganho desbloqueado — altera o projecto"
      : "Desbloquear edição de ganho";
    lock.addEventListener("click", () => {
      state.gainUnlocked = !state.gainUnlocked;
      if (!state.gainUnlocked)
        Object.keys(state.gainTyped).forEach((k) => delete state.gainTyped[k]);
      render();
    });
    host.appendChild(lock);

    const hint = document.createElement("p");
    hint.className = "mix-hint";
    hint.textContent = "Mute apenas informativo. Sem VU. Limites −60 … +12 dB.";
    host.appendChild(hint);

    const grid = document.createElement("div");
    grid.className = "mix-grid";

    const marks = [6, 0, -6, -12, -18, -24, -30, -36, -42, -48, -54, -60];

    slice.forEach((bus) => {
      const strip = document.createElement("section");
      strip.className = "panel mix-strip";
      const title = document.createElement("b");
      title.textContent = bus.name || bus.id || "—";

      const row = document.createElement("div");
      row.className = "mix-fader-row";
      const scale = document.createElement("div");
      scale.className = "scale";
      marks.forEach((m) => {
        const sp = document.createElement("span");
        sp.textContent = String(m);
        scale.appendChild(sp);
      });

      const input = document.createElement("input");
      input.type = "range";
      input.min = String(GAIN_MIN);
      input.max = String(GAIN_MAX);
      input.step = "0.5";
      input.setAttribute("aria-label", (bus.name || bus.id || "Bus") + " ganho");
      const live = state.gainGesture[bus.id];
      const val = live != null ? live : (bus.gainDb != null ? Number(bus.gainDb) : 0);
      input.value = String(val);
      input.disabled = !state.online || !state.gainUnlocked;

      const dbRow = document.createElement("div");
      dbRow.className = "mix-db-row";
      const dbInput = document.createElement("input");
      dbInput.type = "text";
      dbInput.className = "mix-db-input";
      dbInput.inputMode = "decimal";
      dbInput.enterKeyHint = "done";
      dbInput.autocomplete = "off";
      dbInput.spellcheck = false;
      dbInput.setAttribute("aria-label", (bus.name || bus.id || "Bus") + " ganho em dB");
      dbInput.disabled = input.disabled;
      if (state.gainTyped[bus.id] != null)
        dbInput.value = state.gainTyped[bus.id];
      else
        dbInput.value = Number(val).toFixed(1);
      const dbUnit = document.createElement("span");
      dbUnit.className = "mix-db-unit";
      dbUnit.textContent = "dB";
      dbRow.appendChild(dbInput);
      dbRow.appendChild(dbUnit);

      const sendGain = (finalValue) => {
        const g = clampGain(finalValue);
        if (g == null) return;
        const now = performance.now();
        const last = state.gainLastSent[bus.id] || 0;
        if (now - last < GAIN_RATE_MS && state.gainGesture[bus.id] != null) {
          state.gainGesture[bus.id] = g;
          return;
        }
        state.gainLastSent[bus.id] = now;
        postCommand("set_gain", { busId: bus.id, gainDb: g });
      };

      const applyDbField = (commit) => {
        const parsed = parseGainText(dbInput.value);
        const g = clampGain(parsed);
        if (g == null) {
          if (commit) {
            delete state.gainTyped[bus.id];
            dbInput.value = Number(input.value).toFixed(1);
          }
          return;
        }
        input.value = String(g);
        dbInput.value = g.toFixed(1);
        delete state.gainTyped[bus.id];
        if (commit) sendGain(g);
      };

      input.addEventListener("pointerdown", () => {
        state.gainGesture[bus.id] = Number(input.value);
      });
      input.addEventListener("input", () => {
        const g = Number(input.value);
        state.gainGesture[bus.id] = g;
        if (state.gainTyped[bus.id] == null)
          dbInput.value = g.toFixed(1);
        const now = performance.now();
        const last = state.gainLastSent[bus.id] || 0;
        if (now - last >= GAIN_RATE_MS) {
          state.gainLastSent[bus.id] = now;
          postCommand("set_gain", { busId: bus.id, gainDb: g });
        }
      });
      input.addEventListener("change", () => {
        const g = Number(input.value);
        delete state.gainGesture[bus.id];
        sendGain(g);
      });
      input.addEventListener("pointerup", () => {
        if (state.gainGesture[bus.id] != null) {
          const g = state.gainGesture[bus.id];
          delete state.gainGesture[bus.id];
          sendGain(g);
        }
      });

      dbInput.addEventListener("focus", () => {
        state.gainTyped[bus.id] = dbInput.value;
      });
      dbInput.addEventListener("input", () => {
        state.gainTyped[bus.id] = dbInput.value;
      });
      dbInput.addEventListener("keydown", (ev) => {
        if (ev.key === "Enter") {
          ev.preventDefault();
          applyDbField(true);
          dbInput.blur();
        } else if (ev.key === "Escape") {
          ev.preventDefault();
          delete state.gainTyped[bus.id];
          dbInput.value = Number(input.value).toFixed(1);
          dbInput.blur();
        }
      });
      dbInput.addEventListener("blur", () => {
        applyDbField(true);
      });

      row.appendChild(scale);
      row.appendChild(input);

      const mute = document.createElement("span");
      mute.className = "mix-mute";
      mute.textContent = bus.muted ? "Mute (só leitura)" : "Activo";

      const fine = document.createElement("div");
      fine.className = "mix-fine";
      ["−", "+"].forEach((label, i) => {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.textContent = label;
        btn.disabled = input.disabled;
        btn.addEventListener("click", () => {
          const next = clampGain(Number(input.value) + (i === 0 ? -0.5 : 0.5));
          if (next == null) return;
          input.value = String(next);
          dbInput.value = next.toFixed(1);
          delete state.gainTyped[bus.id];
          sendGain(next);
        });
        fine.appendChild(btn);
      });

      strip.appendChild(title);
      strip.appendChild(row);
      strip.appendChild(dbRow);
      strip.appendChild(mute);
      strip.appendChild(fine);
      grid.appendChild(strip);
    });

    host.appendChild(grid);

    if (pages > 1) {
      const pager = document.createElement("div");
      pager.className = "mix-pager";
      const prev = document.createElement("button");
      prev.type = "button";
      prev.textContent = "Anterior";
      prev.disabled = state.mixPage <= 0;
      prev.addEventListener("click", () => { state.mixPage -= 1; render(); });
      const next = document.createElement("button");
      next.type = "button";
      next.textContent = "Seguinte";
      next.disabled = state.mixPage >= pages - 1;
      next.addEventListener("click", () => { state.mixPage += 1; render(); });
      pager.appendChild(prev);
      pager.appendChild(next);
      host.appendChild(pager);
    }
  }

  function render() {
    renderHeader();
    els.main.textContent = "";
    els.app.classList.toggle("tab-cues", state.tab === 1);

    if (state.tab === 0) {
      const grid = document.createElement("div");
      grid.className = "op-grid";
      const left = document.createElement("div");
      renderNextCard(left);
      renderTransport(left);
      renderVoices(left);
      grid.appendChild(left);
      renderCueList(grid, { withPrepare: false });
      els.main.appendChild(grid);
    } else if (state.tab === 1) {
      renderCueList(els.main, { withPrepare: true });
    } else if (state.tab === 2) {
      renderMixer(els.main);
    } else {
      renderPads(els.main);
    }

    els.panic.disabled = !state.online;
  }

  async function loadCatalogIfNeeded(snap) {
    const rev = snap.catalogRevision != null ? Number(snap.catalogRevision) : Number(snap.projectRevision);
    if (rev === state.catalogRevision && state.catalog.length) return;
    try {
      const res = await apiGet("api/cues?offset=0&limit=500");
      if (!res.ok) return;
      const data = await res.json();
      state.catalog = Array.isArray(data.cues) ? data.cues : [];
      state.catalogRevision = rev;
    } catch (_) {
      // Mantém catálogo anterior.
    }
  }

  async function refreshNow() {
    if (state.pollAbort) state.pollAbort.abort();
    const ctrl = new AbortController();
    state.pollAbort = ctrl;
    const gen = ++state.pollGen;
    try {
      const res = await fetch("api/state", { cache: "no-store", signal: ctrl.signal });
      if (gen !== state.pollGen) return;
      if (!res.ok) throw new Error("HTTP " + res.status);
      const snap = await res.json();
      if (state.sessionId && snap.sessionId && snap.sessionId !== state.sessionId) {
        state.uncertain = "Sessão alterada — reconciliação necessária.";
        state.gainUnlocked = false;
        Object.keys(state.gainGesture).forEach((k) => delete state.gainGesture[k]);
        Object.keys(state.gainTyped).forEach((k) => delete state.gainTyped[k]);
      }
      if (snap.sessionId) state.sessionId = snap.sessionId;
      state.snap = snap;
      state.lastOkAt = performance.now();
      state.reconnectMs = POLL_MS;
      setOnline(true);
      syncVoiceClocks(snap.voices, performance.now());
      await loadCatalogIfNeeded(snap);
      // Não reconstruir o Mixer enquanto se edita o campo dB (evita blur/commit a meio).
      if (Object.keys(state.gainTyped).length && state.tab === 2)
        renderHeader();
      else
        render();
      // tab 2 = Mixer (ganho tipado); Pads = 3.
    } catch (e) {
      if (ctrl.signal.aborted && gen !== state.pollGen) return;
      const age = performance.now() - state.lastOkAt;
      if (!state.lastOkAt || age >= OFFLINE_MS) {
        setOnline(false);
        Object.keys(state.gainGesture).forEach((k) => delete state.gainGesture[k]);
        Object.keys(state.gainTyped).forEach((k) => delete state.gainTyped[k]);
        render();
      }
    }
  }

  function schedulePoll() {
    clearTimeout(state.pollTimer);
    const delay = state.online ? POLL_MS : Math.min(RECONNECT_MAX_MS, state.reconnectMs || POLL_MS);
    state.pollTimer = setTimeout(async () => {
      await refreshNow();
      if (!state.online)
        state.reconnectMs = Math.min(RECONNECT_MAX_MS, (state.reconnectMs || POLL_MS) * 1.4);
      schedulePoll();
    }, delay);
  }

  els.panic.addEventListener("click", (ev) => {
    ev.preventDefault();
    postCommand("panic", { commandId: uuid() });
  });

  document.addEventListener("visibilitychange", () => {
    if (!document.hidden) refreshNow();
  });

  // Interpolação visual dos tempos sem spam a leitores de ecrã.
  setInterval(() => {
    if (!state.online || document.hidden || state.reducedMotion) return;
    if (state.tab !== 0) return;
    const voices = state.snap && state.snap.voices;
    if (!voices || !voices.length) return;
    const playing = voices.some((v) => v.playing && !v.paused);
    if (!playing) return;
    render();
  }, 250);

  setOnline(false);
  render();
  refreshNow().then(schedulePoll);

  // Wake Lock opcional só em contexto seguro (HTTPS).
  if (window.isSecureContext && "wakeLock" in navigator) {
    let sentinel = null;
    const request = async () => {
      try {
        if (document.visibilityState === "visible")
          sentinel = await navigator.wakeLock.request("screen");
      } catch (_) {}
    };
    request();
    document.addEventListener("visibilitychange", () => {
      if (document.visibilityState === "visible") request();
    });
  }
})();
