# Legendas dos jogos Arkham em 11 idiomas

Importação local das falas de Origins (SinglePlayer), City GOTY e Knight na instalação Steam. Os três bancos usam o mesmo esquema da biblioteca HelenCaptions. O importador só lê arquivos do jogo. Não abra os bancos como mods no Asylum.

O importador lê en, pt-BR, fr, it, de, es-ES, es-419, pl, ru, ja e ko. As contagens abaixo destacam português e inglês. Com vídeos, os bancos ficam em C:\dev\helenhook\tools\HelenCaptions\output\origins-multilingual.db, C:\dev\helenhook\tools\HelenCaptions\output\city-tv-multilingual.db e C:\dev\helenhook\tools\HelenCaptions\output\knight-multilingual.db. A API de leitura aceita o código de idioma de cada faixa.

No Origins, 697 eventos trazem o mesmo código LANG_Deu em várias traduções e outros 835 contêm apenas texto rotulado como alemão, inclusive frases em inglês. O importador mantém os identificadores desses eventos, registra o problema e não publica o texto duvidoso. Há 21.012 entradas de diálogo em alemão com identificação confiável. Os dados em inglês e PT-BR foram comparados com os bancos bilíngues originais.

## Uso

A partir de `C:\dev\helenhook\tools\HelenCaptions`, com .NET 10 e o Demake Harness ao lado da solução, escolha um banco novo por jogo. O projeto compila o decodificador LZO do Harness diretamente. Ajuste a propriedade DemakeHarnessRoot se necessário.

```powershell
dotnet build .\importers\Arkham\Arkham.csproj -c Release
$ark = '.\importers\Arkham\bin\Release\net10.0\Arkham.dll'
dotnet $ark origins E:\steam\steamapps .\output\origins-rebuilt.db
dotnet $ark city E:\steam\steamapps .\output\city-rebuilt.db
dotnet $ark knight E:\steam\steamapps .\output\knight-rebuilt.db
.\output\win-x64\CaptionTool.exe show .\output\city-rebuilt.db 'dialogue:Death_Joker.upk#478' pt-BR
```

## Importação acessível com nomes nativos

Use `--accessible` para importar diálogos e vídeos nos 11 idiomas com os nomes disponíveis nos arquivos do jogo. O comando mantém os bancos anteriores. Cada destino precisa ser novo.

```powershell
dotnet $ark origins E:\steam\steamapps C:\dev\helenhook\tools\HelenCaptions\output\origins-accessible.db --accessible
dotnet $ark city E:\steam\steamapps C:\dev\helenhook\tools\HelenCaptions\output\city-accessible.db --accessible
dotnet $ark knight E:\steam\steamapps C:\dev\helenhook\tools\HelenCaptions\output\knight-channels.db --accessible
dotnet run --project C:\dev\helenhook\tools\HelenCaptions\tests\Checks\Checks.csproj -- --arkham C:\dev\helenhook\tools\HelenCaptions\output\knight-multilingual.db C:\dev\helenhook\tools\HelenCaptions\output\knight-channels.db
```

O teste compara fontes, eventos, vozes, textos e tempos nos dois sentidos. Para City, use a referência que já resolve TVMOVIE e PDLC, em C:\dev\helenhook\tools\HelenCaptions\output\city-tv-multilingual.db. Para Origins, use C:\dev\helenhook\tools\HelenCaptions\output\origins-multilingual.db.

Origins e City usam o identificador do personagem e a tabela CharacterNames de cada idioma. As cores são de apresentação. O Knight mantém AkDialogueVoice em voice_type para pesquisa. O importador ainda não identificou um campo de personagem nos diálogos dessa edição, então deixa speaker_id vazio. As contagens abaixo de rótulos editoriais do Knight se aplicam apenas à versão anterior.

## Pensamentos do Knight

O modo --accessible lê a referência AkDialogueType de AkDialogueLineSingle. Somente Thought e Thought_Low geram o tipo thought. Quando várias linhas apontam para o mesmo evento, todas precisam confirmar o pensamento. Uma referência ausente ou outro tipo mantém dialogue. O texto importado continua intacto. Na build 13250859, o teste espera 831 marcações entre 75.950 entradas de diálogo, incluindo a amostra Ace.upk#2498. O número localizado é 831 tanto em inglês quanto em português. O catálogo anterior permanece utilizável, sem essas marcações.

## Cobertura dos bancos originais

