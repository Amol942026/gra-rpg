# Lokalne środowisko tworzenia zasobów Emberfall

09.11.2026: [ataki specjalne Kaldery](../volcano/attacks-20261109/README.md).
Krita i dwa przebiegi lokalnego ComfyUI przygotowały cztery tekstury.
Blender dostarczył ruch kart 2D oraz gesty wojownika, draka i Varkhora.
Atlas 2048 × 512 i krzywe próbkowane w 60 Hz są ładowane lokalnie przez grę.

09.11.2026: [lekcje Eldrina i trzy żywioły](../gameplay/eldrin-spells-20261109/README.md).
Natywna Krita, trzy projekty Synfig / 180 klatek, rzeczywiste Csound i Audacity.
Naciąg prawdziwego łuku, nagrany podmuch płomienia, osobne lód/piorun i lekcja.
50 Cue / 150 WAV, cztery OGG; zapis v15 czyta v1–v14. Źródła CC0 i CC BY 3.0
z pełną atrybucją w paczce. Testy i produkcja bez playbacku, okna gry ukryte.

09.11.2026: [przeturlanie z nagrań ubrania i ziemi](../audio/ground-roll-20261109/README.md)
oraz [23 pozostałe ikony przedmiotów](../items/loot-20261109/README.md).
Warstwowa Krita + lokalny ComfyUI, drugi atlas 1024 × 384; 85 ikon sprzętu
bez zmian. Trzy istniejące WAV podmienione przez binder, liczba Cue i zapis
v14 bez zmian. Praca bez playbacku, natywne mastery poza paczką gracza.

Najnowsza aktualizacja: [kula ognia, teleport i naciąg łuku](../audio/flame-20261108/README.md)
oraz [85 ikon wyposażenia Blender/ComfyUI](../equipment/icons-20261108/README.md).
45 Cue / 135 WAV, cztery OGG; zapis v14 z odczytem v1–v13. Modele wykonano
na wyraźne zamówienie użytkownika; dostarczone ikony i runtime pozostają 2D.
Natywne mastery `.blend` i AUP3 są lokalne, grafy Comfy bez płatnych węzłów.

Aktualna korekta audio 08.11.2026 — [głośniejszy miks i nagrane gesty walki](../audio/physical-20261108/README.md).
41 Cue / 123 WAV, w tym 84 nowe warianty nagranego foley CC0; Csound/Audacity
lokalnie. Muzyka −16 LUFS (wieża −17), kanały domyślnie włączone, głośniejsze
poziomy i menu. Bieżący zapis v13 zachowuje odczyt v1–v12. Poprzednie liczby
i poziomy w opisach niżej są historyczne. Test: `tests/audio_suite_qa.ps1 -NoAudio`.

Aktualizacja map 08.11.2026 — [las, pustynia i Kaldera o dwukrotnej powierzchni](../world-expansion/README.md).
102 × 102 pola, podwojone zwykłe populacje, drogi, cztery nowe mosty i 88
wzniesień. Istniejące materiały i postacie 2D, bez nowych bitmap lub modeli.
Bieżący zapis: v12 (migracja v1–v11 bez utraty postępu), scenografia Kaldery 5.
Odbiór: `tests/world_expansion_qa.ps1 -NoAudio`. Opisy rozmiaru i wersji niżej
dotyczą poprzednich etapów.

Aktualizacja audio 08.11.2026 — [cztery kompozycje i 99 wariantów efektów](../audio/suite-20261108/README.md).
Rzeczywiste LMMS 1.2.2, Csound 6.18.1 i pięć zachowanych projektów Audacity
3.7.9; lokalne przenośne instalacje w `AppData/Local/Programs/CodexAudio`.
Historyczne `C:/AI2D/audio/scripts` na tym PC nie istnieje: zastosowano
już skonfigurowane narzędzia MCP, bez instalowania nowego serwera. Zachowano
obejście zamykania: zapis i pozostawienie własnych projektów, bez Close.
Nowe mastery: `C:/AI2D/audio/emberfall-suite-20261108`; bieżący runtime
`assets/audio/production.json`. Test: `tests/audio_suite_qa.ps1 -NoAudio`.

Aktualizacja 08.11.2026 — [cztery zdolności przeciwników pustyni i Kaldery](../gameplay/elite-abilities/README.md).
Proceduralne znaczniki i efekty 2D wykorzystują istniejące malowane postacie
i klipy Synfig, bez nowych bitmap, modeli i usług chmurowych. Bieżący zapis
to v11 (fazy zdolności i pociski); odczyt v1–v10 jest zachowany. Opisy v10
niżej dotyczą wcześniejszych etapów. Odbiór: `tests/enemy_ability_qa.ps1 -NoAudio`.

