# ADR 0003 — Multi-interface em M0

- Estado: Aceite
- Data: 2026-11-12

## Contexto

O produto exige várias interfaces simultâneas. Neste PC não há ASIO SDK nem hardware de referência certificado.

## Decisão

1. `DeviceEndpointRegistry` modela múltiplos endpoints (`Interface A` ASIO simulado + `Interface B` WASAPI).
2. `resolve()` **nunca** faz fallback silencioso; erro explícito se o endpoint faltar ou estiver down.
3. O motor JUCE M0 abre o device default WASAPI para audição; a matriz multi-device real escala em M2.
4. Testes físicos ASIO ficam **pendentes** até SDK + hardware.

## Consequências

- Contrato de routing testável offline já em M0.
- Não se afirma sync sample-accurate entre duas placas físicas.