| Jogo | Build Steam | Pacotes inspecionados | Eventos | Entradas en | Entradas pt-BR | Textos pt-BR distintos | Entradas pt-BR com rótulo |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Origins | 243683 | 2.365 | 35.292 | 20.992 | 20.955 | 12.730 | 20.953 |
| City GOTY | 3718300 | 2.640 | 20.382 | 15.316 | 15.410 | 8.449 | 15.378 |
| Knight | 13250859 | 3.259 | 81.121 | 75.464 | 75.388 | 18.317 | 60.332 |

As contagens incluem eventos repetidos em pacotes diferentes. Um evento pode conter várias entradas ou nenhuma legenda. A identidade combina arquivo e índice de exportação (base 1). A tabela source contém o SHA-256 de cada pacote usado, e event.path mantém o nome nativo. Preserve todos ao comparar builds. O importador valida o manifesto, a versão UE3, os limites de leitura e o total de pacotes. Uma alteração local com esses mesmos identificadores ainda pode mudar o conteúdo.

- **Origins** usa propriedades nomeadas de RDialogueEvent com LANG_Int e LANG_Por. **City** usa propriedades compactas e os códigos INT e POR. O campo de personagem e os tempos relativos vêm do pacote. Há 237 entradas em português com início posterior a zero em Origins e 631 em City. A chave da fala usa o tempo em milissegundos. Os tempos podem mudar entre idiomas, portanto as chaves não garantem alinhamento de traduções.
- **Knight** usa AkDialogueEvent.DialogueText. Nas versões inspecionadas, o índice 0 é inglês e o 6 é português. Há também registros apenas em inglês. AkDialogueLineSingle pode vincular um evento a uma AkDialogueVoice. A voz original fica em voice_type. Os rótulos são editoriais, com funções genéricas para vozes compartilhadas. O campo character_id fica vazio no Knight.
- Origins e City leem os nomes do HUD em CharacterNames dos arquivos FRONTEND de cada idioma. O importador mantém a numeração das chaves ao buscar o nome e preserva o identificador bruto no banco. Duas entradas do Mister Freeze não têm nome em POR. Os outros personagens ausentes das tabelas não têm texto de diálogo nestes idiomas. As cores continuam editoriais. No Knight há rótulos editoriais apenas em português e inglês. A ausência de um nome é válida. Uma fala reproduzida por vários personagens precisa de um evento para desambiguar.
- O importador considera os UPKs da raiz CookedPCConsole do jogo base. Imprime as exclusões (fontes, caches, o pacote vazio no Origins e o arquivo sem assinatura UE3 no City). Não cobre outros diretórios de DLC, multijogador, áudio sem texto, RSubtitle avulso, vídeos USM nem substituições externas como PatchedSubtitles.int do Knight.
- O fim fica em aberto. O consumidor precisa selecionar a entrada válida no relógio do evento, substituir a anterior na próxima marca e limpar no encerramento ou interrupção. Não submeta o vetor completo como intervalos simultâneos.
- Os testes nativos em `C:\dev\helenhook\tests\ArkhamCaptionCatalogTests.cpp` verificam as contagens, o relógio e os pixels de amostras nos dois idiomas em x86 e x64. O teste é offline. O Origins também foi testado em Blackgate no Proton com legendas em português e inglês.


## Faixas de vídeo opcionais

Para incluir os diálogos e as faixas cronometradas dos vídeos em outro banco, passe `--movies` no fim do comando de importação. O modo padrão acima continua lendo apenas diálogos. A importação lê os pacotes @SBT nos USMs da raiz Movies. O início e o fim exclusivo usam milissegundos no relógio do vídeo. Para inglês e português, os canais são 0 e 8 no Origins e no City, 0 e 7 no Knight. As tabelas de canais dos vídeos e de índices de diálogos são independentes. O hash da fonte cobre os dados de legendas dos canais da faixa em ordem de leitura. O Knight inclui nomes no texto de algumas frases, preservados na íntegra.

| Jogo | Vídeos com legendas | Entradas en | Entradas pt-BR |
| --- | ---: | ---: | ---: |
| Origins | 38 | 352 | 349 |
| City | 9 | 70 | 69 |
| Knight | 4 | 42 | 42 |

No City GOTY, a leitura dos vídeos também usa os arquivos TVMOVIE e PDLC de cada idioma em Localization. Nas nove faixas da build 3718300, 518 das 760 entradas em onze idiomas contêm uma referência e o identificador de personagem. O importador resolve o texto e o nome antes de publicar o banco. As outras 242 entradas mantêm o texto literal. Uma referência desconhecida ou personagens divergentes no mesmo intervalo interrompem a importação. Bancos antigos com chaves de localização no texto precisam de nova importação em um arquivo separado.

