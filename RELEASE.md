# v1.0.1 — versão final (CubeDesign 2026)

**v1.0.1, 08/12/2026: só documentação, o ponto em que o repositório foi
arquivado.** O código é o mesmo da `v1.0.0`. O README, o PLANO (com o
encerramento de cada etapa), o progresso da bancada e os READMEs do `obcd` e
do `adsbd` passam a descrever o estado final; a lista de contribuidores foi
corrigida.

## v1.0.0

**08/12/2026.** Esta é a **versão final** do software de TT&C, OBC, payload
ADS-B e estação de solo do CubeSat da Gama Cube Design para a CubeDesign 2026
(provas na UNSAM, 24 a 27/11/2026). O desenvolvimento desta linha termina
aqui: o repositório fica como registro do que foi projetado, testado e levado
à competição. Correções posteriores, se houver, saem como `v1.0.x`.

De 28/04 a 08/12/2026: 286 commits, 24 ADRs, 54 suítes de teste no CTest,
zero avisos de compilação, limpo sob ASan e UBSan.

## Contribuidores

| Quem | O que |
| --- | --- |
| **Bruno Bragança dos Reis** | TT&C, protocolo e enlace LoRa; o software do OBC (`obcd`, desde 20/10); o payload ADS-B a bordo (`adsbd`); a estação de solo (ESP32, console, página); a bancada e a CLI `./gama`; ADRs, budgets e o CDR |
| **Pedro Victor Salerno** | O estimador de origem e destino das aeronaves e o seu dashboard (`ground/host/adsb/estimator/`), os pares de aeroportos e a conclusão combinada por fase, a integração do downlink ao vivo com o estimador |
| **Equipe do AOCS** | O firmware do ESP32 do AOCS, entregue em 25/11 (`flight/aocs/arduino/`): detumbling e vetor solar, com o painel Wi-Fi |
| **Equipes de hardware e antenas** | As placas em KiCad (`hardware/`), a placa nova do OBC e as antenas de 433,92 MHz e 1090 MHz |
| **Equipe de marketing** | A identidade visual (`docs/identidade_visual_gama.pdf`) que os relatórios e a página da ground seguem |

## O que foi feito

### A bordo (Raspberry Pi Zero 2 W)

- **`common/`**: um só codec de quadros (CRC-16, little-endian, sem alocação
  dinâmica) para o rádio e para o IPC, compilado na Pi e na ESP32; os bytes
  de cada registro fixados em `tests/test_vectors.c`. Protocolo versão 2
  (ADR-0013), IPC versão 3 (ADR-0026).
- **`ttcd`**: o enlace LoRa com ARQ (ADR-0007), telecomandos, telemetria
  escalonada por modo do OBC (ADR-0014), 433,92 MHz e 14 dBm (ADR-0015);
  núcleo puro, casca em `epoll`.
- **`flight/radio/`**: driver do SX1278 sobre spidev e GPIO chardev
  (ADR-0012), e o rádio UDP para rodar o satélite inteiro sem hardware.
- **`adsbd`**: supervisiona o `dump1090-fa`, decodifica e agrega as
  aeronaves a bordo — o downlink de 58 KB contra 7,3 MiB brutos (ADR-0003) —,
  grava o registro de bordo em NDJSON e, opcionalmente, a categoria do
  emissor pela porta AVR (ADR-0023, desligada por padrão).
- **`obcd`**: os modos da missão (Figura 44 do CDR), o burn-wire, os
  aquecedores por telecomando (ADR-0026), o DS18B20 na sua thread, o INA219 e
  o I²C emprestado ao ESP32 do AOCS (ADR-0016, ADR-0017).
- **`flight/conf/obc-v2/`**: a configuração de voo da placa nova do OBC,
  conferida fio a fio contra os layouts (`board_check.py`, no CTest).

### Em solo

- **Firmware da ESP32** (ESP-IDF, ADR-0018) e o console portável
  compartilhado com o `gs_cli`; suítes portáveis rodando na ESP32 e no QEMU.
