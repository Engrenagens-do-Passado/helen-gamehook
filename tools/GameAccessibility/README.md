# Game Accessibility 0.3.0

Uma preferência portátil pode virar um ajuste diferente em cada jogo. O resolvedor usa mapeamentos explícitos e mostra quando a tradução é parcial, incompatível ou desconhecida. O módulo funciona fora do processo do jogo. A integração de referência usa os controles disponíveis nos mods de Batman.

[Especificação](SPEC.md) · [Catálogo de 163 recursos](docs/registry.md) · [Pesquisa e fontes](docs/research.md) · [Integração](docs/integration.md) · [Migração](docs/migration.md) · [Schemas](schemas/)

## Começar no Windows

Node.js 24 ou superior e npm. Para a ponte opcional, SDK .NET 10. Executar na raiz do módulo. Para uma cópia extraída, trocar somente o diretório inicial. No Linux, usar npm no lugar de npm.cmd.

```powershell
Set-Location 'C:\dev\helenhook\tools\GameAccessibility'
npm.cmd ci --ignore-scripts
npm.cmd test
npm.cmd run check
node dist/cli.js resolve examples/games/asylum.json examples/profiles/legendas.json --context examples/contexts/asylum.json
node dist/cli.js resolve examples/games/origins.json examples/profiles/legendas.json --context examples/contexts/origins.json
```

Se o cmd.exe perder o PATH por excesso de tamanho, o npm pode relatar que não encontrou node ou npm. Para limitar a mudança ao processo atual do PowerShell, execute o trecho abaixo antes dos comandos. Não é necessário mudar a instalação nem o PATH permanente.

```powershell
$nodeDir = Split-Path (Get-Command node.exe).Source
$dotnetDir = Split-Path (Get-Command dotnet.exe).Source
$env:Path = "$nodeDir;$dotnetDir;$env:SystemRoot\System32;$env:SystemRoot"
```

O [perfil de legendas](examples/profiles/legendas.json) exige identificação de quem fala, prefere PT-BR, cores e 75% de fundo e pede tamanho grande como opção. O campo ready exige que todos os itens obrigatórios tenham sido atendidos. Consultar results também para ver os pedidos não atendidos.

| Jogo | Resultado na versão testada |
|---|---|
| [Asylum](examples/runtime/asylum.json) | Cinco eventos disponíveis. Tamanho grande vira índice 2 e opacidade de 75% vira nível 3. O catálogo examinado está em inglês. O pedido de PT-BR fica incompatível nesse contexto. |
| [Origins 03](examples/runtime/origins.json) | Legendas em PT-BR (1) ou inglês (2) com HUD em inglês. Estilo fixo. |
| [Origins 04](examples/runtime/origins-v4-receipt.json) | O mesmo HUD, com idioma, tamanho, nome, cor e fundo configuráveis. A releitura confirma as opções gravadas. |
| [City](examples/games/city.json) | Na campanha pelo Proton, o mod exibiu e retirou uma fala da Mulher-Gato em PT-BR com HUD inglês e legendas ativadas. O perfil single_player configura o painel ao iniciar. Vídeos ficam fora desse vínculo. A [prévia fixa](examples/games/city-preview.json) continua separada. |
| [Knight](examples/games/knight.json) | O perfil de vídeos exige batman-knight-movie-captions no modo movie. O [contexto de campanha](examples/contexts/knight-gameplay.json) exige batman-knight-gameplay-captions, modo single_player e HUD em inglês com legendas ligadas em 1280 × 720. O painel exibiu seis falas da lanchonete em PT-BR com nomes em inglês. A troca de idioma é parcial. A [prévia](examples/games/knight-preview.json) continua separada. |

O [recibo do Origins](examples/runtime/origins-readback.json) compara o pedido com duas chaves relidas da configuração da cópia de teste. Nenhum comando abaixo instala mods ou escreve no jogo. A ponte produz propostas. O host é responsável por aplicar, reler e testar na tela.

## Comparar e simular

```powershell
node dist/cli.js compare examples/games/asylum.json examples/games/origins.json examples/games/city.json examples/games/knight.json --context examples/contexts/arkham.json --ids text.subtitles,text.speaker_names,text.subtitle_language
node dist/cli.js menu examples/games/asylum.json --context examples/contexts/asylum.json --locale en
node dist/cli.js resolve examples/games/city-preview.json examples/profiles/legendas.json --context examples/contexts/city-preview.json
node dist/cli.js resolve examples/hypothetical/inverse.json examples/profiles/reducao.json
node dist/cli.js resolve examples/hypothetical/levels.json examples/profiles/reducao.json
```

