#include <HelenHook/CaptionCatalog.h>
#include <windows.h>
#include <winsqlite/winsqlite3.h>
#include <memory>
#include <stdexcept>

#pragma comment(lib, "winsqlite3.lib")

namespace {
    /** @brief Retain ownership of the compiled statement even when a later bind fails. */
    using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

    /** @brief Report SQLite errors during catalog preparation, before playback starts. */
    void CheckSql(sqlite3* db, int status) {
        if (status != SQLITE_OK) { throw std::runtime_error(db ? sqlite3_errmsg(db) : "SQLite unavailable"); }
    }

    /** @brief Compile a constant statement on the caller's read-only connection. */
    Statement Prepare(sqlite3* db, const char* sql) {
        sqlite3_stmt* raw = nullptr;
        CheckSql(db, sqlite3_prepare_v2(db, sql, -1, &raw, nullptr));
        return Statement(raw, sqlite3_finalize);
    }

    /** @brief Copy a required SQLite text column before the reader advances to another row. */
    std::wstring Text(sqlite3_stmt* row, int column) {
        const auto* value = static_cast<const wchar_t*>(sqlite3_column_text16(row, column));
        if (!value || !*value) { throw std::runtime_error("Empty HelenCaptions field"); }
        return value;
    }

    /** @brief Accept only channels in the HelenCaptions v1 interchange schema. */
    helen::CaptionKind Channel(sqlite3_stmt* row, int column) {
        const auto value = Text(row, column);
        if (value == L"dialogue") { return helen::CaptionKind::Dialogue; }
        if (value == L"radio") { return helen::CaptionKind::Radio; }
        if (value == L"thought") { return helen::CaptionKind::Thought; }
        if (value == L"sound") { return helen::CaptionKind::Sound; }
        throw std::runtime_error("Unknown HelenCaptions cue kind");
    }
}

helen::CaptionCatalog::Tracks helen::CaptionCatalog::ReadTimed(
    const std::filesystem::path& file, const char* game, const char* build, const char* locale) {
    return Read(file, game, build, locale, false);
}

helen::CaptionCatalog::Tracks helen::CaptionCatalog::ReadTriggered(
    const std::filesystem::path& file, const char* game, const char* build, const char* locale) {
    return Read(file, game, build, locale, true);
}

helen::CaptionCatalog::Tracks helen::CaptionCatalog::Read(
    const std::filesystem::path& file, const char* game, const char* build, const char* locale, bool triggered) {
    sqlite3* raw = nullptr;
    const auto path = file.u8string();
    const int opened = sqlite3_open_v2(reinterpret_cast<const char*>(path.c_str()), &raw, SQLITE_OPEN_READONLY, nullptr);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    CheckSql(raw, opened);
    if (sqlite3_db_readonly(raw, "main") != 1) { throw std::runtime_error("Expected read-only catalog"); }
    CheckSql(raw, sqlite3_exec(raw, "PRAGMA trusted_schema=OFF; BEGIN", nullptr, nullptr, nullptr));
    const Statement verify = Prepare(raw,
        "SELECT 1 FROM pragma_application_id,pragma_user_version,game WHERE application_id=1212371024 "
        "AND user_version=1 AND singleton=1 AND title_id=? AND build_id=?");
    CheckSql(raw, sqlite3_bind_text(verify.get(), 1, game, -1, SQLITE_TRANSIENT));
    CheckSql(raw, sqlite3_bind_text(verify.get(), 2, build, -1, SQLITE_TRANSIENT));
    if (sqlite3_step(verify.get()) != SQLITE_ROW) { throw std::runtime_error("Wrong caption catalog, edition or schema"); }
    const Statement query = Prepare(raw,
        "SELECT event_id,start_ms,end_ms,body,name,rgb,kind FROM localized_cue WHERE locale=? "
        "AND start_ms IS NOT NULL AND (end_ms IS NULL)=? ORDER BY event_id,start_ms,id");
    sqlite3_stmt* row = query.get();
    CheckSql(raw, sqlite3_bind_text(row, 1, locale, -1, SQLITE_TRANSIENT));
    CheckSql(raw, sqlite3_bind_int(row, 2, triggered ? 1 : 0));
    Tracks tracks;
    int status;
    while ((status = sqlite3_step(row)) == SQLITE_ROW) {
        const std::chrono::milliseconds start(sqlite3_column_int64(row, 1));
        const auto end = triggered ? std::chrono::milliseconds::max() :
            std::chrono::milliseconds(sqlite3_column_int64(row, 2));
        if (start.count() < 0 || end <= start) { throw std::runtime_error("Bad caption timing"); }
        CaptionCue cue{start, end, Text(row, 3), std::nullopt, Channel(row, 6)};
        if (sqlite3_column_type(row, 4) != SQLITE_NULL) {
            const auto rgb = sqlite3_column_int64(row, 5);
            if (sqlite3_column_type(row, 5) != SQLITE_INTEGER || rgb < 0 || rgb > 0xffffff) {
                throw std::runtime_error("Invalid speaker accent");
            }
            cue.Speaker = CaptionSpeaker{Text(row, 4), static_cast<std::uint32_t>(rgb)};
        }
        const std::wstring event = Text(row, 0);
        if (triggered) { cue.CatalogEvent = event; }
        tracks[event].push_back(std::move(cue));
    }
    if (status != SQLITE_DONE) { CheckSql(raw, status); }
    return tracks;
}