- **Página central da ground** (`./gama ground`): o satélite sempre à vista,
  uma aba por prova (ADS-B, implantação, AOCS, sobrevivência), a estimativa
  da carga da bateria (ADR-0024).
- **ADS-B em solo**: o adaptador do downlink, o pipeline ao vivo e o
  estimador de origem e destino, com a classe inferida pela cinemática e a
  distância de decolagem pela subida (ADR-0019, ADR-0021, ADR-0022).

### Ferramentas e documentação

- **`./gama`**: a CLI da bancada (rede, Pi, serviços, rádio, antena, missão,
  `sim`/`replay`, e o enlace pelo SSH como plano B do LoRa).
- **`tools/analysis/`**: budget de enlace e de dados (`lora_budget.py
  --check` no CTest), emulação do downlink sobre capturas, carga da página.
- **`tools/live_traffic/`**: tráfego real da adsb.lol com uma verdade de
  origem e destino, para avaliar o estimador.
- **Documentos**: 24 ADRs (`docs/adr/`), budgets, o ICD OBC↔AOCS (rascunho),
  o CDR entregue em 11/10 (`docs/cdr/`), 31 relatórios para a equipe
  (`docs/relatorios/`) e a evidência de bancada dia a dia (`docs/vv/bancada/`).

## O que foi validado em hardware

- **07–09/10**: os seis passos da bancada de rádio a 0,8 m; o `dump1090-fa`
  a 21,9 % de um núcleo; a cadeia SDR → `adsbd` → `ttcd` → LoRa → ground.
- **16/11**: 20 aeronaves simuladas por `adsbd` → `ttcd` → LoRa → ESP32 →
  página: 0 de 359 quadros perdidos, latência p95 2,8 s, erro de trajetória
  p95 23 m.
- **22/11**, satélite montado (`obc-v2`): ping 10/10 na primeira tentativa,
  ACK perdido recuperado, duas missões pela página com todo TC aceito na
  primeira tentativa, 20 de 20 aeronaves na ground, erro de posição p95 14 m.
- **24/11**: teste de mecanismos (REG-07), o burn-wire pelo telecomando.
- **25/11**: com o LoRa fora, a missão de 600 s pelo enlace SSH na Pi real,
  com reboot no meio (não é evidência de RF).
- **27/11**: `SET_HEATER` liga e desliga o GPIO dos aquecedores de ponta a
  ponta.

## O que ficou em aberto

Registrado para quem pegar o projeto depois; cada item tem a sua nota de
bancada ou relatório.

- **LoRa**: o enlace de rádio parou em 25/11; as provas seguintes correram
  pelo SSH (`docs/vv/bancada/2026-11-25/notas.md`).
- **I²C do OBC**: o SDA preso em 0 V (antes, o SCL); o INA219 não dá leitura
  (`2026-11-22-i2c-scl-em-curto.html`, `docs/vv/bancada/2026-11-26/notas.md`).
- **DS18B20**: a linha DQ presa em 0; sem temperatura da bateria.
- **Aquecedores**: o GPIO comuta, mas não passa corrente; resistor de base
  R3 de 4,7 kΩ contra os ~220 Ω propostos (achado A6).
- **Antena de 1090 MHz**: não recebeu aeronaves no prédio; o ADS-B com
  hardware foi validado com `sbs_replay` no lugar do SDR.
- **AOCS**: o contrato I²C (ICD OBC↔AOCS) nunca foi integrado ao firmware da
  equipe do AOCS.
- **Documentos**: a ADR-0010 (armazenamento a bordo) e o ICD OBC↔TT&C não
  foram escritos; o status por requisito em `docs/requisitos.md` é o de
  19/09.
- **Bancada**: o drop-in `bench-heater.conf` na Pi (`heater_without_sensor`)
  é só de bancada e não deve ir a voo.

## Como reproduzir

```bash
git checkout v1.0.1
make && make check          # build, testes, ASan/UBSan e requisitos
make sim INPUT=<captura>    # o satélite inteiro no PC, operado pela página
```

O `ttcd` grava a versão (`git describe`) em cada log: a partir desta tag, ela
aparece como `v1.0.1` (ou `v1.0.0`, no checkout dessa tag).