Aktualna rzeźba trzech krain i poprawione ścieżki Kaldery:
[44 formy terenu, ciągła nawierzchnia i nowy materiał Krita](../terrain/diversity-20261108/README.md).
Produkcja: `krita_caldera_road.py`; odbiór: `verify_caldera_road.py`
i `tests/hills_qa.ps1 -NoAudio`.

Pierwsza implementacja wysokości i dostępnych zboczy trzech krain:
[13 wzniesień, profil ruchu i podniesione podłoże — etap poprzedni](../terrain/hills/README.md).
Wykorzystują istniejące malowane zasoby; bez nowych modeli i tekstur.
Kontrola: `tests/hills_qa.ps1 -NoAudio`.

Aktualne urwiska Kaldery, tło oddali i skrzynie trzech krain:
[przepaść i natywne źródła Krita](../volcano/abyss/README.md).
Zastępują kamienne obrzeże opisane w raporcie rozmieszczenia poniżej.

Aktualne granice Kaldery i bardziej równomierne rozmieszczenie istniejącego
terenu: [obrzeże bazaltowe i rewizja scenografii 4](../volcano/layout/README.md).
Format zapisu pozostaje v10; wcześniejsze opisy rewizji 3 poniżej są historyczne.

Nowsze malowanie siedmiu przeciwników Kaldery, zamówione przez użytkownika
w ComfyUI: [lokalny img2img i istniejące rigi](../volcano/comfy/README.md).
Workflow zachowuje osiem kierunków, sześć części, dokładną alfę i animacje
Synfig. Źródła ComfyUI oraz warstwowe master OpenRaster pozostają w C:\AI2D;
model nie jest częścią paczki gracza. Poprzednie KRA/Laigter poniżej nadal
opisują otoczenie i historyczne malowanie postaci.

Aktualny portal i ciągłe podłoże Kaldery oraz ostrość prezentacji:
[Krita/Synfig, natywny obraz i 60 Hz](../volcano/gateway/README.md).
Produkcja: `caldera_gateway_art.py`, `caldera_gateway_synfig.py`;
kontrola: `verify_caldera_gateway.py`, `tests/image_clarity_probe.ps1 -NoAudio`.
Nowe `ground.png` i `macro.png` zastępują starsze wypalane materiały podłoża.
Pozostała grafika Kaldery: [przeciwnicy, otoczenie i materiały Krita/Laigter](../volcano/materials/README.md).
Produkcja: `caldera_materials_krita.py`, `caldera_materials_bake.py`;
kontrola: `verify_caldera_materials.py`. Preset w `tools/media/presets/`.
Koryta i zamach: [zagłębione koryta lawy, teren i zamach Wojownika](../volcano/depth/README.md).
Produkcja: `caldera_depth_art.py`, `caldera_natural_surfaces.py` (Krita),
`caldera_depth_motion.py` (Synfig); odbiór: `verify_caldera_depth.py`.
Poprzednia produkcja: [płynąca lawa, dodatkowe otoczenie i detale](../volcano/river-detail/README.md).
Produkcja natywna: `volcano_river_detail.py` (Krita), `volcano_river_motion.py`
(Synfig); niezależny odbiór: `verify_volcano_river_detail.py`.
Pierwsza wersja i mechaniki: [Kaldera Popiołu](../volcano/README.md).
`tests/volcano_qa.ps1 -NoAudio` oraz
`tests/volcano_package_qa.ps1 -NoAudio -HelperRoot <katalog helpera>`.
Serializator zapisuje v10, zachowując odczyt v1–v9; rewizja scenografii 3.

Optymalizacja renderera, testy ukryte i rozdzielczość świata/HUD:
[raport 28.10.2026](../performance/20261028/README.md).
`--no-audio --background-test` ukrywa rzeczywisty EXE; helpery renderera
używają ukrytych okien. Nie przywracać ich bez polecenia użytkownika.

Dopasowanie istniejących schodów, kolizje i bezpieczne wczytywanie pozycji:
[art/scenery/tower-stairs-fit/README.md](../scenery/tower-stairs-fit/README.md).
`tests/tower_stairs_fit_qa.ps1 -NoAudio`, `verify_tower_stairs_fit.py` oraz
`tests/tower_stairs_fit_package_qa.ps1 -NoAudio` sprawdzają obrys i mechaniki.