```powershell
dotnet $ark city E:\steam\steamapps C:\dev\helenhook\tools\HelenCaptions\output\city-tv-rebuilt.db --movies
```

Exemplo de consulta da abertura após a importação com vídeos.

```powershell
.\output\win-x64\CaptionTool.exe show .\output\origins-en-ptbr-movies.db movie:Ep1_0010_Ep1_0130_Ep1_0210 pt-BR 30000
```

As faixas são consultáveis offline por ReadTimed. Para reproduzi-las dentro do jogo ainda é necessário validar o relógio e a substituição do texto nativo de cada vídeo.

## Vídeos adicionais da campanha do City

Na build 3718300, acrescente --stereo após --accessible para incluir vinte vídeos verificados de MoviesStereo. A opção também é aceita após --movies. O teste abaixo compara duas importações com --accessible. Use saídas novas para cada importação.

~~~powershell
Set-Location C:\dev\helenhook\tools\HelenCaptions
dotnet build .\importers\Arkham\Arkham.csproj -c Release
$ark = '.\importers\Arkham\bin\Release\net10.0\Arkham.dll'
dotnet $ark city E:\steam\steamapps .\output\city-base-check.db --accessible
dotnet $ark city E:\steam\steamapps .\output\city-stereo-check.db --accessible --stereo
dotnet run --project .\tests\Checks\Checks.csproj -c Release -- --city-stereo .\output\city-base-check.db .\output\city-stereo-check.db
~~~

As 3.843 entradas adicionais incluem 347 em inglês e 352 em português brasileiro. Os pacotes desses vinte vídeos não identificam quem fala. O importador mantém os nomes ausentes, os tempos por idioma e a origem em source.provenance. O conjunto ampliado chega a 29 vídeos, com 417 entradas em inglês e 421 em PT-BR. O controle de reprodução no jogo continua pendente.

A seleção exclui 0_01.usm por divergências de duração e cinco pacotes inválidos. As variantes PDLC continuam representadas apenas pelas faixas de Movies. 2_02 e NVIDIA_TWIMTBP_Bats não apresentaram pacotes de legenda no formato verificado. Qualquer falha ao ler um dos vinte arquivos selecionados cancela a importação.

## Índice local do HUD do Knight

Depois da importação com `--accessible`, execute com um arquivo de saída novo fora da instalação.

~~~powershell
dotnet C:\dev\helenhook\tools\HelenCaptions\importers\Arkham\bin\Release\net10.0\Arkham.dll --knight-hud "E:\steam\steamapps\common\Batman Arkham Knight\BmGame" C:\dev\helenhook\tools\HelenCaptions\output\knight-channels.db C:\dev\helenhook\tools\HelenCaptions\output\knight-gameplay.hkh
~~~

O comando valida o build 13250859 do banco, a fonte e a tabela de nomes ingleses. Ele agrupa os textos importados em inglês e só aceita grupos com uma tradução PT-BR idêntica em todas as ocorrências. A chave representante recupera o texto e não identifica qual evento ocorreu. As máscaras usam a escala de 1280 × 720. O auxiliar também aceita o HUD em 1920 × 1080 e reduz cada linha separadamente para reutilizar o mesmo índice. O nome vem de uma correspondência independente com o prefixo visível na tela. O arquivo HKH1 inclui o SHA-256 do banco e deve ser recriado se o banco mudar. Mantenha o índice e o banco locais, pois contêm dados derivados do jogo.

## Cobertura dos quatro Arkham

O comando C# abaixo lê os quatro bancos prontos em modo somente leitura. Use as importações com acessibilidade, com HUD em inglês e sem edições autorais. O exemplo inclui os vídeos estéreo do City. Os diretórios são ilustrativos. O último caminho de entrada aponta para os arquivos originais do Knight, usados apenas para verificar o alfabeto, a tabela de nomes e as dimensões das máscaras. Nenhum jogo precisa estar em execução.

~~~powershell
Set-Location C:\dev\helen-gamehook\tools\HelenCaptions
dotnet build HelenCaptions.slnx -c Release -p:DemakeHarnessRoot=C:\dev\helprojs\demake-harness
$ark = '.\importers\Arkham\bin\Release\net10.0\Arkham.dll'
$db = 'C:\dev\helencaptions\output'
$report = Join-Path $db 'coverage-run-01'
dotnet $ark --coverage $report "$db\asylum-accessible-en.db" "$db\city-accessible-stereo.db" "$db\origins-accessible.db" "$db\knight-channels.db" 'E:\steam\steamapps\common\Batman Arkham Knight\BmGame'
dotnet .\tests\Checks\bin\Release\net10.0\Checks.dll --coverage $report
~~~

