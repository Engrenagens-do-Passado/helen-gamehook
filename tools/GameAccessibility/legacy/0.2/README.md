# Manifesto de acessibilidade 0.2.0

Proposta experimental. Cada arquivo representa um jogo em uma plataforma. Use gameId estável e platform em snake_case (ps5, xbox_one, xbox_series, windows, linux, switch). Informe build quando conhecida. Guarde uma revisão por versão. reviewedAt indica a data de consulta das fontes. Os exemplos são parciais, baseados em documentação, sem teste em console.

## Como começar

Copie um exemplo, substitua os metadados e apague as declarações que ainda não verificou. Inclua pelo menos um recurso. Valide com JSON Schema Draft 2020-12. O campo $schema no exemplo é uma dica para o editor. O catálogo está em properties.features.properties do schema. Cada chave tem um título em português.

- supported indica presença confirmada. O recurso pode ser permanente ou configurável.
- partial indica cobertura limitada e exige note.
- unsupported exige evidência de ausência para essa versão.
- unknown indica avaliação inconclusiva. Chave omitida também retorna unknown em consultas.
- not_applicable indica que a mecânica não existe nesse jogo.

Uma opção do menu pode controlar vários recursos. A presença de um recurso não informa se está ligado, se é configurável separadamente ou se atende aos critérios de uma loja.

## Consultas

Aplique os filtros de contexto antes de declarar compatibilidade. modes, languages e devices são listas de contextos documentados. Dentro de cada lista vale OU e entre listas vale E. Use tags de idioma como en e pt-BR. Uma dimensão omitida não garante cobertura universal. Fora da lista retorne unknown, salvo evidência explícita. Uma consulta que exige compatibilidade total deve tratar partial separadamente. Nunca conte desconhecidos como ausências.

options contém identificadores de escolhas do jogo. levels lista valores numéricos documentados na escala original. Não compare escalas brutas entre jogos. Para multiplicadores, 2 significa 2×. implementation pode registrar native, system ou external. sources no recurso detalha as referências gerais. A validação estrutural não verifica evidência factual nem a semântica de cada valor.

## Evolução

Preserve o significado dos IDs entre versões. Use x-estudio.recurso para extensões locais. Para promover uma extensão, adicione uma propriedade ao catálogo com title e $ref iguais ao padrão das outras entradas e incremente a versão. Esta versão aceita uma declaração por recurso por manifesto. Não combine contextos com restrições cruzadas em uma mesma lista.

## Referência

https://learn.microsoft.com/en-us/gaming/game-publishing/concepts/metadata-accessibility

## Versão 0.2

30 IDs novos. Os manifestos anteriores foram migrados sem reavaliar as declarações. Para migrar 0.1.0, altere schemaVersion para 0.2.0. CONTROL Resonant usa Windows como referência. O guia cobre várias plataformas. Recursos de controle dependem do hardware. O ajuste de resolução de pós-processamento foi omitido por se referir a desempenho e apresentação.