Balkon obserwatorium i Dolina Świtu: [art/scenery/tower-balcony/README.md](../scenery/tower-balcony/README.md).
`create_tower_balcony.py` rysuje trzy warstwowe źródła Krita; kontrola:
`tests/tower_balcony_qa.ps1 -NoAudio`, `verify_tower_balcony.py` i
`tests/tower_balcony_package_qa.ps1 -NoAudio`.

Zachodni start i rzut Kamiennego Strażnika:
[art/gameplay/guardian/README.md](../gameplay/guardian/README.md).
`create_guardian_stone.py` (Krita), `guardian_throw_synfig.py` (Synfig),
`tests/guardian_qa.ps1 -NoAudio` i `guardian_package_qa.ps1 -NoAudio`.
Serializator zapisuje format 10 (szarże dzików, trzecią krainę i rewizję scenografii) i czyta formaty 1–9.
Szarża korzysta z istniejących póz dzika, chodu zależnego od drogi i lokalnych
efektów. Testy: `tests/boar_charge_qa.ps1 -NoAudio` oraz
`tests/boar_charge_package_qa.ps1 -NoAudio -HelperRoot <katalog helpera>`.
Rozpad głazu: `guardian_fragments.py` (Krita) i `guardian_shatter_synfig.py`
(Synfig), źródła w `art/gameplay/guardian/shatter/`. Weryfikator
`verify_guardian_shatter.py` działa w ramach tych samych testów gry i ZIP-a.
Upadek i wstawanie: `hero_backfall_synfig.py` (Synfig), master w
`art/hero/knockdown`, deformacja istniejącego bohatera w `hero_knockdown.hpp`.
`verify_hero_knockdown.py` sprawdza źródło, eksport, 72 ujęcia pozy i wszystkie
wariantów wyposażenia. Nie dodaje tekstur runtime ani modeli.

Leśne drzewa: [art/scenery/README.md](../scenery/README.md),
`tools/media/create_forest_trees.py` i `refine_forest_trees.py` (natywne Krita
MCP, edytowalne KRA i przezroczyste PNG). Rzeczywisty renderer i rozpakowaną
paczkę kontrolują `tests/forest_trees_qa.ps1` i `forest_trees_package_qa.ps1`
z `-NoAudio`; niezależny odczyt KRA/PNG: `verify_forest_trees.py`.

Animowane menu leśne: [art/menu/README.md](../menu/README.md),
`tools/media/create_menu_forest.py` (Krita) i `tools/media/menu_synfig.py`.
Aktualne wyniki grzybów, chodu entów i menu: [FOREST_QA.md](../menu/FOREST_QA.md).

Bestiariusz (12 gatunków): nowe warstwy Krita, sześć rigów kontrolnych Synfig,
eksport krzywych, integracja renderera i test wersji gracza są opisane w
[art/creatures/README.md](../creatures/README.md). Wejścia produkcyjne:
`tools/media/create_creature_paints.py`, `tools/media/creature_synfig.py`;
kontrole: `tests/creature_qa.ps1`, `tools/media/verify_creatures.py`,
`tests/creature_package_qa.ps1`. Wszystkie wymagają pracy bez dźwięku.

Konfiguracja dla Windows, C++17/raylib 5.5 i C:\AI2D. Produkcja odbywa się
lokalnie, bez płatnych API i wysyłania projektu do usług. Zasady wyglądu,
animacji, audio i wydajności są w STYLE.md. Raport końcowy: REPORT.md.

## Jedno wejście do automatyzacji

Z katalogu repozytorium, w PowerShell 7:

    & '.\tools\media\Run-MediaPipeline.ps1' -Action doctor -NoAudio
    & '.\tools\media\Run-MediaPipeline.ps1' -Action demo -NoAudio

Równoważne wejście Python:

    $mediaPython = "$HOME\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
    & $mediaPython 'tools\media\media_pipeline.py' --no-audio doctor

doctor sprawdza rzeczywiste połączenia i wersje; demo tworzy nowy zestaw
źródeł, eksportów i raportów, a potem importuje go do nowego assets/media/<id>.
Identyfikator i katalog są unikalne. Istniejące pliki wynikowe są odrzucane.
Nie uruchamia ani nie przebudowuje gry. Kompilowany jest tylko mały helper
dekodowania zasobów przez tę samą bibliotekę raylib.

