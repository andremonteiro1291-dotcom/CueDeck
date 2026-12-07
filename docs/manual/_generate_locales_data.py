# -*- coding: utf-8 -*-
# Extended locale CONTENT — exec'd by _generate_locales.py

CONTENT["en-US"] = {
    "index": {
        "title": "CueDeck — User manual",
        "body": """    <header class="hero">
      <p class="hero-kicker">User manual</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Live audio operation for theatre, events, and concerts.
        This manual covers day-to-day show control—and grows as the product evolves.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Updatable</strong> · incremental sections</span>
        <span class="chip"><strong>en-US</strong> · operator guide</span>
        <span class="chip"><a href="sobre.html">About CueDeck</a></span>
      </div>
    </header>

    <nav class="toc" aria-label="Contents">
      <a href="01-arranque.html"><span class="icon">01</span><span class="title">Startup and projects</span><span class="blurb">Welcome screen, new, open, demo template</span></a>
      <a href="02-cues.html"><span class="icon">02</span><span class="title">Cues</span><span class="blurb">List, GO, inspector, reorder</span></a>
      <a href="03-pads.html"><span class="icon">03</span><span class="title">Pads</span><span class="blurb">Tactile firing across pages</span></a>
      <a href="04-mixer-vst3.html"><span class="icon">04</span><span class="title">Mixer and VST3</span><span class="blurb">Gain, mute/solo, inserts</span></a>
      <a href="05-biblioteca.html"><span class="icon">05</span><span class="title">Library</span><span class="blurb">Import, assign, drag to cues</span></a>
      <a href="06-configuracoes.html"><span class="icon">06</span><span class="title">Settings</span><span class="blurb">General, Audio, MIDI, Remote, Sync</span></a>
      <a href="07-saidas.html"><span class="icon">07</span><span class="title">Outputs / routing</span><span class="blurb">Patch master → device → channels</span></a>
      <a href="08-projecto-versoes.html"><span class="icon">08</span><span class="title">Save, package, versions</span><span class="blurb">Auto-save, history, media package</span></a>
      <a href="09-atualizacoes-idioma.html"><span class="icon">09</span><span class="title">Updates and languages</span><span class="blurb">GitHub Releases and i18n</span></a>
      <a href="sobre.html"><span class="icon">★</span><span class="title">About</span><span class="blurb">Version, license, links</span></a>
    </nav>

    <section class="card">
      <h2>Keeping this manual current</h2>
      <p>
        Each new feature should add (or extend) a section under
        <span class="kbd">docs/manual/&lt;locale&gt;/</span>. Keep the table of contents on this page.
        Shared styling lives in <span class="kbd">assets/manual.css</span>—the same file powers
        <a href="sobre.html">About</a>.
      </p>
      <div class="callout">
        Help → <strong>Operator manual</strong> opens this index.
        Help → <strong>About</strong> opens About with the same look and feel.
      </div>
    </section>

    <p class="footer-note">
      CueDeck · AGPLv3 · No hardware certification at this milestone.
      Additional technical reference: <span class="kbd">docs/manual-operador.md</span>.
    </p>""",
    },
    "sobre": {
        "title": "About CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Manual</a>
      <a href="https://github.com/andremonteiro1291-dotcom/CueDeck" rel="noopener">GitHub</a>
    </div>

    <header class="hero">
      <div class="about-logo" aria-hidden="true">CD</div>
      <p class="hero-kicker">Help · About</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Live audio for theatre, events, and concerts—built for fast rehearsal and reliable showtime.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>License</strong> AGPLv3</span>
        <span class="chip"><strong>Platform</strong> Windows</span>
        <span class="chip"><strong>Audio</strong> WASAPI · ASIO via host</span>
      </div>
    </header>

    <div class="about-grid">
      <section class="card">
        <h2>What it is</h2>
        <p>
          CueDeck is an audio cue host with a media library, pads, a mixer with VST3 inserts,
          output patching, and rehearsal tools (preflight, snapshots, auto-save, version history).
        </p>
        <h3>Principles</h3>
        <ul>
          <li><strong>Rehearsal</strong> — free editing, testing, and import.</li>
          <li><strong>Show</strong> — protected operation; structural edits locked.</li>
          <li><strong>.cuedeck project</strong> — single file (or folder with <span class="kbd">media/</span>).</li>
        </ul>
        <div class="actions">
          <a class="btn primary" href="index.html">Open manual</a>
          <a class="btn" href="09-atualizacoes-idioma.html">Updates and languages</a>
        </div>
      </section>

      <section class="card">
        <h2>At a glance</h2>
        <ul class="stat-list">
          <li><span>Product</span><strong>CueDeck</strong></li>
          <li><span>License</span><strong>AGPLv3</strong></li>
          <li><span>Repository</span><strong>GitHub / CueDeck</strong></li>
          <li><span>Base language</span><strong>pt-PT</strong></li>
          <li><span>i18n</span><strong>en · es · fr · de</strong></li>
        </ul>
        <div class="callout warn" style="margin-top:1rem">
          This software is <strong>not</strong> hardware certification and does not replace
          live-sound best practices (redundancy, sound check, limiters).
        </div>
      </section>
    </div>

    <section class="card">
      <h2>Useful links</h2>
      <ul>
        <li><a href="index.html">User manual</a> (this package)</li>
        <li><a href="https://github.com/andremonteiro1291-dotcom/CueDeck">Source code and releases</a></li>
        <li>Machine preferences: <span class="kbd">%APPDATA%\\CueDeck</span></li>
        <li>Extra language overrides: <span class="kbd">Documents\\CueDeck\\locales\\</span></li>
      </ul>
    </section>

    <p class="footer-note">
      Shared visual with the manual (<span class="kbd">assets/manual.css</span>).
      Update this page when product identity or messaging changes.
    </p>""",
    },
    "01-arranque.html": {
        "title": "01 · Startup — CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Contents</a>
      <a href="02-cues.html">Next: Cues →</a>
    </div>
    <h1 class="page-title">01 · Startup and projects</h1>
    <section class="card">
      <h2>Welcome screen</h2>
      <p>When you launch the app, the home panel offers:</p>
      <ul>
        <li><strong>Open recent</strong> — projects on this machine.</li>
        <li><strong>Open another project…</strong> — <span class="kbd">.cuedeck</span> file (or legacy JSON).</li>
        <li><strong>New project</strong> — empty, buses only.</li>
        <li><strong>Template (demo)</strong> — sample cues and media (no autoplay).</li>
      </ul>
    </section>
    <section class="card">
      <h2>First steps</h2>
      <ol>
        <li>Pick a project on the welcome screen.</li>
        <li>Open <strong>Settings → Audio</strong> and clear the preflight check.</li>
        <li>Confirm device and patch under <strong>Outputs</strong>.</li>
        <li>Save with <span class="kbd">Ctrl+S</span> or File → Save.</li>
      </ol>
      <div class="callout warn">
        If the previous session did not close cleanly, you will see a warning—the project
        does <strong>not</strong> resume audio automatically.
      </div>
    </section>
    <p class="footer-note">Update when the welcome flow or .cuedeck format changes.</p>""",
    },
    "02-cues.html": {
        "title": "02 · Cues — CueDeck",
        "body": """    <div class="page-nav">
      <a href="01-arranque.html">← Startup</a>
      <a href="index.html">Contents</a>
      <a href="03-pads.html">Pads →</a>
    </div>
    <h1 class="page-title">02 · Cues</h1>
    <section class="card">
      <h2>List and GO</h2>
      <ul>
        <li><strong>Click a row</strong> — select for editing (does not fire).</li>
        <li><strong>Arm GO</strong> or Enter — sets the next cue (standby).</li>
        <li><strong>GO / Space</strong> — fires the armed cue.</li>
        <li><strong>Play</strong> — fires the current selection directly.</li>
        <li><strong>New cue</strong> — types (Audio, Wait, Group, …).</li>
        <li>Drag in the list to reorder (blocked with filter active or in Show mode).</li>
      </ul>
      <p>Shortcuts: <span class="kbd">Ctrl+N</span> audio, <span class="kbd">F2</span> rename, <span class="kbd">Ctrl+F</span> filter.</p>
    </section>
    <section class="card">
      <h2>Inspector</h2>
      <p>Tabs <strong>General</strong>, <strong>Audio</strong>, <strong>Outputs</strong>, <strong>Notes</strong>.
      Fields commit on blur. Drag media from the Library into the inspector.</p>
    </section>
    <p class="footer-note">Update when new cue types or list gestures ship.</p>""",
    },
    "03-pads.html": {
        "title": "03 · Pads — CueDeck",
        "body": """    <div class="page-nav">
      <a href="02-cues.html">← Cues</a>
      <a href="index.html">Contents</a>
      <a href="04-mixer-vst3.html">Mixer →</a>
    </div>
    <h1 class="page-title">03 · Pads</h1>
    <section class="card">
      <h2>Tactile firing</h2>
      <p>Page-based pad grid for effects and one-shots. The <strong>Now playing</strong> panel lists
      active instances (including paused).</p>
      <div class="callout">View shortcut: <span class="kbd">Ctrl+2</span>.</div>
    </section>
    <p class="footer-note">Expand with pages, colors, and MIDI Learn when the UI stabilizes.</p>""",
    },
    "04-mixer-vst3.html": {
        "title": "04 · Mixer and VST3 — CueDeck",
        "body": """    <div class="page-nav">
      <a href="03-pads.html">← Pads</a>
      <a href="index.html">Contents</a>
      <a href="05-biblioteca.html">Library →</a>
    </div>
    <h1 class="page-title">04 · Mixer and VST3</h1>
    <section class="card">
      <h2>Gain and buses</h2>
      <p>The mixer controls master gain, mute, and solo. In Show mode the engine is source of truth;
      JSON syncs when you leave the mode.</p>
    </section>
    <section class="card">
      <h2>VST3 inserts</h2>
      <ul>
        <li>Select a master, add a module, open the edit controller.</li>
        <li>Scans standard Windows VST3 folders.</li>
        <li>Sample rate and devices live under <strong>Settings → Audio</strong>—not in the Mixer.</li>
      </ul>
      <div class="callout warn">Missing plugins may disable that insert until the path is restored.</div>
    </section>
    <p class="footer-note">Update with project presets and missing-plugin policy.</p>""",
    },
    "05-biblioteca.html": {
        "title": "05 · Library — CueDeck",
        "body": """    <div class="page-nav">
      <a href="04-mixer-vst3.html">← Mixer</a>
      <a href="index.html">Contents</a>
      <a href="06-configuracoes.html">Settings →</a>
    </div>
    <h1 class="page-title">05 · Library</h1>
    <section class="card">
      <h2>Import and assign</h2>
      <ul>
        <li><strong>Import audio…</strong> — multiple files; Explorer drag-and-drop works too.</li>
        <li><strong>New Audio cue</strong> — creates a cue with the selected file.</li>
        <li><strong>Assign to cue</strong> — binds file to active cue (creates cue if none).</li>
        <li>Drag a library item onto a cue row to assign media.</li>
      </ul>
      <div class="callout">Dedicated view: <span class="kbd">Ctrl+6</span>. Side panel in Cues view via Panels.</div>
    </section>
    <p class="footer-note">Update with fixed media/ folders and relink missing files.</p>""",
    },
    "06-configuracoes.html": {
        "title": "06 · Settings — CueDeck",
        "body": """    <div class="page-nav">
      <a href="05-biblioteca.html">← Library</a>
      <a href="index.html">Contents</a>
      <a href="07-saidas.html">Outputs →</a>
    </div>
    <h1 class="page-title">06 · Settings</h1>
    <section class="card">
      <h2>Five tabs</h2>
      <ul>
        <li><strong>General</strong> — project name, recents, exports, auto-save, snapshots, <em>interface language</em>.</li>
        <li><strong>Audio</strong> — sample rate, buffer, devices (up to 4), embedded patch, preflight, master record.</li>
        <li><strong>MIDI</strong> — input/output, Learn, clock.</li>
        <li><strong>Remote</strong> — HTTP server, QR, clients.</li>
        <li><strong>Sync</strong> — timecode / policies (cosmetic per milestone).</li>
      </ul>
      <div class="callout">
        Heavy tabs (Audio / Remote) show “Loading…” first, then enumerate devices or render QR—so the UI stays responsive.
      </div>
    </section>
    <p class="footer-note">Update when a tab gains new sections.</p>""",
    },
    "07-saidas.html": {
        "title": "07 · Outputs — CueDeck",
        "body": """    <div class="page-nav">
      <a href="06-configuracoes.html">← Settings</a>
      <a href="index.html">Contents</a>
      <a href="08-projecto-versoes.html">Project →</a>
    </div>
    <h1 class="page-title">07 · Outputs / routing</h1>
    <section class="card">
      <h2>Patch</h2>
      <p>In <strong>Settings → Audio</strong> (or the Outputs shortcut), set
      master → device → L/R channels and click <strong>Apply output</strong>.</p>
      <ul>
        <li>Devices are configured in Settings → Audio.</li>
        <li>Channels start at 1.</li>
        <li>No silent fallback for a missing endpoint—preflight warns you.</li>
      </ul>
      <div class="callout warn">Changing channels may restart the device and interrupt audio in Rehearsal.</div>
    </section>
    <p class="footer-note">Update with satellite slots and per-device channel names.</p>""",
    },
    "08-projecto-versoes.html": {
        "title": "08 · Project and versions — CueDeck",
        "body": """    <div class="page-nav">
      <a href="07-saidas.html">← Outputs</a>
      <a href="index.html">Contents</a>
      <a href="09-atualizacoes-idioma.html">Updates →</a>
    </div>
    <h1 class="page-title">08 · Save, package, and versions</h1>
    <section class="card">
      <h2>Save</h2>
      <ul>
        <li><strong>Save</strong> — .cuedeck file (does not copy media).</li>
        <li><strong>Save project with library…</strong> — folder with <span class="kbd">media/</span>; optional ZIP.</li>
        <li><strong>Auto-save</strong> — Settings → General (off by default).</li>
        <li><strong>Version history</strong> — up to 10 FIFO entries in the File menu.</li>
      </ul>
    </section>
    <section class="card">
      <h2>Missing media</h2>
      <p>On open, CueDeck may prompt to locate files one by one and stores new paths in the project.</p>
    </section>
    <p class="footer-note">Update with machine preference export/import.</p>""",
    },
    "09-atualizacoes-idioma.html": {
        "title": "09 · Updates and languages — CueDeck",
        "body": """    <div class="page-nav">
      <a href="08-projecto-versoes.html">← Project</a>
      <a href="index.html">Contents</a>
      <a href="sobre.html">About →</a>
    </div>
    <h1 class="page-title">09 · Updates and languages</h1>
    <section class="card">
      <h2>Check for updates</h2>
      <p>Help → <strong>Check for updates…</strong> queries GitHub Releases:</p>
      <ul>
        <li>Up to date → “latest version” message.</li>
        <li>Newer release → prompt to update (or open GitHub).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Interface language</h2>
      <p>Under <strong>Settings → General → Interface language</strong>:</p>
      <ul>
        <li><strong>pt-PT</strong> (base), <strong>en-US</strong>, <strong>es-ES</strong>, <strong>fr-FR</strong>, <strong>de-DE</strong>.</li>
        <li>Stored on this machine (<span class="kbd">app-preferences.json</span>), not in the .cuedeck.</li>
        <li>Overrides: place UTF-8 JSON in <span class="kbd">Documents\\CueDeck\\locales\\</span>.</li>
      </ul>
      <div class="callout">Technical detail: <span class="kbd">docs/i18n.md</span>. HTML manual: <span class="kbd">docs/manual/&lt;locale&gt;/</span>.</div>
    </section>
    <p class="footer-note">Update when new language codes or release channels appear.</p>""",
    },
}

