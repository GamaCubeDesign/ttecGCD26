# Bancada de 27/11 — aquecedores por telecomando, pelo enlace SSH

Satélite montado (`obc-v2`), `ttcd` no rádio UDP da Pi (`./gama service link
ssh`), ground pela página (`./gama ground --ssh`). Software: ADR-0026, sem
commit ainda. Roteiro: `roteiro-aquecedores.md`.

## O DS18B20 não responde

- `/sys/bus/w1/devices/` só com `00-480000000000` e `00-c80000000000`
  (família 00 não existe: ruído no DQ), nenhum `28-…`.
- `pinctrl get 17`: `ip -- | lo` em repouso. Com o pull-up de 4,7 kΩ (R1 da
  `obc-v2`) devia ficar `hi`: DQ preso em 0 (curto, pull-up ausente ou
  sensor sem alimentação). Mesmo sintoma do SDA do I²C em 26/11.
- Driver e `config.txt` certos (`dtoverlay=w1-gpio,gpiopin=17`, `w1_gpio`
  e `w1_therm` carregados).

Por isso o `obcd` rodou com a opção de bancada `heater_without_sensor=1`, sem
limite de tempo, por um drop-in em
`/etc/systemd/system/obcd.service.d/bench-heater.conf` (apagar para o voo):
boot com `"heater_without_sensor":true,"heater_max_on_ms":0`.

## O comando: passou

| Hora | O quê |
|---|---|
| 14:12:39 | `obcd` reiniciado, GPIO23 `lo` (`heater` `why:"boot"`, `driven:true`) |
| 14:14:36 | **Ligar** na página: `ttcd` `tc SET_HEATER seq 3 OK`; `obcd` `heater on, why:"telecommand", driven:true`; GPIO23 `hi` |
| 14:23:47 | **Desligar** na página: `obcd` `heater off, why:"telecommand", driven:true`; GPIO23 `lo` |

GPIO23 lido por `pinctrl get 23` a cada 0,2 s na Pi.

## Os resistores não esquentaram: hardware

- 8 V presente em J1.33 da placa da bateria (`8V Liq`), sem corrente pelos
  aquecedores.
- O previsto (CDR §7.3.1 e BOM): 4 × 1 Ω / 5 W em série por placa,
  (8 − 1,2) V / 4 Ω ≈ **1,7 A**, ~2,9 W por resistor, ~13–14 W por placa.
- A base: o R3 de 4,7 kΩ da OBC (achado **A6**) leva o GPIO23 às duas bases:
  ≈ 0,4 mA no total, ~0,2 mA por TIP120, ou seja, ≤ ~0,2 A por placa
  (~0,16 W). 1,7 A pede 2–5 mA de base. Proposta: **R3 em 220 Ω** (~8,6 mA
  no total, ~4 mA por base, dentro dos 16 mA do GPIO); melhor ainda um
  resistor por placa.
- Corrente **zero**, e não ~0,1–0,2 A, aponta para mais um defeito. Medidas
  a fazer com o aquecedor ligado, contra o GND: pino 16 da Pi (3,3 V), J1.11
  (base, 1,2–1,4 V), coletor do TIP120 (~1 V conduzindo, 8 V se não), emissor
  (0 V). TIP120 em TO-220: B C E da esquerda para a direita, face escrita à
  frente.

## Pendente

- Medir a base e o coletor; trocar o R3 da OBC; repetir o passo 2 do roteiro.
- Consertar o DS18B20 (DQ em 0) e repetir o passo 3 (sensor em falha) sem a
  opção de bancada.
- Com o circuito funcionando, as duas placas são ~27 W do 8 V: o pack 2S de
  3200 mAh (~23 Wh) não dura uma hora só com os aquecedores.
