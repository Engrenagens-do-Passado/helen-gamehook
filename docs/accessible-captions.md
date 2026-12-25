# Shared accessible captions

The first group comprises **Batman Arkham Asylum, Arkham City, Arkham Origins and Arkham Knight**. The plan is to use one engine-independent caption renderer across the four games. Each game still needs its own evidence for dialogue sources, clocks, executable builds and presentation.

| Target | Evidence available for this review | Still to verify |
| --- | --- | --- |
| Arkham Asylum GOTY | English movie tracks bound to the Bink clock in Proton. Scene 106 displayed with distinct speakers and overlapping lines. Menu tested. The Intensive Treatment challenge displayed Joker's announcement during combat. | Radio, interruptions, alternate languages and full campaign coverage. |
| Arkham City GOTY | Steam 3718300, x86, D3D9 on Proton. The English HUD sent a live Catwoman line on channel 2. The panel displayed the Brazilian Portuguese text and name, then cleared on the empty game event. [Campaign setup](../games/HelenBatmanCity/README.md) | Channel 1 verified only in isolation. The opening USM still displayed English. The [windowed Remaster menu](arkham-handoff.md) was tested on Proton with mouse, keyboard and saved preferences. Interruptions, radio, full screen and campaign coverage remain unverified. |
| Arkham Origins | Steam 243683, x86, single player. Native CharacterNames labels for 20,953 of 20,955 Portuguese entries. Blackgate displayed both English and PT-BR captions with the English HUD on Proton. Pause and resume tested in English. Pack 04 loaded at the title screen. Its five preferences were read back and exercised separately on the D3D9 test panel. | Interruptions, map changes, Portuguese voice banks, accessibility menu and USM playback. |
| Arkham Knight | Steam 13250859, x64. [Shared external panel](../games/HelenBatmanKnight/README.md) showed three PT-BR lines in Intro_Part_2, twelve distinct diner lines across 720p and 1080p, Penguin after Intro, and ambient Thug dialogue while gliding over Gotham. All eight Intro cues triggered at 1080p. | Two Intro cues and a repeated hint flickered. Ambiguous translations and unnamed narration stayed native. Other layouts, menus, full campaign, CH10_Press_Gathers and Ending remain unverified. |

## Native-only imports for City, Origins and Knight

Build the .NET 10 Arkham importer and pass `--accessible` as the fourth argument. The importer reads dialogue and USM tracks together. The 11 locales retain the source text, voice fields and time boundaries of the earlier combined imports. The optional C# comparison is documented in `C:\dev\helenhook\tools\HelenCaptions\importers\Arkham\README.md`. Keep the Steam installation untouched.

| Game | English lines with names | PT-BR lines with names | USM tracks |
| --- | ---: | ---: | ---: |
| Origins | 20,992 / 20,992 | 20,953 / 20,955 | 38 |
| City | 15,284 / 15,316 | 15,378 / 15,410 | 9 (29 with `--stereo`) |
| Knight | 0 / 75,464 | 0 / 75,388 | 4 |

Origins and City use the original character key and the selected locale's CharacterNames table. Colors are presentation choices. Knight records voice types for 64,455 English and 64,374 Portuguese dialogue entries. Its voice references alone cannot establish a character identity. The current preview leaves this sample uncredited even with earlier imports. These catalog figures include repeated entries across packages and do not measure live campaign coverage.

The current Knight import marks 831 English and 831 Brazilian Portuguese cues as thoughts from explicit dialogue types. The renderer adds a localized marker to the fixed sample. The game files and the database wording remain unchanged.

Run the test built below with the new databases to check both languages and all nine additional locales. This mode rejects unexpected Knight credits and checks the uncredited render against the speaker toggle. The earlier `--multilingual` test still exercises the historical catalogs with editorial labels.

```powershell
$db = 'C:\dev\helenhook\tools\HelenCaptions\output'
.\ArkhamCheck.exe "$db\origins-accessible.db" "$db\city-accessible.db" "$db\knight-channels.db" --accessible
```

## Offline catalog verification for City, Origins and Knight

The separate HelenCaptions solution owns the importer at `C:\dev\helenhook\tools\HelenCaptions\importers\Arkham\Arkham.csproj`. The three bases use their Steam build IDs and retain package and export identity. The counts above cover base-game dialogue in the inspected packages. They include shared and uncredited texts. No game executable or Steam installation is modified.

