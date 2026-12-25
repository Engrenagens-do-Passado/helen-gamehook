# Integração de um jogo, mod ou emulador

## Manifesto mínimo

Um desenvolvedor pode distribuir o manifesto ao lado dos dados do jogo. Um launcher também pode manter metadados fora da instalação, indexados por jogo, plataforma e build. A CLI recebe o caminho explicitamente. Exemplo fictício completo, usando uma escala invertida.

```json
{
  "schemaVersion": "0.3.0",
  "registryVersion": "0.3.0",
  "gameId": "example",
  "title": "Exemplo de integração",
  "provenance": "hypothetical",
  "features": {
    "camera.shake": {
      "status": "supported",
      "implementation": "native",
      "configuration": {"type":"integer", "min":0, "max":10, "step":1},
      "target": "stabilization",
      "mapping": {
        "kind": "piecewise",
        "points": [{"intent":0,"native":10},{"intent":1,"native":0}]
      }
    }
  }
}
```

Um perfil com `"camera.shake":0` sugere 10. Para um jogo real, confirmar experimentalmente a polaridade e os extremos e documentar as fontes. Um simples status supported já permite descoberta. Publicar o mapeamento só depois de confirmar o domínio.

## Fluxo do host

1. Identificar fora do manifesto o produto, versão, plataforma, mods realmente carregados, modo, idioma atual e dispositivo. Usar fontes confiáveis para o manifesto e o catálogo. Não tratar um identificador autodeclarado como autenticação.
2. Registrar os cinco schemas locais e validar. Em TypeScript, chamar `registry()`, `read(path)` e `resolveProfile(game, profile, catalog, context)`. Em outras linguagens, consumir a saída JSON da CLI. Descartar o plano se qualquer entrada mudar.
3. Para menus, `menu` retorna descritores localizados dos controles no contexto. Gerar um seletor para opções finitas, caixa para boolean e controle com valor textual para escala. Respeitar limites, passo, dependências, precisão e unidades. Não pré-selecionar o padrão como estado atual sem leitura. Exibir as limitações, não usar cor como único identificador e disponibilizar navegação por controle e teclado. Uma simulação deve ser apresentada como tal.
4. Mostrar lacunas, aproximações, reinícios e efeitos sobre conquistas. Bloquear aplicação se ready for falso. Obter consentimento para efeitos no host. Recalcular com `verify` antes de usar os mesmos bytes em memória. Uma validação isolada de runtime não prova que o plano corresponde aos dados de entrada.
5. Aplicar por um adaptador com destinos e valores permitidos. Fazer cópia do estado, não executar scripts ou interpretar comandos recebidos do manifesto. Aguardar confirmação de cada alteração, respeitar a ordem de dependências e restaurar o estado anterior em caso de falha. Para presets, salvar também os valores afetados indiretamente.
6. Reler as chaves efetivas e chamar `confirm`. Testar visualmente a cobertura e o comportamento após recarregar. Um arquivo lido antes de reiniciar comprova apenas o valor persistido. Evitar registrar o perfil pessoal ou diagnósticos em logs compartilhados.

## Adaptador de legendas

A ponte .NET 10 usa JSON na fronteira e valida uma lista local de chaves por jogo. O consumidor continua responsável por verificar o plano completo. O adaptador emite JSON em stdout. Não grava arquivos do jogo, não inicia processos de jogo e não opera como worker. O teste de integração exige o checkout com os handlers originais. A CLI genérica e os testes unitários são independentes desse checkout.

| Jogo e contexto | Entrada portátil | Saída permitida |
|---|---|---|
| Asylum, steam-goty-1.0, batman-aa-live-subtitles, en | tamanho small a xxx_large | evento 23, índice 0 a 5 |
| Mesmo contexto | painel de diálogo, nomes, cores | eventos 41, 42, 43 com 0 ou 1 |
| Mesmo contexto | opacidade de fundo entre 0 e 1 | evento 44, níveis 0 a 4 |
| Origins, steam-243683, helenhook-origins-pack03, single_player, HUD en | idioma pt-BR ou en | origins.captionLanguage igual a 1 ou 2 |
| Origins, steam-243683, batman-origins-subtitles-v4, single_player, HUD en | idioma, tamanho, nomes, cores e fundo | origins.captionLanguage, origins.size, origins.names, origins.colors e origins.background |
| Knight, steam-13250859, batman-knight-caption-preview, caption_preview | os mesmos cinco controles em uma janela D3D11 independente | knight.captionLanguage, knight.size, knight.names, knight.colors e knight.background |
| City, steam-3718300, batman-city-caption-preview, caption_preview | idioma, tamanho, nomes, cores e fundo da amostra | city.captionLanguage, city.size, city.names, city.colors e city.background |

No City, a prévia optativa usa uma fala fixa identificada como amostra. A ponte city-preview retorna uma cópia dos ajustes e exige um plano específico desse modo. O manifesto base do jogo não herda essas capacidades. As duas releituras foram coletadas em sessões distintas do Proton. O perfil inglês usa nome branco e fundo opaco. O perfil em português usa cor por falante e fundo de 75%.

No Asylum, encaminhar eventos pelo canal de legendas existente um por vez e aguardar o resultado do worker. A ordem das chaves de um objeto JSON não é uma ordem de execução. Ativar painel antes de nomes e cores, desativar em ordem reversa. O evento 23 passa pelo cálculo de tamanho do handler. A saída da ponte contém eventos propostos, não gravações nativas. A opção interna de legendas do jogo continua separada.

No Origins, ler o objeto de preferências atual com HUD em inglês (origins.hudLanguage igual a 2). O adaptador preserva campos alheios ao pedido. O usuário ainda precisa ter legendas nativas ativas para o HUD fornecer as falas. Reiniciar o pacote após mudança. O pacote 03 usa estilo fixo. No 04, o comando `origins PLAN CURRENT_RUNTIME` aceita as cinco opções e mantém o HUD em inglês. A releitura confirma a configuração. O teste isolado verifica a composição visual nos dois canais de diálogo. Quando o reconhecimento for ambíguo, preservar o original.

No Knight, executar `knight-preview PLAN` para obter os valores da [prévia x64](../../../games/HelenBatmanKnight/README.md). Só o modo caption_preview aceita essa operação. O painel externo foi observado sobre a tela de título do Knight em PT-BR e inglês no Proton. A amostra vem de um evento fixo do catálogo. Manter o manifesto de campanha separado até validar o fluxo de falas no jogo.

O campo platform usa windows para os binários Windows, inclusive no Proton. Não adicionar ao manifesto um pressuposto de compatibilidade automática com qualquer Wine. A leitura mínima de referência do Origins 03 contém somente duas chaves da cópia de teste. Os dados em tests são sintéticos.

## Evolução dos quatro jogos

A geração do banco de falas e a configuração de acessibilidade têm entradas diferentes. A primeira precisa de leitores específicos para os assets, identidades, tempos e idiomas de cada título. A segunda compartilha o contrato e resolve preferências para o controle disponível. Para City e Knight, preparar evidência por build, ligar o painel ao fluxo real de falas, validar PT-BR e inglês e só então adicionar novos destinos ao adaptador. A presença de uma linha em SQLite não atesta que o painel a exibiu.
