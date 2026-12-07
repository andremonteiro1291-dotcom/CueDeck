# -*- coding: utf-8 -*-
"""One-off generator for manual locale HTML. Run: python _generate_locales.py"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent
PAGES = [
    "index.html",
    "sobre.html",
    "01-arranque.html",
    "02-cues.html",
    "03-pads.html",
    "04-mixer-vst3.html",
    "05-biblioteca.html",
    "06-configuracoes.html",
    "07-saidas.html",
    "08-projecto-versoes.html",
    "09-atualizacoes-idioma.html",
]
LOCALES = ["pt-PT", "en-US", "es-ES", "fr-FR", "de-DE"]

LANG_SWITCH_LABEL = {
    "pt-PT": "Idioma",
    "en-US": "Language",
    "es-ES": "Idioma",
    "fr-FR": "Langue",
    "de-DE": "Sprache",
}

LANG_SHORT = {
    "pt-PT": "PT",
    "en-US": "EN",
    "es-ES": "ES",
    "fr-FR": "FR",
    "de-DE": "DE",
}

# Translations keyed by locale — body fragments without shell wrapper
T = {}  # filled below in script execution

def lang_switch(locale: str, page: str) -> str:
    label = LANG_SWITCH_LABEL[locale]
    links = []
    for loc in LOCALES:
        short = LANG_SHORT[loc]
        links.append(
            f'      <a href="../{loc}/{page}" data-lang="{loc}" hreflang="{loc.split("-")[0]}">{short}</a>'
        )
    return f"""    <nav class="lang-switch" aria-label="{label}">
      <span class="lang-switch__label">{label}</span>
{chr(10).join(links)}
    </nav>"""


def head(locale: str, title: str) -> str:
    return f"""<!DOCTYPE html>
<html lang="{locale}">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>{title}</title>
  <link rel="stylesheet" href="../assets/manual.css" />
  <script src="../assets/manual-lang.js" defer></script>
</head>"""


def wrap(locale: str, page: str, title: str, body: str) -> str:
    return f"""{head(locale, title)}
<body>
  <div class="shell">
{lang_switch(locale, page)}
{body}
  </div>
