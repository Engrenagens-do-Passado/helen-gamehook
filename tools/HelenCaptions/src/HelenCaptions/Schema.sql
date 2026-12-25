PRAGMA application_id = 1212371024;
PRAGMA user_version = 1;
CREATE TABLE game (
    singleton INTEGER PRIMARY KEY CHECK(singleton = 1),
    title_id TEXT NOT NULL CHECK(length(trim(title_id)) > 0),
    build_id TEXT NOT NULL CHECK(length(trim(build_id)) > 0)
) STRICT;

CREATE TABLE source (
    id TEXT PRIMARY KEY CHECK(length(trim(id)) > 0),
    provenance TEXT NOT NULL CHECK(json_valid(provenance))
) STRICT;

CREATE TABLE event (
    id TEXT PRIMARY KEY CHECK(length(trim(id)) > 0),
    source_id TEXT NOT NULL REFERENCES source(id),
    native_key TEXT NOT NULL CHECK(length(trim(native_key)) > 0),
    path TEXT NOT NULL CHECK(length(trim(path)) > 0),
    character_id TEXT,
    voice_type TEXT,
    UNIQUE(source_id, native_key)
) STRICT;
CREATE INDEX event_path ON event(path);

-- Without an end time, a cue needs a playback event or manual timing.
CREATE TABLE cue (
    event_id TEXT NOT NULL REFERENCES event(id),
    id TEXT NOT NULL CHECK(length(trim(id)) > 0),
    kind TEXT NOT NULL CHECK(kind IN ('dialogue','sound','radio','thought')),
    start_ms INTEGER CHECK(start_ms >= 0),
    end_ms INTEGER CHECK(end_ms IS NULL OR (start_ms IS NOT NULL AND end_ms > start_ms)),
    speaker_id TEXT CHECK(length(trim(speaker_id)) > 0),
    PRIMARY KEY(event_id, id)
) STRICT;
CREATE INDEX cue_clock ON cue(event_id, start_ms, end_ms);

CREATE TABLE wording (
    event_id TEXT NOT NULL,
    cue_id TEXT NOT NULL,
    locale TEXT NOT NULL COLLATE NOCASE CHECK(length(trim(locale)) > 0),
    origin TEXT NOT NULL CHECK(origin IN ('import','author')),
    body TEXT NOT NULL CHECK(length(trim(body)) > 0),
    PRIMARY KEY(event_id, cue_id, locale, origin),
    FOREIGN KEY(event_id, cue_id) REFERENCES cue(event_id, id)
) STRICT;

CREATE TABLE speaker (
    id TEXT NOT NULL CHECK(length(trim(id)) > 0),
    locale TEXT NOT NULL COLLATE NOCASE CHECK(length(trim(locale)) > 0),
    name TEXT NOT NULL CHECK(length(trim(name)) > 0),
    rgb INTEGER NOT NULL CHECK(rgb BETWEEN 0 AND 16777215),
    PRIMARY KEY(id, locale)
) STRICT;

-- Prefer reviewed text only in its own language and keep the original wording intact.
CREATE VIEW localized_cue AS
SELECT c.event_id, c.id, c.kind, c.start_ms, c.end_ms, w.locale, w.origin, w.body,
       c.speaker_id, s.name, s.rgb, e.voice_type
FROM cue c
JOIN event e ON e.id = c.event_id
JOIN wording w ON w.event_id = c.event_id AND w.cue_id = c.id
LEFT JOIN speaker s ON s.id = c.speaker_id AND s.locale = w.locale
WHERE w.origin = 'author' OR NOT EXISTS (
    SELECT 1 FROM wording a WHERE a.event_id = c.event_id AND a.cue_id = c.id
        AND a.locale = w.locale AND a.origin = 'author'
);
