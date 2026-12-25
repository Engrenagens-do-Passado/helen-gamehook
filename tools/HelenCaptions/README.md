# HelenCaptions

Biblioteca C# e ferramenta de linha de comando para criar, traduzir e consultar legendas. Cada banco SQLite identifica um jogo e uma versão. A biblioteca e a ferramenta funcionam sem o HelenHook, Unreal Engine, Steam ou o importador.

## Primeiro teste

O banco de demonstração contém um som e uma fala autorais. Aos 100 ms aparecem as duas linhas. Aos 500 ms sobra a fala. Aos 800 ms a consulta fica vazia.

```powershell
Set-Location C:\dev\helenhook\tools\HelenCaptions
$tool = 'C:\dev\helenhook\tools\HelenCaptions\output\win-x64\CaptionTool.exe'
& $tool show 'C:\dev\helenhook\tools\HelenCaptions\output\demo.db' hall pt-BR 100
& $tool show 'C:\dev\helenhook\tools\HelenCaptions\output\asylum-int.db' 'wave:Maps/Max/Max_IntroParty_LOC_INT.upk#17' en
& $tool show 'C:\dev\helenhook\tools\HelenCaptions\output\asylum-int.db' movie:106_Joker_escapes en 6826
```

O executável Native AOT de Windows x64 usa a biblioteca nativa SQLite incluída ao lado dele. A saída é textual para inspeção. A ordem das colunas é chave, início, fim, tipo, personagem, nome revisado, cor RGB, tipo de voz e texto. A API C# devolve objetos tipados e preserva quebras de linha.

## Jogo sem legendas

Use um caminho novo. A criação e a importação recusam bancos existentes. Cada comando de edição é uma transação.

```powershell
$tool = 'C:\dev\helenhook\tools\HelenCaptions\output\win-x64\CaptionTool.exe'
$db = 'C:\dev\helenhook\tools\HelenCaptions\output\meu-jogo.db'
& $tool init $db meu-jogo v1
& $tool event $db corredor
& $tool add $db corredor porta sound 50 500 '-' pt-BR '[Portão se fechando]'
& $tool add $db corredor fala dialogue 100 800 guia pt-BR 'Por aqui!'
& $tool speaker $db guia pt-BR AADDEE 'Guia'
& $tool text $db corredor fala en 'This way!'
& $tool show $db corredor pt-BR 100
```

O hífen indica falante desconhecido. Tipos disponíveis nesta versão são `dialogue`, `sound`, `radio` e `thought`. As cores usam seis dígitos RGB. Uma revisão de texto tem prioridade no idioma escolhido e preserva o original. Um idioma ausente devolve uma lista vazia.

## Contrato de leitura

- Abra `CaptionDatabase.Open(file)` em modo de leitura. Use `Read(eventId, locale)` ao receber um evento e `Read(eventId, locale, positionMs)` para consultar o relógio. Os intervalos incluem o início e excluem o fim. Todas as sobreposições são devolvidas.
- Os leitores nativos podem consultar a visão `localized_cue` com parâmetros. Verifique application_id 1212371024 e user_version 1. Para o jogo, carregue as linhas do evento antes de desenhar. Este projeto não observa nem altera a execução do jogo.
- A chave de áudio inclui pacote localizado e identificador de exportação. O caminho virtual pode se repetir entre mapas. A tabela `source` guarda a procedência, incluindo hashes e o registro da análise por pacote. Consulte `event` para gravações sem texto.
- `voice_type` identifica uma voz compartilhada. A coluna `speaker_id` vem da conversa ou da autoria. Nomes visíveis e cores dependem de revisão no idioma. Evite inferir nomes de arquivos, alvos e frases repetidas.
- Para editar, abra `CaptionDatabase.Open(file, writable: true)`, execute as operações e chame `Commit()`. Descarte a sessão com `using`. Um banco novo ainda sem commit é removido ao descartar a sessão.
- O banco do Asylum preserva 4.184 exportações de áudio, 3.862 textos de gameplay e 233 textos de filmes numerados. Entre os últimos, 231 possuem tempos completos. As falas de gameplay têm início relativo zero e fim desconhecido. A consulta por relógio só mostra intervalos completos. O host ainda precisa informar a gravação escolhida e o encerramento ou interrupção da fala.
- A análise em inglês cobre 3.308 caminhos distintos com texto. Há 1.033 com personagem e outros 834 com tipo de voz. Não há tradução automática ou tentativa de atribuir os demais.

