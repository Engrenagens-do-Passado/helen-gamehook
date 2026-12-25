Repository Guidelines

- One class per file.
- Add Doxygen comments to every class, function, field, constructor, and property-like member. Comments must explain the role, behavior, and important constraints clearly.
- Doxygen comments must be substantive. Do not use placeholder summaries.
- Order members consistently using a predictable C++ layout: constants/static fields, fields, constructors/destructor, properties or accessors, methods.
- Keep code easy for humans to read first.
- Use PascalCase for class names, method names, and fields if you want to preserve the same project style across the port.
- Place opening braces on the same line as declarations and control statements.
- Do not use tuples. Prefer explicit structs or classes with meaningful names.
- Follow MVC or equivalent separation of concerns: keep business logic in separate services/managers/controllers, and keep UI code focused on presentation and input wiring.
- Do not patch broken state with runtime “helper” fixes. Initialize systems correctly or fix the underlying cause.
- Do not hide failures with best-effort fallbacks unless explicitly requested. Preserve failure behavior and fix the root cause.
- Prefer double math for calculations, and convert to float only where an API or engine requires it.
- Do not create local helper functions inside methods. If helper logic is needed, move it to a utility class, namespace, or the related type.
- Avoid repeated dynamic casts or unsafe casts. Prefer stronger typing, virtual dispatch, events, or better ownership boundaries.
- Do not create default values when a valid value is required. Throw an exception or fail fast instead of silently constructing invalid state.
- Do not use nullable-style patterns as a substitute for proper ownership and initialization. Represent optional data explicitly only when the domain truly allows absence.
- Use a well-formatted if / else if chain for mutually exclusive null or validity checks.
- Prefer explicit types and named abstractions over clever shorthand.
- Keep ownership clear. Use references when a value is required, pointers only when absence or polymorphism is intended, and smart pointers only when they reflect real ownership semantics.
- Favor RAII for resource lifetime management.
- Keep headers minimal and implementation details in source files where possible.
- Avoid putting heavy logic in constructors when a separate initialization flow makes failure handling and readability better.
- Prefer standard library facilities over custom infrastructure unless there is a clear technical reason not to.

## Trabalho compartilhado no HelenHook

- Comece pelo [estado dos quatro Arkham](docs/arkham-handoff.md), pelas instruções do mod afetado e pelo histórico recente. Consulte o grupo `helenhook` no Graphiti, se disponível. Verifique o checkout em uso com `git status -sb` e `git submodule status`.
- Há outros agentes editando estes projetos. Confira mudanças locais e remotas antes de editar e novamente antes de publicar. Preserve trabalho alheio, inclusive o que já estiver no índice. Integre mudanças compatíveis e combine a divisão quando houver sobreposição. Evite mover um submódulo que outro agente esteja usando.
- Peça feedback da responsável antes de mudar a arquitetura. Investigue falhas comuns, registre a causa e corrija dentro do desenho aprovado. Faça testes de jogo no Linux com Proton em cópia isolada. Mantenha a instalação da Steam intacta.
- A cada decisão, teste importante ou bloqueio, atualize o registro datado e a documentação do componente afetado. Atualize as instruções deste escopo quando a orientação durável mudar. Registre também no Graphiti, com o grupo `helenhook`, e verifique se o episódio ficou consultável. Se o serviço falhar, deixe a pendência explícita no registro local.
- O histórico compartilhado deve permitir retomar a tarefa sem a conversa. Inclua revisão testada, resultado, limites e próximo passo. Diferencie extração, teste isolado e execução no jogo. Mantenha dados pessoais, caminhos de máquinas, material do jogo e resultados privados fora dos commits.
- Publique primeiro as revisões dos mods afetados. Confira os ponteiros antes de atualizar o repositório principal. Verifique o índice com `python -B tools/check_sources.py . --recursive` e revise o diff. A checagem automática não identifica todos os dados derivados do jogo.
