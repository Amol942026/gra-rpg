# Audacity 3.7.9 dla Emberfall

Skrypty wymagają Windows, Pythona 3.12 i Audacity 3.7.9 z włączonym
mod-script-pipe. Korzystają tylko z biblioteki standardowej Pythona.
Kopia robocza znajduje się w C:\AI2D\audio\scripts. Źródła do odtworzenia
instalacji znajdują się w tools/media/audacity. Skopiuj pliki tego katalogu
bez rejestru sesji. Nie podmieniaj konfiguracji programu. Klient rozpoznaje
lokalną instalację CodexAudio oraz instalację w Program Files.

    $py = "$HOME\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
    & $py C:\AI2D\audio\scripts\audacity_control.py --no-audio
    & $py tools\media\media_pipeline.py --no-audio process-audio C:\AI2D\audio\scripts\audacity_recipe_example.json

Pierwsze polecenie sprawdza samo połączenie. Drugie wykonuje recepturę po
podaniu istniejącego WAV i nowych ścieżek wyjściowych w kopii przykładu.
Bezpośrednie wejście wsadowe to audacity_process.py --recipe <pełna-ścieżka>.
Wszystkie operacje są ciche. Nie otwieraj drugiego klienta potoków i nie
obsługuj edytora podczas przetwarzania. Nigdy nie używaj Play, Record ani
Scrub. Nie zmieniaj preferencji, nie zamykaj okien ani procesu Audacity.

AudacityClient zajmuje blokadę międzyprocesową i sprawdza działający proces,
okno projektu, właścicieli ToSrvPipe i FromSrvPipe, Help oraz GetInfo.
Zamyka tylko połączenie. Używa znacznika Message do rozdzielania odpowiedzi.

Jeśli w przenośnym CodexAudio wszystkie okna projektów są ukryte, klient
z włączonym auto_start obsługuje okno „Automatic Crash Recovery” przez
jednorazowy wybór „Pomiń”. Sprawdza proces, wątek i dokładną nazwę przycisku.
Audacity zachowuje możliwość późniejszego odzyskania projektów. Przy widocznym
projekcie, nieznanym oknie lub niejednoznacznym przycisku klient nie podejmuje
decyzji. Plik JSONL odnotowuje próbę i zamknięcie dialogu.

Po przerwaniu lub przekroczeniu czasu sprawdź stan okien, dziennik JSONL,
GetInfo i pliki. Nigdy nie ponawiaj w ciemno polecenia modyfikującego projekt.
Można ponowić sprawdzenie gotowości oraz bezpieczne zapytania.

AudacityProject pracuje we własnym nowym oknie albo na prywatnej kopii
zapisanego, zamkniętego AUP3. OpenProject2 może zgłosić Failed mimo otwarcia.
Sprawdź tytuł kopii i GetInfo. Nie edytuj cudzego okna. Wybieraj czas przez
SelectTime, sprawdzaj schemat Normalize i ApplyVolume przed normalizacją.
Zachowaj źródła, recepturę, log, sumy SHA-256, projekt AUP3 i WAV stereo
PCM16 48 kHz. Po kontroli wszystkich próbek i projektu wywołaj
release_saved_project(). Okno zostaje otwarte. close_project() jest zablokowane,
bo zamknięcie przyciętego projektu może zakończyć cały proces.

Rejestr audacity-managed-projects.json liczy tylko własne otwarte okna.
Po ośmiu oknach wspólne wejście process-audio wybiera dla obsługiwanych
receptur WAV wariant FFmpeg/Python z zapisaną recepturą i bez AUP3.
Nie kasuj rejestru, aby zwolnić miejsca. Nie otwieraj produkcyjnego AUP3
do edycji w miejscu.
