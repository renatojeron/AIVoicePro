# AI VOICE PRO — Manual de utilização

**Neural Voice Processor · VST3 · Windows 64 bits · v1.0**

O AI VOICE PRO transforma uma voz gravada em microfone numa voz com a assinatura das vozes sintéticas premium: limpa, polida, uniforme, próxima e definida, com brilho controlado e corpo — sem perder a interpretação e a identidade de quem fala.

Ele não é um "EQ + compressor". São 11 módulos que trabalham juntos e reagem ao que a voz está fazendo em cada instante. Você controla tudo por 10 macros e um controle geral.

---

## 1. Começo rápido

1. Insira o AI VOICE PRO na voz (no Sound Forge: pelo *Plug-In Chooser* / *Plug-In Manager*, adicionando AI VOICE PRO à cadeia de efeitos).
2. Escolha o preset **ELEVENLABS INSPIRED**.
3. Ajuste o **AI VOICE AMOUNT** até o ponto em que a voz soa "produzida" mas ainda é você (normalmente entre 60% e 90%).
4. Use **BYPASS** para comparar com o original e **A/B** para comparar duas configurações.
5. Ajuste o **OUTPUT** para o volume final desejado.

**Dica de nível de entrada:** grave com picos entre -12 e -6 dBFS. O nivelador interno aceita gravações bem mais baixas (até ~-40 dBFS RMS), mas quanto melhor a gravação, melhor o resultado.

---

## 2. A interface

```
┌──────────────────────────────────────────────────────────────────────────┐
│ AI VOICE PRO     PRESET [ ELEVENLABS INSPIRED ▼ ] SAVE  [A][B][A>B]  BYPASS │
├────┬───────────────────────────────────────────────────────────┬────┬────┤
│ IN │                 ESPECTRO (entrada / saída)                 │OUT │ GR │
├────┴───────────────────────────────────────────────────────────┴────┴────┤
│ HPF  CLEAN  LEVEL  EQ  DYN EQ  RESO  DE-ESS  HARMONIC  MULTIBAND  DENSITY  LIMITER │
├──────────────┬─────────────────────────────────────────────┬─────────────┤
│  AI VOICE    │ AI CHARACTER  METALLIC  WARMTH  CLARITY  PRESENCE │   OUTPUT   │
│   AMOUNT     │     SMOOTH     DEPTH   DE-ESSER  COMPRESSION      │            │
└──────────────┴─────────────────────────────────────────────┴─────────────┘
```

| Elemento | Função |
|---|---|
| **PRESET** | 8 presets de fábrica + seus presets salvos (seção USER) |
| **SAVE** | Salva a configuração atual como `.aivp` em `Documentos\AI Voice Pro\Presets` |
| **A / B** | Duas memórias independentes. Clique em B para ir à memória B; volte para A quando quiser |
| **A>B / B>A** | Copia a configuração atual para a outra memória |
| **BYPASS** | Desliga o processamento com crossfade suave e latência compensada (comparação justa, sem estalos) |
| **IN / OUT** | Medidores de pico com indicador de pico retido (fica vermelho acima de -1 dBFS) |
| **GR** | Redução de ganho total da compressão multibanda + limiter |
| **Espectro** | Cinza = entrada, ciano = saída (inclinação de 4,5 dB/oitava para leitura musical) |
| **Chips de módulo** | LED aceso = módulo ativo; brilho mais forte = módulo trabalhando naquele momento |

Controles: arraste para cima/baixo, **duplo clique** volta ao valor padrão, clique no valor para digitar.

---

## 3. Os controles

