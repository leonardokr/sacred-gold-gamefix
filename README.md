# Sacred Gold GameFix

Mod para o **Sacred Gold** que corrige bugs conhecidos em missões do jogo original em tempo de execução, carregado via [Sacred Gold Mod Loader](https://github.com/leonardokr/sacred-gold-mod-loader).

## Correções

- **O Pergaminho de Mhic'Dar-Mon (`QID 2411`):** Destranca o portão da masmorra nas catacumbas sob a abadia de Khorad-Nur caso o jogador tenha entrado no local antes de aceitar a missão com Gulak.
- **A Pintura de Mascarell (`QID 601 / 1601`):** Corrige a entrega do item para que Janosch aceite a pintura recuperada.
- **O Enigma no Deserto (`QID 10260`):** Corrige o gatilho da missão caso o jogador colete a água antes de falar com Trevill.

## Instalação

1. Instale o [Sacred Gold Mod Loader](https://github.com/leonardokr/sacred-gold-mod-loader) (`version.dll` na raiz do jogo).
2. Copie `sacred-gamefix.dll` para a pasta `mods/`.
3. (Opcional) Copie `sacred_gamefix.ini` para a raiz do jogo se desejar desativar alguma correção.

## Configuração (`sacred_gamefix.ini`)

```ini
[Fixes]
AutoFixMhicDarMonGate=1
AutoFixPaintingQuest=1
AutoFixDesertRiddleQuest=1
```