O contexto de comparação lista os dois mods para selecionar as respectivas declarações em uma simulação. Não prova instalação. Usar os contextos individuais para um plano real. A comparação retorna as declarações com proveniência. Os exemplos research-* são recortes documentados dos jogos pesquisados. Os importados sem revisão ficam em uma pasta separada.

## Verificar e adaptar

```powershell
node dist/cli.js validate manifest examples/games/asylum.json
node dist/cli.js verify examples/games/asylum.json examples/profiles/legendas.json examples/runtime/asylum.json --context examples/contexts/asylum.json
node dist/cli.js verify examples/games/origins.json examples/profiles/legendas.json examples/runtime/origins.json --context examples/contexts/origins.json
node dist/cli.js confirm examples/games/origins.json examples/profiles/legendas.json examples/contexts/origins-readback.json --context examples/contexts/origins.json

dotnet build adapters/HelenHook/HelenHook.csproj -c Release
$bridge = 'adapters/HelenHook/bin/Release/net10.0/HelenHook.dll'
dotnet $bridge asylum examples/runtime/asylum.json
dotnet $bridge origins examples/runtime/origins.json tests/origins-current.json
dotnet $bridge origins examples/runtime/origins-v4.json examples/contexts/origins-v4-readback.json
dotnet $bridge knight-preview examples/runtime/knight-preview.json
dotnet $bridge city-preview examples/runtime/city-preview.json examples/contexts/city-preview-en-readback.json
```

O teste adicional que exercita os scripts reais exige o checkout do HelenHook. Executá-lo somente com o código local confiável.

```powershell
npm.cmd run integration -- $bridge 'C:\dev\helenhook'
```

## Referência da CLI

Usar `node dist/cli.js` seguido do comando. A saída é JSON, exceto a documentação Markdown. `--out ARQUIVO` cria um arquivo novo. Apenas docs permite regenerar o destino. `--registry CATÁLOGO` substitui o catálogo inteiro. `--context CONTEXTO` fornece o contexto de avaliação.

| Comando | Finalidade |
|---|---|
| validate TIPO ARQUIVO | Validar registry, manifest, configuration, preferences ou runtime. |
| compare JOGO JOGO ... [--ids a,b] | Comparar suporte efetivo com um contexto comum. |
| resolve JOGO PERFIL | Calcular o plano, sem efeitos no jogo. |
| verify JOGO PERFIL PLANO | Recalcular e comparar com o plano completo. |
| confirm JOGO PERFIL RELEITURA | Conferir todos os destinos aplicáveis e produzir recibo. |
| menu JOGO [--locale pt-BR] | Gerar descritores JSON para um menu. |
| migrate ANTIGO | Importar declarações legadas sem habilitar escritas. |
| docs | Gerar a documentação do catálogo. |
| check | Validar os documentos de exemplo e reproduzir as três migrações. |

Código 0 indica sucesso do comando. Código 1 indica erro. Código 2 em resolve indica que há exigência não atendida, com relatório na saída. verify confirma igualdade mesmo para um plano bloqueado. O consumidor precisa verificar ready e a procedência.

O pacote inclui código-fonte, exemplos, schemas e a CLI compilada no ZIP. A instalação das dependências continua necessária. Não inclui arquivos dos jogos, bancos de diálogo, executáveis dos mods ou dados de conta.

## Qualidade gráfica

O catálogo 0.4.0 usa o contrato 0.3.0. A presença de um menu, a aplicação sem reiniciar e as comparações visuais são três observações independentes. Cada opção configurável pode declarar `requiresRestart` separadamente. A ausência desse campo deixa a exigência de reinício desconhecida. O perfil abaixo consulta capacidades e não envia comandos para mudar os gráficos.

```powershell
node dist/cli.js resolve examples/games/asylum.json examples/profiles/graficos.json --context examples/contexts/asylum-comparisons.json
node dist/cli.js compare examples/games/asylum.json examples/games/city.json examples/games/origins.json examples/games/knight.json --context examples/contexts/asylum-comparisons.json --ids graphics.in_game_menu,graphics.apply_without_restart,graphics.screenshot_comparison
```

O marcador batman-aa-graphics-comparisons identifica a variante com imagens. Só inclua esse marcador quando o pacote de comparações estiver presente. O contexto de teste do [Asylum](../../games/HelenBatmanAA/scripts/live-graphics/Comparisons.md) tem três pares confirmados. A simples presença do HelenHook ou do menu gráfico não confirma que as capturas estejam instaladas.