| Controle | O que faz | Módulos que move |
|---|---|---|
| **AI VOICE AMOUNT** | Intensidade geral. Escala todos os outros controles ao mesmo tempo. 0% = voz original (só o limiter de segurança fica ativo) | todos |
| **AI CHARACTER** | A "assinatura de IA": limpa o fundo entre as frases, tira lama (380 Hz) e nasalidade (1 kHz), adiciona ar, nivela o volume, filtro passa-altas mais firme | HPF, CLEAN, LEVEL, EQ, DYN EQ, RESO |
| **METALLIC** | Brilho metálico refinado: harmônicos ímpares acima de 4 kHz, realce em 5,2 kHz e um "sheen" muito sutil nos agudos. Use com moderação — acima de 60% fica evidente | HARMONIC, EQ |
| **WARMTH** | Calor e corpo: realce em 110–220 Hz e saturação suave na região grave-média. A lama de 300–400 Hz continua sendo controlada, então a voz não abafa | EQ, HARMONIC |
| **CLARITY** | Nitidez e definição: exciter de harmônicos pares (brilho doce), prateleira de ar em 9,5 kHz e limpeza da lama | HARMONIC, EQ, DYN EQ |
| **PRESENCE** | Coloca a voz "na frente": realce em 3 kHz e 5,2 kHz, com controle dinâmico de aspereza | EQ, DYN EQ |
| **SMOOTH** | Polimento: controle de ressonâncias em 24 bandas (600 Hz–10 kHz) e EQ dinâmica que só age quando uma frequência "salta". Tira dureza sem apagar o brilho | RESO, DYN EQ, EQ |
| **DEPTH** | Profundidade e densidade: corpo grave e compressão paralela (a voz fica "grossa" e próxima sem perder transientes) | EQ, DENSITY, HARMONIC |
| **DE-ESSER** | Sibilância (S, X, CH). Detecção relativa: compara a banda sibilante com o resto da voz, então funciona em qualquer volume e não abafa as vogais | DE-ESS |
| **COMPRESSION** | Uniformidade: nivelador lento + compressor de 3 bandas com release automático (sem bombeamento) + ganho de loudness | LEVEL, MULTIBAND |
| **OUTPUT** | Volume final (-18 a +12 dB), antes do limiter de -1 dBFS | — |

---

## 4. Presets de fábrica

| Preset | Para quê | Destaques |
|---|---|---|
| **ELEVENLABS INSPIRED** | Ponto de partida universal: limpa, polida e natural | Equilíbrio de todos os módulos |
| **AI METALLIC** | Voz brilhante, definida, levemente metálica | METALLIC 75%, CLARITY 70% |
| **AI WARM** | Voz quente, encorpada e aveludada | WARMTH 80%, SMOOTH 70% |
| **AI NARRATOR** | Audiobook, documentário, narrações longas | DEPTH 65%, COMPRESSION 70% |
| **AI RADIO** | Locução moderna de rádio/publicidade | PRESENCE 75%, COMPRESSION 85%, DEPTH 70% |
| **AI DEEP** | Grave, densa, sofisticada | DEPTH 90%, WARMTH 70% |
| **AI CRYSTAL** | Cristalina e extremamente definida | CLARITY 90%, DE-ESSER 70% |
| **AI NATURAL** | Processamento discreto, preserva o original | AMOUNT 45% |

Os presets também aparecem na lista de *programs* do host (menu de presets do Sound Forge). Cópias editáveis estão na arquivos `.aivp` do projeto.

---

## 5. A cadeia de processamento

