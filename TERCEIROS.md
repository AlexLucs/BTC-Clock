# Componentes de terceiros

O BTC Clock é distribuído sob a [PolyForm Noncommercial 1.0.0](LICENSE.md). Essa licença **não** se aplica ao que segue, que continua sob a licença dos seus autores (textos na pasta [`licencas`](licencas)).

## No código deste repositório

| Arquivo | Origem | Licença |
|---|---|---|
| `firmware/BTC_Clock/tls_enxuto.cpp` e `tls_enxuto.h` | Baseados no `WiFiClientSecure` do core ESP8266 para Arduino, © 2018 Earle F. Philhower, III, e no `ssl_io.c` da BearSSL, © 2016 Thomas Pornin. Modificados em 2026 por AlexLucs | LGPL 2.1 ou posterior; partes da BearSSL: MIT |
| `firmware/BTC_Clock/fontes.h` | Gerado a partir da fonte Inter 4.1, © 2016 The Inter Project Authors | SIL OFL 1.1 |

## Só no firmware compilado (`.bin`)

| Componente | Licença |
|---|---|
| [Core ESP8266 para Arduino 3.1.2](https://github.com/esp8266/Arduino/tree/3.1.2) e suas bibliotecas | LGPL 2.1 ou posterior, na maior parte |
| [BearSSL](https://bearssl.org) | MIT |
| [lwIP](https://savannah.nongnu.org/projects/lwip/) | BSD de 3 cláusulas |
| SDK NONOS da Espressif | MIT da Espressif, só para uso em ESP8266 |

## Permissão adicional

Quem recebe o firmware pode modificá-lo para uso próprio, recompilá-lo com versões modificadas das bibliotecas LGPL e fazer engenharia reversa para depurar essas modificações, como a LGPL 2.1 exige. O código-fonte e os scripts para recompilar estão neste repositório (`build/`).
