# Game Accessibility 0.3.0

Especificação de intercâmbio experimental. Os verbos DEVE, PODE e NÃO DEVE indicam exigência, opção e proibição. Este documento fixa as regras semânticas. Os cinco [schemas](schemas/) em [JSON Schema Draft 2020-12](https://json-schema.org/draft/2020-12/json-schema-validation) fixam os campos, obrigatoriedade e tipos. O formato não depende de UE3, Node, .NET, launcher ou plataforma.

## Documentos e identificação

Usar JSON UTF-8, chaves únicas e números finitos. Na implementação de referência, usar números IEEE 754 de dupla precisão e inteiros exatos na faixa segura do JavaScript. Evitar chaves reservadas __proto__, prototype e constructor. O produtor é responsável por eliminar duplicatas antes da serialização. A CLI usa JSON.parse e não detecta chaves literais repetidas já colapsadas.

| Contrato | Papel |
|---|---|
| [Registry](schemas/registry.schema.json) | Atribui a cada ID um título, uma definição e o domínio portátil `intent`. |
| [Manifest](schemas/manifest.schema.json) | Identifica jogo, escopo, proveniência e funcionalidades declaradas. Nome recomendado no jogo ou no diretório de metadados do launcher, `accessibility.json`. |
| [Configuration](schemas/configuration.schema.json) | Descreve um domínio nativo ou portátil. Reutilizado por referência. |
| [Preferences](schemas/preferences.schema.json) | Guarda intenções e prioridades portáveis, sem nome, diagnóstico ou identificador de conta obrigatório. |
| [Runtime](schemas/runtime.schema.json) | Registra contexto, resultados por intenção e valores nativos planejados ou confirmados. |

O sexto componente, o resolvedor, é uma função sobre esses documentos e um contexto. Versões são independentes. `schemaVersion` identifica o contrato, `registryVersion` identifica o vocabulário. A referência exige esquema 0.3.0 e versão idêntica à do catálogo carregado. `$schema` nos exemplos é uma indicação local para editores. Os identificadores sob game-accessibility.example servem para resolver referências localmente. Registrar os schemas pelo `$id` antes da validação. Não obter recursos remotos durante a leitura.

## Vocabulário

O ID usa segmentos minúsculos separados por ponto, cada um iniciado por letra e continuado por letras ASCII, dígitos, hífen ou sublinhado. Usar ao menos dois segmentos. Sua definição e unidade têm precedência sobre o rótulo. `labels` pode oferecer traduções, com retorno ao título se a localidade exata estiver ausente. `aliases` são sinônimos globais sem colisões. Rejeitar duas entradas com o mesmo ID canônico. `deprecated` permite manter leitores antigos. `replacedBy` é uma recomendação sem conversão automática e não pode gerar ciclos.

IDs privados como `x-studio.aim.scan` podem ser transportados sem definição. Uma associação executável ou um valor fixo exige domínio cadastrado. As demais chaves desconhecidas do vocabulário padrão são erros. Onde disponível, `extensions` aceita chaves `x-fornecedor` contendo JSON opaco. Extensões não podem alterar a semântica dos campos principais nem executar código.

## Manifesto e evidência

`gameId` é estável e `title` é legível. `platform` e `build` limitam o alvo, inclusive quando o binário roda em uma camada de compatibilidade. `reviewedAt` representa a revisão dos dados. Não inferir recência do jogo. `provenance` distingue `observed` (inspeção ou teste local), `documented` (fonte publicada), `unverified` (alegação pendente) e `hypothetical` (simulação). Declarar `sources` no manifesto ou na funcionalidade para afirmações positivas, parciais ou negativas observadas e documentadas. As fontes locais com prefixo `repo:` são relativas à raiz do HelenHook. Fontes específicas prevalecem no relatório. `confidence` aceita low, medium e high. Baixa confiança e material não verificado bloqueiam a resolução. A referência valida presença de fontes, sem autenticar seu conteúdo.

| status | Interpretação |
|---|---|
| supported | Função presente no escopo indicado. Pode não haver controle conhecido. |
| partial | Cobertura limitada. `note` obrigatória explica a limitação. |
| unsupported | Há evidência explícita de indisponibilidade. |
| unknown | Falta evidência. Este é também o resultado de omissão. |
| not_applicable | O contexto exclui o recurso. |

`implementation` identifica o fornecedor efetivo entre native, system, peripheral, emulator, mod, external e source_port. Não presumir native se omitido. Um valor portátil `fixed` declara um comportamento fixo, sem controle mutável. `configuration` preserva o domínio nativo. Apenas `mapping` mais `target` e `configuration` autorizam uma proposta de ajuste. `target` é um identificador opaco interpretado por um adaptador. `observed` preserva detalhes importados sem força normativa.

`requiresRestart`, `adjustableDuringGameplay` e `disablesAchievements` descrevem efeitos conhecidos da funcionalidade. Ausência significa informação desconhecida, inclusive para restrições sobre conquistas. O consumidor DEVE exibir avisos relevantes antes da aplicação.

## Contexto e substituições

Usar `platform`, `device`, `language`, `mode`, `build` e `mods`. Uma lista de mods vazia significa ausência confirmada. Omitir a lista significa desconhecimento. Idioma é o do contexto atual, independente do idioma solicitado. Comparar literalmente, inclusive maiúsculas. O manifesto preenche plataforma e build se conhecidos. Divergência explícita é erro.

Em `overrides[].when` e `restrictions`, as listas platforms, devices, languages, modes e builds aceitam qualquer membro. A lista mods exige todos os membros. Combinar campos por conjunção. Uma divergência conhecida domina dados ausentes. Cada override correspondente substitui a declaração inteira dos IDs indicados. Não há mesclagem de campos nem precedência por posição. Dois overrides selecionados para o mesmo ID são erro. Se um override ainda puder afetar um ID por falta de contexto, o resultado desse ID é unknown. Avaliar então restrictions. Divergência implica not_applicable, informação insuficiente implica unknown. Validar todos os registros mesmo quando inativos.

## Domínios

| Tipo | Forma de valor |
|---|---|
| boolean | true ou false |
| integer, float | inteiro seguro ou número finito |
| duration | número não negativo com unit obrigatória |
| multiplier | fator multiplicativo, 1 representa o original |
| percentage | número entre 0 e 100 |
| enum, preset | valor escalar presente em options. Um preset pode afetar vários ajustes. |
| color | texto hexadecimal #RRGGBB ou #RRGGBBAA |
| vector | vetor de números com dimensions de 2 a 16 |
| range | dois números em ordem não decrescente |
| curve | dois ou mais pares numéricos com abscissas estritamente crescentes |
| binding | objeto com device e control textuais não vazios |
| flags | lista de opções textuais sem repetições |
| object, array | objeto ou lista JSON |

`min` e `max` são inclusivos para escalares numéricos. `step` positivo parte do mínimo ou de zero se omitido o mínimo. A ferramenta tolera erro numérico de até oito epsilons relativos à maior magnitude ou a um, na checagem de passos e de inteiros interpolados. `options` restringe valores possíveis. `default` e `recommended` precisam estar no domínio, nunca são inseridos automaticamente. `constraints` admite minItems e maxItems para coleções sequenciais, minLength e maxLength em pontos de código para opções textuais ou cor, e requiredKey para objetos e bindings. Campos compostos exigem validação adicional pelo adaptador quando a estrutura interna tiver regras específicas.

## Resolução e normalização

Em `preferences`, um escalar ou lista é abreviação de `{"priority":"preferred","value":...}`. Objetos exigem a forma completa. Prioridades válidas são required, preferred e optional. Somente required bloqueia o plano se não for cumprida exatamente. Não usar prioridade para ocultar conflitos.

1. Validar documentos, catálogo, aliases, contexto, tipos, limites e relações. Ordenar IDs canônicos para resultados estáveis. Não alterar entradas.
2. Para cada preferência, obter a capacidade efetiva. Falta de evidência ou mapeamento produz unknown. Ausência explícita ou inaplicabilidade produz incompatible. Um valor fixo só satisfaz uma solicitação igual. Não emite ajuste.
3. Calcular o valor nativo exclusivamente pela relação declarada. Não deduzir polaridade nem unidade pelo nome da opção. Preservar `requested`, o valor portátil representado `matched` e, para controles, `native` e `target`.
4. `identity` requer tipo e unidade iguais e valor nativo válido. `table` lista pares intent/native únicos dos dois lados. `piecewise` interpola linearmente dentro de cada segmento numérico, com intenções crescentes e valores nativos estritamente crescentes ou estritamente decrescentes. Rejeitar extrapolação. Cada ponto deve ser válido nos dois domínios.
5. Sem `approximation`, exigir representação exata. Para intenções numéricas, nearest permite o mais próximo, at_most exige intensidade portátil no máximo igual à pedida, at_least exige no mínimo a pedida. Examinar as linhas declaradas da tabela ou os vizinhos na grade numérica, inverter a curva e minimizar a distância em unidades portáteis. No empate preferir menor intenção. Uma aproximação ou suporte parcial produz partial, inclusive se o resultado numérico coincidir num recurso parcial. Sem valor permitido, incompatible.
6. `conflicts` e `dependencies` usam listas de condições `{"feature":"text.subtitles","equals":true}` em unidades portáteis. Rejeitar os dois lados de um conflito atingido ou de uma colisão de destino. Em seguida exigir todos os pré-requisitos com resultado met e valor igual. Rejeitar ciclos e propagar bloqueios. Um pré-requisito ausente ou desconhecido deixa a dependência sem comprovação. Não habilitar outra opção sem pedido. A referência considera apenas o plano, cabendo ao host revisar o estado restante.
7. Gerar `results` com support, priority, requested, outcome e reason. `met` indica equivalência exata no escopo descrito. `partial`, `incompatible` e `unknown` conservam os diagnósticos. `settings` contém apenas propostas nativas de met ou partial. `ready` exige que todo required seja met. Um plano bloqueado continua útil para diagnóstico. Nunca aplicá-lo.

### Demonstração hipotética reproduzível

`camera.shake` significa intensidade restante de 0 a 1. No [perfil de redução](examples/profiles/reducao.json) o limite é 0,4 e aceita-se intensidade inferior.

| [Representação](examples/hypothetical/) | Pedido 0 | Limite 0,4 | Avaliação do limite |
|---|---|---|---|
| percent | 0 | 40 | met |
| fraction | 0 | 0,4 | met |
| levels | Off | Low (0,25) | partial |
| switch | false | false (0) | partial |
| inverse | 100 | 84 | met |

Na curva inversa, os pares são (0,100), (0,5 em escala portátil, 80 na nativa) e (1,0). A interpolação no primeiro segmento calcula 100 − 20 × (0,4 / 0,5) = 84. A mesma regra permite converter milissegundos em segundos quando os pontos forem documentados. A referência não traz conversões implícitas.

## Confirmação

`phase: planned` não comprova efeito. `verify` recalcula e compara o plano inteiro com entradas confiáveis. `confirm` recalcula o plano, exige ready, proveniência observada ou documentada e ao menos uma chave, compara cada valor com a releitura fornecida pelo host e emite `phase: applied`. Chaves extras do host são ignoradas. O recibo comprova correspondência com os dados fornecidos. Não atesta renderização, identidade do processo, atualização do jogo ou origem da leitura. Simulações e importações não verificadas não podem fornecer recibos. O host DEVE verificar contexto, pré-requisitos externos e efeitos visuais separadamente.