CONTENT["es-ES"] = {
    "index": {
        "title": "CueDeck — Manual de usuario",
        "body": """    <header class="hero">
      <p class="hero-kicker">Manual de usuario</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Operación de audio en vivo para teatro, eventos y música.
        Este manual cubre el trabajo diario del operador y crece con el producto.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Actualizable</strong> · secciones incrementales</span>
        <span class="chip"><strong>es-ES</strong> · guía del operador</span>
        <span class="chip"><a href="sobre.html">Acerca de CueDeck</a></span>
      </div>
    </header>

    <nav class="toc" aria-label="Índice">
      <a href="01-arranque.html"><span class="icon">01</span><span class="title">Inicio y proyectos</span><span class="blurb">Bienvenida, nuevo, abrir, plantilla demo</span></a>
      <a href="02-cues.html"><span class="icon">02</span><span class="title">Cues</span><span class="blurb">Lista, GO, inspector, reordenar</span></a>
      <a href="03-pads.html"><span class="icon">03</span><span class="title">Pads</span><span class="blurb">Disparo táctil por páginas</span></a>
      <a href="04-mixer-vst3.html"><span class="icon">04</span><span class="title">Mezclador y VST3</span><span class="blurb">Ganancia, mute/solo, inserts</span></a>
      <a href="05-biblioteca.html"><span class="icon">05</span><span class="title">Biblioteca</span><span class="blurb">Importar, asignar, arrastrar a cues</span></a>
      <a href="06-configuracoes.html"><span class="icon">06</span><span class="title">Configuración</span><span class="blurb">General, Audio, MIDI, Remoto, Sync</span></a>
      <a href="07-saidas.html"><span class="icon">07</span><span class="title">Salidas / routing</span><span class="blurb">Patch master → dispositivo → canales</span></a>
      <a href="08-projecto-versoes.html"><span class="icon">08</span><span class="title">Guardar, paquete y versiones</span><span class="blurb">Auto-guardado, historial, media</span></a>
      <a href="09-atualizacoes-idioma.html"><span class="icon">09</span><span class="title">Actualizaciones e idiomas</span><span class="blurb">GitHub Releases e i18n</span></a>
      <a href="sobre.html"><span class="icon">★</span><span class="title">Acerca de</span><span class="blurb">Versión, licencia, enlaces</span></a>
    </nav>

    <section class="card">
      <h2>Mantener este manual</h2>
      <p>
        Cada función nueva debe añadir (o ampliar) una sección en
        <span class="kbd">docs/manual/&lt;locale&gt;/</span>. Mantenga el índice en esta página.
        El estilo compartido está en <span class="kbd">assets/manual.css</span>—el mismo archivo alimenta
        <a href="sobre.html">Acerca de</a>.
      </p>
      <div class="callout">
        Ayuda → <strong>Manual del operador</strong> abre este índice.
        Ayuda → <strong>Acerca de</strong> abre la misma apariencia.
      </div>
    </section>

    <p class="footer-note">
      CueDeck · AGPLv3 · Sin certificación de hardware en este hito.
      Referencia técnica: <span class="kbd">docs/manual-operador.md</span>.
    </p>""",
    },
    "sobre": {
        "title": "Acerca de CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Manual</a>
      <a href="https://github.com/andremonteiro1291-dotcom/CueDeck" rel="noopener">GitHub</a>
    </div>

    <header class="hero">
      <div class="about-logo" aria-hidden="true">CD</div>
      <p class="hero-kicker">Ayuda · Acerca de</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Audio en vivo para teatro, eventos y conciertos—pensado para ensayo rápido y función fiable.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Licencia</strong> AGPLv3</span>
        <span class="chip"><strong>Plataforma</strong> Windows</span>
        <span class="chip"><strong>Audio</strong> WASAPI · ASIO vía host</span>
      </div>
    </header>

    <div class="about-grid">
      <section class="card">
        <h2>Qué es</h2>
        <p>
          CueDeck es un host de cues de audio con biblioteca de medios, pads,
          mezclador con inserts VST3, parcheo de salidas y herramientas de ensayo
          (preflight, snapshots, auto-guardado, historial de versiones).
        </p>
        <h3>Principios</h3>
        <ul>
          <li><strong>Ensayo</strong> — edición libre, pruebas e importación.</li>
          <li><strong>Función</strong> — operación protegida; cambios estructurales bloqueados.</li>
          <li><strong>Proyecto .cuedeck</strong> — un archivo (o carpeta con <span class="kbd">media/</span>).</li>
        </ul>
        <div class="actions">
          <a class="btn primary" href="index.html">Abrir manual</a>
          <a class="btn" href="09-atualizacoes-idioma.html">Actualizaciones e idiomas</a>
        </div>
      </section>

      <section class="card">
        <h2>Ficha</h2>
        <ul class="stat-list">
          <li><span>Producto</span><strong>CueDeck</strong></li>
          <li><span>Licencia</span><strong>AGPLv3</strong></li>
          <li><span>Repositorio</span><strong>GitHub / CueDeck</strong></li>
          <li><span>Idioma base</span><strong>pt-PT</strong></li>
          <li><span>i18n</span><strong>en · es · fr · de</strong></li>
        </ul>
        <div class="callout warn" style="margin-top:1rem">
          Este software <strong>no</strong> certifica hardware ni sustituye buenas prácticas
          de sonido en vivo (redundancia, soundcheck, limitadores).
        </div>
      </section>
    </div>

    <section class="card">
      <h2>Enlaces útiles</h2>
      <ul>
        <li><a href="index.html">Manual de usuario</a> (este paquete)</li>
        <li><a href="https://github.com/andremonteiro1291-dotcom/CueDeck">Código y releases</a></li>
        <li>Preferencias de la máquina: <span class="kbd">%APPDATA%\\CueDeck</span></li>
        <li>Idiomas extra: <span class="kbd">Documentos\\CueDeck\\locales\\</span></li>
      </ul>
    </section>

    <p class="footer-note">
      Visual compartido con el manual (<span class="kbd">assets/manual.css</span>).
      Actualice cuando cambie la identidad del producto.
    </p>""",
    },
    "01-arranque.html": {
        "title": "01 · Inicio — CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Índice</a>
      <a href="02-cues.html">Siguiente: Cues →</a>
    </div>
    <h1 class="page-title">01 · Inicio y proyectos</h1>
    <section class="card">
      <h2>Pantalla de bienvenida</h2>
      <p>Al abrir la aplicación aparece el panel inicial:</p>
      <ul>
        <li><strong>Abrir reciente</strong> — proyectos en esta máquina.</li>
        <li><strong>Abrir otro proyecto…</strong> — archivo <span class="kbd">.cuedeck</span> (o JSON legado).</li>
        <li><strong>Nuevo proyecto</strong> — vacío, solo buses.</li>
        <li><strong>Plantilla (demo)</strong> — cues y medios de ejemplo (sin autoplay).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Primeros pasos</h2>
      <ol>
        <li>Elija un proyecto en la bienvenida.</li>
        <li>Abra <strong>Configuración → Audio</strong> y corrija el preflight.</li>
        <li>Confirme dispositivo y parche en <strong>Salidas</strong>.</li>
        <li>Guarde con <span class="kbd">Ctrl+S</span> o Archivo → Guardar.</li>
      </ol>
      <div class="callout warn">
        Si la sesión anterior no cerró bien, verá un aviso—el proyecto
        <strong>no</strong> reanuda el audio automáticamente.
      </div>
    </section>
    <p class="footer-note">Actualizar cuando cambie el flujo de bienvenida o el formato .cuedeck.</p>""",
    },
    "02-cues.html": {
        "title": "02 · Cues — CueDeck",
        "body": """    <div class="page-nav">
      <a href="01-arranque.html">← Inicio</a>
      <a href="index.html">Índice</a>
      <a href="03-pads.html">Pads →</a>
    </div>
    <h1 class="page-title">02 · Cues</h1>
    <section class="card">
      <h2>Lista y GO</h2>
      <ul>
        <li><strong>Clic en una fila</strong> — selecciona para editar (no dispara).</li>
        <li><strong>Preparar GO</strong> o Intro — define la siguiente cue (standby).</li>
        <li><strong>GO / Espacio</strong> — dispara la cue preparada.</li>
        <li><strong>Reproducir</strong> — dispara la selección directamente.</li>
        <li><strong>Nueva cue</strong> — tipos (Audio, Espera, Grupo, …).</li>
        <li>Arrastrar en la lista reordena (bloqueado con filtro o en Función).</li>
      </ul>
      <p>Atajos: <span class="kbd">Ctrl+N</span> audio, <span class="kbd">F2</span> renombrar, <span class="kbd">Ctrl+F</span> filtro.</p>
    </section>
    <section class="card">
      <h2>Inspector</h2>
      <p>Pestañas <strong>General</strong>, <strong>Audio</strong>, <strong>Salidas</strong>, <strong>Notas</strong>.
      Los campos se confirman al perder el foco. Arrastre medios de la Biblioteca al inspector.</p>
    </section>
    <p class="footer-note">Actualizar con nuevos tipos de cue o gestos de lista.</p>""",
    },
    "03-pads.html": {
        "title": "03 · Pads — CueDeck",
        "body": """    <div class="page-nav">
      <a href="02-cues.html">← Cues</a>
      <a href="index.html">Índice</a>
      <a href="04-mixer-vst3.html">Mezclador →</a>
    </div>
    <h1 class="page-title">03 · Pads</h1>
    <section class="card">
      <h2>Disparo táctil</h2>
      <p>Cuadrícula de pads por páginas para efectos y one-shots. El panel
      <strong>En reproducción</strong> muestra instancias activas (incluidas pausadas).</p>
      <div class="callout">Atajo de vista: <span class="kbd">Ctrl+2</span>.</div>
    </section>
    <p class="footer-note">Ampliar con páginas, colores y MIDI Learn cuando la UI se estabilice.</p>""",
    },
    "04-mixer-vst3.html": {
        "title": "04 · Mezclador y VST3 — CueDeck",
        "body": """    <div class="page-nav">
      <a href="03-pads.html">← Pads</a>
      <a href="index.html">Índice</a>
      <a href="05-biblioteca.html">Biblioteca →</a>
    </div>
    <h1 class="page-title">04 · Mezclador y VST3</h1>
    <section class="card">
      <h2>Ganancia y buses</h2>
      <p>El mezclador controla ganancia, mute y solo de los masters. En Función el motor es la fuente de verdad;
      el JSON se sincroniza al salir del modo.</p>
    </section>
    <section class="card">
      <h2>Inserts VST3</h2>
      <ul>
        <li>Seleccione un master, añada un módulo y abra el controlador de edición.</li>
        <li>Busca en las carpetas VST3 estándar de Windows.</li>
        <li>Sample rate y dispositivos están en <strong>Configuración → Audio</strong>—no en el Mezclador.</li>
      </ul>
      <div class="callout warn">Plugins ausentes pueden desactivar ese insert hasta restaurar la ruta.</div>
    </section>
    <p class="footer-note">Actualizar con presets en el proyecto y política de plugins faltantes.</p>""",
    },
    "05-biblioteca.html": {
        "title": "05 · Biblioteca — CueDeck",
        "body": """    <div class="page-nav">
      <a href="04-mixer-vst3.html">← Mezclador</a>
      <a href="index.html">Índice</a>
      <a href="06-configuracoes.html">Configuración →</a>
    </div>
    <h1 class="page-title">05 · Biblioteca</h1>
    <section class="card">
      <h2>Importar y usar</h2>
      <ul>
        <li><strong>Importar audio…</strong> — varios archivos; también arrastre desde el Explorador.</li>
        <li><strong>Nueva cue Audio</strong> — crea cue con el archivo seleccionado.</li>
        <li><strong>Asignar a cue</strong> — enlaza el archivo a la cue activa (crea cue si no hay).</li>
        <li>Arrastre un elemento a una fila de cue para asignar el medio.</li>
      </ul>
      <div class="callout">Vista dedicada: <span class="kbd">Ctrl+6</span>. Panel lateral en Cues vía Paneles.</div>
    </section>
    <p class="footer-note">Actualizar con carpetas media/ fijas y reenlazar archivos faltantes.</p>""",
    },
    "06-configuracoes.html": {
        "title": "06 · Configuración — CueDeck",
        "body": """    <div class="page-nav">
      <a href="05-biblioteca.html">← Biblioteca</a>
      <a href="index.html">Índice</a>
      <a href="07-saidas.html">Salidas →</a>
    </div>
    <h1 class="page-title">06 · Configuración</h1>
    <section class="card">
      <h2>Cinco pestañas</h2>
      <ul>
        <li><strong>General</strong> — nombre del proyecto, recientes, exportaciones, auto-guardado, snapshots, <em>idioma de la interfaz</em>.</li>
        <li><strong>Audio</strong> — sample rate, buffer, dispositivos (hasta 4), parche integrado, preflight, grabación master.</li>
        <li><strong>MIDI</strong> — entrada/salida, Learn, clock.</li>
        <li><strong>Remoto</strong> — servidor HTTP, QR, clientes.</li>
        <li><strong>Sync</strong> — timecode / políticas (cosmético según hito).</li>
      </ul>
      <div class="callout">
        Las pestañas pesadas (Audio / Remoto) muestran «Cargando…» antes de enumerar dispositivos o generar QR.
      </div>
    </section>
    <p class="footer-note">Actualizar cuando una pestaña gane nuevas secciones.</p>""",
    },
    "07-saidas.html": {
        "title": "07 · Salidas — CueDeck",
        "body": """    <div class="page-nav">
      <a href="06-configuracoes.html">← Configuración</a>
      <a href="index.html">Índice</a>
      <a href="08-projecto-versoes.html">Proyecto →</a>
    </div>
    <h1 class="page-title">07 · Salidas / routing</h1>
    <section class="card">
      <h2>Parche</h2>
      <p>En <strong>Configuración → Audio</strong> (o atajo Salidas) configure
      master → dispositivo → canales I/D y pulse <strong>Aplicar salida</strong>.</p>
      <ul>
        <li>Los dispositivos se abren en Configuración → Audio.</li>
        <li>Los canales empiezan en 1.</li>
        <li>Sin fallback silencioso si falta un endpoint—el preflight avisa.</li>
      </ul>
      <div class="callout warn">Cambiar canales puede reiniciar el dispositivo e interrumpir audio en Ensayo.</div>
    </section>
    <p class="footer-note">Actualizar con slots satélite y nombres de canal por dispositivo.</p>""",
    },
    "08-projecto-versoes.html": {
        "title": "08 · Proyecto y versiones — CueDeck",
        "body": """    <div class="page-nav">
      <a href="07-saidas.html">← Salidas</a>
      <a href="index.html">Índice</a>
      <a href="09-atualizacoes-idioma.html">Actualizaciones →</a>
    </div>
    <h1 class="page-title">08 · Guardar, paquete y versiones</h1>
    <section class="card">
      <h2>Guardar</h2>
      <ul>
        <li><strong>Guardar</strong> — archivo .cuedeck (sin copiar medios).</li>
        <li><strong>Guardar proyecto con biblioteca…</strong> — carpeta con <span class="kbd">media/</span>; ZIP opcional.</li>
        <li><strong>Auto-guardado</strong> — Configuración → General (desactivado por defecto).</li>
        <li><strong>Historial de versiones</strong> — hasta 10 entradas FIFO en el menú Archivo.</li>
      </ul>
    </section>
    <section class="card">
      <h2>Medios faltantes</h2>
      <p>Al abrir, CueDeck puede pedir localizar archivos uno a uno y guarda las nuevas rutas en el proyecto.</p>
    </section>
    <p class="footer-note">Actualizar con exportación/importación de preferencias de máquina.</p>""",
    },
    "09-atualizacoes-idioma.html": {
        "title": "09 · Actualizaciones e idiomas — CueDeck",
        "body": """    <div class="page-nav">
      <a href="08-projecto-versoes.html">← Proyecto</a>
      <a href="index.html">Índice</a>
      <a href="sobre.html">Acerca de →</a>
    </div>
    <h1 class="page-title">09 · Actualizaciones e idiomas</h1>
    <section class="card">
      <h2>Buscar actualizaciones</h2>
      <p>Ayuda → <strong>Buscar actualizaciones…</strong> consulta GitHub Releases:</p>
      <ul>
        <li>Si está al día → mensaje de versión actualizada.</li>
        <li>Si hay versión más nueva → pregunta si desea actualizar (o abrir GitHub).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Idioma de la interfaz</h2>
      <p>En <strong>Configuración → General → Idioma de la interfaz</strong>:</p>
      <ul>
        <li><strong>pt-PT</strong> (base), <strong>en-US</strong>, <strong>es-ES</strong>, <strong>fr-FR</strong>, <strong>de-DE</strong>.</li>
        <li>La elección queda en esta máquina (<span class="kbd">app-preferences.json</span>), no en el .cuedeck.</li>
        <li>Overrides: JSON UTF-8 en <span class="kbd">Documentos\\CueDeck\\locales\\</span>.</li>
      </ul>
      <div class="callout">Detalle técnico: <span class="kbd">docs/i18n.md</span>. Manual HTML: <span class="kbd">docs/manual/&lt;locale&gt;/</span>.</div>
    </section>
    <p class="footer-note">Actualizar cuando haya nuevos idiomas o canales de release.</p>""",
    },
}