## Compilação e importação

Use o SDK .NET 10. Somente o importador precisa do Demake Harness. O projeto procura o checkout em `C:\dev\helprojs\demake-harness`. Para outro local, passe a propriedade MSBuild `DemakeHarnessRoot`. A ferramenta nativa requer as ferramentas C++ do Visual Studio para publicação no Windows.

```powershell
Set-Location C:\dev\helenhook\tools\HelenCaptions
dotnet build C:\dev\helenhook\tools\HelenCaptions\HelenCaptions.slnx -c Release
dotnet publish C:\dev\helenhook\tools\HelenCaptions\src\CaptionTool\CaptionTool.csproj -c Release -r win-x64 -o C:\dev\helenhook\tools\HelenCaptions\output\win-x64
dotnet run --project C:\dev\helenhook\tools\HelenCaptions\importers\Asylum\Asylum.csproj -c Release -- 'D:\steam\steamapps\common\Batman Arkham Asylum GOTY\BmGame' C:\dev\helenhook\tools\HelenCaptions\output\asylum-audit.json C:\dev\helenhook\tools\HelenCaptions\output\asylum-rebuilt.db
```

A entrada é uma cópia local do catálogo de evidências do Asylum GOTY PC 576/21 INT. O importador confere os hashes dos pares de pacotes e a identidade das exportações. Exige nova análise para outra edição. As contagens são verificações da edição estudada. O banco e o catálogo contêm material derivado do jogo e ficam fora do controle de versão. Importar de novo cria um banco separado. A mesclagem automática de edições entre versões ainda não está implementada.

## Verificação

Execute `dotnet run --project C:\dev\helenhook\tools\HelenCaptions\tests\Checks\Checks.csproj -c Release -- <pasta-temporária-existente> C:\dev\helenhook\tools\HelenCaptions\output\asylum-int.db` com a pasta temporária reservada para o teste. O segundo argumento é opcional. O teste C++ em `C:\dev\helenhook\tools\HelenCaptions\tests\Win32\CheckAsylum.cpp` usa o SDK do Windows, compilação x86 e a biblioteca winsqlite3. Recebe o caminho do banco como argumento. Ele valida o formato SQLite e as consultas fora do jogo. A compatibilidade desse leitor com Proton ainda precisa de teste.


## Inspecionar tremores de câmera e pistas de efeitos luminosos

Os dois importadores oferecem a opção independente `--audit-visuals`. Ela lê os pacotes locais e grava um JSON novo fora da instalação. Dispensa banco de falas, serviços, inferência e execução do jogo. Compile em Release com .NET 10 e configure `DemakeHarnessRoot` para o leitor Unreal3. Exemplo no PowerShell a partir da raiz da solução HelenCaptions, com os caminhos de entrada e a pasta privada de saída fornecidos pelo desenvolvedor.

~~~powershell
dotnet run -c Release --project importers/Asylum -- --audit-visuals $bmGameAsylum "$saida/asylum.json"
foreach ($game in 'city','origins','knight') {
    dotnet run -c Release --project importers/Arkham -- --audit-visuals $game $steamapps "$saida/$game.json"
}
dotnet run -c Release --project tests/Checks -- --audit-visuals $pastaTemporariaVazia
~~~

O Asylum verifica o script original GOTY e 701 mapas. Os demais usam o inventário de pacotes base e a versão Steam do importador de falas. O escopo varia entre títulos. Cada referência combina o pacote e o índice de exportação a partir de 1. Mantenha o relatório local e regenere a partir dos assets da própria instalação.

- `RSeqAct_CameraShake` registra objetos de sequência. Um objeto pode ser acionado nenhuma ou várias vezes.
- `RBMScreenShakeModifier` identifica objetos do modificador. Os objetos padrão e seus filhos diretos são excluídos. Vibração de controle e animação de HUD ficam fora dessas duas categorias.
- `camera.function.*` e `weapon.function.*` identificam declarações por classe proprietária. A existência de uma função não garante que seja possível aplicar um ajuste global.
- `Material.name.*` e `ParticleSystem.name.*` são pistas lexicais para revisão. Não medem luminância, frequência ou área de flashes. A ausência de pistas deixa o efeito desconhecido.

O comando não altera a câmera ou a imagem. Os resultados não habilitam recursos no manifesto de acessibilidade. É preciso medir a cena no jogo antes e depois da mudança para verificar o efeito.