Use um destino novo a cada execução. Para acrescentar evidência de gameplay, anexe ao primeiro comando de execução quantos argumentos forem necessários no formato `asylum=caminho`, `city=caminho`, `origins=caminho` ou `knight=caminho`. Exemplo de argumento com espaços, `"city=D:\testes locais\campaign.log"`. Use um registro de apresentação por sessão. Arquivos idênticos para o mesmo jogo são rejeitados. Recortes diferentes da mesma sessão podem se sobrepor. Os arquivos de log não atestam a versão do banco em uso.

- `coverage.md` resume eventos, lacunas, frases por idioma, identificação de falante, cinema e sessões. Um evento pode conter várias frases com tempos distintos. Ausência de texto importado não comprova ausência de fala.
- `coverage.json` guarda a edição e o SHA-256 de cada banco, os detalhes dos índices e a identificação dos logs por hash. `hud.ptBR` é nulo para o Asylum. `candidateEvents` exige pelo menos uma frase elegível na forma simples, `completeEvents` exige todas e `anyFormEvents` também aceita o prefixo original quando suportado. O conjunto com prefixo e o simples podem se sobrepor. Os dados do Knight contam corpos candidatos, condicionados a um nome reconhecível e à confirmação visual. Os índices não comprovam que o motor envia cada uma das falas.
- `events.csv` contém uma linha por exportação de gameplay. `all_wordings` soma registros de texto em todos os idiomas. `pt_br_prefixed` só se aplica ao City e ao Origins. Filtre `blockers` para investigar lacunas. Um mesmo texto pode ser bloqueado por outra ocorrência sem alinhamento. Os campos de ID de personagem e tipo de voz registram presença, sem deduzir identidade.
- As sessões medem chamadas de apresentação conforme os marcadores existentes de cada adaptador. Repetições contam outra vez. O número depois de `Knight HUD cue` mede o comprimento do texto. Na versão 2, o sufixo `catalog=` identifica o único candidato para aquela chave do HUD ou traz `ambiguous`. O leitor verifica os IDs no banco. Registros antigos entram em `legacy`. O campo `distinctCatalogCandidates` desconta repetições entre sessões e fica nulo quando nenhuma sessão tem marcador. O ID nativo acionado pelo motor continua desconhecido, por isso `distinctGameplayEvents` permanece nulo. A cobertura não mede progresso da campanha, áudio fora dos pacotes importados ou filmes sem faixa importada.

Mantenha os três relatórios fora do Git. O CSV contém identificadores derivados do jogo. O comando de verificação usa os totais das quatro edições conhecidas, os índices de referência e a auditoria do Asylum.

## Auditoria local de lacunas

Use os bancos e a variável `$ark` do exemplo de cobertura. Guarde a auditoria inglesa original do Asylum usada na importação. Escolha um diretório existente fora dos jogos e nomes de saída novos.

```powershell
$steam = 'E:\steam\steamapps'
dotnet $ark --audit-asylum-gaps "$db\asylum-accessible-en.db" "$db\asylum-audit.json" "$report\asylum.csv"
dotnet $ark --audit-gaps city $steam "$db\city-accessible-stereo.db" "$report\city.csv"
dotnet $ark --audit-gaps origins $steam "$db\origins-accessible.db" "$report\origins.csv"
dotnet $ark --audit-gaps knight $steam "$db\knight-channels.db" "$report\knight.csv"
```

Compare os IDs de cada CSV aos do mesmo jogo com `all_wordings=0` no relatório de cobertura. No Asylum, o cruzamento verifica os hashes e os vínculos do inventário INT. A mesma gravação pode aparecer várias vezes. As referências a conversas, falas incidentais e ações podem se sobrepor. Uma ação que desliga legendas não prova que todas as ocorrências do áudio estão sem legenda.

Nos outros jogos, o comando verifica a edição Steam, o inventário de pacotes e os hashes dos pacotes com diálogos. O campo `reason` distingue a ausência de `LocalizedSubtitles`, textos em branco e idiomas ambíguos. Uma marca `LANG_Deu` isolada ou repetida não permite determinar o idioma das respectivas frases no Origins. Os CSVs contêm identificadores locais e devem ficar fora do Git.