Build the native test in an x86 or x64 Visual Studio developer shell from a scratch directory. Run it with the three original databases in Origins, City, Knight order.

```powershell
$repo = 'C:\dev\helenhook'
$db = 'C:\dev\helenhook\tools\HelenCaptions\output'
cl /nologo /EHsc /std:c++20 /MD /O2 /DUNICODE /D_UNICODE /DNOMINMAX /I"$repo\include" "$repo\tests\ArkhamCaptionCatalogTests.cpp" "$repo\HelenRuntime\CaptionCatalog.cpp" "$repo\HelenRuntime\CaptionRenderer.cpp" /Fe:ArkhamCheck.exe
.\ArkhamCheck.exe "$db\origins-en-ptbr.db" "$db\city-en-ptbr.db" "$db\knight-en-ptbr.db"
```

Both targets loaded English and Brazilian Portuguese via ReadTriggered. The test counts all entries and checks the colored Batman and Joker labels against pixels rendered with names disabled. The two x86 games carry multiple starts per recording. Select the current phrase at the event clock and retire it before the next start. Rendering every open interval together would stack earlier phrases. Knight voice assignments require verification with the actual playback event. The Asylum Bink clock, display offsets and executable profile are specific to Asylum.

The optional HelenCaptions `--movies` import reads timed USM subtitles. Pass three combined databases in the same order and append `--movies` to the native test to check 38 Origins, 9 City and 4 Knight movie tracks. The test renders the first cue at its start and checks silence at the exclusive end for both locales. Dialogue-only imports work as before.

The [Origins profile](../games/HelenBatmanOrigins/README.md) describes independent HUD and caption languages. Launch with INT when Steam has installed English voices only. The verified Portuguese pack is `C:\dev\helenhook\output\origins-243683\pack03`. Its source database and the other multilingual imports contain all eleven locales and movie tracks. Run the same native test with these inputs to check dialogue counts and movie samples for every locale.

```powershell
.\ArkhamCheck.exe "$db\origins-multilingual.db" "$db\city-tv-multilingual.db" "$db\knight-multilingual.db" --multilingual
```

Use a fresh City import including the TVMOVIE and PDLC localization tables. The corrected database resolves 518 speaker and text references among 760 timed cues in eleven languages. A two-way comparison of the non-movie dialogue found no changes. The movie test fails on unresolved references or missing TV speaker labels. Earlier imports containing literal localization keys will fail the test.

These checks do not establish font coverage, movie playback or in-game support for the nine additional locales. Knight's speaker labels currently cover English and Portuguese. Asylum uses separate packages and this installation has no Brazilian Portuguese localization.

## Asylum PC main menu

The combined graphics and subtitle build adds **Accessibility** between **Options** and **Exit** on the PC main screen. Back returns focus to the new button. The graphics screen remains in Options. The new labels use English to match the graphics screen.

| Control | Effect on the shared renderer | Lifetime |
| --- | --- | --- |
| Captions | Enables or suppresses the panel. Disabling it locks the other four rows. | Session |
| Caption Size | Uses the six existing scale choices. At an XL reference of 32 px the text sizes are 20, 24, 28, 32, 40 and 48 px. | Existing saved font setting |
| Speaker Names | Hides supplied speaker labels and locks the color control. | Session |
| Speaker Colors | Uses the supplied RGB accent or white for each known label. | Session |
| Background Opacity | Selects 0%, 25%, 50%, 75% or 100% black backing. | Session |

The screen shares the subtitle worker's outstanding request and cancellation path. It displays a change only after the native status and slot readback agree. Events 41 through 44 write the visibility, name, color and opacity slots respectively. Size continues to use events 23 and 24. The native game subtitle toggle remains separate.

The combined GFx test checks the decompiled PC navigation, five rows, dependencies, pending and rejected changes, and cancellation. The Windows staged pack test calls the approved numeric interface and verifies synthetic pixels through the real worker and `AsylumCaptionAdapter`. The standalone adapter test also passed in x86 Wine with Liberation Sans. The isolated Wine installation lacks `DeriveAppContainerSidFromAppContainerName`, so it could not start the approved worker. The worker's isolation requirements remain enabled.

The Asylum PC menu, Bink playback and native gameplay text have run in the game on Proton. The playback tests use the initial accessibility settings.

### In-game speech

