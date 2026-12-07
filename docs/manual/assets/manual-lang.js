(function () {
  var KEY = "cuedeck.manual.lang";
  var LOCALES = ["pt-PT", "en-US", "es-ES", "fr-FR", "de-DE"];

  function localeFromPath() {
    var m = location.pathname.match(/\/(pt-PT|en-US|es-ES|fr-FR|de-DE)\//);
    return m ? m[1] : null;
  }

  function saveLocale(code) {
    try {
      localStorage.setItem(KEY, code);
    } catch (e) {}
  }

  function initLangSwitch() {
    var nav = document.querySelector(".lang-switch");
    if (!nav) return;
    var cur = localeFromPath();
    nav.querySelectorAll("a[data-lang]").forEach(function (a) {
      if (a.getAttribute("data-lang") === cur) {
        a.classList.add("is-active");
        a.setAttribute("aria-current", "true");
      }
      a.addEventListener("click", function () {
        saveLocale(a.getAttribute("data-lang"));
      });
    });
  }

  function resolvePreferredLocale() {
    try {
      var saved = localStorage.getItem(KEY);
      if (saved && LOCALES.indexOf(saved) >= 0) return saved;
    } catch (e) {}
    var raw = (navigator.language || navigator.userLanguage || "").toLowerCase();
    if (raw.indexOf("pt") === 0) return "pt-PT";
    if (raw.indexOf("es") === 0) return "es-ES";
    if (raw.indexOf("fr") === 0) return "fr-FR";
    if (raw.indexOf("de") === 0) return "de-DE";
    if (raw.indexOf("en") === 0) return "en-US";
    return "pt-PT";
  }

  window.CueDeckManualLang = {
    KEY: KEY,
    LOCALES: LOCALES,
    resolvePreferredLocale: resolvePreferredLocale,
    saveLocale: saveLocale,
  };

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initLangSwitch);
  } else {
    initLangSwitch();
  }
})();