CONTENT["fr-FR"] = {
    "index": {
        "title": "CueDeck — Manuel utilisateur",
        "body": """    <header class="hero">
      <p class="hero-kicker">Manuel utilisateur</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Exploitation audio live pour le théâtre, les événements et la musique.
        Ce manuel couvre le quotidien de l'opérateur et évolue avec le produit.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Évolutif</strong> · sections incrémentales</span>
        <span class="chip"><strong>fr-FR</strong> · guide opérateur</span>
        <span class="chip"><a href="sobre.html">À propos de CueDeck</a></span>
      </div>
    </header>

    <nav class="toc" aria-label="Sommaire">
      <a href="01-arranque.html"><span class="icon">01</span><span class="title">Démarrage et projets</span><span class="blurb">Accueil, nouveau, ouvrir, modèle démo</span></a>
      <a href="02-cues.html"><span class="icon">02</span><span class="title">Cues</span><span class="blurb">Liste, GO, inspecteur, réordonner</span></a>
      <a href="03-pads.html"><span class="icon">03</span><span class="title">Pads</span><span class="blurb">Déclenchement tactile par pages</span></a>
      <a href="04-mixer-vst3.html"><span class="icon">04</span><span class="title">Mixeur et VST3</span><span class="blurb">Gain, mute/solo, inserts</span></a>
      <a href="05-biblioteca.html"><span class="icon">05</span><span class="title">Bibliothèque</span><span class="blurb">Importer, assigner, glisser vers cues</span></a>
      <a href="06-configuracoes.html"><span class="icon">06</span><span class="title">Paramètres</span><span class="blurb">Général, Audio, MIDI, Distant, Sync</span></a>
      <a href="07-saidas.html"><span class="icon">07</span><span class="title">Sorties / routage</span><span class="blurb">Patch master → périphérique → canaux</span></a>
      <a href="08-projecto-versoes.html"><span class="icon">08</span><span class="title">Enregistrer, paquet, versions</span><span class="blurb">Auto-save, historique, media</span></a>
      <a href="09-atualizacoes-idioma.html"><span class="icon">09</span><span class="title">Mises à jour et langues</span><span class="blurb">GitHub Releases et i18n</span></a>
      <a href="sobre.html"><span class="icon">★</span><span class="title">À propos</span><span class="blurb">Version, licence, liens</span></a>
    </nav>

    <section class="card">
      <h2>Maintenir ce manuel</h2>
      <p>
        Chaque nouvelle fonctionnalité doit ajouter (ou étendre) une section dans
        <span class="kbd">docs/manual/&lt;locale&gt;/</span>. Gardez le sommaire à jour sur cette page.
        Le style partagé est dans <span class="kbd">assets/manual.css</span>—le même fichier alimente
        <a href="sobre.html">À propos</a>.
      </p>
      <div class="callout">
        Aide → <strong>Manuel opérateur</strong> ouvre cet index.
        Aide → <strong>À propos</strong> utilise le même habillage.
      </div>
    </section>

    <p class="footer-note">
      CueDeck · AGPLv3 · Pas de certification matérielle à ce stade.
      Référence technique : <span class="kbd">docs/manual-operador.md</span>.
    </p>""",
    },
    "sobre": {
        "title": "À propos de CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Manuel</a>
      <a href="https://github.com/andremonteiro1291-dotcom/CueDeck" rel="noopener">GitHub</a>
    </div>

    <header class="hero">
      <div class="about-logo" aria-hidden="true">CD</div>
      <p class="hero-kicker">Aide · À propos</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Audio live pour théâtre, événements et concerts—conçu pour des répétitions rapides et des représentations fiables.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Licence</strong> AGPLv3</span>
        <span class="chip"><strong>Plateforme</strong> Windows</span>
        <span class="chip"><strong>Audio</strong> WASAPI · ASIO via hôte</span>
      </div>
    </header>

    <div class="about-grid">
      <section class="card">
        <h2>Ce que c'est</h2>
        <p>
          CueDeck est un hôte de cues audio avec bibliothèque média, pads,
          mixeur à inserts VST3, patch de sorties et outils de répétition
          (preflight, snapshots, auto-save, historique des versions).
        </p>
        <h3>Principes</h3>
        <ul>
          <li><strong>Répétition</strong> — édition libre, tests et import.</li>
          <li><strong>Représentation</strong> — exploitation protégée ; modifications structurelles bloquées.</li>
          <li><strong>Projet .cuedeck</strong> — un fichier (ou dossier avec <span class="kbd">media/</span>).</li>
        </ul>
        <div class="actions">
          <a class="btn primary" href="index.html">Ouvrir le manuel</a>
          <a class="btn" href="09-atualizacoes-idioma.html">Mises à jour et langues</a>
        </div>
      </section>

      <section class="card">
        <h2>Fiche</h2>
        <ul class="stat-list">
          <li><span>Produit</span><strong>CueDeck</strong></li>
          <li><span>Licence</span><strong>AGPLv3</strong></li>
          <li><span>Dépôt</span><strong>GitHub / CueDeck</strong></li>
          <li><span>Langue de base</span><strong>pt-PT</strong></li>
          <li><span>i18n</span><strong>en · es · fr · de</strong></li>
        </ul>
        <div class="callout warn" style="margin-top:1rem">
          Ce logiciel <strong>ne</strong> certifie pas le matériel et ne remplace pas les bonnes pratiques
          du son live (redondance, balance, limiteurs).
        </div>
      </section>
    </div>

    <section class="card">
      <h2>Liens utiles</h2>
      <ul>
        <li><a href="index.html">Manuel utilisateur</a> (ce paquet)</li>
        <li><a href="https://github.com/andremonteiro1291-dotcom/CueDeck">Code source et releases</a></li>
        <li>Préférences machine : <span class="kbd">%APPDATA%\\CueDeck</span></li>
        <li>Langues supplémentaires : <span class="kbd">Documents\\CueDeck\\locales\\</span></li>
      </ul>
    </section>

    <p class="footer-note">
      Visuel partagé avec le manuel (<span class="kbd">assets/manual.css</span>).
      Mettez à jour lors d'un changement d'identité produit.
    </p>""",
    },
    "01-arranque.html": {
        "title": "01 · Démarrage — CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Sommaire</a>
      <a href="02-cues.html">Suivant : Cues →</a>
    </div>
    <h1 class="page-title">01 · Démarrage et projets</h1>
    <section class="card">
      <h2>Écran d'accueil</h2>
      <p>À l'ouverture, le panneau initial propose :</p>
      <ul>
        <li><strong>Ouvrir récent</strong> — projets sur cette machine.</li>
        <li><strong>Ouvrir un autre projet…</strong> — fichier <span class="kbd">.cuedeck</span> (ou JSON ancien).</li>
        <li><strong>Nouveau projet</strong> — vide, buses seulement.</li>
        <li><strong>Modèle (démo)</strong> — cues et médias d'exemple (sans autoplay).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Premiers pas</h2>
      <ol>
        <li>Choisissez un projet à l'accueil.</li>
        <li>Ouvrez <strong>Paramètres → Audio</strong> et corrigez le preflight.</li>
        <li>Confirmez périphérique et patch dans <strong>Sorties</strong>.</li>
        <li>Enregistrez avec <span class="kbd">Ctrl+S</span> ou Fichier → Enregistrer.</li>
      </ol>
      <div class="callout warn">
        Si la session précédente ne s'est pas fermée proprement, un avertissement s'affiche—le projet
        ne <strong>reprend pas</strong> l'audio automatiquement.
      </div>
    </section>
    <p class="footer-note">Mettre à jour si le flux d'accueil ou le format .cuedeck change.</p>""",
    },
    "02-cues.html": {
        "title": "02 · Cues — CueDeck",
        "body": """    <div class="page-nav">
      <a href="01-arranque.html">← Démarrage</a>
      <a href="index.html">Sommaire</a>
      <a href="03-pads.html">Pads →</a>
    </div>
    <h1 class="page-title">02 · Cues</h1>
    <section class="card">
      <h2>Liste et GO</h2>
      <ul>
        <li><strong>Clic sur une ligne</strong> — sélection pour édition (ne déclenche pas).</li>
        <li><strong>Préparer GO</strong> ou Entrée — définit la prochaine cue (standby).</li>
        <li><strong>GO / Espace</strong> — déclenche la cue préparée.</li>
        <li><strong>Lecture</strong> — déclenche directement la sélection.</li>
        <li><strong>Nouvelle cue</strong> — types (Audio, Attente, Groupe, …).</li>
        <li>Glisser dans la liste pour réordonner (bloqué avec filtre ou en Représentation).</li>
      </ul>
      <p>Raccourcis : <span class="kbd">Ctrl+N</span> audio, <span class="kbd">F2</span> renommer, <span class="kbd">Ctrl+F</span> filtre.</p>
    </section>
    <section class="card">
      <h2>Inspecteur</h2>
      <p>Onglets <strong>Général</strong>, <strong>Audio</strong>, <strong>Sorties</strong>, <strong>Notes</strong>.
      Les champs se valident à la perte de focus. Glissez des médias de la Bibliothèque vers l'inspecteur.</p>
    </section>
    <p class="footer-note">Mettre à jour pour nouveaux types de cue ou gestes de liste.</p>""",
    },
    "03-pads.html": {
        "title": "03 · Pads — CueDeck",
        "body": """    <div class="page-nav">
      <a href="02-cues.html">← Cues</a>
      <a href="index.html">Sommaire</a>
      <a href="04-mixer-vst3.html">Mixeur →</a>
    </div>
    <h1 class="page-title">03 · Pads</h1>
    <section class="card">
      <h2>Déclenchement tactile</h2>
      <p>Grille de pads par pages pour effets et one-shots. Le panneau
      <strong>En lecture</strong> affiche les instances actives (y compris en pause).</p>
      <div class="callout">Raccourci vue : <span class="kbd">Ctrl+2</span>.</div>
    </section>
    <p class="footer-note">Étendre avec pages, couleurs et MIDI Learn quand l'UI se stabilise.</p>""",
    },
    "04-mixer-vst3.html": {
        "title": "04 · Mixeur et VST3 — CueDeck",
        "body": """    <div class="page-nav">
      <a href="03-pads.html">← Pads</a>
      <a href="index.html">Sommaire</a>
      <a href="05-biblioteca.html">Bibliothèque →</a>
    </div>
    <h1 class="page-title">04 · Mixeur et VST3</h1>
    <section class="card">
      <h2>Gain et buses</h2>
      <p>Le mixeur contrôle gain, mute et solo des masters. En Représentation le moteur fait foi ;
      le JSON se synchronise en quittant le mode.</p>
    </section>
    <section class="card">
      <h2>Inserts VST3</h2>
      <ul>
        <li>Sélectionnez un master, ajoutez un module, ouvrez l'éditeur.</li>
        <li>Scan des dossiers VST3 Windows standards.</li>
        <li>Fréquence d'échantillonnage et périphériques dans <strong>Paramètres → Audio</strong>—pas dans le Mixeur.</li>
      </ul>
      <div class="callout warn">Plugins manquants peuvent désactiver l'insert jusqu'à restauration du chemin.</div>
    </section>
    <p class="footer-note">Mettre à jour avec presets projet et politique plugins manquants.</p>""",
    },
    "05-biblioteca.html": {
        "title": "05 · Bibliothèque — CueDeck",
        "body": """    <div class="page-nav">
      <a href="04-mixer-vst3.html">← Mixeur</a>
      <a href="index.html">Sommaire</a>
      <a href="06-configuracoes.html">Paramètres →</a>
    </div>
    <h1 class="page-title">05 · Bibliothèque</h1>
    <section class="card">
      <h2>Importer et assigner</h2>
      <ul>
        <li><strong>Importer audio…</strong> — plusieurs fichiers ; glisser-déposer depuis l'Explorateur.</li>
        <li><strong>Nouvelle cue Audio</strong> — crée une cue avec le fichier sélectionné.</li>
        <li><strong>Assigner à la cue</strong> — lie le fichier à la cue active (crée une cue si besoin).</li>
        <li>Glisser un élément sur une ligne de cue pour assigner le média.</li>
      </ul>
      <div class="callout">Vue dédiée : <span class="kbd">Ctrl+6</span>. Panneau latéral en vue Cues via Panneaux.</div>
    </section>
    <p class="footer-note">Mettre à jour avec dossiers media/ fixes et relier fichiers manquants.</p>""",
    },
    "06-configuracoes.html": {
        "title": "06 · Paramètres — CueDeck",
        "body": """    <div class="page-nav">
      <a href="05-biblioteca.html">← Bibliothèque</a>
      <a href="index.html">Sommaire</a>
      <a href="07-saidas.html">Sorties →</a>
    </div>
    <h1 class="page-title">06 · Paramètres</h1>
    <section class="card">
      <h2>Cinq onglets</h2>
      <ul>
        <li><strong>Général</strong> — nom du projet, récents, exports, auto-save, snapshots, <em>langue de l'interface</em>.</li>
        <li><strong>Audio</strong> — sample rate, tampon, périphériques (jusqu'à 4), patch intégré, preflight, enregistrement master.</li>
        <li><strong>MIDI</strong> — entrée/sortie, Learn, clock.</li>
        <li><strong>Distant</strong> — serveur HTTP, QR, clients.</li>
        <li><strong>Sync</strong> — timecode / politiques (cosmétique selon jalon).</li>
      </ul>
      <div class="callout">
        Les onglets lourds (Audio / Distant) affichent « Chargement… » avant d'énumérer les périphériques ou le QR.
      </div>
    </section>
    <p class="footer-note">Mettre à jour quand un onglet gagne de nouvelles sections.</p>""",
    },
    "07-saidas.html": {
        "title": "07 · Sorties — CueDeck",
        "body": """    <div class="page-nav">
      <a href="06-configuracoes.html">← Paramètres</a>
      <a href="index.html">Sommaire</a>
      <a href="08-projecto-versoes.html">Projet →</a>
    </div>
    <h1 class="page-title">07 · Sorties / routage</h1>
    <section class="card">
      <h2>Patch</h2>
      <p>Dans <strong>Paramètres → Audio</strong> (ou raccourci Sorties), configurez
      master → périphérique → canaux G/D et cliquez <strong>Appliquer la sortie</strong>.</p>
      <ul>
        <li>Les périphériques s'ouvrent dans Paramètres → Audio.</li>
        <li>Les canaux commencent à 1.</li>
        <li>Pas de repli silencieux si un endpoint manque—le preflight avertit.</li>
      </ul>
      <div class="callout warn">Changer les canaux peut redémarrer le périphérique et couper l'audio en Répétition.</div>
    </section>
    <p class="footer-note">Mettre à jour avec slots satellite et noms de canaux par périphérique.</p>""",
    },
    "08-projecto-versoes.html": {
        "title": "08 · Projet et versions — CueDeck",
        "body": """    <div class="page-nav">
      <a href="07-saidas.html">← Sorties</a>
      <a href="index.html">Sommaire</a>
      <a href="09-atualizacoes-idioma.html">Mises à jour →</a>
    </div>
    <h1 class="page-title">08 · Enregistrer, paquet et versions</h1>
    <section class="card">
      <h2>Enregistrer</h2>
      <ul>
        <li><strong>Enregistrer</strong> — fichier .cuedeck (sans copier les médias).</li>
        <li><strong>Enregistrer le projet avec bibliothèque…</strong> — dossier avec <span class="kbd">media/</span> ; ZIP optionnel.</li>
        <li><strong>Auto-save</strong> — Paramètres → Général (désactivé par défaut).</li>
        <li><strong>Historique des versions</strong> — jusqu'à 10 entrées FIFO dans le menu Fichier.</li>
      </ul>
    </section>
    <section class="card">
      <h2>Médias manquants</h2>
      <p>À l'ouverture, CueDeck peut demander de localiser les fichiers un par un et enregistre les nouveaux chemins.</p>
    </section>
    <p class="footer-note">Mettre à jour avec export/import des préférences machine.</p>""",
    },
    "09-atualizacoes-idioma.html": {
        "title": "09 · Mises à jour et langues — CueDeck",
        "body": """    <div class="page-nav">
      <a href="08-projecto-versoes.html">← Projet</a>
      <a href="index.html">Sommaire</a>
      <a href="sobre.html">À propos →</a>
    </div>
    <h1 class="page-title">09 · Mises à jour et langues</h1>
    <section class="card">
      <h2>Vérifier les mises à jour</h2>
      <p>Aide → <strong>Vérifier les mises à jour…</strong> interroge GitHub Releases :</p>
      <ul>
        <li>À jour → message « dernière version ».</li>
        <li>Version plus récente → proposition de mise à jour (ou ouverture GitHub).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Langue de l'interface</h2>
      <p>Dans <strong>Paramètres → Général → Langue de l'interface</strong> :</p>
      <ul>
        <li><strong>pt-PT</strong> (base), <strong>en-US</strong>, <strong>es-ES</strong>, <strong>fr-FR</strong>, <strong>de-DE</strong>.</li>
        <li>Stocké sur cette machine (<span class="kbd">app-preferences.json</span>), pas dans le .cuedeck.</li>
        <li>Overrides : JSON UTF-8 dans <span class="kbd">Documents\\CueDeck\\locales\\</span>.</li>
      </ul>
      <div class="callout">Détail technique : <span class="kbd">docs/i18n.md</span>. Manuel HTML : <span class="kbd">docs/manual/&lt;locale&gt;/</span>.</div>
    </section>
    <p class="footer-note">Mettre à jour pour nouveaux codes langue ou canaux de release.</p>""",
    },
}