Główny Python ma już Pillow i NumPy. Produkcyjne integracje LMMS, Csound oraz
Audacity używają biblioteki standardowej; pakowanie i analiza korzystają z tych
dwóch istniejących bibliotek. Nie instalowano dodatkowego serwera MCP.

W Codex zapis do C:\AI2D i dostęp do pulpitu/potoków wymagają zatwierdzonego
wykonania poza izolacją systemu plików. Użytkownik upoważnił do tych operacji
w ramach tego zadania. Brak procesu w sandboxie nie dowodzi zatrzymania aplikacji.

## Programy i integracje

| Program | Sprawdzona wersja | Lokalizacja i metoda |
| --- | --- | --- |
| Krita | 5.3.4.1 | C:\Program Files\Krita (x64)\bin\krita.exe; lokalny krita-codex-mcp 0.2.0 |
| Blender | 5.3.0 | C:\Program Files\Blender Foundation\Blender 5.3\blender.exe; MCP for Blender 2.3.1 przez STDIO, dodatek na 127.0.0.1:9876 |
| Synfig | 1.4.5 | `EMBERFALL_SYNFIG_EXE`, następnie `C:\Program Files\Synfig\bin\synfig.exe` lub `C:\AI2D\Tools\Synfig-1.4.5-spells\portable\bin\synfig.exe` |
| Laigter | 1.14.0 | C:\AI2D\Tools\Laigter\laigter.exe; CLI bez GUI |
| LMMS | 1.2.2 | C:\Program Files\LMMS\lmms.exe; XML MMP i render CLI |
| Csound | 6.18 | C:\Program Files\Csound6_x64\bin\csound.exe; CSD i render offline |
| Audacity | 3.7.9.0 | `%LOCALAPPDATA%\Programs\CodexAudio\audacity-win-3.7.9-64bit\Audacity.exe` lub `C:\Program Files\Audacity\Audacity.exe` przez mod-script-pipe |

Wersje i SHA-256 binariów są odczytywane w doctor/environment.json danego
przebiegu. Po aktualizacji programu ponów doctor i celowany test produkcji.
Diagnostyka używa ścieżek z `synfig_cli.py` i `laigter_cli.py`.
Dla starszych projektów na tym komputerze działają również
`C:\AI2D\animations\Render-Synfig.ps1` i `C:\AI2D\Tools\Generate-LaigterMaps.ps1`.
Oba wywołują odpowiedni skrypt CLI repozytorium w trybie cichym.
Obsługę okna odzyskiwania w ukrytej sesji CodexAudio opisuje
[instrukcja połączenia](../../tools/media/audacity/README-Audacity.md).

Krita MCP jest już skonfigurowane w Codex. tools/media/krita_mcp_client.py
potrafi też użyć tego samego przypiętego serwera przez prawdziwe STDIO MCP:
initialize, tools/list, tools/call, uvx --offline --from krita-codex-mcp==0.2.0.
Bridge działa wyłącznie na 127.0.0.1:17641; dozwolony katalog C:\AI2D.
Sekret pozostaje w istniejącej prywatnej konfiguracji bridge i nie jest logowany.
Przed zmianami odczytuj krita_state, po zmianach krita_preview.
Nowe dokumenty wybieraj po document_id, warstwy po UUID. Nie dotykaj obcych
otwartych dokumentów. Skrypt tworzący sprite zapisuje i zamyka własny dokument.

## Grafika i animacja

1. Rysuj i edytuj warstwy natywnymi narzędziami Krita MCP. Przykład:

       & $mediaPython 'tools\media\create_krita_sprite.py' --name new_crystal --log-directory 'C:\AI2D\pipeline\new_crystal_krita'

2. Zachowaj master KRA i eksport PNG w C:\AI2D\sprites. Eksportuj oddzielne
   części do rigów przez krita_asset(action=export_layer).
