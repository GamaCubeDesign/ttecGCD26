# Bancada — testes em hardware

Evidência dos testes do TT&C no hardware de verdade: a Raspberry Pi Zero 2 W,
os dois RA-02, o NESDR Nano 3 e a ESP32 da ground. O procedimento das
etapas 1 a 7 é o
[roteiro de testes na Raspberry Pi](../../relatorios/2026-10-05-roteiro-testes-raspberry.html);
o das etapas 8 a 15, o [roteiro de novembro em HTML](../../relatorios/2026-11-05-roteiro-bancada.html) (revisado em 05/11, com a ground separada da Pi)
(resumo em [`roteiro-2026-11.md`](roteiro-2026-11.md)). Os passos
da bancada dos rádios estão em `flight/ttcd/README.md`.

## Como a pasta se organiza

Uma pasta por dia de bancada, `AAAA-MM-DD/`, com:

| Arquivo | De onde vem |
|---|---|
| `notas.md` | escrito à mão: montagem, resultados de cada etapa, problemas — o que os logs não contam |
| `HHMMSS-<passo>-ttcd.jsonl`, `HHMMSS-<passo>-ground.jsonl` | cada passo do `make bench`, um par por passo |
| `HHMMSS-toa.txt` | tempo no ar medido × modelo (passo 2) |
| `ganho.txt`, `cpu.txt` | varredura de ganho e CPU do `dump1090` (etapa 5) |
| `adsb.ndjson`, `adsbd.jsonl`, `manual-*.jsonl` | `adsbd` com o SDR e a cadeia completa (etapas 6 e 7) |
| `antena/<antena>-HHMMSS/` | `./gama antenna check`: a antena de 1090 MHz no SDR, sem o satélite (abaixo) |

Os logs são gravados na Pi, em `~/ttec/docs/vv/bancada/`, e chegam aqui com
`make pi-fetch` (os alvos `make pi-bench-…` já fazem isso no fim). O
`make pi-sync` nunca toca nesta pasta na Pi, então os logs de lá não se perdem.

## Teste da antena de 1090 MHz (`./gama antenna check`)

Responde uma pergunta só: **a antena entrega aeronaves ao SDR?** Roda no PC ou na
Pi, sem satélite e sem o `adsbd`: `./gama antenna check` no PC e
`./gama antenna check --pi` na Pi, que recusa enquanto o `adsbd` segura o SDR
(`./gama service stop adsbd` antes), grava com a data do PC e traz os logs
(`--antenna`, `--secs`, `--gain`, `--lat`/`--lon`, `--no-reference`). Era
`make sdr-check` até 24/11.

```bash
./gama antenna check --antenna cots              # 60 s com a antena COTS
./gama antenna check --antenna gama --secs 120   # a nossa, por 2 min
./gama antenna compare                           # todas as medições lado a lado
```

1. **A referência:** com internet, as aeronaves que a OpenSky vê num raio de
   150 km do receptor naquele momento. Sem internet, o teste roda igual e o
   veredito diz que não houve referência.
2. **O `dump1090`** por `SDR_SECS` segundos, ganho máximo (49,6 dB), Mode A/C ligado.
3. **O veredito**, pelo que prova a antena: mensagens com CRC certo e aeronaves com
   posição.

| Veredito | Quando |
|---|---|
| **APROVADA** | pelo menos uma aeronave com posição; o resumo diz o alcance |
| **RECEBE** | mensagens com CRC certo, mas nenhuma posição: repetir por mais tempo ou num lugar mais aberto |
| **REPROVADA** | nenhuma mensagem, com a OpenSky vendo uma aeronave no ar a até 100 km: antena, cabo ou conector |
| **INCONCLUSIVO** | nenhuma mensagem, e nenhuma aeronave perto na referência, ou sem referência |

Os preâmbulos e as respostas Mode A/C **não** contam como prova: com ganho máximo,
o ruído do próprio receptor gera preâmbulos falsos (em 18/11, 159 025 preâmbulos
para 18 mensagens com CRC certo em 10 s). Não há medida com a antena retirada: uma
entrada sem carga não é uma referência confiável.

Tudo fica em `AAAA-MM-DD/antena/<antena>-HHMMSS/`: `resumo.txt` e `resumo.json`,
a referência (`referencia.json`), as aeronaves a cada 5 s (`aeronaves/`) e a saída
do `dump1090` compactada (`dump1090.txt.gz`). As distâncias supõem o receptor na FGA
(−15,99, −48,04); em outro lugar, `SDR_OPTS="--lat … --lon …"`.

## Progresso

Etapas do roteiro. ✅ feito · ⏳ parcial · ❌ falhou · — não feito.
**Encerrado em 08/12/2026** (versão final, `RELEASE.md`): o que está ⏳ ou —
ficou assim.