| # | Módulo | Como funciona |
|---|---|---|
| 1 | **Passa-altas inteligente** | Butterworth 24 dB/oitava (55–90 Hz conforme AI CHARACTER) + guarda de plosivas: detecta rajadas de grave (P, B) e corta só nesse instante |
| 2 | **Limpeza (CLEAN)** | Expansor que mede sozinho o ruído de fundo da sala e o reduz entre as frases (até 14 dB), com hold para não cortar finais de palavras |
| 3 | **Nivelador (LEVEL)** | AGC lento que só ajusta enquanto há fala: frases altas e baixas chegam ao mesmo nível (até +18 / -12 dB) |
| 4 | **EQ paramétrica** | 7 bandas: 110 Hz (prateleira), 220 Hz, 380 Hz, 1 kHz, 3 kHz, 5,2 kHz, 9,5 kHz (prateleira) |
| 5 | **EQ dinâmica** | Lama (300 Hz) e aspereza (3,2 kHz): corta só quando a banda se destaca do resto da voz |
| 6 | **Controle de ressonâncias** | 24 bandas estreitas; cada uma é comparada às vizinhas e atenuada só quando sobressai (picos de sala/microfone) |
| 7 | **De-esser** | Split-band: só os agudos acima de ~4,5 kHz são reduzidos, e só durante a sibilância |
| 8 | **Harmônicos** | Com oversampling 2x (sem aliasing): saturação suave grave-média (calor) + exciter par/ímpar acima de 2,8 kHz (brilho e metal) |
| 9 | **Compressor multibanda** | 3 bandas Linkwitz-Riley (220 Hz / 3,2 kHz) com joelho suave e release duplo dependente do programa: controla sem bombear e preserva o equilíbrio tonal |
| 10 | **Densidade + sheen** | Compressão paralela (DEPTH) e brilho metálico sutil (METALLIC) |
| 11 | **Limiter** | Lookahead de 1,5 ms, teto de -1 dBFS, nunca deixa clipar |

Todos os parâmetros mudam com rampas suaves (sem ruído de "zipper"), mesmo com automação.

---

## 6. Fluxos de trabalho

**Narração longa (audiobook, YouTube):** AI NARRATOR → AMOUNT 70–80%. Se cansar o ouvido depois de alguns minutos, suba SMOOTH e baixe METALLIC/CLARITY.

**Voz "igual à IA":** ELEVENLABS INSPIRED → AI CHARACTER 80–90%, COMPRESSION 70%, SMOOTH 65%. Grave perto do microfone (15–20 cm), em sala tratada.

**Sala com eco:** o plugin reduz o ruído entre as frases, mas não remove reverberação. Grave mais perto do microfone e use AI CHARACTER alto.

**Voz que já é muito brilhante:** METALLIC 0–15%, CLARITY ≤ 40%, SMOOTH ≥ 65%, DE-ESSER 65%.

**Voz grave/escura:** CLARITY 70%, PRESENCE 65%, WARMTH ≤ 40%.

**Ordem no projeto:** use o AI VOICE PRO como primeiro efeito da voz (depois de uma eventual redução de ruído). Não precisa de compressor/limiter depois.

---

## 7. Especificações técnicas

| Item | Valor |
|---|---|
| Formato | VST3 (+ Standalone), Windows 64 bits |
| Canais | Mono e estéreo (detecção vinculada em estéreo) |
| Taxas de amostragem | 44,1 / 48 / 88,2 / 96 kHz (e outras) |
| Processamento | Ponto flutuante 32 bits; aceita hosts em 64 bits |
| Latência | ~2,2 ms (97 amostras a 44,1 kHz; 103 a 48 kHz) — informada ao host, compensação automática |
| CPU | ~4–8% de um núcleo por canal (medido em servidor; PCs comuns tendem a ser mais rápidos) |
| Saída | Teto de -1 dBFS (limiter com lookahead) |
| Internet | Não usa. Nenhum serviço externo: todo o áudio é processado localmente |

---

## 8. Solução de problemas

| Problema | Causa provável / solução |
|---|---|
| Plugin não aparece | Confirme a pasta `C:\Program Files\Common Files\VST3\AI VOICE PRO.vst3` e reescaneie (Sound Forge: *Options → Preferences → VST Effects → Refresh*) |
| Som "processado demais" | Baixe o AI VOICE AMOUNT ou use AI NATURAL |
| "S" ainda forte | DE-ESSER 70–85% |
| Respiração/ruído alto entre frases | AI CHARACTER mais alto (o CLEAN atua mais) |
| Volume variando | COMPRESSION mais alto |
| Agudos ásperos | SMOOTH mais alto, METALLIC mais baixo |
| Voz fina | WARMTH e DEPTH mais altos |
| Voz abafada | CLARITY e PRESENCE mais altos, WARMTH mais baixo |
| Indicador IN vermelho | A gravação está clipando na origem: regrave com ganho menor |