3. Mapy i animacja:

       & $mediaPython 'tools\media\media_pipeline.py' --no-audio maps 'C:\AI2D\sprites\new_crystal.png'
   W Blenderze łącz płaskie części w rzucie ortograficznym. W Codex serwer
   `blender` uruchamia lokalny `C:\AI2D\Tools\BlenderMCP\.venv\Scripts\mcp-for-blender.exe`
   przez STDIO. Dodatek w Blenderze 5.3 uruchamia nasłuch na `127.0.0.1:9876`
   razem z aplikacją. Wyłączono telemetrię i połączenia zdalne. Gdy Blender jest
   zamknięty, uruchom aplikację przed wykonaniem operacji. W próbie użyj
   osobnego projektu i uruchomienie pomocnicze wykonaj z `-noaudio`.

   Sprawdź połączenie przez `get_addon_status` i odczytaj aktywną scenę przez
   `get_scene_info`. `execute_blender_code` daje dostęp do API `bpy`,
   a `look` zwraca podgląd. Przy Szakalu wydmowym `execute_blender_code`
   uruchamia `tools/media/jackal_blender.py`
   z parametrem `JOB` wskazującym JSON z polami `paint` i `output`.
   Zachowuj projekt BLEND, klatki RGBA, kotwicę, zakres ruchu i raport renderu.
4. Starsze projekty SIF zachowują narzędzia `animate` i `Render-Synfig.ps1`.
5. bake_lighting w asset_tools.py przygotowuje oświetlony PNG na podstawie
   manifestu Laigtera. Obecny silnik zużywa gotowy kolor; mapy nie są
   automatycznie podłączane jako nieistniejący shader.
6. import-pack kopiuje zweryfikowane eksporty do assets/media/<id> i zapisuje
   receipt z pochodzeniem. runtime_atlas.hpp to adapter tekstury i animacji
   DrawTexturePro, gotowy do użycia przy konkretnym zadaniu integracji grafiki.

Obecne proceduralne postacie nie są zastępowane samym skopiowaniem PNG.
Przy poleceniu dodania nowej postaci/obiektu agent podłącza adapter w jej
konkretnym miejscu renderowania i wykonuje ciche QA. Końcowy test środowiska
sprawdza zgodność plików bez przebudowy gry.

Produkcyjny bohater ma już integrację malowanych paneli Krity i dodatkowych
krzywych ruchu Synfiga. Źródła, ponowny eksport i ograniczenia podglądu
wycinanki opisuje `art/hero/README.md`. Aktualna korekta twarzy i gesty miecza:
`art/hero/SWORD_CLEARANCE_QA.md`; wcześniejsza weryfikacja: `art/hero/QA.md`.
Przy kolejnych zmianach zachowuj dynamiczne wyposażenie wszystkich 75
przedmiotów oraz testuj rzeczywisty renderer, nie sam arkusz lub SIF.
Główny chód od 21.10.2026 także pochodzi z Synfiga: `art/hero/walk/walk.sif`,
eksporter `tools/media/walk_synfig.py`, klip `src/generated/hero_walk_data.hpp`.
Procedurę i testy opisują `art/hero/README.md` oraz `art/hero/WALK_QA.md`.

## Muzyka i efekty

### Stable Audio 3.0 Small SFX przez ComfyUI MCP

