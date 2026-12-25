# Helen’s Remaster · continuidade dos quatro Arkham

O objetivo é oferecer acessibilidade, legendas e ajustes explicados dentro dos jogos. A prioridade escolhida em 25/12/2026 é conforto visual, em especial tremores da câmera e flashes. PhysX fica em segundo plano. Use por enquanto a DLL da cópia isolada, sem gerenciador obrigatório.

## Como trabalhar em paralelo

1. Confira [as instruções do HelenHook](../AGENTS.md), as do mod, o estado do Git em ambos e as alterações recentes. Se abriu só um mod, confira também qual revisão o HelenHook usa. Registre o escopo em andamento quando houver trabalho compartilhado no mesmo componente.
2. Ao alcançar um resultado verificável, acrescente uma entrada datada abaixo. Atualize o guia do mod quando o uso mudar e as instruções do escopo se surgir uma regra durável. Ao integrar trabalho paralelo, preserve as entradas dos outros agentes. Corrija uma conclusão antiga com uma referência à evidência nova.
3. Registre a decisão e o motivo no Graphiti, grupo `helenhook`. A migração de dezembro usa a saga `helenhook-arkham-2026-12`. Há registros anteriores no grupo `main`. Confira o episódio com `get_episodes` e a recuperação com `search_memory_facts`. Uma resposta de fila indica processamento pendente.
4. Em um clone separado, documente a mudança no próprio mod e identifique o commit para a integração. Na integração, registre aqui a revisão do mod e o resultado combinado. Uma revisão de código de um jogo pode exigir retestar outro.
5. Use fontes locais da edição identificada. Extraia texto, tempo e falante em C# com origem verificável. Preserve o HUD nativo quando a identificação falhar. Não complete lacunas com modelos. Regenere os dados de cada instalação e publique apenas fontes, testes e documentação próprios.

### Modelo de entrada

- Data, jogo, componente e responsável ou agente.
- Decisão, razão e aprovação relevante. Distinga proposta, implementação e validação.
- Revisão e ambiente testados, comando ou cenário reproduzível, resultado observado e falhas.
- Próximo passo e dependências entre repositórios. Registre evidências privadas apenas no ambiente local.

## 2026-12-25 · Legendas e menu

Revisões de referência do trabalho funcional antes dos ajustes de documentação. Consulte o Git para os ponteiros atuais.

| Jogo e revisão | O que foi observado | Limites e próximo teste |
| --- | --- | --- |
| [Asylum](../games/HelenBatmanAA/README.md) · `5de12e1` | Menu, escolta, falas sobrepostas no vídeo 106 e anúncio no desafio Intensive Treatment em inglês. | Recriar e testar o pacote combinado a partir dos arquivos locais. Verificar rádio e interrupções. |
| [City](../games/HelenBatmanCity/README.md) · `edd06c1` | Fala da Mulher-Gato no canal 2 em PT-BR com HUD inglês. No Proton em janela, botão do Helen’s Remaster por clique ou F10, setas, Enter e Esc. A prévia usa o banco local por seis segundos. Tamanho, fundo, nome e cor persistem. | Canal 1 testado isoladamente. Abertura USM ainda em inglês. Verificar controle, tela cheia, pausa e interrupções durante a campanha. |
| [Origins](../games/HelenBatmanOrigins/README.md) · `ce3c01c` | Blackgate em inglês e PT-BR, pausa e retomada em inglês. O painel D3D9 atende também o City. | A prévia do menu é exclusiva do City. Verificar rádio, mudança de mapa, menu e USM no Origins. |
| [Knight](../games/HelenBatmanKnight/README.md) · `c8fbd9e` | Painel externo em 720p e 1080p. Foram observadas falas na lanchonete e após a introdução. | Houve cintilação em duas falas da introdução e numa dica repetida. Verificar pausa, perda de foco e narração sem nome. |

O HelenHook `5e843fa` conectou as preferências do City. Para retestar, selecione 40 px relativos a 720p, fundo opaco e nomes ocultos. Reinicie a cópia de teste, confira os valores e reative os nomes. A preferência de cor deve voltar. A prévia cede a uma fala real, inclusive se o texto não tiver correspondência. Compare com os [testes de legendas](accessible-captions.md).

## 2026-12-25 · Conforto visual

O HelenHook `0099aed` acrescentou [a inspeção C# dos pacotes](../tools/HelenCaptions/README.md) com `--audit-visuals`. Os testes sintéticos e as recusas de saída inválida, arquivo existente e inventário incompleto passaram. Foram verificados 42 testes do resolvedor, 44 exemplos e 163 recursos. O perfil de movimento mantém `camera.shake` e `video.flash_reduction` como `unknown` nos quatro manifestos.

| Jogo | Escopo inspecionado | Objetos de sequência de tremor | Arquivos com esses objetos |
| --- | --- | ---: | ---: |
| Asylum | Script GOTY e 701 mapas | 161 | 30 |
| City | 2.640 pacotes | 60 | 37 |
| Origins | 2.365 pacotes | 7 | 3 |
| Knight | 3.259 pacotes | 32 | 17 |

Os quatro declaram `RBMScreenShakeModifier`, `ApplyShake` e `OverrideShakeStrength`. As contagens de `RSeqAct_CameraShake` medem objetos estáticos. A frequência de execução, a cobertura da campanha e o efeito de um ajuste global seguem sem medição. Nomes de materiais e partículas são pistas para revisão visual.

**Próxima validação.** Começar no City e comparar a mesma ação com e sem ajuste. Separar deslocamento, rotação e campo de visão da câmera do movimento intencional e da vibração do controle. Para flashes, medir a imagem em cenas equivalentes de tiros e relâmpagos. Desfoque e bloom são ajustes distintos. Um filtro novo na DLL depende de aval arquitetural. Não anunciar redução de flashes ou tremores antes da validação em jogo.