Use separate sibling directories for compiler scratch files and the MSBuild source/build tree. MSBuild can omit dependency tracking below the directory named by TEMP (MSB8029). A stale allocation site after changes to the adapter layout corrupted the first Batmobile interval in an incremental build. Rebuild the complete host and runtime from clean outputs after that warning. The first interval must remain 28,160 to 31,296 ms through game initialization and presentation.

Keep the game's own Subtitles setting on. In a clean staging directory, run the movie command below with the additional argument `--gameplay`. Copy `captions.db` and `hooks.json` to the isolated subtitle build and both `asylum-caption.bin` and `asylum-caption-end.bin` to its `assets/native` directory. Use a matching live HelenGameHook DLL exporting `HelenAsylumSpeechRows` and `HelenAsylumSpeechEnd`. The manifest extends the stock live subtitle template for the verified Steam GOTY executable. Keep the report `coverage.json` outside the game. The editor database and Steam packages stay untouched.

The generic catalog separates timed tracks from events whose end is controlled by the host. Asylum reads the complete group chosen by UE3 before its native row loop. The adapter joins wrapped rows, skips empty timing markers and collapses spaces, tabs and line breaks on both sides. Punctuation, case and accents must match. Matching groups use the same panel as movies. Unrecognized or malformed groups retain the game's rendering. Text alone cannot identify the playing wave. Games without native text need a separate event binding.

The end of each display pass publishes the selection or clears it on silence. If passes stop altogether the panel expires after 250 ms on the monotonic clock. Only recognized movies take over the panel, so animated Bink textures can run during gameplay. Run the catalog test with the staged database followed by `--gameplay` to exercise wrapped input for every event, malformed rows, lifetimes and timed coverage.

#### English GOTY coverage from game data only

Use the SQLite output from the C# HelenCaptions `--accessible` export directly as `captions.db` in the isolated live pack described below. Keep both speech callbacks and the matching DLL. Skip the legacy Python staging step for this database because it adds editorial credits. Keep native subtitles enabled so UE3 submits speech to the adapter.

The adapter indexes 3,862 speech events by 3,034 normalized texts. It keeps a speaker and color only when all events sharing a text agree (1,001 texts). It checks the channel independently and adds `[Radio]` (138 texts) or `[Thought]` (136 texts) only to the displayed line. A missing name leaves the dialogue readable. Native identifiers can appear when the game supplies no localized display name. Events that UE3 never submits cannot be recovered through text matching.

Link `games/HelenBatmanAA/scripts/live-subtitles/AccessibleCatalogTests.cpp` with `HelenRuntime/CaptionCatalog.cpp` for Win32 and pass the exported database as the sole argument. This checks all speech texts and 237 timed cues on 26 movie tracks. The Proton playback check covered all six additional cues in `Max_S3_sequence` and `Cave_B1_MixSyrum`, the Warden introduction and the Joker escort. Radio and thought markers were checked in the automated test only.

#### Legacy English GOTY coverage with editorial credits

| Catalog measure | Count |
| --- | ---: |
| Wave exports with English text | 3,862 |
| Original speaker IDs preserved | 1,086 |
| Additional event credits from game-specific editorial rules | 2,607 |
| Different texts after layout normalization | 3,034 |
| Texts with one consistent character label | 1,646 |
| Texts with one consistent role or announcement label | 1,219 |
| Texts with missing or conflicting credits | 169 |
| Timed cues with a credit across 24 movies | 201 of 231 |

These are catalog counts. Editorial assignments in `asylum_speech.json`, `asylum_movies.json` and the staging script require listening checks. Original speaker IDs take priority. Shared texts with any missing or inconsistent display credit have no label or accent. The report lists affected event IDs without dialogue. Review these against the source database. Never infer identity from a voice preset alone.

The earlier Proton check displayed all four Batmobile lines at 28,161, 31,831, 62,929 and 66,099 ms. It temporarily selected this film at startup, then restored the isolated configuration. The background changed from 100% to 75% in Accessibility. The grouped display check in the fourth slot on Proton at 1280 by 720 displayed the Warden introduction with overlapping lines, then rendered Batman, the guard and the previously missed long Joker and Warden lines during the escort. Check other resolutions and later campaign areas separately.

At the scanner, the guard, Joker and Aaron Cash used distinct labels. The scan initialization message appeared with no speaker. The 114-character Joker cue after the gate opened was cleared and resubmitted once in the trace. Its label remained visible at every one-second sample from 57 through 68. Check the transition at full frame rate before ruling out a brief flicker. The game exited with code zero. The fourth test slot autosaved and the three original saves and profile retained their hashes.