| Etapa | O que prova | Estado | Onde |
|---|---|---|---|
| 1 · Conectar e preparar a Pi | o PC comanda a Pi; sistema, data e SPI conferidos | ✅ 07/10 | [notas](2026-10-07/notas.md#etapa-1) |
| 2 · O código na Pi | compila e passa nos testes no compilador da Pi | ✅ 07/10 — 23/23 nos dois builds, citações 71/71; na Pi o ASan é impossível e roda só o UBSan, que achou um defeito no `test_tm` (corrigido) | [notas](2026-10-07/notas.md#etapa-2) |
| 3 · Ligar os dois rádios | a fiação está certa | ✅ 09/10 — com placa perfurada (na protoboard nenhum chip respondia); 80 cm | [07/10](2026-10-07/notas.md#etapa-3), [09/10](2026-10-09/notas.md) |
| 4 · A bancada dos rádios | tempo no ar, PER, troca de taxa, ACK perdido, LBT (HLR-COMM-01, HLR-COMM-03; aceite dos ADRs 0007 e 0012) | ✅ 09/10 — os 6 passos: ToA ≤ 1,9%, PER 0 em ~2,2 mil frames por sentido, 7/7 trocas, ACK perdido recuperado (23 s), LBT header = preamble; driver corrigido (RX on-going) | [notas](2026-10-09/notas.md) |
| 5 · O SDR e o dump1090 | o receptor funciona; ganho; CPU do `dump1090` (risco do PLANO 3.4) | ✅ 09/10 — dump1090-fa 11.1, 0 amostras perdidas, **CPU 22% de um núcleo**, 46 °C; ganho inconclusivo (0–3 aeronaves), fica `-10` | [notas](2026-10-09/notas.md#etapa-5--o-sdr-e-o-dump1090) |
| 6 · O `adsbd` com o SDR | o daemon com o hardware de verdade | ✅ 09/10 — sobe o dump1090-fa real, `sbs_up` em 1 s, 24 mensagens de 2 aeronaves gravadas, parada limpa | [notas](2026-10-09/notas.md#etapa-6--o-adsbd-com-o-sdr-1120-a-1125-) |
| 7 · ADS-B real pelo LoRa real | a cadeia da missão, em hardware (bônus) | ✅ 09/10 — SDR → `adsbd` → `ttcd` → LoRa → ground, `SET_TIME` e âncora de ponta a ponta, 0 perdas; ⚠️ sem `TM_TRACKS`: o único avião não mandou posição | [notas](2026-10-09/notas.md#etapa-7--ads-b-real-pelo-lora-real-1130-a-1134--a-cadeia--sem-tracks) |
| 8 · O código novo na Pi | protocolo v2, `obcd`, ground na ESP32: compila e passa no compilador da Pi | ✅ 05/11 — 38/38 nos dois builds (normal e UBSan), citações 71/71, sem warnings; 3 min 54 s | [notas](2026-11-05/notas.md) |
| 9 · Os rádios em 433,92 MHz | os seis passos na frequência nova (ADR-0015) | — não feito como roteiro; o enlace em 433,92 MHz funcionou no satélite em 16 e 22/11 (etapas 11, 12 e 16) | [roteiro](roteiro-2026-11.md) |
| 10 · A ESP32 | as suítes portáveis na placa (TTC-16); o firmware da ground | ⏳ 05/11 — as 11 suítes passam na ESP32 com as contagens do PC (TTC-16); o rádio B responde (`reset=14 dio0=27`), depois de um defeito de firmware corrigido (`polling_start`) e de um contato intermitente sem causa identificada | [notas](2026-11-05/notas.md) |
| 11 · Os rádios com a ESP32 de ground | os seis passos com a ground das provas (ADR-0018) | ⏳ 22/11 — no satélite montado, **nos pinos da placa**: ping 10/10 na 1ª tentativa, 281 ms; ACK perdido recuperado em 20,9 s (11 tentativas); faltam ToA, PER, trocas e LBT. Em 16/11, com o `.conf` da placa sobre a fiação de outubro, 9 de 10 precisaram de 2 tentativas | [22/11](2026-11-22/notas.md), [16/11](2026-11-16/notas.md) |
| 12 · Os três daemons pelo modo | a Figura 44 em hardware; o `adsbd` seguindo o modo (ADR-0014, ADR-0016) | ⏳ 16/11 — o ramo da missão: `SET_TIME` → `SET_MODE` pelo botão da interface, `MISSION_ADSB` por 600 000 ms, `MISSION_DOWNLINK` com roster e estatísticas, volta a `PRE_TEST`; faltam os outros modos. 22/11: no satélite montado, pelo `./gama mission` e pelos serviços de voo, todos os TC na 1ª tentativa, uma transição no `obcd` por `SET_MODE`, o downlink também pelo TC | [16/11](2026-11-16/notas.md), [22/11](2026-11-22/notas.md) |
| 13 · O `obcd` com sensores e LEDs | V, I e temperatura (OBC-7), termostato, burn-wire, saídas após `kill -9`, NACK do I²C (ADR-0017); a corrente do burn-wire numa réplica (P2) | ⏳ 05/11 — INA219 e DS18B20 detectados; pulso de 5000 ms; entra e sai de `ENV_SURVIVAL`; EIO no I²C vazio (o `obcd` só reconhece `EREMOTEIO`/`ENXIO`); o DS18B20 deixou de responder (DQ sem pull-up), A3–A6, A8 e A10 pendentes. ❌ 22/11, no satélite montado: o SCL do I²C fica em 0 V mesmo com o `obcd` parado (curto ao GND, a confirmar com multímetro), o INA219 não responde | [05/11](2026-11-05/notas.md), [22/11](2026-11-22/notas.md) |
| 14 · A corrente do RA-02 a 14 dBm | o orçamento de potência (CDR, Tabela 13: 110 mA) | — | [roteiro](roteiro-2026-11.md) |
| 15 · Os serviços (opcional) | as unidades do systemd e o watchdog na Pi | ⏳ 25/11 — a unit do `ttcd` com o drop-in do SSH: o reinício em loop no LoRa, o limite de partidas do systemd e o reboot (etapa 17); falta o watchdog | [25/11](2026-11-25/notas.md), [roteiro](roteiro-2026-11.md) |
| 16 · A cadeia ADS-B com 20 aeronaves | `adsbd` → `ttcd` → LoRa → ESP32 → interface → estimador, com o SDR trocado pelo `sbs_replay` (HLR-ADS-07, HLR-ADS-08) | ✅ 16/11 — 359 quadros, 0 perdidos; latência p95 2,8 s; trajetória com erro p95 de 23 m e 0,11 s; ⚠️ o estimador erra sem a categoria, que não chega à ground; ❌ a antena não recebe aviões (etapa 5 a refazer). 22/11, no satélite montado: 20 de 20 aviões na ground, erro de posição p95 de 14 m e 10 m em duas missões | [16/11](2026-11-16/notas.md), [22/11](2026-11-22/notas.md), [roteiro](roteiro-adsb-2026-11.md) |
| 17 · O enlace pelo SSH (plano B) | com o LoRa quebrado, o satélite operado pela página pelo SSH: o `gama-link`, os serviços, a queda do ssh, o reboot; não é evidência de RF | ⏳ 25/11 — só a placa do OBC: a missão de 600 s pelos serviços com todos os TC aceitos; a página volta sozinha da queda do ssh (13 s) e do reboot (48 s); ❌ a 1ª troca a partir do LoRa em loop caiu no limite de partidas do systemd, e a hora do satélite atrasava de 0,5 a 4,4 s: os dois corrigidos, falta conferir na Pi | [notas](2026-11-25/notas.md) |
| 18 · A prova de mecanismos (REG-07) | o burn-wire pelo telecomando, no satélite montado | ✅ 24/11 — com o R2 de 4,7 kΩ o fio não rompia o nylon (achado A5); com o R2 trocado por uma ponte e `burnwire_ms = 750`, o mecanismo funcionou | [notas](2026-11-24/notas.md) |
| 19 · O I²C do OBC e a linha de base do ADS-B | por que a bateria "caiu a 0 V"; a captura contra o downlink emulado | ❌ 26/11 — o SDA do I²C preso em 0: o INA219 sem leitura (o `obcd` passou a tratar isso como falha, `e9d4d2c`); ✅ a linha de base do ADS-B e a categoria a bordo emulada | [notas](2026-11-26/notas.md) |
| 20 · Os aquecedores por telecomando | `SET_HEATER` de ponta a ponta pelo SSH (ADR-0026) | ⏳ 27/11 — o GPIO23 liga e desliga pelo TC; os aquecedores não esquentaram (8 V presentes, sem corrente; R3 de 4,7 kΩ, achado A6); o DS18B20 mudo (DQ preso em 0) | [notas](2026-11-27/notas.md) |

## A Pi da bancada

Conferido em 07/10/2026; atualize quando mudar.

| | |
|---|---|
| Placa | Raspberry Pi Zero 2 W Rev 1.0 · 415 MB de RAM utilizáveis · 4 núcleos |
| Sistema | Debian 13 (trixie), **arm64**, kernel 6.18.34+rpt-rpi-v8 |
| Ferramentas | gcc 14.2.0 (o PC: gcc 16.2.1), CMake 3.31.6 |
| Swap | 415 MB em zram |
| Acesso | `pi@gamapi.local`, por ssh com chave; rede `gama-bancada`, o ponto de acesso do PC (seção abaixo); reserva: o hotspot do celular |
| Console local | monitor pelo micro-HDMI, para ver a rede (`nmcli device status`) sem ssh |
| Usuários | `pi` nos grupos `spi`, `gpio` e `plugdev`; `gama` (serviço) em `spi` e `gpio` |

## Rede da bancada: o PC como ponto de acesso

A Pi Zero 2 W não tem porta de rede, e o hotspot do celular é lento e
instável. A solução adotada em 07/10: **o PC vira o ponto de acesso Wi-Fi**,
a Pi se conecta nele, e o PC repassa a ela a internet que recebe pelo cabo.

```
Pi (wlan0, 10.42.0.x) ──Wi-Fi 2,4 GHz── PC (wlp2s0, 10.42.0.1) ──cabo── rede da universidade
```

No NetworkManager isso é uma conexão com `ipv4.method shared`: ele sobe o
Wi-Fi em modo AP, roda um `dnsmasq` próprio que entrega endereço (DHCP) e DNS
à Pi, liga o encaminhamento de pacotes e faz NAT para a saída do PC. A rede da
universidade só enxerga o PC.

- **Sem o cabo, a bancada funciona igual** (ssh, `make pi-…`, os rádios); só a
  Pi fica sem internet — sem `apt` e sem acertar a hora pela rede.
- O nome `gamapi.local` continua resolvendo (mDNS), então `local.mk` e
  `~/.ssh/config` não mudam.

### Uma vez, no PC

Valores deste PC: Wi-Fi `wlp2s0`, cabo `eth0`, firewall `ufw`. Troque `SENHA`
por uma de 8 caracteres ou mais, a mesma no PC e na Pi.

```bash
# o NetworkManager usa o dnsmasq para o DHCP da rede shared — instalar, não ativar o serviço
sudo pacman -S --needed dnsmasq

# o ufw bloqueia por padrão o DHCP e o DNS que chegam pelo Wi-Fi e o repasse Wi-Fi → cabo
sudo ufw allow in on wlp2s0 to any port 67 proto udp
sudo ufw allow in on wlp2s0 to any port 53
sudo ufw route allow in on wlp2s0 out on eth0

# o ponto de acesso: 2,4 GHz (a Pi Zero 2 W não tem 5 GHz), WPA2 (ela lida mal com WPA3),
# autoconnect no (não sobe sozinho a cada boot do PC)
nmcli con add type wifi ifname wlp2s0 con-name bancada-ap autoconnect no ssid gama-bancada \
    802-11-wireless.mode ap 802-11-wireless.band bg 802-11-wireless.channel 6 \
    wifi-sec.key-mgmt wpa-psk wifi-sec.proto rsn wifi-sec.pairwise ccmp wifi-sec.group ccmp \
    wifi-sec.psk "SENHA" ipv4.method shared ipv6.method disabled
```

### Uma vez, na Pi

Pelo ssh, **enquanto ela ainda está em outra rede** (sem monitor, não há outro
jeito de entrar depois):

```bash
sudo nmcli con add type wifi ifname wlan0 con-name gama-bancada ssid gama-bancada \
    wifi-sec.key-mgmt wpa-psk wifi-sec.psk "SENHA" connection.autoconnect-priority 20
```

A prioridade 20 (as outras redes estão em 0) faz a Pi preferir a
`gama-bancada` no boot ou quando perde a rede atual. Já conectada em outra, ela
não troca sozinha.

### A cada sessão

```bash
nmcli con up bancada-ap      # no PC: o Wi-Fi do PC sai da rede em que estava; o cabo segue
nmcli con down bancada-ap    # no fim: o Wi-Fi do PC volta para a rede de costume
```

### A Pi conectou? Sem monitor, pelo PC

```bash
iw dev wlp2s0 station dump | grep -E 'Station|signal:'   # aparelhos associados, com o sinal
journalctl -b -u NetworkManager | grep DHCPACK            # o endereço que a Pi recebeu
ssh pi@gamapi.local hostname -I
```

### Se a Pi não aparecer

Ela guarda a rede do celular. Ligue o hotspot do celular e rode
`nmcli con down bancada-ap` no PC: os dois voltam para o celular, e o ssh
volta a funcionar.

### Medido em 07/10/2026

| | |
|---|---|
| Endereço da Pi | 10.42.0.75 |
| Sinal no PC | −53 dBm, 52 Mbit/s (MCS 5) |
| Internet da Pi | HTTP 200 de `deb.debian.org` em 0,25 s; DNS ok |
| `ping` para fora | não responde: a rede da universidade bloqueia ICMP — sem efeito para a bancada |
| Hora | sincronizada (`System clock synchronized: yes`) |
