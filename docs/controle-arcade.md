# Controle arcade com Raspberry Pi Pico

Para um painel arcade (alavanca e botões), use um **Raspberry Pi Pico** por jogador com o [GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE), um firmware livre para controles arcade, no modo **XInput**. O Pico aparece no USB como controle de Xbox 360 (`045e:028e`), e o snes-pi-os o trata como qualquer controle de Xbox (driver `xpad`).

> **Estado:** testado no Pi em 2026-12-30, com dois Picos com o GP2040-CE v0.8.0 em modo XInput, numa imagem local: navegação no menu, os botões dos dois jogadores no **Teste - Controles**, Select + Start e o Home dos dois controles saindo do jogo.

## Ligação e gravação

Siga o guia do GP2040-CE: os pinos de cada botão, o arquivo `.uf2` para o Pico e o modo XInput. Cada chave liga o seu pino a um pino GND, sem resistor.

Os pinos do Pico trabalham com 3,3 V: nunca ligue 5 V neles (cuidado com botões iluminados, que usam 5 V ou 12 V no LED).

## No snes-pi-os

- **Menu:** A confirma, B volta, X favorita, Back troca o filtro, Start abre o menu do sistema.
- **Jogo:** vale a posição dos botões no controle do SNES: A do Xbox = B do SNES, B = A, X = Y, Y = X, LB = L, RB = R, Back = Select. Select + Start ou o Home saem e gravam o save, nos dois controles. Select + R grava o estado e Select + L carrega **(verificar)**.
- O `snes9x.cfg` do jogo é gerado pelo launcher pela numeração de cada controle (ver "Mapeamento" em [launcher.md](launcher.md)).
- Os outros modos do GP2040-CE (PlayStation, Switch, teclado) não foram testados **(verificar)**. No de PlayStation, X e Y do SNES devem sair trocados.

## Firmware próprio (até 2026-12)

Até 2026-12-30, o repositório tinha um firmware próprio para o Pico (`firmware/arcade/`), que imitava um controle USB estilo SNES, com dois jogadores num Pico só. Ele saiu em favor do GP2040-CE, que serve também em consoles como Xbox e PlayStation. A Release `arcade-v1.0.0` continua no GitHub, e o código está no histórico do git (commit `e68ff72` da `main`).
