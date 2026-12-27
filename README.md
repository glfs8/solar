# Lunar

Setlist de palco para o Ableton Live 11 e 12, em massinha, com timecode LTC. VST3 e AU para Mac, mais um script que o Live carrega.

## Instalar

1. Na aba **Actions**, abra a última execução verde e baixe `Install-Lunar`.
2. Abra o `Install Lunar.pkg`. Ele instala o plugin em `~/Library/Audio/Plug-Ins` e o script em `~/Music/Ableton/User Library/Remote Scripts`, sem pedir senha. Se a sua User Library fica em outro lugar, copie a pasta `Live/Lunar` para `Remote Scripts` dentro dela.
3. O instalador não é notarizado pela Apple. Se o Mac bloquear, vá em Ajustes do Sistema > Privacidade e Segurança e clique em Abrir Mesmo Assim.
4. Reabra o Live. Em Settings > Link, Tempo & MIDI, escolha **Lunar** num slot de Control Surface. Input e Output ficam em None.
5. Crie uma track de áudio vazia, ponha o Lunar nela e escolha de onde vem o timecode.

### Timecode já gravado (padrão)

No Lunar dentro da track, abra a seta do dispositivo, ligue **Sidechain** e escolha a track do LTC em **Audio From**. O Lunar lê a hora, mostra na tela e passa o sinal adiante sem mexer nele. Use só um dos dois caminhos para a luz: a saída da track do Lunar ou a da track do LTC. Também funciona pôr o Lunar na própria track do LTC, sem sidechain. Os clips de LTC precisam estar com Warp desligado.

Se entrar áudio que não é LTC, o Lunar corta em um quarto de segundo. A hora de cada música é a da gravação.

### Timecode gerado

Em lua > ltc > **generated**, o Lunar cria o sinal, com uma hora fixa por música.

Use um Lunar só por projeto.

## Locators

- `Nome / 3:42 / Dm` é uma música.
- `refrão`, sem barra, é uma parte da música de cima.
- `! troca de violão` é um aviso: aparece na tela 10 segundos antes, com contagem.
- `end` ou `fim` marca onde a música acaba. Sem ele, vale a duração do nome, encostada no compasso mais perto.

Ponha os locators em cima do compasso.

O setlist começa vazio. No botão **locators** aparecem todos os do projeto: clique para pôr ou tirar, na ordem que quiser. Com **all**, dá para escolher também um locator sem duração. Nesse caso o tempo conta até a próxima música. O setlist vai salvo com o projeto e não mexe no Arrangement.

## No show

- **play** é o único que começa uma música.
- **next, prev** e clicar numa música: com o som tocando, só marcam a próxima. Com o som parado, vão até ela e esperam o play.
- **stop**: um toque para na hora. Depois ele espera na marcada ou, se não houver, no começo da mesma música.
- O Lunar **não para sozinho**. Se você não parar, a timeline segue. Quando ela vai trazer uma música que não é a vez, aparece um aviso grande nos últimos 10 segundos.
- **go** em uma música: emenda na próxima do setlist, em qualquer ordem. Vem desligado.
- **loop** segura a parte atual e solta no fim dela. No modo gerado, **loop: ltc repeats** faz o timecode voltar junto e **runs** deixa ele correr. O gravado sempre volta junto.
- **Partes**: entram no próximo compasso. Tocar de novo desmarca.
- **Timecode** de cada música, no modo gerado: clique para mudar. Vermelho quer dizer que invade o de outra.
- **Planeta**: pula a música neste show sem tirar do setlist.
- **Lua**: cor, controle remoto, pedal e estado da conexão.
- Teclado, com a janela na frente: espaço, setas, `L`, `1` a `8`, `cmd Z`.

**Pedal**: lua > pedal > learn, e pise. Tem play / stop, stop, next e prev. Aceita nota, CC e Program Change, de qualquer entrada MIDI do Mac.

**iPad e celular**: lua > remote. Abra o endereço no navegador, na mesma rede. Ver é livre para quem está na rede; comandar pede o PIN. Uma ordem nova vai como sugestão, e você aceita no plugin. Fica desligado até você ligar.

## Limites conhecidos

- O pulo no compasso usa a quantização global do Live por um instante e depois devolve a sua.
- No modo gerado, numa música que muda de andamento, o LTC sai certo do começo. Para entrar certo no meio, ela precisa ter tocado uma vez inteira com o Lunar no projeto.
- A conversa com o Live usa as portas 47830 e 47831, só dentro do Mac. O remoto usa a 47833.

## Testar sem o Ableton

`Tests/show.py` roda um show inteiro com o script de verdade contra um Live de mentira: `python3 show.py <LunarPalco>`, depois de compilar com `-DCOMPILAR_TESTES=ON`.

## Licença

Código sob AGPLv3 (veja `LICENSE`). O JUCE também é usado sob a AGPLv3. A fonte Sniglet usa a SIL Open Font License (veja `Arte`). Projeto independente, sem ligação com a Ableton.
