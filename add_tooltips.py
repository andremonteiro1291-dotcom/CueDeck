import re

path = r"c:\Users\andre\Desktop\CueDeck\src\ui\views\SettingsView.cpp"
with open(path, 'r', encoding='utf-8') as f:
    content = f.read()

# Add tooltip to sampleRateBox
content = content.replace(
    'sampleRateBox.setSelectedId(48000, juce::dontSendNotification);\n  addAndMakeVisible(sampleRateBox);',
    'sampleRateBox.setSelectedId(48000, juce::dontSendNotification);\n  sampleRateBox.setTooltip(cuedeck::u8s(u8"Taxa de amostragem do motor de áudio (não altera ficheiros gravados)"));\n  addAndMakeVisible(sampleRateBox);')

# Add tooltip to bufferBox
content = content.replace(
    'bufferBox.setSelectedId(256, juce::dontSendNotification);\n  addAndMakeVisible(bufferBox);',
    'bufferBox.setSelectedId(256, juce::dontSendNotification);\n  bufferBox.setTooltip(cuedeck::u8s(u8"Tamanho do buffer de áudio (menor = menos latência, mais risco de xruns)"));\n  addAndMakeVisible(bufferBox);')

# Add tooltip to stopFadeBox
content = content.replace(
    'stopFadeBox.setSelectedId(100, juce::dontSendNotification);\n  addAndMakeVisible(stopFadeBox);',
    'stopFadeBox.setSelectedId(100, juce::dontSendNotification);\n  stopFadeBox.setTooltip(cuedeck::u8s(u8"Tempo de fade ao parar todas as vozes (Stop All)"));\n  addAndMakeVisible(stopFadeBox);')

with open(path, 'w', encoding='utf-8') as f:
    f.write(content)

print("Sample rate, buffer, stopFade tooltips added")