Graf API `tools/media/presets/stable_audio_3_small_sfx_api.json` generuje
krótki efekt z opisu. Współdzielony katalog Comfy Desktop to
`%LOCALAPPDATA%/Comfy-Desktop/ComfyUI-Shared/models`. Umieść w nim
[Small SFX](https://huggingface.co/Comfy-Org/stable-audio-3/blob/main/checkpoints/stable_audio_3_small_sfx.safetensors)
w `checkpoints` i [T5Gemma](https://huggingface.co/Comfy-Org/stable-audio-3/blob/main/text_encoders/t5gemma_b_b_ul2.safetensors)
w `text_encoders`. Dekoder audio SAME jest w pliku modelu.

Na Ryzen 5 7530U uruchamiaj serwer w tle na `127.0.0.1:8188` z `--cpu
--offline --disable-auto-launch`. Jeśli uruchamiasz backend poza Desktop,
podaj katalog współdzielony przez `--extra-model-paths-config`. Przykładowe
mapowanie jest w `C:/AI2D/pipeline/runs/stable-audio-3-small-sfx-20261117/models.yaml`.
W tym środowisku zmienna `SSLKEYLOGFILE` powodowała błąd OpenSSL przy starcie.
Usuń ją z otoczenia procesu uruchamiającego ComfyUI.

W kopii grafu ustaw opis w węźle 3, długość w węźle 5, ziarno w węźle 6
i prefiks pliku w węźle 8. Przez `comfy_local` sprawdź `server_info` i
`validate_workflow`, następnie użyj `run_workflow(wait=false)`, `job` oraz
`fetch_outputs`. Węzeł `SaveAudio` zapisuje FLAC. Zdekoduj go i przekonwertuj
do stereo WAV PCM16 48 kHz przed obróbką i sprawdź liczbę próbek, szczyt,
RMS oraz przesterowanie bez odtwarzania. Zachowaj graf, ziarno, FLAC i raport.

Test z 17.11.2026 przeszedł na ComfyUI 0.44.2. Generacja na CPU trwała
11,41 s i dała 2,60 s audio. Obie wagi zweryfikowano przez SHA-256.
Plik, identyfikator zadania i metryki są w
`C:/AI2D/pipeline/runs/stable-audio-3-small-sfx-20261117`.
Komercyjne użycie modelu podlega
[Stability AI Community License](https://kb.stability.ai/knowledge-base/stable-audio-commerical-and-usage-licensing),
w tym rejestracji i limitowi przychodu w bezpłatnym wariancie licencji.

### LMMS, Csound i obróbka

    & $mediaPython 'tools\media\media_pipeline.py' --no-audio music new_composition
    & $mediaPython 'tools\media\media_pipeline.py' --no-audio sfx new_sfx_set

Muzyka powstaje przez edycję nut i instrumentów MMP na podstawie
C:\AI2D\audio\music\szablon.mmp. Komenda music zapisuje nową partyturę JSON,
nowy MMP i 30-sekundowy render trzech cykli. Edycja dowolnej nowej kompozycji:
C:\AI2D\audio\music\LMMS-Music.ps1 / lmms_music.py, opis README-LMMS.md.
Nie wykorzystuj rendertracks z tej instalacji; właściwy render działa.

Csound: C:\AI2D\audio\sfx\Csound-Audio.ps1 / csound_generate.py. Presety
electric, weapon_hit, loot i music; parametry seed, pitch, gain, tempo/bars.
Źródła CSD i parametry pozostają edytowalne. Renderer ignoruje CsOptions,
ustawia rtaudio/rtmidi=null i jawne wyjście WAV. LMMS renderuje przez AudioDummy
z osobną konfiguracją; zapisane preferencje użytkownika pozostają bez zmian.

Obróbka:

    & $mediaPython 'tools\media\media_pipeline.py' --no-audio process-audio 'C:\AI2D\audio\scripts\my_recipe.json'
    & $mediaPython 'tools\media\media_pipeline.py' --no-audio loop-music 'C:\AI2D\audio\edited\music.wav' 'C:\AI2D\audio\edited\new_loop.wav'

Receptura obsługuje inputs, opcjonalny project_source AUP3, trim,
track_gain_db, mix, effects, fade_in/out, normalize_db, output i project.
normalize_db to normalizacja szczytowa. loop-music robi pomiar i normalizację
LUFS, zachowuje liczbę próbek, łagodzi szew i sprawdza ponownie zdekodowany OGG.
FFmpeg z Krity ma loudnorm; libvorbis do zapisu OGG jest w FFmpeg Synfiga.
Program sprawdza enkoder przed rozpoczęciem pracy.

### Partytury krain i połączenie z Audacity

Skrypty połączenia i przykład receptury są w [tools/media/audacity](../../tools/media/audacity/README-Audacity.md).
Na komputerze z CodexAudio ich aktywna kopia jest w C:\AI2D\audio\scripts.
Użyj Pythona z profilu bieżącego użytkownika. Samo sprawdzenie urządzeń
i wersji programów muzycznych nie wymaga narzędzi do grafiki.

    $py = "$HOME\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
    & $py tools\media\media_pipeline.py --no-audio doctor --audio-only
    & $py C:\AI2D\audio\scripts\audacity_control.py --no-audio

Partytury pięciu krain są w tools/media/realm_scores.py, a instrumenty
w tools/media/realm_orchestra.orc. Źródłem ustawień syntezatorów jest
forest.mmp z suity z 08.11.2026. Przygotuj nowy katalog roboczy z plikami
forest-detail.wav, desert-detail.wav, volcano-detail.wav, marsh-detail.wav
i ridge-detail.wav. W katalogu źródłowym sesji zachowaj także grafy i ziarna
Stable Audio. Użyj nowych ścieżek do raportów i projektów.

    & $py tools\media\realm_scores.py --no-audio $katalogRoboczy
    & $py tools\media\realm_scores.py --no-audio --finish $katalogRaportow $katalogRoboczy

Pierwszy etap zapisuje cykliczne partie LMMS i Csound z pogłosem poprzedniego
obiegu. Drugi obrabia WAV w Audacity, zachowuje projekt i mierzy gotowy Vorbis.
Po przerwaniu sprawdź stan okien i zapisanych plików. Nie powtarzaj importu
lub efektu, jeśli operacja już się wykonała. Nazwy docelowe muzyki odczytuje
game_import.py z tabeli ScoreNames. Katalog nagrań w assets/media/piec-krain
zawiera sumy SHA-256 plików OGG umieszczonych w assets/audio.

### Ograniczenie Audacity 3.7.9 i bezpieczny tryb

Przy zamykaniu niektórych przyciętych projektów program potrafi zakończyć
cały proces. Potwierdzono to rzeczywistym testem; samo oczekiwanie na HWND,
WM_CLOSE i rozłączenie pipe nie rozwiązały wszystkich przypadków.

Produkcja zapisuje nowy AUP3 i WAV, wywołuje release_saved_project(), kończy
połączenie i pozostawia zapisany projekt otwarty. Nie wysyła Close ani nie
zamyka okien użytkownika. close_project() celowo odmawia wykonania.
Rejestr własnych okien: C:\AI2D\audio\scripts\audacity-managed-projects.json.
Limit: osiem zachowanych projektów, filtrowanych według rzeczywistych PID/HWND.

Po osiągnięciu limitu wspólne wejście process-audio używa FFmpeg/Python dla
WAV: trim, gain, miks, Echo, fade i normalizacja. Zapisuje WAV i recepturę,
raport wyraźnie podaje silnik oraz project=null. Nie tworzy pozornego AUP3.
AUP3 i inne efekty wymagają Audacity; nieobsługiwane operacje są odrzucane.
To pozwala wykonywać kolejne zwykłe zadania audio bez ręcznej obsługi aplikacji.

Nie ponawiaj mutacji po niepewnym wyniku transportu. Sprawdź stan i pliki.
Źródła są chronione SHA-256, wyjścia muszą mieć nowe nazwy.

## Import i podłączanie do zdarzeń

    & $mediaPython 'tools\media\media_pipeline.py' --no-audio import-pack 'C:\AI2D\pipeline\my_pack.json'
    & $mediaPython 'tools\media\media_pipeline.py' --no-audio bind-audio 'C:\AI2D\pipeline\events.json'
    & $mediaPython 'tools\media\media_pipeline.py' --no-audio restore-audio 'ABSOLUTNA_SCIEZKA_DO_binding-receipt.json'

bind-audio używa istniejących nazw z src/audio.hpp: np. spell, swing, pickup,
bow-shot; music wskazuje echoes-of-the-ruins.ogg. Zanim atomowo podmieni
plik w repo/assets/audio, sprawdza format i zachowuje kopię wraz z hashami w
art/pipeline/backups/<id>. restore-audio odmawia, jeśli plik zmieniono po
podpięciu. Nowe pliki bez poprzednika są przenoszone do katalogu kopii.

Test demo używa izolowanej kopii assets w art/pipeline/qa. Produkcyjne audio
pozostaje nietknięte. Aby podłączyć zatwierdzone brzmienia także do istniejącego
dist bez kompilacji, można ponownie użyć bind_audio z asset_root=repo/dist/assets;
stosuj tę samą walidację i backup. Publikowanie/pakowanie wymaga osobnego zadania.

Manifest paczki: schema=1, id, files[{source,path,role,sha256}], provenance.
Dozwolone eksporty: PNG, WAV, OGG i JSON. KRA/BLEND/MMP/CSD pozostają masterami
w C:\AI2D. Nie pakuj programów i źródeł roboczych do paczki gracza.

## Kontrola i diagnostyka

Przebiegi: C:\AI2D\pipeline\runs/<id>. Każdy etap ma stdout/stderr logi,
manifesty i raporty. report.json oznacza sukces całego demo; failure.json
zawiera tylko ukończone etapy. Kod wyjścia 0 bez plików nie jest sukcesem.

- PNG/KRA: dekodowanie, alfa, rozmiar, integralność ZIP i warstwy.
- Sekwencja: liczba i kolejność PNG, zmiana obrazu, obcięcie, przejście pętli.
- Audio: komplet PCM, długość, kanały, peak, clipping, LUFS/true peak i OGG.
- Gra: niezależny LoadImage/LoadWave przez używany raylib, adapter atlasu,
  test mapowania Cue i odtworzenia backupów, hashe istniejących zasobów i EXE.

Po nieudanym etapie zachowaj pliki. Wznowienie opieraj na zapisanych manifestach
i rzeczywistym stanie aplikacji; nie uruchamiaj w ciemno ponownie efektu.
Nowy pełny test używa nowego ID. Testy uruchomienia gry zawsze --no-audio.

## Źródła integracji

- [Krita MCP](https://github.com/cyyprezz/krita-codex-mcp)
- [Synfig SIF](https://synfig-docs-dev.readthedocs.io/en/latest/common/sif_file_format.html)
- [Laigter](https://github.com/azagaya/laigter)
- [LMMS CLI 1.2.2](https://github.com/LMMS/lmms/blob/v1.2.2/src/core/main.cpp)
- [Csound CLI](https://csound.com/docs/manual/CommandFlags.html)
- [Audacity scripting](https://manual.audacityteam.org/man/scripting.html)
- [Audacity Close crash](https://github.com/audacity/audacity/issues/9705)

## Fontanny pustyni i ponowne tempo animacji (26.10.2026)

`tools/media/desert_fountains.py --source <nowy-katalog-w-C:\AI2D\sprites>
--animation <nowy-katalog-w-C:\AI2D\animations> --no-audio` tworzy natywne
KRA i wyeksportowane części przez istniejący Krita MCP, a następnie natywne
pętle/opróżnianie w Synfigu. Zachowuje logi oraz źródła; dostarcza dwa atlasy
1024×960 i obrazy suchych mis. Szczegóły i bieżący receipt:
`art/gameplay/fountains/`. Oryginalne pliki nie są nadpisywane; wybierz świeże
foldery dla kolejnej produkcji. `src/fountain_art.hpp` ładuje obrazy raz,
a `Game` przechowuje jednorazowe użycie i zegar opróżniania.

Przy zmianie tempa animacji modyfikuj SIF i ponownie wyrenderuj Synfig,
zamiast zmieniać jedynie zegar gry. Rzut: `guardian_throw_synfig.py`, ruch
na plecy: `hero_backfall_synfig.py`. Kontroluj wspólne gniazda obu dłoni,
pocisku, cienia i znaczników oraz migrację starszych faz zapisu.

Test rzeczywistego silnika, handlarza i fontann:
`pwsh -NoProfile -File tests/guardian_qa.ps1 -NoAudio`.
Niezależna kontrola wszystkich źródeł/klatek:
`verify_guardian.py --qa <folder> --previews --no-audio`.
Nowa paczka: `tests/guardian_package_qa.ps1 -NoAudio`.
Benchmark `--desert-benchmark --windowed --no-audio` obejmuje oba nowe źródła.

## Okna rozwoju, zapas strzał i szczątki Żywej Wydmy (26.10.2026)

`tools/media/create_dune_corpse.py` rysuje natywnie w Kricie ośmiokierunkową
warstwową grafikę pokonanego drugiego bossa. Źródła i receipt są w
`art/gameplay/dune-fallen/`. Runtime wczytuje PNG do ośmiu komórek przy starcie,
wykonując premultiplikację alfa. Cień i maska kursora odpowiadają nowym pikselom.
Pozostałe działające ciała i stary atlas pozostają niezmienione.

Regresje logiki: `build.ps1 -Test` (wywołuje testy z --no-audio).
Interfejs, handel, prawdziwa śmierć bossa i zapis:
`pwsh -NoProfile -File tests/balance_qa.ps1 -NoAudio`.
Niezależne obrazy/KRA: `verify_balance.py --qa <katalog-checks> --no-audio`.
Paczka gracza: `tests/balance_package_qa.ps1 -NoAudio`.
Przy zmianie progu PD aktualizuj funkcję experienceForLevel, a fixture testów
ustawiaj względem bieżącego progu, nie liczby 79 z pierwotnego balansu.
Zachowuj poziomy i procent postępu starszych zapisów. Zapas merchantArrows
jest wspólny dla MAX, zwykłego zakupu i dwukliku; odnawia się tylko przy
pierwszej śmierci Żywej Wydmy, nie przy sprzedaży czy otwarciu okna.

Okna statystyk i umiejętności używają PausedWorldCache w visual_qa.hpp.
To kopia nieruchomego świata w natywnej rozdzielczości; nie zmienia toru
rysowania zwykłej rozgrywki ani worldCanvas. openStats/openSkills unieważniają
cache, podobnie jak zmiana czasu, lokacji, pozycji i rozmiaru bufora. Przy
nowych wejściach do tych okien pamiętaj o invalidatePausedWorld(). Benchmark
resource_performance_qa musi respektować produkcyjną pauzę pod menu.
