#include <windows.h>
#include <winsqlite/winsqlite3.h>
#include <memory>
#include <cstdio>
#include <cstring>

/** @brief Verify that a 32-bit host can read the same catalog and select the observed Asylum cues. */
int main(int argc, char** argv) {
    static_assert(sizeof(void*) == 4);
    if (argc != 2) {
        std::fprintf(stderr, "Pass the path to the Asylum database.\n");
        return 1;
    }
    sqlite3* raw = nullptr;
    int status = sqlite3_open_v2(argv[1], &raw, SQLITE_OPEN_READONLY, nullptr);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    if (status != SQLITE_OK || sqlite3_db_readonly(db.get(), "main") != 1) {
        std::fprintf(stderr, "Cannot open the catalog read-only.\n");
        return 2;
    }
    const char* query = R"sql(
        SELECT speaker_id, length(body),
            (SELECT count(*) FROM localized_cue WHERE event_id='movie:106_Joker_escapes'
             AND locale='en' AND start_ms<=6826 AND end_ms>6826)
        FROM localized_cue WHERE event_id='wave:Maps/Max/Max_IntroParty_LOC_INT.upk#17'
        AND locale='en' AND end_ms IS NULL
    )sql";
    sqlite3_stmt* statement = nullptr;
    status = sqlite3_prepare_v2(db.get(), query, -1, &statement, nullptr);
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> cmd(statement, sqlite3_finalize);
    if (status != SQLITE_OK || sqlite3_step(cmd.get()) != SQLITE_ROW) {
        std::fprintf(stderr, "Missing elevator cue or SQL error: %s\n", sqlite3_errmsg(db.get()));
        return 3;
    }
    const unsigned char* text = sqlite3_column_text(cmd.get(), 0);
    if (!text || std::strcmp(reinterpret_cast<const char*>(text), "Frank_Boles") != 0 ||
        sqlite3_column_int(cmd.get(), 1) < 1 || sqlite3_column_int(cmd.get(), 2) != 2) {
        std::fprintf(stderr, "Unexpected speaker, missing text or bad overlap.\n");
        return 4;
    }
    std::puts("Win32 read-only checks passed for the elevator speaker and simultaneous movie lines.");
    return 0;
}