</body>
</html>
"""


# —— Content definitions per locale ——
CONTENT = {
    "pt-PT": {
        "index": {
            "title": "CueDeck — Manual do utilizador",
            "body": """    <header class="hero">
      <p class="hero-kicker">Manual do utilizador</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Operação de áudio para teatro, eventos e música ao vivo.
        Este manual cobre o dia-a-dia do operador — e cresce à medida que o produto evolui.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Actualizável</strong> · secções incrementais</span>
        <span class="chip"><strong>pt-PT</strong> · base do produto</span>
        <span class="chip"><a href="sobre.html">Sobre o CueDeck</a></span>
      </div>
    </header>

    <nav class="toc" aria-label="Índice">
      <a href="01-arranque.html"><span class="icon">01</span><span class="title">Arranque e projectos</span><span class="blurb">Boas-vindas, novo, abrir, template demo</span></a>
      <a href="02-cues.html"><span class="icon">02</span><span class="title">Cues</span><span class="blurb">Lista, GO, inspetor, reordenar</span></a>
      <a href="03-pads.html"><span class="icon">03</span><span class="title">Pads</span><span class="blurb">Disparo tátil por páginas</span></a>
      <a href="04-mixer-vst3.html"><span class="icon">04</span><span class="title">Mixer e VST3</span><span class="blurb">Ganhos, mute/solo, inserts</span></a>
      <a href="05-biblioteca.html"><span class="icon">05</span><span class="title">Biblioteca</span><span class="blurb">Importar, atribuir, arrastar para cues</span></a>
      <a href="06-configuracoes.html"><span class="icon">06</span><span class="title">Configurações</span><span class="blurb">Geral, Áudio, MIDI, Remoto, Sync</span></a>
      <a href="07-saidas.html"><span class="icon">07</span><span class="title">Saídas / Routing</span><span class="blurb">Patch master → dispositivo → canais</span></a>
      <a href="08-projecto-versoes.html"><span class="icon">08</span><span class="title">Guardar, pacote e versões</span><span class="blurb">Auto-save, histórico, pacote com media</span></a>
      <a href="09-atualizacoes-idioma.html"><span class="icon">09</span><span class="title">Atualizações e idiomas</span><span class="blurb">GitHub Releases e i18n</span></a>
      <a href="sobre.html"><span class="icon">★</span><span class="title">Sobre</span><span class="blurb">Versão, licença e contactos</span></a>
    </nav>

    <section class="card">
      <h2>Como actualizar este manual</h2>
      <p>
        Cada funcionalidade nova deve acrescentar (ou alargar) uma secção em
        <span class="kbd">docs/manual/&lt;locale&gt;/</span>. Mantenha o índice nesta página.
        O estilo visual vive em <span class="kbd">assets/manual.css</span> —
        o mesmo ficheiro alimenta o <a href="sobre.html">Sobre</a>.
      </p>
      <div class="callout">
        Ajuda → <strong>Manual do operador</strong> abre este índice.
        Ajuda → <strong>Sobre</strong> abre a página Sobre com o mesmo visual.
      </div>
    </section>

    <p class="footer-note">
      CueDeck · AGPLv3 · Sem certificação de hardware neste marco.
      Referência técnica adicional: <span class="kbd">docs/manual-operador.md</span>.
    </p>""",
        },
        "sobre": {
            "title": "Sobre o CueDeck",
            "body": """    <div class="page-nav">
      <a href="index.html">← Manual</a>
      <a href="https://github.com/andremonteiro1291-dotcom/CueDeck" rel="noopener">GitHub</a>
    </div>

    <header class="hero">
      <div class="about-logo" aria-hidden="true">CD</div>
      <p class="hero-kicker">Ajuda · Sobre</p>
      <h1 class="brand">Cue<span>Deck</span></h1>
      <p class="lead">
        Operação de áudio para teatro, eventos e música ao vivo.
        Construído para ensaio rápido e espetáculo fiável.
      </p>
      <div class="hero-meta">
        <span class="chip"><strong>Licença</strong> AGPLv3</span>
        <span class="chip"><strong>Plataforma</strong> Windows</span>
        <span class="chip"><strong>Áudio</strong> WASAPI · ASIO via host</span>
      </div>
    </header>

    <div class="about-grid">
      <section class="card">
        <h2>O que é</h2>
        <p>
          O CueDeck é um host de cues de áudio com biblioteca de media, pads,
          mixer com inserts VST3, patch de saídas e ferramentas de ensaio
          (preflight, snapshots, auto-save, histórico de versões).
        </p>
        <h3>Princípios</h3>
        <ul>
          <li><strong>Ensaio</strong> — edição livre, testes e importação.</li>
          <li><strong>Espetáculo</strong> — operação protegida; alterações estruturais bloqueadas.</li>
          <li><strong>Projecto .cuedeck</strong> — um ficheiro (ou pasta com <span class="kbd">media/</span>).</li>
        </ul>
        <div class="actions">
          <a class="btn primary" href="index.html">Abrir manual</a>
          <a class="btn" href="09-atualizacoes-idioma.html">Atualizações e idiomas</a>
        </div>
      </section>

      <section class="card">
        <h2>Ficha</h2>
        <ul class="stat-list">
          <li><span>Produto</span><strong>CueDeck</strong></li>
          <li><span>Licença</span><strong>AGPLv3</strong></li>
          <li><span>Repositório</span><strong>GitHub / CueDeck</strong></li>
          <li><span>Idioma base</span><strong>pt-PT</strong></li>
          <li><span>i18n</span><strong>en · es · fr · de</strong></li>
        </ul>
        <div class="callout warn" style="margin-top:1rem">
          Este software <strong>não</strong> constitui certificação de hardware
          nem substitui boas práticas de som ao vivo (redundância, soundcheck, limiares).
        </div>
      </section>
    </div>

    <section class="card">
      <h2>Ligações úteis</h2>
      <ul>
        <li><a href="index.html">Manual do utilizador</a> (este pacote)</li>
        <li><a href="https://github.com/andremonteiro1291-dotcom/CueDeck">Código-fonte e releases</a></li>
        <li>Preferências da máquina: <span class="kbd">%APPDATA%\\CueDeck</span></li>
        <li>Idiomas extra (override): <span class="kbd">Documentos\\CueDeck\\locales\\</span></li>
      </ul>
    </section>

    <p class="footer-note">
      Visual partilhado com o manual (<span class="kbd">assets/manual.css</span>).
      Actualize esta página quando mudar a identidade ou a mensagem de produto.
    </p>""",
        },
        "01-arranque.html": {
            "title": "01 · Arranque — CueDeck",
            "body": """    <div class="page-nav">
      <a href="index.html">← Índice</a>
      <a href="02-cues.html">Seguinte: Cues →</a>
    </div>
    <h1 class="page-title">01 · Arranque e projectos</h1>
    <section class="card">
      <h2>Ecrã de boas-vindas</h2>
      <p>Ao abrir a aplicação aparece o painel inicial:</p>
      <ul>
        <li><strong>Abrir recente</strong> — projectos desta máquina.</li>
        <li><strong>Abrir outro projecto…</strong> — ficheiro <span class="kbd">.cuedeck</span> (ou JSON legado).</li>
        <li><strong>Novo projecto</strong> — vazio, só com buses.</li>
        <li><strong>Modelo (demo)</strong> — cues e media de exemplo (sem autoplay).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Primeiros passos</h2>
      <ol>
        <li>Escolha um projecto no ecrã de boas-vindas.</li>
        <li>Abra <strong>Configurações → Áudio</strong> e corrija o Preflight check.</li>
        <li>Confirme o dispositivo e o patch em <strong>Saídas</strong>.</li>
        <li>Guarde com <span class="kbd">Ctrl+S</span> ou Ficheiro → Guardar.</li>
      </ol>
      <div class="callout warn">
        Se a sessão anterior não fechou limpo, aparece um aviso — o projecto
        <strong>não</strong> retoma som automaticamente.
      </div>
    </section>
    <p class="footer-note">Actualizar esta secção quando mudar o fluxo de boas-vindas ou o formato .cuedeck.</p>""",
        },
        "02-cues.html": {
            "title": "02 · Cues — CueDeck",
            "body": """    <div class="page-nav">
      <a href="01-arranque.html">← Arranque</a>
      <a href="index.html">Índice</a>
      <a href="03-pads.html">Pads →</a>
    </div>
    <h1 class="page-title">02 · Cues</h1>
    <section class="card">
      <h2>Lista e GO</h2>
      <ul>
        <li><strong>Clique numa linha</strong> — selecciona para edição (não dispara).</li>
        <li><strong>Preparar GO</strong> ou Enter — define a próxima cue (standby).</li>
        <li><strong>GO / Espaço</strong> — dispara a cue preparada.</li>
        <li><strong>Reproduzir</strong> — dispara directamente a selecção.</li>
        <li><strong>Nova cue</strong> — tipos (Áudio, Espera, Grupo, …).</li>
        <li>Arrastar na lista reordena (bloqueado com filtro ou em Espetáculo).</li>
      </ul>
      <p>Atalhos úteis: <span class="kbd">Ctrl+N</span> áudio, <span class="kbd">F2</span> renomear, <span class="kbd">Ctrl+F</span> filtro.</p>
    </section>
    <section class="card">
      <h2>Inspetor</h2>
      <p>Separadores <strong>Geral</strong>, <strong>Áudio</strong>, <strong>Saídas</strong>, <strong>Notas</strong>.
      Os campos confirmam ao perder o foco. Pode arrastar media da Biblioteca para o inspetor.</p>
    </section>
    <p class="footer-note">Actualizar quando houver novos tipos de cue ou gestos de lista.</p>""",
        },
        "03-pads.html": {
            "title": "03 · Pads — CueDeck",
            "body": """    <div class="page-nav">
      <a href="02-cues.html">← Cues</a>
      <a href="index.html">Índice</a>
      <a href="04-mixer-vst3.html">Mixer →</a>
    </div>
    <h1 class="page-title">03 · Pads</h1>
    <section class="card">
      <h2>Disparo tátil</h2>
      <p>Grelha de pads por páginas para efeitos e one-shots. O painel
      <strong>Em reprodução</strong> mostra instâncias activas (incluindo pausadas).</p>
      <div class="callout">Atalho de vista: <span class="kbd">Ctrl+2</span>.</div>
    </section>
    <p class="footer-note">Expandir com páginas, cores e mapeamento MIDI Learn quando estabilizar a UI.</p>""",
        },
        "04-mixer-vst3.html": {
            "title": "04 · Mixer e VST3 — CueDeck",
            "body": """    <div class="page-nav">
      <a href="03-pads.html">← Pads</a>
      <a href="index.html">Índice</a>
      <a href="05-biblioteca.html">Biblioteca →</a>
    </div>
    <h1 class="page-title">04 · Mixer e VST3</h1>
    <section class="card">
      <h2>Ganhos e buses</h2>
      <p>O Mixer controla gain, mute e solo dos masters. Em Espetáculo o motor é a fonte de verdade;
      o JSON sincroniza ao sair do modo.</p>
    </section>
    <section class="card">
      <h2>Inserts VST3</h2>
      <ul>
        <li>Seleccione um master, adicione um módulo e abra o edit controller.</li>
        <li>Pesquisa nas pastas VST3 padrão do Windows.</li>
        <li>Sample rate e dispositivos ficam em <strong>Configurações → Áudio</strong> — não no Mixer.</li>
      </ul>
      <div class="callout warn">Plugins em falta podem desactivar o processamento desse insert até religar o path.</div>
    </section>
    <p class="footer-note">Actualizar com presets no projecto e política de plugins em falta.</p>""",
        },
        "05-biblioteca.html": {
            "title": "05 · Biblioteca — CueDeck",
            "body": """    <div class="page-nav">
      <a href="04-mixer-vst3.html">← Mixer</a>
      <a href="index.html">Índice</a>
      <a href="06-configuracoes.html">Configurações →</a>
    </div>
    <h1 class="page-title">05 · Biblioteca</h1>
    <section class="card">
      <h2>Importar e usar</h2>
      <ul>
        <li><strong>Importar áudio…</strong> — vários ficheiros; também aceita arrasto do Explorador.</li>
        <li><strong>Nova cue Áudio</strong> — cria cue com o ficheiro seleccionado.</li>
        <li><strong>Atribuir à cue</strong> — liga o ficheiro à cue activa (cria cue se não houver).</li>
        <li>Arrastar um item da lista para uma linha de cue atribui o media.</li>
      </ul>
      <div class="callout">Vista dedicada: <span class="kbd">Ctrl+6</span>. Painel lateral na vista de Cues via Painéis.</div>
    </section>
    <p class="footer-note">Actualizar com pastas media/ fixas e religar ficheiros em falta.</p>""",
        },
        "06-configuracoes.html": {
            "title": "06 · Configurações — CueDeck",
            "body": """    <div class="page-nav">
      <a href="05-biblioteca.html">← Biblioteca</a>
      <a href="index.html">Índice</a>
      <a href="07-saidas.html">Saídas →</a>
    </div>
    <h1 class="page-title">06 · Configurações</h1>
    <section class="card">
      <h2>Cinco separadores</h2>
      <ul>
        <li><strong>Geral</strong> — nome do projecto, recentes, exports, auto-save, snapshots, <em>idioma da interface</em>.</li>
        <li><strong>Áudio</strong> — sample rate, buffer, dispositivos (até 4), patch embutido, preflight, gravação master.</li>
        <li><strong>MIDI</strong> — entrada/saída, Learn, clock.</li>
        <li><strong>Remoto</strong> — servidor HTTP, QR, clientes.</li>
        <li><strong>Sync</strong> — timecode / políticas (cosmético conforme marco).</li>
      </ul>
      <div class="callout">
        Os separadores pesados (Áudio / Remoto) mostram «A carregar…» e só então
        enumeram dispositivos ou geram QR — para a UI não ficar presa.
      </div>
    </section>
    <p class="footer-note">Actualizar quando um separador ganhar novas secções.</p>""",
        },
        "07-saidas.html": {
            "title": "07 · Saídas — CueDeck",
            "body": """    <div class="page-nav">
      <a href="06-configuracoes.html">← Configurações</a>
      <a href="index.html">Índice</a>
      <a href="08-projecto-versoes.html">Projecto →</a>
    </div>
    <h1 class="page-title">07 · Saídas / Routing</h1>
    <section class="card">
      <h2>Patch</h2>
      <p>Em <strong>Configurações → Áudio</strong> (ou atalho de Saídas) configure
      master → dispositivo → canais E/D e clique <strong>Aplicar saída</strong>.</p>
      <ul>
        <li>Dispositivos abrem-se em Configurações → Áudio.</li>
        <li>Canais começam em 1.</li>
        <li>Endpoint em falta não tem fallback silencioso — o preflight avisa.</li>
      </ul>
      <div class="callout warn">Alterar canais pode reiniciar o dispositivo e interromper áudio em Ensaio.</div>
    </section>
    <p class="footer-note">Actualizar com slots satélite e nomes de canal por dispositivo.</p>""",
        },
        "08-projecto-versoes.html": {
            "title": "08 · Projecto e versões — CueDeck",
            "body": """    <div class="page-nav">
      <a href="07-saidas.html">← Saídas</a>
      <a href="index.html">Índice</a>
      <a href="09-atualizacoes-idioma.html">Atualizações →</a>
    </div>
    <h1 class="page-title">08 · Guardar, pacote e versões</h1>
    <section class="card">
      <h2>Guardar</h2>
      <ul>
        <li><strong>Guardar</strong> — ficheiro .cuedeck (sem copiar media).</li>
        <li><strong>Guardar projecto com biblioteca…</strong> — pasta com <span class="kbd">media/</span>; ZIP opcional.</li>
        <li><strong>Auto-save</strong> — em Configurações → Geral (por omissão desligado).</li>
        <li><strong>Histórico de versões</strong> — até 10 entradas FIFO no menu Ficheiro.</li>
      </ul>
    </section>
    <section class="card">
      <h2>Media em falta</h2>
      <p>Ao abrir, o CueDeck pode pedir para localizar ficheiros um a um e grava os novos caminhos no projecto.</p>
    </section>
    <p class="footer-note">Actualizar com export/import de preferências de máquina.</p>""",
        },
        "09-atualizacoes-idioma.html": {
            "title": "09 · Atualizações e idiomas — CueDeck",
            "body": """    <div class="page-nav">
      <a href="08-projecto-versoes.html">← Projecto</a>
      <a href="index.html">Índice</a>
      <a href="sobre.html">Sobre →</a>
    </div>
    <h1 class="page-title">09 · Atualizações e idiomas</h1>
    <section class="card">
      <h2>Verificar atualizações</h2>
      <p>Ajuda → <strong>Verificar atualizações…</strong> consulta as GitHub Releases:</p>
      <ul>
        <li>Se está na última versão → mensagem «versão actualizada».</li>
        <li>Se há versão mais recente → pergunta se quer actualizar (ou abrir no GitHub).</li>
      </ul>
    </section>
    <section class="card">
      <h2>Idioma da interface</h2>
      <p>Em <strong>Configurações → Geral → Idioma da interface</strong>:</p>
      <ul>
        <li><strong>pt-PT</strong> (base), <strong>en-US</strong>, <strong>es-ES</strong>, <strong>fr-FR</strong>, <strong>de-DE</strong>.</li>
        <li>A escolha fica nesta máquina (<span class="kbd">app-preferences.json</span>), não no .cuedeck.</li>
        <li>Overrides: coloque JSON UTF-8 em <span class="kbd">Documentos\\CueDeck\\locales\\</span>.</li>
      </ul>
      <div class="callout">Detalhe técnico: <span class="kbd">docs/i18n.md</span>. Manual HTML: pastas em <span class="kbd">docs/manual/&lt;locale&gt;/</span>.</div>
    </section>
    <p class="footer-note">Actualizar quando houver novos códigos de idioma ou canais de release.</p>""",
        },
    },
}

# en-US, es-ES, fr-FR, de-DE — add as separate dict updates in continued file...
# For brevity the script imports extended translations from embedded strings below

exec(open(ROOT / "_generate_locales_data.py", encoding="utf-8").read())

def main():
    for locale in LOCALES:
        loc_dir = ROOT / locale
        loc_dir.mkdir(exist_ok=True)
        data = CONTENT[locale]
        for page in PAGES:
            key = "index" if page == "index.html" else ("sobre" if page == "sobre.html" else page)
            item = data[key]
            html = wrap(locale, page, item["title"], item["body"])
            (loc_dir / page).write_text(html, encoding="utf-8")
            print("wrote", loc_dir / page)

    # Remove legacy chapter HTML at manual root (keep landing index + sobre redirect)
    for page in PAGES:
        if page in ("index.html", "sobre.html"):
            continue
        p = ROOT / page
        if p.exists():
            p.unlink()
    print("done:", len(LOCALES) * len(PAGES), "locale pages")

if __name__ == "__main__":
    main()