CONTENT["de-DE"] = {
    "index": {
        "title": "CueDeck — Benutzerhandbuch",
        "body": """    <header class="hero">
      <p class="hero-kicker">Benutzerhandbuch</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Live-Audio für Theater, Events und Konzerte.
        Dieses Handbuch begleitet den Operator im Alltag und wächst mit dem Produkt.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Aktualisierbar</strong> · schrittweise Kapitel</span>
        <span class="chip"><strong>de-DE</strong> · Operator-Guide</span>
        <span class="chip"><a href="sobre.html">Über CueDeck</a></span>
      </div>
    </header>

    <nav class="toc" aria-label="Inhalt">
      <a href="01-arranque.html"><span class="icon">01</span><span class="title">Start und Projekte</span><span class="blurb">Willkommen, neu, öffnen, Demo-Vorlage</span></a>
      <a href="02-cues.html"><span class="icon">02</span><span class="title">Cues</span><span class="blurb">Liste, GO, Inspektor, sortieren</span></a>
      <a href="03-pads.html"><span class="icon">03</span><span class="title">Pads</span><span class="blurb">Taktiles Auslösen über Seiten</span></a>
      <a href="04-mixer-vst3.html"><span class="icon">04</span><span class="title">Mixer und VST3</span><span class="blurb">Gain, Mute/Solo, Inserts</span></a>
      <a href="05-biblioteca.html"><span class="icon">05</span><span class="title">Bibliothek</span><span class="blurb">Import, zuweisen, auf Cues ziehen</span></a>
      <a href="06-configuracoes.html"><span class="icon">06</span><span class="title">Einstellungen</span><span class="blurb">Allgemein, Audio, MIDI, Remote, Sync</span></a>
      <a href="07-saidas.html"><span class="icon">07</span><span class="title">Ausgänge / Routing</span><span class="blurb">Patch Master → Gerät → Kanäle</span></a>
      <a href="08-projecto-versoes.html"><span class="icon">08</span><span class="title">Speichern, Paket, Versionen</span><span class="blurb">Auto-Save, Verlauf, Media-Paket</span></a>
      <a href="09-atualizacoes-idioma.html"><span class="icon">09</span><span class="title">Updates und Sprachen</span><span class="blurb">GitHub Releases und i18n</span></a>
      <a href="sobre.html"><span class="icon">★</span><span class="title">Über</span><span class="blurb">Version, Lizenz, Links</span></a>
    </nav>

    <section class="card">
      <h2>Handbuch pflegen</h2>
      <p>
        Jede neue Funktion sollte einen Abschnitt unter
        <span class="kbd">docs/manual/&lt;locale&gt;/</span> ergänzen oder erweitern. Halten Sie das Inhaltsverzeichnis hier aktuell.
        Gemeinsames Styling: <span class="kbd">assets/manual.css</span>—dieselbe Datei für
        <a href="sobre.html">Über</a>.
      </p>
      <div class="callout">
        Hilfe → <strong>Operator-Handbuch</strong> öffnet diesen Index.
        Hilfe → <strong>Über</strong> nutzt dasselbe Erscheinungsbild.
      </div>
    </section>

    <p class="footer-note">
      CueDeck · AGPLv3 · Keine Hardware-Zertifizierung in diesem Meilenstein.
      Technische Referenz: <span class="kbd">docs/manual-operador.md</span>.
    </p>""",
    },
    "sobre": {
        "title": "Über CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Handbuch</a>
      <a href="https://github.com/andremonteiro1291-dotcom/CueDeck" rel="noopener">GitHub</a>
    </div>

    <header class="hero">
      <div class="about-logo" aria-hidden="true">CD</div>
      <p class="hero-kicker">Hilfe · Über</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Live-Audio für Theater, Events und Konzerte—schnelle Probe, zuverlässige Show.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Lizenz</strong> AGPLv3</span>
        <span class="chip"><strong>Plattform</strong> Windows</span>
        <span class="chip"><strong>Audio</strong> WASAPI · ASIO über Host</span>
      </div>
    </header>

    <div class="about-grid">
      <section class="card">
        <h2>Was es ist</h2>
        <p>
          CueDeck ist ein Audio-Cue-Host mit Medienbibliothek, Pads,
          Mixer mit VST3-Inserts, Ausgangs-Patch und Probe-Werkzeugen
          (Preflight, Snapshots, Auto-Save, Versionsverlauf).
        </p>
        <h3>Prinzipien</h3>
        <ul>
          <li><strong>Probe</strong> — freies Bearbeiten, Tests und Import.</li>
          <li><strong>Show</strong> — geschützter Betrieb; strukturelle Änderungen gesperrt.</li>
          <li><strong>.cuedeck-Projekt</strong> — eine Datei (oder Ordner mit <span class="kbd">media/</span>).</li>
        </ul>
        <div class="actions">
          <a class="btn primary" href="index.html">Handbuch öffnen</a>
          <a class="btn" href="09-atualizacoes-idioma.html">Updates und Sprachen</a>
        </div>
      </section>

      <section class="card">
        <h2>Steckbrief</h2>
        <ul class="stat-list">
          <li><span>Produkt</span><strong>CueDeck</strong></li>
          <li><span>Lizenz</span><strong>AGPLv3</strong></li>
          <li><span>Repository</span><strong>GitHub / CueDeck</strong></li>
          <li><span>Basissprache</span><strong>pt-PT</strong></li>
          <li><span>i18n</span><strong>en · es · fr · de</strong></li>
        </ul>
        <div class="callout warn" style="margin-top:1rem">
          Diese Software <strong>ist keine</strong> Hardware-Zertifizierung und ersetzt keine
          Live-Sound-Best Practices (Redundanz, Soundcheck, Limiter).
        </div>
      </section>
    </div>

    <section class="card">
      <h2>Nützliche Links</h2>
      <ul>
        <li><a href="index.html">Benutzerhandbuch</a> (dieses Paket)</li>
        <li><a href="https://github.com/andremonteiro1291-dotcom/CueDeck">Quellcode und Releases</a></li>
        <li>Maschinen-Einstellungen: <span class="kbd">%APPDATA%\\CueDeck</span></li>
        <li>Zusätzliche Sprachen: <span class="kbd">Dokumente\\CueDeck\\locales\\</span></li>
      </ul>
    </section>

    <p class="footer-note">
      Gemeinsames Layout mit dem Handbuch (<span class="kbd">assets/manual.css</span>).
      Bei Produktidentität oder Messaging aktualisieren.
    </p>""",
    },
    "01-arranque.html": {
        "title": "01 · Start — CueDeck",
        "body": """    <div class="page-nav">
      <a href="index.html">← Inhalt</a>
      <a href="02-cues.html">Weiter: Cues →</a>
    </div>
    <h1 class="page-title">01 · Start und Projekte</h1>
    <section class="card">
      <h2>Willkommensbildschirm</h2>
      <p>Beim Start erscheint das Startpanel:</p>
      <ul>
        <li><strong>Zuletzt geöffnet</strong> — Projekte auf diesem Rechner.</li>
        <li><strong>Anderes Projekt öffnen…</strong> — <span class="kbd">.cuedeck</span>-Datei (oder Legacy-JSON).</li>
        <li><strong>Neues Projekt</strong> — leer, nur Buses.</li>
        <li><strong>Vorlage (Demo)</strong> — Beispiel-Cues und Medien (ohne Autoplay).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Erste Schritte</h2>
      <ol>
        <li>Projekt auf dem Willkommensbildschirm wählen.</li>
        <li><strong>Einstellungen → Audio</strong> öffnen und Preflight bereinigen.</li>
        <li>Gerät und Patch unter <strong>Ausgänge</strong> bestätigen.</li>
        <li>Speichern mit <span class="kbd">Ctrl+S</span> oder Datei → Speichern.</li>
      </ol>
      <div class="callout warn">
        War die letzte Sitzung nicht sauber beendet, erscheint eine Warnung—das Projekt
        setzt Audio <strong>nicht</strong> automatisch fort.
      </div>
    </section>
    <p class="footer-note">Aktualisieren bei Änderungen am Willkommensfluss oder .cuedeck-Format.</p>""",
    },
    "02-cues.html": {
        "title": "02 · Cues — CueDeck",
        "body": """    <div class="page-nav">
      <a href="01-arranque.html">← Start</a>
      <a href="index.html">Inhalt</a>
      <a href="03-pads.html">Pads →</a>
    </div>
    <h1 class="page-title">02 · Cues</h1>
    <section class="card">
      <h2>Liste und GO</h2>
      <ul>
        <li><strong>Zeile anklicken</strong> — zur Bearbeitung wählen (löst nicht aus).</li>
        <li><strong>GO vorbereiten</strong> oder Eingabe — nächste Cue setzen (Standby).</li>
        <li><strong>GO / Leertaste</strong> — vorbereitete Cue auslösen.</li>
        <li><strong>Wiedergabe</strong> — Auswahl direkt auslösen.</li>
        <li><strong>Neue Cue</strong> — Typen (Audio, Warte, Gruppe, …).</li>
        <li>Ziehen in der Liste sortiert (gesperrt mit Filter oder im Show-Modus).</li>
      </ul>
      <p>Tastenkürzel: <span class="kbd">Ctrl+N</span> Audio, <span class="kbd">F2</span> umbenennen, <span class="kbd">Ctrl+F</span> Filter.</p>
    </section>
    <section class="card">
      <h2>Inspektor</h2>
      <p>Register <strong>Allgemein</strong>, <strong>Audio</strong>, <strong>Ausgänge</strong>, <strong>Notizen</strong>.
      Felder werden beim Verlassen übernommen. Medien aus der Bibliothek in den Inspektor ziehen.</p>
    </section>
    <p class="footer-note">Aktualisieren bei neuen Cue-Typen oder Listengesten.</p>""",
    },
    "03-pads.html": {
        "title": "03 · Pads — CueDeck",
        "body": """    <div class="page-nav">
      <a href="02-cues.html">← Cues</a>
      <a href="index.html">Inhalt</a>
      <a href="04-mixer-vst3.html">Mixer →</a>
    </div>
    <h1 class="page-title">03 · Pads</h1>
    <section class="card">
      <h2>Taktiles Auslösen</h2>
      <p>Pad-Raster über Seiten für Effekte und One-Shots. Das Panel
      <strong>Läuft gerade</strong> zeigt aktive Instanzen (auch pausiert).</p>
      <div class="callout">Ansichts-Tastenkürzel: <span class="kbd">Ctrl+2</span>.</div>
    </section>
    <p class="footer-note">Erweitern mit Seiten, Farben und MIDI Learn, wenn die UI stabil ist.</p>""",
    },
    "04-mixer-vst3.html": {
        "title": "04 · Mixer und VST3 — CueDeck",
        "body": """    <div class="page-nav">
      <a href="03-pads.html">← Pads</a>
      <a href="index.html">Inhalt</a>
      <a href="05-biblioteca.html">Bibliothek →</a>
    </div>
    <h1 class="page-title">04 · Mixer und VST3</h1>
    <section class="card">
      <h2>Gain und Buses</h2>
      <p>Der Mixer steuert Gain, Mute und Solo der Masters. Im Show-Modus ist die Engine maßgeblich;
      JSON synchronisiert beim Verlassen des Modus.</p>
    </section>
    <section class="card">
      <h2>VST3-Inserts</h2>
      <ul>
        <li>Master wählen, Modul hinzufügen, Edit-Controller öffnen.</li>
        <li>Scannt Standard-VST3-Ordner unter Windows.</li>
        <li>Sample Rate und Geräte unter <strong>Einstellungen → Audio</strong>—nicht im Mixer.</li>
      </ul>
      <div class="callout warn">Fehlende Plugins können das Insert deaktivieren, bis der Pfad wieder stimmt.</div>
    </section>
    <p class="footer-note">Aktualisieren mit Projekt-Presets und Richtlinie fehlender Plugins.</p>""",
    },
    "05-biblioteca.html": {
        "title": "05 · Bibliothek — CueDeck",
        "body": """    <div class="page-nav">
      <a href="04-mixer-vst3.html">← Mixer</a>
      <a href="index.html">Inhalt</a>
      <a href="06-configuracoes.html">Einstellungen →</a>
    </div>
    <h1 class="page-title">05 · Bibliothek</h1>
    <section class="card">
      <h2>Import und Zuweisung</h2>
      <ul>
        <li><strong>Audio importieren…</strong> — mehrere Dateien; Drag &amp; Drop aus dem Explorer.</li>
        <li><strong>Neue Audio-Cue</strong> — Cue mit gewählter Datei.</li>
        <li><strong>Cue zuweisen</strong> — Datei an aktive Cue binden (erstellt Cue falls nötig).</li>
        <li>Element auf eine Cue-Zeile ziehen, um Medien zuzuweisen.</li>
      </ul>
      <div class="callout">Eigene Ansicht: <span class="kbd">Ctrl+6</span>. Seitenpanel in Cues-Ansicht über Panels.</div>
    </section>
    <p class="footer-note">Aktualisieren mit festen media/-Ordnern und fehlenden Dateien verknüpfen.</p>""",
    },
    "06-configuracoes.html": {
        "title": "06 · Einstellungen — CueDeck",
        "body": """    <div class="page-nav">
      <a href="05-biblioteca.html">← Bibliothek</a>
      <a href="index.html">Inhalt</a>
      <a href="07-saidas.html">Ausgänge →</a>
    </div>
    <h1 class="page-title">06 · Einstellungen</h1>
    <section class="card">
      <h2>Fünf Register</h2>
      <ul>
        <li><strong>Allgemein</strong> — Projektname, Zuletzt, Exporte, Auto-Save, Snapshots, <em>Oberflächensprache</em>.</li>
        <li><strong>Audio</strong> — Sample Rate, Puffer, Geräte (bis 4), eingebetteter Patch, Preflight, Master-Aufnahme.</li>
        <li><strong>MIDI</strong> — Ein/Ausgang, Learn, Clock.</li>
        <li><strong>Remote</strong> — HTTP-Server, QR, Clients.</li>
        <li><strong>Sync</strong> — Timecode / Richtlinien (kosmetisch je Meilenstein).</li>
      </ul>
      <div class="callout">
        Schwere Register (Audio / Remote) zeigen „Wird geladen…“, bevor Geräte oder QR erscheinen.
      </div>
    </section>
    <p class="footer-note">Aktualisieren, wenn ein Register neue Bereiche erhält.</p>""",
    },
    "07-saidas.html": {
        "title": "07 · Ausgänge — CueDeck",
        "body": """    <div class="page-nav">
      <a href="06-configuracoes.html">← Einstellungen</a>
      <a href="index.html">Inhalt</a>
      <a href="08-projecto-versoes.html">Projekt →</a>
    </div>
    <h1 class="page-title">07 · Ausgänge / Routing</h1>
    <section class="card">
      <h2>Patch</h2>
      <p>In <strong>Einstellungen → Audio</strong> (oder Ausgänge-Kurzbefehl) Master → Gerät → L/R-Kanäle setzen und
      <strong>Ausgabe anwenden</strong> klicken.</p>
      <ul>
        <li>Geräte werden unter Einstellungen → Audio konfiguriert.</li>
        <li>Kanäle beginnen bei 1.</li>
        <li>Kein stilles Fallback bei fehlendem Endpoint—Preflight warnt.</li>
      </ul>
      <div class="callout warn">Kanaländerungen können das Gerät neu starten und Audio in der Probe unterbrechen.</div>
    </section>
    <p class="footer-note">Aktualisieren mit Satelliten-Slots und Kanalnamen pro Gerät.</p>""",
    },
    "08-projecto-versoes.html": {
        "title": "08 · Projekt und Versionen — CueDeck",
        "body": """    <div class="page-nav">
      <a href="07-saidas.html">← Ausgänge</a>
      <a href="index.html">Inhalt</a>
      <a href="09-atualizacoes-idioma.html">Updates →</a>
    </div>
    <h1 class="page-title">08 · Speichern, Paket und Versionen</h1>
    <section class="card">
      <h2>Speichern</h2>
      <ul>
        <li><strong>Speichern</strong> — .cuedeck-Datei (kopiert keine Medien).</li>
        <li><strong>Projekt mit Bibliothek speichern…</strong> — Ordner mit <span class="kbd">media/</span>; optional ZIP.</li>
        <li><strong>Auto-Save</strong> — Einstellungen → Allgemein (standardmäßig aus).</li>
        <li><strong>Versionsverlauf</strong> — bis zu 10 FIFO-Einträge im Datei-Menü.</li>
      </ul>
    </section>
    <section class="card">
      <h2>Fehlende Medien</h2>
      <p>Beim Öffnen kann CueDeck Dateien einzeln suchen lassen und speichert neue Pfade im Projekt.</p>
    </section>
    <p class="footer-note">Aktualisieren mit Export/Import von Maschineneinstellungen.</p>""",
    },
    "09-atualizacoes-idioma.html": {
        "title": "09 · Updates und Sprachen — CueDeck",
        "body": """    <div class="page-nav">
      <a href="08-projecto-versoes.html">← Projekt</a>
      <a href="index.html">Inhalt</a>
      <a href="sobre.html">Über →</a>
    </div>
    <h1 class="page-title">09 · Updates und Sprachen</h1>
    <section class="card">
      <h2>Updates prüfen</h2>
      <p>Hilfe → <strong>Updates prüfen…</strong> fragt GitHub Releases ab:</p>
      <ul>
        <li>Aktuell → Meldung „neueste Version“.</li>
        <li>Neuere Version → Frage nach Update (oder GitHub öffnen).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Oberflächensprache</h2>
      <p>Unter <strong>Einstellungen → Allgemein → Oberflächensprache</strong>:</p>
      <ul>
        <li><strong>pt-PT</strong> (Basis), <strong>en-US</strong>, <strong>es-ES</strong>, <strong>fr-FR</strong>, <strong>de-DE</strong>.</li>
        <li>Gespeichert auf diesem Rechner (<span class="kbd">app-preferences.json</span>), nicht im .cuedeck.</li>
        <li>Overrides: UTF-8-JSON in <span class="kbd">Dokumente\\CueDeck\\locales\\</span>.</li>
      </ul>
      <div class="callout">Technisches Detail: <span class="kbd">docs/i18n.md</span>. HTML-Handbuch: <span class="kbd">docs/manual/&lt;locale&gt;/</span>.</div>
    </section>
    <p class="footer-note">Aktualisieren bei neuen Sprachcodes oder Release-Kanälen.</p>""",
    },
}