The speech rules are pinned to the sorted English event paths and wording. Corrections to speaker IDs alone do not invalidate this check. Run `python -B games/HelenBatmanAA/scripts/live-subtitles/test_speech_coverage.py` to check collisions, generic labels and localization drift.

### In-game movie playback

Build the live pack as described below. The optional database belongs under the selected subtitle build at
`helengamehook/packs/batman-aa-live-subtitles/builds/steam-goty-1.0/captions.db`. Without the database the movie callbacks are inactive. The x86 game uses the Windows SQLite API to read the HelenCaptions catalog during startup. No database calls are made while presenting frames.

For the legacy editorial workflow only, use Python 3.11 or later with SQLite serialization enabled. From the repository root, pass the independent English editor database and a **new** output file. Keep the generated database private with the local game assets.

```powershell
python -B games/HelenBatmanAA/scripts/live-subtitles/stage_movie_captions.py C:\dev\helenhook\tools\HelenCaptions\output\asylum-int.db <new-captions.db>
```

The staging script retains the movie records, including untimed evidence. It applies reviewed roles and colors for 15 timed lines in scene 106 and preserves existing speaker assignments. Other lines can appear without names. Only complete intervals play. The native query test in `games/HelenBatmanAA/scripts/live-subtitles/CaptionCatalogTests.cpp` links with `HelenRuntime/CaptionCatalog.cpp` and takes the staged database as its single argument.

