# Versões e migração

## O que mudou

O esquema de entrada 0.2 reunia os 148 IDs e o formato de cada declaração no mesmo documento. Listas de opções não diziam se o jogo aceitava uma seleção única, uma combinação ou uma escala. Havia informação suficiente para comparação descritiva, sem uma conversão verificável entre preferências e controles.

A versão 0.3.0 mantém os IDs, separa definições de declarações e acrescenta 12 conceitos. O catálogo pode crescer sem reescrever o schema de manifestos. O campo de versão fixa o catálogo para permitir reprodução. Um consumidor mantém a cópia correspondente ou realiza a atualização explícita da referência, com revalidação. Não renomear as chaves originais durante a atualização. Exemplos de aliases aceitos são input.remapping para input.remap, input.stick_swap para input.swap_sticks e camera.head_bobbing para camera.bobbing.

## Catálogo 0.4.0

Os três IDs graphics.in_game_menu, graphics.apply_without_restart e graphics.screenshot_comparison foram acrescentados ao catálogo. O contrato permanece em 0.3.0. O [catálogo anterior](../legacy/0.3/features.json) pode ser passado com `--registry` para ler documentos antigos. Para migrar para 0.4.0, atualizar somente registryVersion nos perfis e manifestos, validar os documentos e resolver os planos novamente. Preservar os recibos anteriores com seu catálogo original. Sem evidência adicional, os novos IDs continuam desconhecidos.

## Importar

O conversor usa schemaVersion do conteúdo. O schema avulso fornecido era da versão 0.1.0. O exemplo avulso de CONTROL já declarava 0.2.0. O arquivo ZIP da versão 0.2 permanece como documentos extraídos em [legacy](../legacy/), com os originais de pesquisa intactos. Exemplos da importação ficam em [migrated](../examples/migrated/).

```powershell
node dist/cli.js migrate legacy/0.2/control-resonant.json
node dist/cli.js migrate legacy/0.2/gta-vi.json
node dist/cli.js migrate legacy/0.2/forza-motorsport-7.json
npm.cmd run check
```

1. Validar contra o schema de origem 0.1.0 ou 0.2.0. Versão desconhecida é erro.
2. Manter os metadados, substituir a versão, remover a referência de editor obsoleta e fixar registryVersion. Preservar status, note, sources e implementation quando disponíveis. Armazenar os demais campos descritivos em observed. Se os dados não forem representáveis, a validação falha. Não inferir opções nativas.
3. Marcar o resultado como unverified. A comparação preserva a declaração acompanhada de sua procedência. A resolução não emite ajustes. A suíte reconstrói as declarações dos três jogos para verificar equivalência com a entrada.
4. Revisar separadamente cada afirmação com fonte, plataforma e versão. Manter somente afirmações confirmadas no manifesto ativado. Declarar limitações como partial com note. Migrar para documented ou observed apenas depois da revisão. Mapear as unidades e testar ida e volta antes de autorizar escrita pelo host.

## Política proposta

Usar versões estáveis de três componentes para catálogo e contrato. Enquanto a versão principal for zero, reservar incrementos menores para alterações incompatíveis acompanhadas de conversor. Correções editoriais usam a versão de correção. A partir de 1.0, mudanças incompatíveis exigem nova versão principal. Novos IDs e extensões opcionais compatíveis usam versão menor. A semântica e a polaridade de um ID publicado são permanentes. Para outro conceito, criar outro ID, descontinuar o anterior e indicar replacedBy quando apropriado. Usar alias apenas para equivalência plena.

Para uma extensão privada, adicionar uma entrada de namespace próprio à cópia integral do catálogo, versioná-la e fornecer `--registry` com a mesma versão em todos os documentos. A CLI não combina arquivos automaticamente. Preservar extensões desconhecidas ao retransmitir. Publicar definição, unidade, fontes, limites, traduções e testes positivos e negativos antes de promover um conceito compartilhado. Regenerar o catálogo legível com `npm.cmd run docs`.
