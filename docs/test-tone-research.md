# Pesquisa — Tom de teste / soundcheck (item 10)

Data: 2026-12-15

## Fontes

- [Jun-Murakami/TestTone](https://github.com/Jun-Murakami/TestTone) (JUCE): seno + pink (Voss–McCartney), mute L/R, nível dBFS seguro (−18 por omissão).
- [NULL JSFX Test Signal](https://nulljsfx.tech/plugins/test-signal/): white/pink + canais Both/Left/Right; presets «Left Speaker» / «Right Speaker».
- [Sound On Sound — Audio Test Files](https://www.soundonsound.com/techniques/sos-audio-test-files): pink para calibração acústica; idents falados L/R para confirmar routing.

## Decisão CueDeck (actual)

Tons manuais (Iniciar / Parar), um de cada vez no master (Ensaio):

- Senoide — frequência livre **20 Hz…20 kHz**, escala **logarítmica**, tempo real; selector L+R / Só L / Só R
- Ruído rosa / White noise — idem canais
- **Soundcheck QDeck** (única opção; sem selector de canal):
  - Voz **sempre em inglês** em todos os idiomas da UI: «soundcheck QDeck left» / «soundcheck QDeck right»
  - + **2 s** rosa em cada lado; ciclo até Parar; sem misturar línguas nos WAV

WAVs embutidos: `soundcheck_enUS_l/r.wav` (inglês only). BinaryData: `CueDeckTestTones`.
