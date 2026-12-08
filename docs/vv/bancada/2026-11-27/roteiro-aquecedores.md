# Aquecedores por telecomando, pelo enlace SSH (27/11)

O que verificar: os aquecedores ligam e desligam só pelo telecomando
`SET_HEATER` (ADR-0026), o estado real desce no HK, e o `obcd` desliga
sozinho se o DS18B20 falhar. Tudo pelo enlace SSH (o LoRa está fora desde
25/11): o `ttcd` no rádio UDP da Pi e a ground no console da Pi, a página no
PC.

Placa `obc-v2`: aquecedores no **GPIO23** (TIP120, J1.11 para as duas placas
de bateria), DS18B20 no **GPIO17** (1-Wire). O `tmp/controle_termico.py` não
entra: ele acionava o GPIO17, que nesta placa é o 1-Wire.

## 0 · Instalar

No PC, na raiz do repositório:

```bash
./gama pi sync                 # o código novo na Pi
./gama board install           # compila na Pi, make install, a config da obc-v2 (mostra o diff antes)
./gama service restart         # ttcd, obcd e adsbd juntos: o IPC agora é a versão 3
./gama service link ssh        # o ttcd no rádio UDP da Pi (se ainda não estiver)
./gama doctor
```

O `ttcd` e o `obcd` precisam ser da mesma versão: um `obcd` antigo é
recusado no HELLO e o HK mostra `obcd ligado ao ttcd: não`.

Se o `/etc/gama/obcd.conf` ainda tiver `heater_on_below_ccel` ou
`heater_off_above_ccel`, o `obcd` sobe assim mesmo e avisa no journal:

```bash
./gama service logs obcd       # "heater_on_below_ccel/heater_off_above_ccel ignored"
```

## 1 · A página

```bash
./gama ground --ssh
```

Aba **OBC**, cartão **Temperaturas**: a temperatura da bateria, a linha
**Aquecedores** (`DESLIGADOS` no boot) e os botões **Ligar** / **Desligar**.
Ligue o **HK rápido (2 s)** no cartão da carga para ver cada mudança em
~2 s em vez de 10 s.

Para acompanhar o pino na Pi, noutro terminal:

```bash
./gama pi ssh
watch -n 0.5 pinctrl get 23    # hi = ligado, lo = desligado
```

## 2 · Ligar e desligar

| Passo | Esperado | Anotar |
|---|---|---|
| a. Com o DS18B20 lendo (a temperatura aparece na página), **Ligar** | ACK `SET_HEATER OK`; GPIO23 `hi`; a página mostra `LIGADOS` no próximo HK; LED ou multímetro na base do TIP120 | hora, temperatura, tempo até o HK mostrar |
| b. Esperar 2 min | continua ligado; a temperatura sobe (o DS18B20 está perto dos resistores) | temperatura no início e no fim |
| c. **Desligar** | GPIO23 `lo`; `DESLIGADOS` no HK | |
| d. **Ligar** em outro modo: `mode survival`, **Ligar**, `mode task_done` | o modo muda e o aquecedor fica como estava | |

No log do `obcd` (`/var/lib/gama/obcd.jsonl`, ou `./gama pi fetch` depois),
cada passo é uma linha `heater` com `"why":"telecommand"` e
`"driven":true`. `"driven":false` quer dizer que o GPIO não foi escrito
(linha errada no `obcd.conf`): o HK então continua `DESLIGADOS`.

## 3 · O sensor falha com o aquecedor ligado

| Passo | Esperado |
|---|---|
| a. **Ligar**, conferir `LIGADOS` | |
| b. Tirar o DS18B20 (ou o fio de dados do GPIO17) | em até ~10 s (`temp_stale_ms`) o GPIO23 vai a `lo`; no log, `temp_fault` e depois `heater` com `"why":"sensor fault"`; a página mostra a temperatura `—` e `DESLIGADOS` |
| c. Repor o sensor | `temp_ok` no log; o aquecedor **continua desligado** |
| d. **Ligar** de novo | liga |
| e. Sem o sensor, **Ligar** | ACK OK do `ttcd`, mas o `obcd` recusa: `heater_refused` no log, GPIO23 continua `lo`, HK `DESLIGADOS` |

## 4 · Reinício

`./gama service restart` com o aquecedor ligado: o `obcd` volta em
`PRE_TEST` com o aquecedor **desligado** (linha `heater` com
`"why":"boot"`).

## Resultado

Registrar em `docs/vv/bancada/2026-11-27/notas.md` e, se passar, a última
linha da tabela de verificação da ADR-0026 deixa de ser "pending".