The Asylum adapter matches frame count, dimensions and exact frame rate against installed Bink v1 headers. Duplicate signatures are excluded. The adapter requires a unique binding for every timed track. It reads the one-based frame number during decode using the [Bink v1 public handle layout](https://github.com/TheSuperHackers/bink-sdk-stub/blob/master/bink.h). Closing the movie clears the active track. HelenHook hides only matched timing files through its virtual filesystem to prevent duplicate subtitles. The mod caption toggle controls those movies. Removing the optional database before launching restores the stock movie path.

The renderer caches CPU pixels by visible cue set, preferences and back buffer size. D3D9 composites the panel before Present with premultiplied alpha and restores device state. The checked Proton session matched 24 tracks and loaded 231 timed lines. For repeatable verification the isolated profile temporarily played scene 106 in place of the first startup logo. The game displayed Batman at 6006 ms, Batman and Jim Gordon at 6840 ms, then Gordon alone at 7407 ms. The initial run exposed duplicate stock text. A repeat with the stock profile subtitle preference and virtual timing suppression showed one panel. Changes made during a movie and device loss during playback have not been verified.

### Steam and Proton verification

Steam reported App ID 35140 fully installed on Linux. The executable and both source packages matched the exact SHA-256 fingerprints in the combined pack. Proton Experimental `experimental-11.0-20261221-x86_64` ran the x86 adapter test with Liberation Sans in a separate prefix under Steam Linux Runtime 4.0. The rendering test exited successfully. The AppContainer prerequisite probe exited with code 3, indicating an unavailable function.

The 32-bit `userenv.dll` in both the Steam game prefix and the test prefix had the same SHA-256 digest and lacked the `DeriveAppContainerSidFromAppContainerName` export. The default Windows DLL depends on that function for its AppContainer worker. A separate [Proton build](proton-live-worker.md) uses an isolated Linux worker instead. The x86 combined host passed all 55 exchanges on Proton with DXVK. The transport test checked 17 caption changes, worker failure, digest mismatch, a missing launcher and graceful shutdown. In the isolated retail game copy, the main screen opened Accessibility and all five controls acknowledged changes through HelenHook. Ten successful requests covered changing and restoring each setting. Turning off speaker names disabled colors. Turning off captions disabled the other four rows. Reopening the screen retained the changed values in the same session. Graphics Options applied VSync off and back on, with the two corresponding Direct3D presentation resets. The game exited normally. SHA-256 checks after shutdown matched the original executable, BmGame.u and Frontend.umap in both trees.

## Preview


This offscreen sample uses synthetic Portuguese dialogue at 7000 ms, 32 px Segoe UI and an opaque black background.

## Linux rendering check


On Ubuntu 26.04 with Wine 10.0, Xvfb and software rendering, the x86 (WoW64) and x64 builds produced identical pixels for the same two-line sample. The Windows test fixture requested Segoe UI and correctly rejected the missing family. A separate fixture explicitly selected Liberation Sans. The renderer source was unchanged.

Both architectures passed a **synthetic** workload of 24 sequences, 231 cues, 461 transitions and 54 overlapping pairs. Each visible interval produced a nonempty panel with visible foreground pixels. The workload used invented dialogue and timings. This exercise did not run an Arkham game, test Proton or measure in-game frame rate.

Each sample rasterized the same two-line panel at 38 px in a 1536 by 540 px safe area. The old version created a target for each panel. The new version prepares the target once and redraws the panel on every call. Both versions returned identical preview pixels on both architectures. All times below are milliseconds.

| Build | Previous median | Previous p95 | Reused median | Reused p95 | New initialization |
| --- | ---: | ---: | ---: | ---: | ---: |
| x86 | 104.3 | 114.5 | 5.60 | 6.87 | 100.6 |
| x64 | 183.3 | 193.4 | 2.93 | 3.70 | 93.2 |

Median and p95 cover 25 calls per build after drawing the preview. Initialization is a single separate measurement per build. In the original renderer, creating the target alone took about 90 ms per call. Prepare the renderer before playback so the first line does not pay that cost. The software bitmap occupies four bytes per safe-area pixel, about 3.16 MiB for this test, in addition to the returned panel and graphics resources.

## Using the shared renderer

Construct `helen::CaptionRenderer renderer(width, height)` once per safe area in physical pixels. Keep it on the COM-initialized thread that created it and destroy it there before calling `CoUninitialize`. Create a new instance when the safe area changes. The renderer owns the DirectWrite factory reference, WIC bitmap, Direct2D target and white text brush for that lifetime. Calling `Render` from another thread throws before drawing.

Call `renderer.Render(cues, position, style)` with the localized cues, playback position in milliseconds and current presentation style. No game device, engine callback or rendering hook is required to test it.

- A cue is visible from its start up to but excluding its end. Keep display times independent of audio duration. A repeated line may have several distinct intervals.
- Supply cues in display order. Overlapping intervals remain visible together. A clock jump recomputes the active set, including when seeking backwards.
- Provide a speaker name and RGB accent only when the identity is known. Anonymous dialogue and descriptive sound captions can omit the speaker. Disabling colors retains the bold text labels.
- The returned panel occupies the supplied width and the measured height including padding. Pixels are top-down, premultiplied BGRA8. Composite with source factor one and destination factor inverse source alpha. An empty result means clear the previous panel.
- Reuse the returned panel while the visible cues and style remain unchanged. Each draw clears the backing bitmap, measures the current lines and copies only the visible rows. Earlier frames own their pixels and remain valid after another draw or destruction of the renderer.
- Invalid inputs, unavailable fonts, insufficient space and rendering failures are reported to the caller. Resolve invalid source data before rendering. Never assign an arbitrary speaker or invent times for an untimed entry.

## Arkham Asylum evidence

The English cinematic sample covers 24 numbered movies, 231 timed entries and 54 overlapping pairs. At 38 px in Segoe UI, with a 1536 by 540 pixel safe area and original text without speaker labels, the largest rendered panel measured 279 px high. The offline check visited 461 distinct start and end positions across the movies on both x86 and x64. On Windows x64, the concatenated pixel data for all visible panels had the same SHA-256 before and after target reuse. These are renderer checks. The current hook projects target Win32.

Movie 106 provides a small regression case. Its first two intervals are [6000, 7400) and [6826, 17749) ms. The native tests use these boundaries with synthetic dialogue and speaker colors. Movie 704 contains seven entries without timestamps. Two have nonempty English text. The timing file for movie 607 is empty. None of these untimed entries contributed to the counts.

The movie timing keys and localized text are separate from gameplay audio properties. In a localized introduction package, all 28 inspected sound waves had localized subtitle arrays, but only 14 had text. An empty array alone cannot establish whether another source supplies captions. The per-character text blocks also contain placeholders. Treat text matches as review candidates.

### Asylum scripted conversations

In GOTY PC 576/21, `RScriptConversation.ConversationLines` carries a `CharacterName` and a `Cue` on each line. Follow the exported `SoundCue.FirstNode` to a wave import or to the `ChildNodes` of a `SoundNodeRandom`. The wave import has an exported package as its parent. Resolve the entire virtual path in the sibling English localization package and read `SoundNodeWave.Subtitles[].Text`. The audit counts nonblank primary texts only. It never searches by dialogue, filename fragment or an inferred character abbreviation.

| Scope of the offline English scan | Result |
| --- | --- |
| Paired localization packages | 321 |
| Wave exports with nonblank primary text | 3,862 of 4,184 |
| Distinct virtual wave paths with text linked to a scripted speaker | 1,033 of 3,308 (31.2%) |
| Additional paths with text linked to a voice preset | 834 of 3,308 (25.2%) |
| Union of scripted speakers and voice presets | 1,867 of 3,308 (56.4%) |
| Remaining paths referenced by the inspected playback actions | 1,129 |
| Remaining paths outside these associations | 312 |
| Conversation lines across 275 conversation exports | 1,097 with 42 distinct character labels, including generic roles |
| Lines with text on all / some / none of the candidate waves | 1,046 / 1 / 50 |
| Lines with a random selector | 22 |

Repeated wave paths agreed on the speaker across all observed conversations. One identical text was used by both `Harley_Quinn` and `Henchman_6`. Keep package hashes and export IDs together. At playback, the selected wave matters even when the speaker is known. An empty primary text does not establish that the game displays no subtitle. This coverage excludes speaker inference from other speech actions, tapes and movie timings.

### Voice banks and playback actions

The catalog keeps `lines[].character` separate from `barks[].voiceType`. Eleven `RBarkSet` exports contain 368 bark definitions. Each `Voice[].voicetype` applies to the cues in its own `Bark[].BarkAudio` list. These cues lead to 869 distinct paths, 834 with text. Those include 654 for the two ordinary henchman voices, 113 for Joker and another 67 across six other presets. A reused voice does not identify an individual pawn. Preserve the raw preset for review, especially for guards, henchmen and transformed characters.

The `actions` array records 1,377 sequence actions. Use a variable ID only within its source package. In `Max_C8`, actions 370 and 371 point to variable 428. Conversation links for that variable include both Joker and Jack Ryder. A single fixed label would be unsafe. One action in `Garden_B7` plays a local FMOD effect with subtitles explicitly disabled and has no wave node. Missing boolean flags in the report mean that the export did not serialize a value.

The game script for `RSeqAct_PlaySpeechConversation.PlaySpeechLine` looks up actors using the current line's character name and calls `PlaySpeech` with its cue. `RSeqAct_ConversationDialogue.PlaySpeechLine` can also use an individual target or the player pawn. The radio subclass can play through `RadioAudioComponent` with a subtitle priority of 128. Of 173 radio actions, 49 reference conversations and 124 contain a direct speech cue. These direct cues account for 131 additional captioned paths awaiting attribution. Neither the radio channel nor the thought flag establishes a name. Some unrelated structs produced UELib diagnostics. The inspected playback function bodies matched the installed compressed package by export hash.

The Proton menu log verifies changes to settings. The subsequent gameplay test identified William North and Warden Sharp during the escort and the Joker at the beginning of an Intensive Treatment challenge. These are text bindings. A playback check for direct audio events must correlate the selected wave, actor or voice, and visible text, then verify interruption and clearing. Use the elevator for a known sequence, a randomized combat bark for the voice bank and a radio exchange for the alternate audio path.

The elevator regression case in `Max_IntroParty` uses conversation export 1604, cue exports 1970–1977 and localized wave exports 14–21. In order the speakers are Joker, Batman, Joker, Frank Boles, Joker, Batman, Joker and Joker. The game declares `RBMSpeechManager.PlaySpeech` with a cue and a subtitle flag. `RGFxMovieHUD.SetSubtitle` takes text, size and justification. Neither signature proves that the HUD function displays this conversation. Verify actual start, interruption and clear events in Proton before routing this exchange through the adapter. The opening fullscreen movie has a separate Bink path.

Build `games/HelenBatmanAA/scripts/speaker-audit/AsylumSpeakerAudit.csproj` with .NET 9. Override the MSBuild property `DemakeHarnessRoot` if the harness checkout is outside the default sibling workspace. Run the built executable with the game's `CookedPC` directory as its sole argument. Save standard output as UTF-8 JSON and run `node games/HelenBatmanAA/scripts/speaker-audit/Test-SpeakerAudit.js <catalog.json>` from the repository root. The regression totals target the inspected GOTY English corpus. The catalog contains references and counts without dialogue or audio.

### Checking another title

For a new title, first identify its installed edition, inspect its own sources with the Demake Harness where applicable, and compare an actual playback trace with localized text and visible timing. Check a movie, an interruptible gameplay exchange, pause and resume, a scene change, native caption settings, resolution changes and device recovery before claiming in-game support.
