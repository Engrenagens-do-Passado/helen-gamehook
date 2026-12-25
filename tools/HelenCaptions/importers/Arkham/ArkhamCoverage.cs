using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using Microsoft.Data.Sqlite;

/// @brief Build a reproducible four-edition report from read-only imports and optional private session logs.
internal sealed class ArkhamCoverage {
    /// @brief One primary lookup count per event even when multiple English lines are present.
    readonly StringBuilder Summary = new();
    /// @brief Primary lookup blockers by game, grouping split exports by their exact set of reasons.
    readonly StringBuilder Gaps = new();
    /// @brief Localized gameplay and movie rows are reported independently.
    readonly StringBuilder Languages = new();
    /// @brief Presentation counts remain per input file. Repeated sessions can cover the same events.
    readonly StringBuilder Sessions = new();
    /// @brief Event-level repair inventory. This output stays outside the source repositories.
    readonly StringBuilder Inventory = new StringBuilder().AppendLine("game,event_id,character_id_present,voice_type_present,all_wordings,en_lines,pt_br_lines,en_candidates,pt_br_candidates,pt_br_prefixed,blockers");

    /// @brief Mirror the actual adapter for the selected edition and keep optional fields explicitly unknown.
    object Analyze(string game, string build, int expected, string file, string knightRoot, string[] logs) {
        using FileStream original = File.OpenRead(file);
        string sha256 = Convert.ToHexString(SHA256.HashData(original));
        using SqliteConnection db = new(new SqliteConnectionStringBuilder {
            DataSource = Path.GetFullPath(file), Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        db.Open();
        CoverageInventory.Validate(db, game, build, expected);
        bool asylum = game == "asylum";
        Dictionary<string, List<CoverageLine>> source = CoverageLine.Read(db, "en", asylum);
        CoverageHud english = game == "knight" ? CoverageHud.Knight(db, source, knightRoot)
            : CoverageHud.Text(source, source, asylum);
        CoverageHud? portuguese = game switch {
            "asylum" => null,
            "knight" => english,
            _ => CoverageHud.Text(source, CoverageLine.Read(db, "pt-BR", false), false)
        };
        return new {
            game, build, sha256,
            gameplay = CoverageInventory.Events(db, game, english, portuguese, Summary, Inventory, Gaps),
            languages = CoverageInventory.Languages(db, game, Languages),
            asylumAudit = asylum ? CoverageInventory.Asylum(db) : null,
            hud = new { source = "en", en = english.Summary(), ptBR = portuguese?.Summary() },
            observed = CoverageSessions.Read(logs, game, Sessions, db)
        };
    }

    /// @brief Make the denominators explicit, including the cases where only partial matching is possible.
    string Markdown() {
        return $"""
            # Cobertura das legendas dos quatro Arkham

            ## Eventos de gameplay

            | Jogo | Eventos | Sem texto importado | Com EN | Com PT-BR | Ambos | Candidatos EN | Candidatos PT-BR | Adicionais com prefixo → PT-BR |
            |---|---:|---:|---:|---:|---:|---:|---:|---:|
            {Summary}
            Cada evento conta uma vez por coluna. Asylum conta exportações de áudio. Nos demais jogos contamos eventos de diálogo dos pacotes importados. Duplicatas entre pacotes permanecem. A ausência de texto pode incluir sons sem fala e idiomas que o importador não conseguiu validar.

            Candidatos têm ao menos uma frase compatível com o índice do HUD inglês. City e Origins usam a forma sem prefixo nesta tabela. A última coluna conta apenas os eventos adicionais se o nome vier junto da fala no HUD em inglês. O JSON detalha as colisões e os eventos com todas as frases elegíveis. Knight exige também um nome visível reconhecível. A mesma máscara atende aos dois idiomas. O traço indica que a coluna não se aplica.

            ## Lacunas por evento

            | Jogo | Motivo | Eventos |
            |---|---|---:|
            {Gaps}
            O CSV identifica as lacunas por evento. A coluna blockers analisa o texto sem prefixo e usa a saída PT-BR quando disponível e a inglesa no Asylum. O código noImportedText indica ausência em todos os idiomas importados. noEnglish e noEnglishTrigger indicam falta de texto inglês ou de gatilho. unaligned inclui traduções ausentes, tempos incompatíveis e colisões com essas ocorrências. ambiguous indica traduções divergentes. No Knight, noTranslationConsensus significa que o grupo não tem uma única tradução para todas as ocorrências, e maskLimits indica que o texto não cabe nas máscaras aceitas.

            ## Texto e identificação por idioma

            | Jogo | Meio | Idioma | Eventos com texto | Frases | Com ID | Com rótulo | Com intervalo completo |
            |---|---|---|---:|---:|---:|---:|---:|
            {Languages}
            Um vídeo pode ter várias frases. Os totais de vídeo incluem só faixas importadas. Falas acionadas pelo jogo normalmente não têm tempo final. Rótulos incluem IDs brutos no Asylum. Consulte asylumAudit no JSON para distinguir os nomes localizados. No Knight os nomes vêm da imagem do HUD. Tipo de voz não comprova identidade.

            ## Evidência das sessões

            | Jogo | Log | Apresentações | Sem marcador | Ambíguas | IDs distintos no catálogo |
            |---|---|---:|---:|---:|---:|
            {Sessions}
            Cada ID corresponde ao único candidato de uma chave do HUD. Repetições contam uma vez por arquivo nessa coluna. O JSON também deduplica entre sessões do mesmo jogo. O traço indica logs antigos sem marcador. O total de eventos nativos do motor permanece desconhecido. Uma sessão sem log não produz uma linha. Estes números não medem porcentagem da campanha.
            """;
    }

    /// @brief Create new reports exclusively, without replacing another run or distributing extracted strings.
    static void Publish(string folder, string name, string text) {
        using FileStream destination = new(Path.Combine(folder, name), FileMode.CreateNew, FileAccess.Write, FileShare.None);
        using StreamWriter writer = new(destination, new UTF8Encoding(false));
        writer.Write(text);
    }

    /// @brief Validate every input before creating the private report directory.
    internal static int Run(string[] args) {
        if (args.Length < 7) {
            throw new ArgumentException("Arkham --coverage <new-folder> <asylum.db> <city.db> <origins.db> <knight.db> <Knight BmGame> [game=log ...]");
        }
        string folder = Path.GetFullPath(args[1]);
        string root = Path.TrimEndingDirectorySeparator(Path.GetFullPath(args[6])) + Path.DirectorySeparatorChar;
        if (Directory.Exists(folder) || File.Exists(folder) || folder.StartsWith(root, StringComparison.OrdinalIgnoreCase)) {
            throw new ArgumentException("Use a new report directory outside BmGame");
        }
        string[] logs = args[7..];
        foreach (string argument in logs) {
            if (argument.Split('=', 2) is not ["asylum" or "city" or "origins" or "knight", { Length: > 0 }]) {
                throw new ArgumentException("Expected game=log");
            }
        }
        ArkhamCoverage report = new();
        object[] games = [
            report.Analyze("asylum", "GOTY-PC-576-21-INT", 4184, args[2], root, logs),
            report.Analyze("city", "steam-3718300", 20382, args[3], root, logs),
            report.Analyze("origins", "steam-243683", 35292, args[4], root, logs),
            report.Analyze("knight", "steam-13250859", 81121, args[5], root, logs)
        ];
        string json = JsonSerializer.Serialize(new { version = 2, games }, new JsonSerializerOptions { WriteIndented = true });
        Directory.CreateDirectory(folder);
        Publish(folder, "events.csv", report.Inventory.ToString());
        Publish(folder, "coverage.md", report.Markdown());
        Publish(folder, "coverage.json", json);
        Console.WriteLine(report.Summary);
        return 0;
    }
}
