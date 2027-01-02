# Raport konfiguracji — 19.10.2026

**Płomienie Varkhora, sygnalizacja walki i bieg bez pancerza, 02.01.2027**

Krzywe ruchu ramion, zgięcia łokci i siły wyrzutu ognia powstały w Blenderze 5.3 przez lokalny serwer MCP.
Projekt `C:\AI2D\animations\emberfall-zar-20270102-0148\wiatr.blend` odtwarza skrypt `tools/media/sun_wind.py`.
Eksport do `src/generated/sun_wind.hpp` zachowuje wszystkie wcześniejsze kanały bez zmian.
Ruch przechodzi na wolne dłonie w fazie biegu. Sprawdzono długości obu odcinków kończyny w 120 fazach dla każdej strony.

Shader `assets/shaders/wybuch-varkhora.fs` stosuje istniejącą teksturę płomienia z pakietu `iskry-kniei`.
Obrysy ostrzeżeń wykorzystują wspólną geometrię z wygładzanymi brzegami w `src/combat_markers.hpp`.
Pasek życia wyświetla bąbelki w płynie. Zmiany graficzne działają w rendererze bez dodatkowych atlasów.
Kontrola narzędzi i 301 sprawdzeń scen zakończyły się powodzeniem. W 28 pomiarach do glFinish
mediana wyniosła 7,80 ms przy 1440 × 900 w ukrytym oknie, bez eksportu. Nie mierzono wyświetlanego FPS.
Materiały porównawcze, kopie i wyniki znajdują się w `C:\AI2D\pipeline\runs\emberfall-zar-20270102-0148`.

**Wskaźniki bohatera, pieczęć Varkhora i ataki obszarowe, 02.01.2027**

Projekt 2D z Blendera 5.3 zapisano w `C:\AI2D\animations\emberfall-imie-20270102-0051\wiatr.blend`.
Skrypt `tools/media/sun_wind.py` odtwarza krzywe i eksportuje je do
`src/generated/sun_wind.hpp`. Poprzednie kanały zachowały identyczne próbki.

Wskaźniki życia, many i PD w `src/hud_gauges.hpp` korzystają z jednego
wywołania shadera. Kolor i światło poruszają się wewnątrz słupka.
Granica wypełnienia odpowiada bieżącej wartości. Pieczęć i znaczniki
Varkhora w `src/varkhor_seal.hpp` przylegają do siatki wysokości terenu.
Zasięg ostrzeżenia wynika z promienia trafienia. Kula Upiora i wybuch
korzystają z tej samej wysokości w punkcie kontaktu.
Fala Skarabeusza narasta przez 0,58 s po 0,85 s przygotowania.
Pomiary i ujęcia z gry są w `C:\AI2D\pipeline\runs\emberfall-imie-20270102-0051`.

**Miedziana fala, Żywa Wydma i prolog, 02.01.2027**

Krzywe 2D z Blendera 5.3 są w `C:\AI2D\animations\emberfall-piasek-20270101-2348/wiatr.blend`.
Narzędzie `tools/media/sun_wind.py` eksportuje je do `src/generated/sun_wind.hpp`.
Dla Wydmy chwila trafienia odpowiada klatce 42 z 64. Dla Skarabeusza
uderzenie przednich odnóży w piasek wyznacza początek fali po 0,85 s.
Zasięg obrażeń nadal wynika z reguł walki. Otwieranie ust bohatera
wykorzystuje ten sam czas wypowiedzi co animacja portretu.

Silnik wyznacza grubość leżącego sprzętu z jego rodzaju. Górna powierzchnia
i dolna krawędź korzystają z tych samych próbek wysokości gruntu. Cienie
na wysokich i najwyższych ustawieniach korzystają z rozdzielczości sceny.
Minimapa pól ma mapę źródłową 1080 × 672. Dokumentacja prób i pomiary
są w `C:\AI2D\pipeline\runs\emberfall-piasek-20270101-2348`.

**Ekwipunek Wędrowca, mowa w profilu i odwilż na Grani, 01.01.2027**

Atlas `assets/media/zestaw-zwiadowcy/wyprawa.png` zawiera sześć ilustracji
po 512 × 512 px. Oryginał GPT Image, warstwy Krity w `wyprawa.kra` i manifest
pochodzenia są w `C:\AI2D\sprites\emberfall-podmuch-20270101-2250`.
Wspólne ikony trafiają do HUD, plecaka i sklepu. Na ziemi kształt i wysokość
terenu określają położenie sprzętu oraz obszar kliknięcia.

Projekt Blendera 5.3 `C:\AI2D\animations\emberfall-podmuch-20270101-2250\wiatr.blend`
zawiera krzywe ruchu ust widzianych z boku oraz zaniku lodu pod urwiskiem.
Skrypt `tools/media/sun_wind.py` eksportuje je do `src/generated/sun_wind.hpp`.
Oba fragmenty ściany korzystają ze wspólnego zegara topnienia. Pomiary i próby
z gry są w `C:\AI2D\pipeline\runs\emberfall-podmuch-20270101-2250`.

**Prolog, Przesieka Wędrowca i podmuch Sowy, 01.01.2027**

Panorama Obserwatorium pochodzi z wbudowanego generatora obrazów. Projekt
Krity jest w `C:\AI2D\sprites\emberfall-pieczec-20270101-1947\sala.kra`. Gra
wczytuje `assets/media/prolog-obserwatorium/sala.png` wraz z grafiką Eldrina
z wieży. Portrety i sylwetki korzystają z tych samych czasów głosek.
Położenie ust uwzględnia ruch głowy, a cień Eldrina korzysta z jego nowej pozy.

Projekt 2D `C:\AI2D\animations\emberfall-pieczec-20270101-1947\wiatr.blend`
powstał w Blenderze 5.3 przez MCP. Krzywe szczęki, lądowania, skrzydeł
i topnienia odtwarza `tools/media/sun_wind.py`. Dane gry są w
`src/generated/sun_wind.hpp`. Strumień śledzi bohatera przez pięć sekund.
W Grani za zanik ściany odpowiada shader `podstawa-lodu.fs`. Podczas zapisu
gra zachowuje pozostały czas podmuchu i topnienia każdej ściany.

Wielkość łupu wynika z profilu broni i obrysu ikony. Pomiar odbywa się przy
wczytaniu. Wygładzanie skóry uwzględnia pokrycie piksela na konturze, a filtr
pancerza Obsydianowego Wojownika działa wewnątrz jego sylwetki.
Pod Żywą Wydmą spod piasku wystają fragmenty kamiennej róży słonecznej.
Ujęcia z gry i wyniki prób są w
`C:\AI2D\pipeline\runs\emberfall-pieczec-20270101-1947`.

**Wieża, leśny pająk i Grań Zaćmienia, 01.01.2027**

Eldrin ma osobną animację w Sali Przybycia. Porusza głową, klatką
piersiową i dłonią, a laska i stopy mają stałe punkty podparcia.
Skala Mirona wzrosła z 0,625 do 0,69. Krok Leśnego Pająka wynika
z drogi przebytej w rzucie izometrycznym. Sowa szybciej wraca do lotu
po nurkowaniu. Osobna, dłuższa przerwa po trafieniu światłem pozwala
bohaterowi wykorzystać ogłuszenie.

W Blenderze 5.3 przez lokalne MCP powstały projekty 2D
`sala.blend`, `pajak.blend` i `Obserwatorium.blend`. Są w
`C:/AI2D/animations/emberfall-sakwy-20270101-1854` razem z klatkami
RGBA Eldrina. Odpowiadają im skrypty `tower_idle_blender.py`,
`spider_step.py` i `observatory_curves.py` w `tools/media`.
Dane w `src/generated` trafiają do gry przy kompilacji.

Renderer łączy odsłonięte barki bohatera z klatką piersiową i mocuje
płaszcze przy kołnierzu. Śnieg ma białe grzbiety i miękką podstawę.
Światło zwierciadeł pada na wierzch sceny przed warstwą interfejsu.
Wskaźnik łupu korzysta ze wspólnej tekstury z wygładzonym obrysem.
Wyniki i podglądy gry są w `C:/AI2D/pipeline/runs/emberfall-sakwy-20270101-1854`.

**Postacie, schody i kontakt z podłożem, 01.01.2027**

Nowy prawy prosty ma klatkę kontaktu po 0,15 s i zasięg 1,38 pola.
Projekt Blendera 5.3 z lokalnego MCP oraz klatki RGBA są w
`C:/AI2D/animations/emberfall-styki-20270101-1800`. Skrypt
`tools/media/scout_motion.py` eksportuje krzywe do
`src/generated/scout_motion.hpp`. W spoczynku, ruchu i przy uderzeniu
bez broni silnik uwzględnia zwrot osi poprzecznej postaci. Otwarta księga
opiera się dalej na dłoni. Odsłonięte ręce mają wspólny obrys od nadgarstka
przez łokieć i bark aż pod obojczyk.

Gra wykorzystuje dotychczasowe atlasy. Pysk, ogon i łapy wilka korzystają
z półtonów sierści z boku tułowia. W Grani osłabienie kontrastu i wtopienie
podstaw zasp odbywa się przy wczytaniu tekstury. Po przygotowaniu ikon
silnik mierzy dolną krawędź każdej z nich. Łup, cień i wykrywanie kursora
korzystają z tego samego punktu oparcia na zboczu.

Skala postaci w wieży obejmuje sylwetki, podpisy, cienie i obszary wyboru.
Zbliżenia fabularne Eldrina zachowują własny kadr. Stare zapisy z pozycji
przy słupkach są korygowane na piętrze, na którym je wykonano.
Próby gry i przebiegi diagnostyczne są w
`C:/AI2D/pipeline/runs/emberfall-styki-20270101-1800`.

**Strój zwiadowcy, gesty i zaspy Grani, 01.01.2027**

Projekt `zaspy.kra` i warstwy RGBA zapisano w
`C:/AI2D/sprites/emberfall-szlak-20270101-1710`. Cztery autorskie zaspy
z GPT Image opracowano w ComfyUI z RealESRGAN x2plus oraz w Kricie.
`tools/media/ridge_snow_layers.py` pakuje je przez `game_import.py` do
`assets/media/zaspy/drifts.png` (1024 × 512 px, 2 MiB RGBA8 przed mipmapami).
Gra wybiera miejsca na półkach z dala od trasy. Zaspy są przechodnie.

W Blenderze 5.3 przez MCP zapisano projekt `ruch-zwiadowcy.blend`
i klatki RGBA w `C:/AI2D/animations/emberfall-szlak-20270101-1710`.
`tools/media/scout_motion.py` wypala krzywe gestu rzucania czarów, ciosu
i prowadzenia księgi do `src/generated/scout_motion.hpp`. Silnik wylicza
łokcie przy stałych długościach kości. Kontakt pięści wypada w 9. klatce
przy 60 Hz. Model bez sprzętu, ikona butów, maski emblematów i futro dzika
korzystają z renderera gry. Raporty i kopie sprzed zmian znajdują się w
`C:/AI2D/pipeline/runs/emberfall-szlak-20270101-1710`.

**Księgi, podszerstek i ogień draka, 01.01.2027**

Oryginalne ilustracje GPT Image opracowano w ComfyUI z RealESRGAN x2plus
i na osobnych warstwach w Kricie 5.3. Pliki `grimuar.kra`, `siersc.kra`,
eksporty i manifesty są w `C:/AI2D/sprites/emberfall-grimuar-20270101-0324`.
Skrypty `tools/media/grimuar_layers.py` i `tools/media/pelt_layers.py`
pakują komórki i importują je przez `game_import.py`. Atlas czterech ksiąg
`assets/media/grimuar/codices.png` ma 512 × 512 px, a materiały wilka
i dzika w `assets/media/podszerstek/pelts.png` mają 1024 × 512 px.
Łącznie to 3 MiB RGBA8 przed mipmapami. Rozkład włosków jest stały
i związany z powierzchnią zwierzęcia. Otwarta księga korzysta z kotwicy
dłoni i osobnych stron, które uczestniczą w sortowaniu głębi postaci.

W pustej scenie Blendera 5.3 przez lokalny MCP funkcja `bake` ze skryptu
`tools/media/drake_jet_motion.py` przyjmuje atlas `assets/volcano/caldera-attack-fx.png`
i nowy katalog docelowy. Projekt VSE z trzema falami ognia, klatki RGBA
i 64 próbki ruchu zachowano w `C:/AI2D/animations/emberfall-grimuar-20270101-0324`.
Plik `zarowy-wydech-osiowanie.blend` jest źródłem `src/generated/drake_jet.hpp`.
Oddech bierze początek z bieżącej pozy pyska. Zasięg obrażeń i ich
rytm wyznacza dotychczasowa logika walki.

Kontrole `doctor` przeszły dla wszystkich sześciu narzędzi. Wyniki,
kopie sprzed zmian oraz ujęcia z gry są w
`C:/AI2D/pipeline/runs/emberfall-grimuar-20270101-0324`.

**Samir, Zarodnik i sierść zwierząt, 01.01.2027**

Portret i sylwetka Samira pochodzą z oryginalnej ilustracji GPT Image.
Detal opracowano lokalnie za pomocą RealESRGAN x2plus w ComfyUI i warstwy
w Kricie. Plik KRA, źródła i manifest zachowano w
`C:/AI2D/sprites/emberfall-zaklinacz-20270101-0227`. Skrypt
`tools/media/samir_layers.py` pakuje portret 384 × 384 i cztery płaskie
warstwy postaci 928 × 348. Razem zajmują 1,79 MiB RGBA8 bez mipmap.
Import do `assets/media/samir` korzysta z `game_import.py`.

Projekt `C:/AI2D/animations/emberfall-zaklinacz-20270101-0227/gotowe/samir-i-zarodnik.blend`
zawiera ruch nakrycia głowy, kaftana, ręki z fletem i krzywe obu łap Zarodnika.
Funkcja `bake` w `tools/media/samir_motion.py` używa pustej sceny Blendera 5.3
przez lokalny MCP. Przyjmuje katalog źródeł i osobny katalog wynikowy.
Po odtworzeniu przenieś `charmer_motion.hpp` z wyników do `src/generated`.
Klatka 35 odpowiada trafieniu. Stopy Samira i koszyk pozostają nieruchome.
Portret korzysta z tej samej artykulacji co pozostałe rozmowy w wieży.

Warstwa włosów okrywowych wilka i szczeciny dzika korzysta z punktów okrywy
w `forest_pelts.hpp` oraz istniejącego atlasu `kronika-kniei/okrywa.png`.
Kontury symboli menu są próbkowane przy wczytaniu, a następnie używane
jako jeden atlas z przezroczystością. Materiały kontrolne, czasy ukończenia
renderu i dokumentacja prób są w
`C:/AI2D/pipeline/runs/emberfall-zaklinacz-20270101-0227`.

**Początek wyprawy i Wielka Knieja, 01.01.2027**

Paczka `assets/media/kronika-kniei` zawiera malowaną panoramę Wieży Eldrina
1920 × 1200, kafel trawy 1024 × 1024 z wysokością w kanale alfa i atlas
1024 × 512. Sześć pól atlasu tworzy okrywę wilka i dzika. Kość i metal
są identyczne z poprzednią wersją. Ruch kamery i animacje zwierząt pozostały
bez zmian. Niemy dzwon i jego podpory korzystają ze wspólnej skali.

Ilustracje powstały w GPT Image, lokalnym węźle ComfyUI RealESRGAN x2plus
i Kricie 5.3.4.1. Warstwy bazowe i detale są w trzech plikach KRA w
`C:\AI2D\sprites\emberfall-dziennik-20270101-0136`. Skrypty pakowania,
pomiary, manifest i zrzuty z gry są w
`C:\AI2D\pipeline\runs\emberfall-dziennik-20270101-0136`.

**Miron, wyposażenie Wieży Eldrina i leśne runo, 20.12.2026**

W `assets/media/pracownia-eldrina` są 21 grafik wyposażenia, atlas Mirona
i trzy pasy ściółki na jednej teksturze. Ilustracje przygotowano z użyciem
GPT Image, lokalnego RealESRGAN x2plus w węźle ComfyUI i Krity. Ruch siedmiu
warstw Mirona oraz ruch detali wyposażenia pochodzą z Blendera 5.3.
Eksport z `Miron.blend` przez `tools/media/atelier_blender.py` odtwarza
`src/generated/atelier_motion.hpp` z użyciem `layout.json` obok plików KRA.

Wyniki i źródła wskazuje `C:\AI2D\pipeline\runs\eldrin-podszyt-20261220-01\Raport.md`.
Ukryte testy bez dźwięku przeszły 6797 kontroli, w tym porównanie każdego
piksela alfa trzech gatunków drzew. Renderowanie i zapis 220 klatek Mirona
zajęły 2,93 s, a 78 klatek kominka 1,75 s. Nie mierzono FPS na pierwszym planie.

**Odświeżone ikony dziewięciu starszych trofeów, 15.12.2026**

[Źródła i składanie arkusza](../loot/trofea/klasyczne/README.md).
Wbudowany generator obrazów, lokalny DreamShaper 8 z LCM-LoRA SD 1.5
i dwa projekty Krity. Lokalny render trwał 130,18 s, obróbka alfy 0,12 s.
Każda z dziewięciu ikon ma jeden spójny obrys oraz co najmniej 8 px
marginesu. Pozostałe 14 ikon i puste pole w `assets/sprites/loot-icons.png`
są identyczne piksel po pikselu. Bez zmian rozmiaru tekstury i kodu gry.

Wyniki w `C:\AI2D\pipeline\runs\trofea-klasyczne-20261215-96b433`.
Ukryty test handlu bez dźwięku trwał 17,22 s łącznie ze startem i zapisem
podglądów. Wszystkie 754 kontrole przeszły. Nie mierzono FPS na pierwszym planie.
Plik `przed-i-po.png` zestawia widoki z renderera gry w oryginalnej skali.

**Trofea przeciwników, 15.12.2026**

Wszystkie 33 gatunki, w tym pięciu bossów, dają po jednym własnym trofeum
do sprzedaży u Mirona. Ceny od 5 do 135 złota wynikają z siły gatunku.
Dziewięć pozycji zachowało dawne ikony i identyfikatory. Pozostałe 24
pochodzą z [nowego atlasu](../loot/trofea/README.md) przygotowanego
wbudowanym generatorem obrazów, w lokalnym ComfyUI i Kricie.
Tekstura RGBA8 ma 768 × 512 px i zajmuje 2 MiB wraz z mipmapami.
Lokalny render ComfyUI trwał 165,24 s, a oczyszczenie alfy 0,11 s.

Wyniki w `C:\AI2D\pipeline\runs\trofea-20261215-5e0423` obejmują 3 300 000
losowań oraz 49 500 prób we wszystkich kombinacjach krain i trudności.
Przeszły testy gry, zapisów, katalogu DEV, importu, diagnostyki narzędzi
i 754 kontrole w oknie Mirona. Ukryty test gry bez audio trwał 18,80 s
łącznie ze startem i eksportem podglądów. Nie mierzono FPS na pierwszym planie.
Grafika `qa-v42/trofea.png` przedstawia ikony i ceny z renderera gry.

**Strój Wędrowca, 15.12.2026**

Zbroje otrzymały profilowane napierśniki, naramienniki, karwasze i ruchome
osłony ud. Krój obuwia zależy od przedmiotu. Cholewy i sprzączki podążają
za golenią, a noski, zapiętki i podeszwy za stopą. Hełmy mają dopasowane
osłony policzków. Wykończenie kapturów uwzględnia splot tkaniny i futro.
Pozostają dotychczasowe palety, statystyki przedmiotów i animacje.

[Źródła i opis wykonania](../hero/attire/README.md) obejmują oryginalną planszę
z generatora obrazów, graf ComfyUI i projekty Krity. Lokalny render
DreamShaper 8 z LCM-LoRA trwał 239,40 s. Arkusz 256 × 256 px zawiera
16 wzorów. Przy wczytywaniu gry zajmują cztery wolne pola dotychczasowego
atlasu 512 × 2048 px po zarezerwowaniu masek twarzy.

Test wyposażenia sprawdził zakładanie i zdejmowanie 296 przedmiotów,
w tym 29 nakryć głowy, 51 elementów na tułów i 25 par butów. Cztery
komplety przeszły próby w ośmiu kierunkach i pięciu pozach. Render plansz
wraz z 1737 kontrolami zajął 43,50 s. W zbudowanym pliku gry sprawdzono
walkę, ruch i wygładzanie krawędzi. Te 107 kontroli zajęło 33,13 s.
Render 60 ujęć rozgrywki z wygładzaniem wraz z odczytem obrazu trwał 1,29 s.
Próby wykonano w ukrytych oknach bez dźwięku. Nie mierzono wyświetlanego FPS.
Po uruchomieniu Audacity w tle pełny test narzędzi przeszedł pomyślnie.

[Porównanie](C:/AI2D/pipeline/runs/stroj-20261215-979481/final/porownanie-stroj.png)
oraz [wyniki kontroli](C:/AI2D/pipeline/runs/stroj-20261215-979481/report.json).

**Rzucanie czarów i trafienia, 15.12.2026**

Ognisty deszcz ma osobne brzmienie przy rzuceniu i przy każdej z czterech
fal. Kamienna Skóra i Furia mają własne efekty aktywacji. Kula ognia,
Sopel lodu, Kulisty piorun i Ognisty deszcz sygnalizują utratę zdrowia
przez cel. Jeden wybuch lub jedna fala daje najwyżej jeden taki sygnał,
z pozycji trafionego przeciwnika najbliższego środkowi. Dotychczasowe
numery zdarzeń w zapisach gry zachowano.

Z 16 ujęć Stable Audio 3.0 Small SFX w lokalnym ComfyUI przez MCP powstały
24 różne WAV stereo PCM16 48 kHz. Generowanie trwało 145,29 s, render
montażu 6,19 s, a obróbka w Audacity 25,79 s. Najwyższy szczyt wyniósł
−3,14 dBTP. Początek sygnału występuje w pierwszych 6,5 ms każdego pliku.
[Skrypt](../../tools/media/spell_sfx.py) przyjmuje `--no-audio`, etap
`render`, `master` lub `split`, katalog FLAC z nazwami źródeł z
[katalogu czarów](../../assets/media/czary-sfx/czary-sfx.json), osobny katalog
montażu i katalog raportów. W lokalnym `C:\AI2D\audio\scripts\audacity_process.py`
uzupełniono obsługę `--no-audio`. Kopia sprzed zmiany znajduje się obok
raportu. Zapisany [projekt Audacity](C:/AI2D/audio/czary-sfx-20261215-627219/mix/Czary.aup3)
pozostał otwarty.

Testy bez odsłuchu objęły 3003 kontrole miksera, dekodowanie 720 wariantów WAV
i sześciu utworów, 101 kontroli EXE, rozgrywkę oraz zapisy. Render i odczyt
281 klatek w tle trwał 3,76 s. Nie mierzono FPS na pierwszym planie.
[Raport i czasy](C:/AI2D/pipeline/runs/czary-sfx-20261215-627219/report.json)

**Wybuchy Ognistego deszczu i narzędzia multimedialne, 15.12.2026**

W oknie odzyskiwania przenośnego Audacity wybrano „Pomiń”. Przedtem
zabezpieczono trzy wpisy sesji razem z plikami WAL i SHM. Po połączeniu
sumy SHA-256 pozostały takie same. Dwa projekty były puste, a trzeci
był zapisanym testem bez nowszego autozapisu. Klient obsługuje wyłącznie
przycisk „Pomiń” przy ukrytych oknach projektów CodexAudio. Nie odrzuca
danych ani nie zamyka projektów. Zweryfikowano Help i GetInfo, ponowne
połączenia oraz dziesięć symulowanych przypadków obsługi okna.

[Laigter 1.14.0](https://github.com/azagaya/laigter/releases/tag/1.14.0)
jest w `C:\AI2D\Tools\Laigter`. Suma pobranego archiwum zgadza się z wydaniem.
Diagnostyka i eksport używają tych samych ścieżek, w tym dostępnego
Synfiga 1.4.5 w wersji przenośnej. W obu testach produkcyjnych, z Pythona
i przez skrypty PowerShell 7, sprawdzono po cztery mapy materiałowe
i po 60 klatek SIF. Render testowy Synfiga wraz z kontrolą trwał kolejno
1,972 s i 1,679 s. Wszystkie sześć narzędzi przeszło `doctor`.

[Atlas wybuchów](../../assets/media/eldrin-burst/effects.png) zawiera
rdzeń wybuchu, język ognia, falę żaru i dym. Źródło z GPT Image rozdzielono
w Kricie i przeskalowano w lokalnym ComfyUI z kanałem alfa (0,19 s).
Tekstura 512 × 512 px RGBA8 zajmuje 1 048 576 bajtów, z mipmapami
1 398 100 bajtów. W Blenderze 5.3 przez lokalny MCP dodano 132 próbki ruchu.
Zweryfikowano zgodność 198 dotychczasowych próbek. Pierwsza kontrola
wykryła odrzucanie arkusza z dwiema kolumnami. Po zmianie kontroli wymiarów
i ponownej kompilacji przeszło 3591 kontroli, w tym 69 czarów, 2276 grafiki
i 1162 cieni. Dla Furii i Kamiennej Skóry 90 par klatek jest identycznych
piksel po pikselu. Render i odczyt 281 klatek w tle bez dźwięku trwały 4,262 s.
Nie mierzono FPS na pierwszym planie.

KRA i pliki ComfyUI są w `C:\AI2D\sprites\ognisty-wybuch-1797294755889`,
projekt BLEND w `C:\AI2D\animations\ognisty-wybuch-1797294755889`,
a raport, kopie, testy i podglądy w
`C:\AI2D\pipeline\runs\ognisty-wybuch-1797294755889`.

**Ognisty deszcz i Furia, 15.12.2026**

[Nowy atlas](../../assets/media/eldrin-storm/effects.png) zawiera sześć
warstw efektów. W Kricie rozdzielono grafikę z GPT Image na pocisk,
rozbryzg lawy, dym, wilczego ducha, język ognia i smugę. Lokalny
ComfyUI zachował przezroczystość przy skalowaniu w 0,18 s. Atlas ma
768 × 512 px i komórki po 256 × 256 px. Tekstura RGBA8 zajmuje
1 572 864 bajty, z pełnymi mipmapami 2 097 148 bajtów.

[Skrypt animacji](../../tools/media/eldrin_storm_motion.py) przygotował
w Blenderze 5.3 przez lokalny MCP sześć ścieżek 2D po 33 próbki.
Po poprawieniu zapisu przesunięcia obrazu sprawdzono projekt BLEND
i [dane ruchu](../../src/generated/eldrin_storm_motion.hpp).
W każdej z czterech fal główny pocisk dotyka ziemi z chwilą zadania
obrażeń. Trzy odłamki trafiają wcześniej, a trzy później. Iskry lecą po
łukach nad stygnącymi szczelinami. Furia przywołuje na 1,26 s wilczą
sylwetkę. Smugi okrążają bohatera, a wzmocnione trafienia zostawiają
ślad pazurów i iskry. Parametry czarów i dźwięki pozostawiono bez zmian.

Sprawdzono czary na trawie i piasku. We wszystkich 90 parach klatek
Kamiennej Skóry obraz z gry jest identyczny piksel po pikselu.
Bez błędów przeszły kontrole czarów (65), postępów (24), sterowania (60),
grafiki (2276) i cieni (1162). Render i odczyt 281 klatek z gry w tle
bez dźwięku trwały 4,363 s. Nie mierzono FPS na pierwszym planie.
Podgląd GIF i MP4 zawiera dwa wycinki z gry, po 90 klatek na czar.

Źródła KRA i ComfyUI są w `C:\AI2D\sprites\deszcz-furia-1797293291664`,
projekt BLEND w `C:\AI2D\animations\deszcz-furia-1797293291664`,
a raport, sumy kontrolne i podglądy w
`C:\AI2D\pipeline\runs\deszcz-furia-1797293291664`.
Diagnostyka potwierdziła połączenie z Kritą. Pod domyślnymi ścieżkami
nie znalazła Laigtera i Synfiga. Osobno sprawdzono przenośny Synfig 1.4.5.
Audacity wciąż czeka na decyzję o odzyskiwaniu projektów. Zostawiono
otwarte okno i projekty bez zmian. Te narzędzia nie były potrzebne do efektów.

**Zaawansowane czary Eldrina, 15.12.2026**

[Atlas](../../assets/media/eldrin-advanced/spells.png) ma 768 × 512 px i sześć
komórek po 256 × 256 px. U góry są ikony, a na dole żagiew, odłamek
i smugę. Źródło z GPT Image rozdzielono w Kricie na warstwy. Lokalny
ComfyUI zachował kanał alfa i przeskalował grafikę filtrem Lanczosa w 0,20 s.
[Drugi atlas](../../assets/media/eldrin-field/effects.png) z tego samego
potoku (ComfyUI 0,20 s) zawiera pióropusz ognia, płytę z runą, ślad pazurów,
szczeliny, ochronny krąg i wir Furii. Każda komórka ma przynajmniej 18 px
marginesu. Obie tekstury RGBA8 zajmują łącznie 3 145 728 bajtów,
z pełnymi mipmapami 4 194 296 bajtów. Gra ładuje je przy starcie.
Filtrowanie trójliniowe wygładza małe odłamki Kamiennej Skóry.

[Skrypt Blendera](../../tools/media/eldrin_spell_motion.py) przygotował przez
lokalny MCP sześć krzywych ruchu w 2D. Każda ma 33 próbki. Po błędzie
częściowego zapisu sceny w Blenderze 5.2.2 zapisano cały osobny projekt.
Sprawdzono sumy kontrolne, przebieg krzywych oraz ich wartości końcowe.
Gra korzysta z istniejących dźwięków rzutu i wybuchu ognia, kamienia i zamachu.
Nie podmieniano plików audio.

Księga mieści sześć lekcji. Ognisty deszcz razi w promieniu 3,2 pola.
Każda z czterech fal sprawdza pozycję wrogów, także po wczytaniu gry.
Kamienna Skóra i Furia niezależnie zwiększają pancerz i obrażenia fizyczne
o 20% przez 15 s. Odnowienie trwa 45 s od rzucenia. Premie z kapliczek
dodają się do premii magicznych. Gra oznacza wzmocnione uderzenie
w chwili trafienia, więc efekt pazurów nie urywa się po wygaśnięciu Furii.
Format 57 zachowuje poznane czary, czas
odnowienia i stan deszczu. DEV odblokowuje wszystkie sześć czarów.

W testach zapisu dostosowano starsze postacie DEV do trzech lekcji
dostępnych przed wersją 57. Dodano kontrolę zakresu identyfikatora czaru
przed dostępem do tablicy liczników. Po poprawkach przeszło 1 450 686
kontroli rozgrywki i animacji, 22 638 kontroli zapisu, 52 kontroli czarów
oraz 904 trybu DEV. Bez błędów przeszły też testy sterowania, postępów,
inspekcji, wskazywania myszą, kapliczek, grafiki (2276) i cieni (1162).
Render i odczyt 280 klatek czarów trwały 4,308 s w ukrytym oknie
bez dźwięku. Z trzech ujęć na mapie złożono 90 klatek podglądu GIF
i MP4. Po zdekodowaniu GIF potwierdzono cztery fale ognia i ruch obu
wzmocnień we wszystkich kolejnych klatkach. Nie mierzono FPS na pierwszym planie.

KRA i pliki ComfyUI są w `C:\AI2D\sprites\czary-eldrina-1797291054289`,
a BLEND i atlasy w `C:\AI2D\animations\czary-eldrina-1797291054289`.
Podkatalogi `field` zawierają źródła efektów na mapie.
Raport, opisy dla GPT Image oraz ujęcia z gry są w
`C:\AI2D\pipeline\runs\czary-eldrina-1797291054289`. Diagnostyka potwierdziła
działanie Krity. Nie znalazła Laigtera i Synfiga w domyślnych lokalizacjach.
Przenośny Synfig 1.4.5 potwierdzono osobno. Oba narzędzia były zbędne.
Audacity czeka na decyzję o odzyskiwaniu projektów. Okna nie zmieniano.

**Kapliczki obrony, 14.12.2026**

[Atlas](../../assets/media/defense-shrines/shrines.png) zawiera pięć kapliczek
z błękitną tarczą. Wbudowany GPT Image przygotował grafikę na wzór kapliczek
ataku. W Kricie obiekty rozdzielono na warstwy i wyrównano ich podstawy.
Po pierwszym eksporcie trzy komórki miały o piksel za mały margines.
Po korekcie i ponownym skalowaniu w lokalnym ComfyUI (Lanczos, 0,21 s)
wszystkie mają co najmniej 8 px odstępu od krawędzi. Atlas RGBA8 ma
1000 × 320 px (1 280 000 bajtów), komórki 200 × 320 px i punkt oparcia
(100, 284). Gra przy starcie łączy trzy atlasy w teksturę 1000 × 960 px
(3 840 000 bajtów przed mipmapami i obrysem).

Dar Ochrony zwiększa obronę fizyczną wraz z wyposażeniem o 30% na 60 sekund
rozgrywki. Gra zachowuje ułamkowe punkty pancerza przy obliczaniu obrażeń.
Obrona magiczna pozostaje bez zmian. Format zapisu 56 zachowuje położenie,
zużycie i pozostały czas każdego daru.

W pierwszej próbie na Grani zabrakło miejsca na trzecią kapliczkę.
Losowanie obejmuje teraz pobocze nad schodami i zapasowe miejsce na tarasie.
Ponownie sprawdzono 1000 układów map i 480 000 punktów przy 3000 kapliczek.
Wszystkie podejścia były dostępne. Sprawdzono też wczytanie zapisu z bohaterem
na poboczu. W tle bez dźwięku przeszło 153 kontroli kapliczek,
75 inspekcji, 24 wskazywania myszą, 904 trybu deweloperskiego,
1162 cieni i 2276 grafiki. Render i odczyt 31 klatek zajęły 0,584179 s.
Nie mierzono FPS na pierwszym planie.

Projekt KRA i źródła są w `C:\AI2D\sprites\kapliczki-obrony-1797287780820`.
Raport, opis dla GPT Image oraz ujęcia z gry są w
`C:\AI2D\pipeline\runs\kapliczki-obrony-1797287780820`. Kontrola Krity przeszła.
Diagnostyka nie znalazła Laigtera i Synfiga w domyślnych lokalizacjach.
Przenośny Synfig 1.4.5 potwierdzono osobno. Oba narzędzia były zbędne.
Okno odzyskiwania projektów zablokowało kontrolę Audacity. Pozostało bez zmian.
Kapliczki korzystają z istniejącego dźwięku odnowy.

**Kapliczki ataku, 14.12.2026**

[Atlas](../../assets/media/attack-shrines/shrines.png) zawiera pięć kapliczek
ze skrzyżowanymi czerwonymi mieczami. GPT Image wykorzystał kapliczki szybkości
z gry jako wzór stylu. W Kricie osobno wyrównano podstawy pięciu obiektów.
Lokalny ComfyUI przeskalował grafikę metodą Lanczosa z zachowaniem kanału
alfa w 0,25 s. Nowy atlas RGBA8 ma 1000 × 320 px (1 280 000 bajtów).
Przy starcie gra łączy oba rodzaje kapliczek w teksturę 1000 × 640 px
(2 560 000 bajtów przed mipmapami i obrysem). Każda komórka ma 200 × 320 px,
a punkt oparcia wypada w (100, 284).

Dar Furii wzmacnia trafienia bronią o 30% po uwzględnieniu pancerza.
Działa przez 60 sekund rozgrywki, niezależnie od Daru Wichru. Zapis
w wersji 55 zachowuje położenie, zużycie i czas obu darów. Gra dodaje
nowe kapliczki także po wczytaniu wcześniejszych zapisów.

W 1000 losowań sprawdzono 160 000 punktów podejścia. Wszystkie były dostępne.
Testy w tle bez dźwięku przeszły pomyślnie. Obejmowały 96 kontroli
kapliczek, 75 inspekcji, 24 wskazywania myszą, 904 trybu deweloperskiego,
1162 cieni i 2276 grafiki. Render i odczyt 21 klatek kapliczek zajęły
0,395054 s. Nie mierzono FPS na pierwszym planie.

Projekt KRA i źródła są w `C:\AI2D\sprites\kapliczki-ataku-1797286808603`.
Raport, opis dla GPT Image oraz ujęcia z gry są w
`C:\AI2D\pipeline\runs\kapliczki-ataku-1797286808603`. Diagnostyka potwierdziła
działanie Krity. Nie znalazła Laigtera i Synfiga w domyślnych lokalizacjach.
Osobno potwierdzono przenośny Synfig 1.4.5. Żaden z tych dwóch programów
nie był potrzebny do przygotowania kapliczek. Kontrolę Audacity zablokowało
okno odzyskiwania projektów. Pozostawiono je bez zmian. Aktywacja korzysta
z istniejącego dźwięku odnowy.

**Kapliczki szybkości, 14.12.2026**

[Atlas](../../assets/media/swift-shrines/shrines.png) zawiera pięć kapliczek ze
złotym uskrzydlonym butem. GPT Image przygotował grafikę źródłową. W Kricie
rozdzielono warstwy i wyrównano podstawy. Lokalny ComfyUI zachował kanał
alfa przy skalowaniu metodą Lanczosa. Przetwarzanie trwało 0,30 s.
Atlas RGBA8 ma 1000 × 320 px (1 280 000 bajtów przed mipmapami), komórki
200 × 320 px i punkt oparcia (100, 284). Gra wczytuje go przy starcie,
tworzy maskę wyboru i obrys. Aktywacja korzysta z istniejącego dźwięku
odnowy. Wygaszenie zmienia barwę i usuwa znacznik z minimapy.

Dla 1000 rozmieszczeń sprawdzono 160 000 punktów podejścia. Po poprawce
odstępów wszystkie były dostępne. W tle bez dźwięku przeszły 44 kontrole
kapliczek, 75 inspekcji, 24 wskazywania myszą, 904 trybu deweloperskiego,
1162 cieni i 2276 grafiki. Obrys chochlika, upiora i obsydianowego wojownika
korzysta z gotowej sylwetki. W trzech sprawdzanych pozach liczba przebarwionych
pikseli wnętrza spadła z 699 do 0. Render i odczyt 11 klatek kapliczek trwał
0,211 s. Nie mierzono FPS na pierwszym planie.

Projekt KRA i źródła są w `C:\AI2D\sprites\kapliczki-1797283806888`.
Raport, opis dla GPT Image oraz ujęcia z gry są w
`C:\AI2D\pipeline\runs\kapliczki-1797283806888`. Diagnostyka potwierdziła
działanie Krity. Nie znalazła Laigtera i Synfiga w domyślnych lokalizacjach.
Osobno potwierdzono przenośny Synfig 1.4.5. Oba programy były zbędne
przy tworzeniu statycznych grafik.

**Trafienia trzema rodzajami strzał, 14.12.2026**

[Atlas efektów](../../assets/media/arrow-impacts/impact.png) zawiera pęd
cierniowy, półksiężyc i skrzydło feniksa. Źródło powstało w GPT Image,
warstwy i ich położenie w Kricie, a atlas RGBA8 w lokalnym ComfyUI.
Gra wczytuje 768 × 256 px przy starcie (768 KiB bez mipmap).
[Projekt ruchu](../../tools/media/arrow_impact_blender.py) w Blenderze 5.3
korzysta z siedmiu płaskich warstw. Przez lokalny MCP wyeksportowano
37 próbek ruchu na 0,6 s oraz kontrolne klatki RGBA. Render Blendera trwał
0,545 s. [Renderer](../../src/arrow_impact_art.hpp) korzysta z transformacji
warstw i atlasu. Każde trafienie pamięta amunicję z chwili wystrzału.

W tle bez dźwięku przeszło 130 kontroli łuku, 100 umiejętności i 384
piątej krainy. Przechwycenie i zapis 33 klatek z gry trwały 1,194 s.
Sprawdzono wszystkie klatki GIF po dekodowaniu. Nie mierzono FPS na
pierwszym planie. Diagnostyka nie znalazła Laigtera i Synfiga pod
domyślnymi ścieżkami. Osobno potwierdzono przenośny Synfig 1.4.5.
Te programy nie uczestniczyły w tworzeniu efektów.

Źródła, plik BLEND i raport są w katalogach `C:\AI2D\sprites`,
`C:\AI2D\animations` i `C:\AI2D\pipeline\runs` w podfolderze
`trafienia-strzal-1797205194167`. Projekt Blendera znajduje się w `motion-3`.

**Strzały cierniowe, księżycowe i feniksa, 14.12.2026**

[Atlas strzał](../../assets/media/enchanted-arrows/arrows.png) ma trzy pola
192 × 192 px. Ilustracje powstały w GPT Image. W Kricie rozdzielono warstwy,
wyrównano osie i rozjaśniono detale liścia i skrzydeł. Lokalny ComfyUI
złożył kanał alfa i przeskalował atlas filtrem Lanczosa. Obraz RGBA8
576 × 192 px zajmuje 432 KiB przed dodaniem mipmap. Gra wczytuje go
przy starcie. Kołczan, łuk i pocisk w locie korzystają z tych samych
motywów w [rendererze postaci](../../src/hero_weapon_art.hpp).

W sześciu porównaniach masek czterech rodzajów amunicji różnice wyniosły
od 143 do 380 pikseli przy skali 1. Test 1309 kontroli ikon zakończył się
bez błędów. Render i zapis podglądu czterech pól plecaka trwały 0,012 s.
Okno było ukryte, dźwięk wyłączony. Nie mierzono FPS na pierwszym planie.
Test łuku zaliczył 124 kontrole, a test podnoszenia łupu z 11 skrzyń
zaliczył 258 kontroli. Pełny `doctor` nie odnalazł Synfiga i Laigtera
w domyślnych lokalizacjach. Oddzielnie potwierdzono działanie przenośnego
Synfiga 1.4.5. Żaden z tych dwóch programów nie uczestniczył w tworzeniu ikon.

Pliki źródłowe i przebieg ComfyUI są w `C:\AI2D\sprites\strzaly-1797201943502`.
Raport i podglądy są w `C:\AI2D\pipeline\runs\strzaly-1797201943502`.

**Szczecina leśnego dzika, 13.12.2026**

[Rysunek grzbietu](../../src/forest_boar_art.hpp) korzysta z 104 drobnych
włosków o stałych nasadach na profilu tułowia. Wcześniej na grzbiecie
były 42 stożki. Włoski pobierają kolor z tej samej tekstury co boki dzika.
Najdłuższe rosną przy karku i stopniowo skracają się w stronę zadu.

Porównano 444 klatki z gry i 72 ujęcia w dwóch skalach. Ujęcia wilka
i szkieleta pozostały identyczne. Wszystkie 11 035 kontroli grafiki,
obsługi ciał i upadków zakończyło się pomyślnie. Render i zapis sekwencji
dzika trwały 17,52 s, a 72 ujęć porównawczych 2,50 s. W teście upadków
render z odczytem i eksportem trwał 33,67 s. Gra działała w ukrytym
oknie bez dźwięku. Nie mierzono FPS na pierwszym planie.
Raport i podglądy są w `C:\AI2D\pipeline\runs\knieja-grzbiet-1797191873342`.

**Drobniejsza sierść wilka i dzika, 13.12.2026**

[Nowe próbki i odtworzenie atlasu](../creatures/knieja-futro-kosci/README.md)
zastępują długie, kontrastowe kreski drobnym włosem i krótką szczeciną.
Zmieniło się sześć pól w istniejącej teksturze. Dwa pola szkieleta i wszystkie
24 jego ujęcia pozostały identyczne. Wymiary atlasu, sylwetki i ruch pozostały
bez zmian. Import obejmuje zasoby projektu i gry w `dist`.

W ukrytym oknie bez dźwięku przeszło 11 035 kontroli grafiki, obsługi
ciał i upadków. Render i zapis 72 ujęć porównawczych zajęły 3,58 s.
W teście upadków render z odczytem i eksportem trwał 39,98 s. Render
i zapis całej sekwencji ruchu i walki z kontrolą szkieleta trwał 59,73 s.
Nie mierzono FPS na pierwszym planie. Raport, kopie i podglądy są w
`C:\AI2D\pipeline\runs\knieja-wlos-1797190490960`.

**Wilk, dzik i szkielet Wielkiej Kniei, 13.12.2026**

[Źródła i odtworzenie atlasu](../creatures/knieja-futro-kosci/README.md)
obejmują cztery próbki z generatora OpenAI, lokalne powiększenie
RealESRGAN_x2plus i korektę w Kricie. Atlas 1024 × 512 px rozdziela
długą sierść, szczecinę, kość i metal. Wzór biegnie wzdłuż obu boków
zwierzęcia także po upadku. Szkielet ma wspólny rysunek czaszki, żeber,
kończyn, naramiennika i tkaniny dla wszystkich póz.

Pierwszy pełny test śmierci wykazał 197 niezgodności u pięciu innych
przeciwników. Poprawiono przejście z chodu do upadku szakala i Błędnika,
zaznaczanie macek, ułożenie rąk Dzwonnika po trafieniu i cień Sowy.
Próba ćmy korzysta teraz z tego samego zegara co renderer. Testy osobno
sprawdzają powrót fabularnej Sowy na grzędę i upadek przywołanej Sowy.

Po poprawkach wszystkie 11 419 kontroli zakończyło się pomyślnie.
Obejmowały grafikę (2273), obsługę ciał (40), upadki i przejścia między
pozami (8722) oraz piątą krainę (384).

Render i zapis 72 ujęć trwały 2,98 s, a w teście śmierci render, odczyt
i eksport trwały 33,74 s. Próby odbyły się bez dźwięku w ukrytym oknie.
Render i zapis ujęć porównawczych wcześniejszej wersji zajęły 2,91 s.
Wszystkie 36 ujęć sprzed zmian w zwykłej skali odtworzono piksel w piksel.
Nie mierzono FPS na pierwszym planie. Kopie, ujęcia i raport są w
`C:\AI2D\pipeline\runs\knieja-futro-kosci-1797185170744`.

**Tekstury 33 przeciwników z pięciu krain, 13.12.2026**

[Materiały źródłowe i sposób odtworzenia](../creatures/faktury-bestii/README.md)
obejmują 16 próbek z wbudowanego generatora obrazów, obróbkę RealESRGAN_x2plus
w ComfyUI i korektę w Kricie. Atlas ma 1024 × 1280 px i 19 pól z marginesami.
W 51 pozostałych arkuszach wszystkie wartości kanału alfa są identyczne
z oryginałami. Dla kozioroga i ćmy poprawiono prześwitywanie złotego obrysu
przez prawie kryjące powierzchnie. Animacje i reguły kolizji pozostały bez zmian.

Test grafiki przeszedł 2273 kontrole, próba grani 410, a osobny test
wskazywania mieszkańców grani 128. Render i zapis 396 ujęć trwały 12,37 s,
a render w teście grani 39,60 s. Próby odbyły się w ukrytym oknie bez dźwięku.
Nie mierzono FPS na pierwszym planie. Kopie, manifesty i raport znajdują się
w `C:\AI2D\pipeline\runs\faktury-bestii-1797180147319`.

**Interakcje w świecie i menu pauzy**

Z 28 ujęć Stable Audio 3.0 Small SFX w lokalnym ComfyUI wybrano 24.
Powstały po trzy warianty otwierania skrzyni, fontann zdrowia i many,
źródła odnowy, wejścia i zejścia po schodach, zakupu, sprzedaży,
otwarcia portalu Eldrina i najechania kursorem na przycisk pauzy.
Zatrzask i wieko zastąpiły trzy starsze pliki `chest-open`.
Pozostałe dziewięć sygnałów dopisano na końcu tabeli zdarzeń.
Otwarcie przejścia poprzedza dotychczasowy efekt materializacji o 0,9 s.

[Skrypt montażu](../../tools/media/interaction_sfx.py) przyjmuje `--no-audio`,
etap `render`, `master` lub `split`, katalog źródeł FLAC, nowy katalog
montażu i katalog raportów. Audacity 3.7.9 zapisało projekt
[Interakcje.aup3](C:/AI2D/audio/interakcje-1797165469566/mix/Interakcje.aup3). Okno pozostało otwarte.
Generowanie ujęć zajęło 27,70 s, render montażu 12,72 s, a obróbka
w Audacity 2,61 s. Wszystkie 30 plików stereo PCM16 48 kHz ma różne
próbki. Najwyższy szczyt rzeczywisty wynosi −3,19 dBTP.

Dekoder raylib odczytał 696 plików WAV i sześć utworów. Przeszły
2894 kontrole miksera, 961 kontroli menu i grafiki, osiem kontroli EXE
z wyłączonym audio oraz testy rozgrywki i zapisów. Bez odsłuchu.
[Katalog efektów](../../assets/media/interakcje/interakcje.json)
· [Raport](C:/AI2D/pipeline/runs/interakcje-1797165469566/report.json)
· [Próbka](C:/AI2D/pipeline/runs/interakcje-1797165469566/Emberfall-interakcje.wav)

**Ludzkie krzyki śmierci**

Leśny rozbójnik, Szklany żniwiarz i Obsydianowy wojownik korzystają
z dziewięciu osobnych nagrań HaelDB (CC0). Obowiązujące sumy dla tych
sygnałów są w `assets/media/ludzkie-glosy-smierci/voices.json`.
Każdy głos ma osobne ujęcia i cichy efekt towarzyszący ze Stable Audio
3.0 Small SFX. Upadek nadal uruchamia się przy kontakcie z podłożem.

Montaż można powtórzyć przez `tools/media/human_death_voices.py --no-audio`
z katalogiem źródeł `C:/AI2D/audio/ludzkie-glosy-20261213-0115`, nowym
katalogiem wyników i katalogiem logów. Osiem zachowanych projektów
Audacity włączyło wariant FFmpeg/Python. Receptura i raport są w
`C:/AI2D/pipeline/runs/ludzkie-glosy-20261213-0115`.

Render efektów trwał 17,17 s, końcowy montaż i pomiary 6,75 s.
Wynik to stereo PCM16 48 kHz, od −15,78 do −15,75 LUFS, maksymalnie
−5,30 dBTP. Test miksera przeszedł 2763 kontrole, w tym 462 kontrole
unikalności danych PCM. Diagnostyka audio zakończyła się powodzeniem.
Weryfikacja przebiegała bez odsłuchu.

**Głosy przeciwników i odgłosy umiejętności**

Każdy z 33 rodzajów przeciwników ma własny odgłos ataku, trafienia,
śmierci i kontaktu z podłożem. Uzupełniono braki u 11 gatunków.
Wszystkie 16 umiejętności specjalnych ma osobne brzmienie. U Dzwonnika
Topieli osobno słychać uderzenie dzwonu i zaciskanie się korzeni. Szum wiru
sowy podąża za tornadem i milknie po przerwaniu czaru.

Z 67 lokalnych nagrań Stable Audio 3.0 Small SFX w ComfyUI wybrano 64.
Csound i Audacity 3.7.9 przygotowały 59 nowych efektów po trzy warianty.
Do gry trafiło 177 nowych WAV PCM16 stereo 48 kHz. Wspólny master ma
−18,19 LUFS i −4,36 dBTP. Nie stwierdzono przesterowania. Zapisany projekt
AUP3 pozostał otwarty. Zachowano wszystkie dotychczasowe numery zdarzeń
i pliki dźwiękowe. Katalog zawiera opis źródeł, wariantów i pomiarów.

- [Katalog nagrań](../../assets/media/glosy-przeciwnikow/voices.json)
- [Synteza i montaż](../../tools/media/field_enemy_sfx.py)
- [Orkiestra Csound](../../tools/media/field_enemy_sfx.orc)

Zbudowano jeden plik EXE. Dekoder raylib odczytał 669 plików WAV
oraz sześć utworów. 2763 kontrole miksera, osiem kontroli z wyłączonym
audio, testy rozgrywki i zgodności zapisów zakończyły się powodzeniem.
Porównanie zdekodowanych próbek 465 nagrań przeciwników objęło również
dodatkowe fazy ataków. Wszystkie przebiegi były różne. Testy nie odtwarzały
dźwięku. Raport i lokalny odsłuch zapisano w katalogu
`C:\AI2D\pipeline\runs\glosy-przeciwnikow-20261213-002716`.

**Muzyka pięciu krain i połączenie z Audacity 3.7.9**

Każda kraina ma osobną, zapętloną kompozycję. Motyw wieży pozostał bez zmian.
Partie LMMS i Csound uzupełniają pojedyncze akcenty z lokalnego Stable Audio
3.0 Small SFX. Edycja w Audacity obejmowała usunięcie składowej stałej
i wspólną normalizację kanałów. Wszystkie pięć pętli zachowało liczbę ramek
po eksporcie do Vorbis q5. Nie wykryto przerw ani przesterowania.
Łączna długość wynosi 9 min 13,33 s. Po dekodowaniu głośność wynosi od
−16,54 do −16,47 LUFS, maksymalny szczyt rzeczywisty −1,86 dBTP.

Render pięciu utworów z połączeniem pętli trwał 205,75 s. Kodowanie,
kontrola i pomiary końcowe zajęły 67,25 s. Kompilacja jednej wersji gry
trwała 144,83 s. Przeszło 1709 kontroli audio, 8 kontroli gry bez dźwięku
i 1 127 891 kontroli mechaniki oraz animacji. Dekoder raylib odczytał sześć
ścieżek. Testy przeprowadzono bez otwierania urządzenia odtwarzającego.

Przywrócono skrypty w C:\AI2D\audio\scripts. W osobnych oknach pozostało
pięć projektów muzycznych, próbka i montaż odsłuchowy. Zweryfikowano bazy
AUP3, blokadę poleceń odtwarzania i zamykania, wyłączność połączenia,
ponowne połączenie oraz wariant offline przy symulowanym limicie ośmiu okien.
Test doctor --audio-only potwierdził Audacity, LMMS i Csound. Pełny doctor
nie znalazł Synfiga i Laigtera w domyślnych lokalizacjach graficznych.

[Minuta muzyki](C:/AI2D/pipeline/runs/muzyka-krain-20261212-234821/Emberfall-Piec-krain.mp3) · [Raport testów](C:/AI2D/pipeline/runs/muzyka-krain-20261212-234821/report.json) · [Źródła i projekty](C:/AI2D/audio/muzyka-krain-20261212-234821) · [Skrypty](../../tools/media/audacity/README-Audacity.md)

**Grań Zaćmienia — obfitszy opad**

Liczba płatków wzrosła z 896 do 1792 w powtarzającym się obszarze. Wokół postaci śnieg jest bardziej przezroczysty. Przy schronisku odsetek pikseli śniegu z alfą co najmniej 8/255 wzrósł z 0,61% do 1,27%. Piksele z alfą co najmniej 128/255 zajęły 0,079% widoku. Na panelu bocznym nie było śniegu.

[Podgląd z gry](C:/AI2D/pipeline/runs/gran-obfitszy-opad-20261212-223120/Snieg.webp) i [wyniki porównania](C:/AI2D/pipeline/runs/gran-obfitszy-opad-20261212-223120/report.json). Przeszło 405 kontroli Grani i 75 kontroli interfejsu. Render i eksport 80 klatek w ukrytym oknie bez dźwięku zajęły 8,91 s. Podgląd obejmuje pierwszych 55 klatek.

**Grań Zaćmienia — gęstszy śnieg**

Do 392 płatków w powtarzającym się obszarze dodałem 504 drobniejsze, dalsze płatki. Przy schronisku odsetek pikseli warstwy śniegu z alfą co najmniej 8/255 wzrósł z 0,32% do 0,61% widoku świata. W dwóch próbkach nad bohaterem maksymalna alfa wyniosła 22/255. Na panelu bocznym pozostała zerowa.

[Podgląd z gry](C:/AI2D/pipeline/runs/gran-gestszy-snieg-20261212-215004/Snieg.webp) i [porównanie](C:/AI2D/pipeline/runs/gran-gestszy-snieg-20261212-215004/report.json). Przeszły 404 kontrole Grani i 75 kontroli interfejsu. Render i eksport 80 klatek w ukrytym oknie bez dźwięku zajęły 4,95 s. Podgląd obejmuje pierwszych 55 klatek.

**Grań Zaćmienia — lekki opad śniegu**

[Projekt animacji w Blenderze 5.3](C:/AI2D/animations/gran-snieg-20261212-214203/Gran-snieg.blend) zawiera ośmiosekundową pętlę podmuchów i kołysania płatków. Silnik odczytuje krzywe w różnych fazach, z osobną prędkością opadania każdego płatka. Pozycje wynikają z czasu gry i współrzędnych świata. Płatki łagodnie bledną wokół bohatera. Efekt korzysta z istniejącego renderera pogody i nie wymaga dodatkowych tekstur.

[Podgląd ze schroniska](C:/AI2D/pipeline/runs/gran-snieg-20261212-214203/Snieg.webp) i [raport](C:/AI2D/pipeline/runs/gran-snieg-20261212-214203/report.json). W ukrytym oknie bez dźwięku przeszły 404 kontrole Grani i 75 kontroli interfejsu. Sprawdzono ruch kamery, zatrzymanie czasu oraz brak opadu w wieży i na bocznym panelu. Render i eksport 80 klatek zajęły 4,74 s. Podgląd obejmuje pierwszych 55 klatek. Pomiar nie określa FPS na pierwszym planie.

**Miedziana Sowa i tornado**

Po 7,5 s walki strażniczka może rozpocząć wznoszenie, gdy skończy poprzedni manewr. Utrzymuje pozycję i śledzi wir przez 10 s. Kolejne przywołanie wymaga 18 s walki po zejściu z zawisu. Wysoko lecącą Sowę dosięgają tylko strzały. Przy podstawie wiru o promieniu 0,84 pola bohater otrzymuje 26 bazowych obrażeń magicznych co 0,75 s. Unik chroni przed kontaktem. Po pokonaniu Sowy wir gaśnie. Zapis w wersji 50 zachowuje fazę, tor lotu, prędkość wiru i czas do następnego trafienia.

[Blender 5.3 przez lokalny MCP](C:/AI2D/animations/sowa-tornado-20261212-211127/Miedziana-Sowa-walka.blend) zachowuje dotychczasowe warstwy 2D i dziesięć wcześniejszych animacji. Dwie nowe animacje obejmują zawis z 32 uderzeniami skrzydeł i wyjście z zawisu. Silnik wylicza podmuchy od końcówek skrzydeł, wir i śnieg po obu stronach postaci. Na podejściu do areny kamera płynnie odsłania przestrzeń nad bohaterem.

[Podgląd z gry](C:/AI2D/pipeline/runs/sowa-tornado-20261212-211127/Tornado.webp) i [wyniki](C:/AI2D/pipeline/runs/sowa-tornado-20261212-211127/report.json). Render i eksport 280 klatek zajęły 19,93 s. Próba w ukrytym oknie z wyłączonym dźwiękiem potwierdziła 720 kroków symulacji po 1/72 s i pełną widoczność skrzydeł. Pomiar nie określa FPS na pierwszym planie. Przeszło 411 kontroli piątej krainy, 75 kontroli interfejsu, 1 127 880 kontroli rozgrywki i animacji oraz 20 133 kontroli zapisu.

**Skarby pięciu krain — 180 nowych przedmiotów**

Po 36 przedmiotów w każdej krainie, po trzy odmiany każdego z 12 rodzajów. Sprzęt pochodzi z lokalnych przeciwników i czwartego pola skrzyni. Przy wczytywaniu zapisu sprzed wersji 49 gra uzupełnia tylko zamknięte skrzynie. Tryb DEV udostępnia całość przy starcie, przeniesieniu i wczytaniu postaci. [Katalog z szansami na łup](C:/AI2D/pipeline/runs/skarby-krain-20261212-202428/Skarby-pieciu-krain.html)

Wbudowany GPT Image przygotował 15 amuletów. [Projekt Krity](C:/AI2D/sprites/skarby-krain-20261212-202428/Amulety.kra) rozdziela je na pięć warstw. Oryginał, polecenie generatora i manifest importu są w [raporcie](C:/AI2D/pipeline/runs/skarby-krain-20261212-202428/report.json). Pozostałe przedmioty wykorzystują profile, barwy i zdobienia silnika oraz wcześniejsze materiały bohatera z ComfyUI i Krity. Włócznie korzystają z pięciu istniejących rodzin animacji i dźwięków.

[Ikony](C:/AI2D/pipeline/runs/skarby-krain-20261212-202428/icons2/regional.png) i [75 wariantów na bohaterze](C:/AI2D/pipeline/runs/skarby-krain-20261212-202428/icons2/regional-worn.png) pochodzą z renderera gry. Atlas broni 768 × 1536 zajmuje 4 718 592 B, a atlas noszonego wyposażenia 1664 × 1280 zajmuje 8 519 680 B w RGBA8 bez mipmap. Arkusz amuletów 1619 × 971 zajmuje tymczasowo 6 288 196 B. Gra zwalnia go po przygotowaniu ikon.

Testy bez dźwięku przeszły bez błędów. Wykonano 1 121 375 kontroli rozgrywki, 20 133 kontroli zapisu, 1293 kontrole grafiki i interfejsu oraz 902 kontrole DEV na gotowym `dist/Emberfall.exe`. Render i eksport obu plansz zajęły 0,527 s. Pomiar w ukrytym oknie nie określa FPS na pierwszym planie.

[Dodatkowy test broni](C:/AI2D/pipeline/runs/skarby-krain-20261212-202428/carry2/render-verification.json) objął 122 bronie, 4461 wyrenderowanych póz i 507 775 kontroli. Wynik to zero przyciętych pikseli i zero błędów. Cała próba z eksportem trwała 48,672 s. Dla łuku pomiar ładowania zaczyna się po założeniu strzały. Sprawdzono także mocny atak każdej z 75 nowych broni.

**Miedziana Sowa — wyrównane łapy po upadku**

Na plecach Sowa trzyma obie łapy równolegle. Nasady leżą na tej samej linii w poprzek tułowia, a szpony zginają się jednakowo ku piersi. Przy ładowaniu atlasu silnik wyznacza oś skoku na podstawie zarysu łapy w każdym z 25 widoków. [Projekt Blendera](C:/AI2D/animations/sowa-rowne-skoki-20261212-201306/Miedziana-Sowa-walka.blend)

W 96 kierunkach i dla obu stron upadku odchylenie od równoległego ustawienia skoków i szponów wyniosło poniżej 0,01 px. W widokach od głowy i ogona odstęp między wewnętrznymi szponami wyniósł 4,3 px. Stawy palców znalazły się co najmniej 17,8 px powyżej nasad łap. W ośmiu ujęciach z gry sprawdzono pozę na śniegu. Kąt skrzydeł nadal wynosi 45°, a upadek trwa 0,50 s. Przeszło 391 kontroli Grani i 75 kontroli interfejsu. Render i zapis 339 klatek Sowy w tle trwały 14,35 s. [Dwa widoki z gry](C:/AI2D/pipeline/runs/sowa-rowne-skoki-20261212-201306/Sowa-lapy.png) · [Animacja](C:/AI2D/pipeline/runs/sowa-rowne-skoki-20261212-201306/Sowa-rowne-lapy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-rowne-skoki-20261212-201306/report.json)

**Miedziana Sowa — uniesione łapy po upadku**

Gdy Sowa przewraca się na plecy, każda łapa obraca się osobno i podkurcza szpony. Łapy wystają ponad pióra pod różnymi kątami. Cień przy nasadzie słabnie w stronę palców. [Projekt Blendera](C:/AI2D/animations/sowa-uniesione-lapy-20261212-193358/Miedziana-Sowa-walka.blend)

Sprawdzono 96 kierunków i obie strony upadku. Stawy palców znalazły się co najmniej 16,6 px powyżej nasad łap. W ośmiu ujęciach z gry sprawdzono pozę na śniegu. Kąt skrzydeł nadal wynosi 45°, a upadek trwa 0,50 s. Przeszło 389 kontroli Grani i 75 kontroli interfejsu. Render i zapis 339 klatek Sowy w tle trwały 14,35 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-uniesione-lapy-20261212-193358/Sowa-uniesione-lapy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-uniesione-lapy-20261212-193358/report.json)

**Miedziana Sowa — objętość po upadku**

Podczas upadku na plecy przywołana Sowa odsłania ciemniejszą warstwę piór przy śniegu. Pierś unosi się razem z łapami, a lotki wyginają się między barkiem i końcówkami. Głowa, grzbiet i oba skrzydła rzucają osobne cienie. Tułów widziany z boku ma 59 px wysokości przy poprzednich ok. 40 px. Pomiar pomija łapy, skrzydła i cień. [Projekt Blendera](C:/AI2D/animations/sowa-objetosc-po-upadku-20261212-192126/final/Miedziana-Sowa-walka.blend)

Silnik potwierdził kąt skrzydeł 45° w 96 kierunkach, widoczność obu łap, położenie błysku i nieruchomą pozę od kontaktu ze śniegiem po 0,50 s. Przeszło 387 kontroli Grani i 75 kontroli interfejsu. Render i zapis 339 klatek Sowy w tle trwał 14,27 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-objetosc-po-upadku-20261212-192126/Sowa-po-upadku.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-objetosc-po-upadku-20261212-192126/report.json)

**Miedziana Sowa — skrzydła i błysk trafienia**

Po upadku na plecy końce obu skrzydeł przywołanej Sowy wskazują w stronę ogona pod kątem 45° względem osi tułowia. Odgłos i kontakt ze śniegiem wypadają po 0,50 s. Błysk trafienia podąża za piersią Sowy także na początku upadku. Przy pojawianiu się cienia zniknęło białe mignięcie na ziemi. [Projekt Blendera](C:/AI2D/animations/sowa-skrzydla-i-trafienie-20261212-185507/Miedziana-Sowa-walka.blend)

Gra potwierdziła kąt obu skrzydeł w 96 kierunkach, widoczność łap i położenie błysku po obu ciosach mieczem. Przeszło 385 kontroli Grani i 75 kontroli interfejsu. Render i zapis 339 klatek Sowy w tle trwał 14,20 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-skrzydla-i-trafienie-20261212-185507/Sowa-skrzydla-i-trafienie.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-skrzydla-i-trafienie-20261212-185507/report.json)

**Miedziana Sowa — szybszy upadek**

Po ostatnim trafieniu przywołana Sowa pada na plecy w 0,50 s. Wcześniej zajmowało to 0,73 s. Gra wyzwala odgłos i efekt uderzenia w chwili kontaktu ze śniegiem. Obrys ciała z rozłożonymi skrzydłami i podkurczonymi łapami pozostaje od tej chwili nieruchomy. [Projekt Blendera](C:/AI2D/animations/sowa-szybszy-upadek-20261212-155734/Miedziana-Sowa-walka.blend)

Przeszły 382 kontrole Grani i 75 kontroli interfejsu. Silnik wyrenderował i zapisał 339 klatek w tle w 14,48 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-szybszy-upadek-20261212-155734/Szybszy-upadek-sowy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-szybszy-upadek-20261212-155734/report.json)

**Miedziana Sowa — widoczne łapy po upadku**

Sowa podkurcza łapy nad brzuchem podczas upadku na plecy. Szpony stopniowo wychodzą spod piór, a obie łapy utrzymują pozę po kontakcie ze śniegiem. Renderer potwierdził ich widoczność z 24 kierunków dla obu stron upadku. [Projekt Blendera](C:/AI2D/animations/sowa-widoczne-lapy-20261212-020200/odbior/Miedziana-Sowa-walka.blend)

Przeszło 381 kontroli Grani i 75 kontroli interfejsu. Silnik wyrenderował i zapisał 339 klatek w tle w 15,31 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-widoczne-lapy-20261212-020200/Widoczne-lapy-sowy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-widoczne-lapy-20261212-020200/report.json)

**Miedziana Sowa — upadek na plecy i mniejsze łapy**

Przywołana sowa odchyla się do tyłu i rozkłada skrzydła, obracając pierś ku górze. Oba skrzydła i tułów utrzymują pozę po kontakcie ze śniegiem. Łapy są o 7,5% krótsze i o 8% węższe. Sprawdzono kontakt szponów podczas nurkowania we wszystkich 96 kierunkach. [Projekt Blendera](C:/AI2D/animations/sowa-upadek-na-plecy-20261212-014635/Miedziana-Sowa-walka.blend)

Przeszło 379 kontroli Grani i 75 kontroli interfejsu. Silnik wyrenderował i zapisał 339 klatek Sowy w tle w 15,26 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-upadek-na-plecy-20261212-014635/Miedziana-Sowa-upadek-na-plecy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-upadek-na-plecy-20261212-014635/report.json)

**Miedziana Sowa — wyraźny ruch piersi i krótsze łapy**

Pierś obniża się przed uderzeniem skrzydeł, potem wyraźnie unosi i wysuwa do przodu. Na nieruchomej kamerze punkt piersi pokonuje co najmniej 29 px w pionie, a w ujęciach bocznych porusza się o 28 px wzdłuż kierunku lotu. Łapy są krótsze o około 15%. Każda łapa zgina się na wspólnym przegubie, a szpony sięgają celu podczas nurkowania we wszystkich 96 kierunkach. [Projekt Blendera](C:/AI2D/animations/sowa-praca-piersi-20261212-011653/finalna/Miedziana-Sowa-walka.blend)

Przeszło 380 kontroli Grani i 75 kontroli interfejsu. Silnik wyrenderował i zapisał 339 klatek Sowy w tle w 15,28 s. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-praca-piersi-20261212-011653/Lot-i-krotsze-lapy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-praca-piersi-20261212-011653/report.json)

**Miedziana Sowa — praca tułowia i głowy w locie**

Po uderzeniu skrzydeł pierś mocniej się unosi, a sterówki reagują z opóźnieniem. Głowa ma osobną pracę karku i wychyla się do środka skrętu. Ruch słabnie w szybowaniu. Klatka piersiowa zachowuje proporcje, a kark przechodzi płynnie w pierś przez pełny obrót. [Krzywe i warstwy Blendera](C:/AI2D/animations/sowa-miekki-lot-20261212-004149/finalna/Miedziana-Sowa-walka.blend)

Przeszło 378 kontroli Grani i 75 kontroli interfejsu. Silnik wyrenderował i zapisał 315 klatek Sowy w tle w 14,39 s. [Lot w grze](C:/AI2D/pipeline/runs/sowa-miekki-lot-20261212-004149/Lot-Miedzianej-Sowy.webp) · [Raport testów](C:/AI2D/pipeline/runs/sowa-miekki-lot-20261212-004149/report.json)

**11.12.2026 · Brama Eldrina, pogoda na Grani i nalot Miedzianej Sowy**

- Kamienno-mosiężny łuk Grani pochodzi z oryginalnego obrazu Sunburst. Lokalne ComfyUI wyostrzyło ryt kamienia modelem RealESRGAN, a w Kricie połączono rysunek z oryginalną sylwetką. Shader regionalnych bram pokazuje dolinę widzianą z wieży, warstwy gwiezdnego pyłu i światło progu. Rama, otwór i maska wyboru dzielą tę samą kotwicę. [Projekt Krity](<C:/AI2D/sprites/gran-brama-niebo-lot-20261211-7136911/Brama Eldrina.kra>) · [Portal w grze](<C:/AI2D/pipeline/runs/gran-brama-niebo-lot-20261211-7136911/Brama-Eldrina.webp>)
- Na Grani chmury płyną na dwóch głębokościach za maską skał. Okna wież mają własne światło, a przez dolinę przelatują niewielkie stada ptaków. Sosna wiatrowa, skała łupkowa i kopiec szlakowy otrzymały osobne profile podparcia, które łączą namalowane korzenie i kamienie z cieniem. [Panorama](<C:/AI2D/pipeline/runs/gran-brama-niebo-lot-20261211-7136911/Panorama-Grani.webp>) · [Podparcie](<C:/AI2D/pipeline/runs/gran-brama-niebo-lot-20261211-7136911/Podparcie-na-Grani.png>)
- Sowa poszerza łuk w fazie wznoszenia, zacieśnia go przed nurkowaniem i szybciej pracuje skrzydłami. Podczas wysokiego lotu trafiają ją zwykłe i przeszywające strzały wymierzone w widoczną sylwetkę. Nisko lecąca i oszołomiona Sowa ponownie przyjmuje trafienia bronią i czarami. Zapis 48 zachowuje wysokość strzału, a zapis 47 odtwarza dotychczasową trajektorię. [Projekt Blendera](<C:/AI2D/animations/gran-brama-niebo-lot-20261211-7136911/Miedziana-Sowa-walka.blend>) · [Nalot w grze](<C:/AI2D/pipeline/runs/gran-brama-niebo-lot-20261211-7136911/Nalot-Sowy.webp>)
- W ukrytym oknie z wyłączonym dźwiękiem przeszło 376 kontroli Grani, 628 931 kontroli logiki i animacji oraz 12 458 kontroli zapisu. Przeszły także 194 kontrole pustyni, w tym wskazanie i przejście przez bramę. Render ujęć Grani zajął 34.9026 s, osobna sekwencja Sowy 15.4343 s, a 80 klatek pościgu 6.24701 s. [Wyniki z wydania](<C:/AI2D/pipeline/runs/gran-brama-niebo-lot-20261211-7136911/wynik.json>)

**11.12.2026 · Grań Zaćmienia · murki schroniska, zapora i pościg Sowy**

Kolizja schroniska odwzorowuje podstawę murów z obrazu Krity i zostawia przejście między nimi. Przednie fragmenty muru mają własną kolejność rysowania względem postaci. Jałowiec przy zachodnim przyczółku i kopiec przy zaporze zostały odsunięte. Korekta obejmuje również Grań przechowywaną w zapisie podczas pobytu w innej krainie. Brama i zapora miały 39 pikseli odstępu w sprawdzonym ujęciu 1050 × 900. Po otwarciu przejścia lód znikał także ze skalnej ściany. Nazwa skały w grze to „Skała łupkowa”. [Ujęcia z gry](C:/AI2D/pipeline/runs/gran-murek-brama-sowa-20261211-887256/Gran-Zacmienia.jpg)

Lokalny Real-ESRGAN general x4v3 i Krita posłużyły do przygotowania tekstury obserwatorium 720 × 920. Kiedy budynek zasłania gracza, przezroczysty staje się tylko obszar wokół jego sylwetki. [Projekt kopuły](C:/AI2D/sprites/gran-murek-brama-sowa-20261211-887256/Obserwatorium.kra) · [Warstwa murków](C:/AI2D/sprites/gran-murek-brama-sowa-20261211-887256/Przedmurze.kra)

Miedziana Sowa patroluje grań, podejmuje pościg i śledzi bohatera podczas wznoszenia. Cel uwzględnia ruch gracza i zostaje ustalony przy rozpoczęciu nurkowania. W rozgrywce sprawdzono trafienie idącej postaci, unik przewrotem, kolejny nalot, ogłuszenie promieniem oraz zachowanie przyzwanej Sowy. [Pościg w grze](C:/AI2D/pipeline/runs/gran-murek-brama-sowa-20261211-887256/Poscig-Miedzianej-Sowy.webp)

Końcowy plik `dist/Emberfall.exe` uruchomiono w tle z wyłączonym dźwiękiem. Przeszły 354 kontrole Grani, 628 931 kontroli logiki i animacji oraz 12 457 kontroli zapisu. Render 80 klatek pościgu zajął 4,98 s, 315 klatek galerii Sowy 13,00 s, a pozostałe ujęcia regionu 27,61 s. [Raport odbioru](C:/AI2D/pipeline/runs/gran-murek-brama-sowa-20261211-887256/report.json)

**Grań Zaćmienia — schronisko, urwisko, most i lot Sowy**

Schronisko ma skalę 1,92× względem dotychczasowej grafiki, większe wejście i obrys fundamentu dopasowany do ścian. Detal gontu i drewna pochodzi z lokalnego Real-ESRGAN general x4v3 i eksportu Krity. Jałowiec odzyskał gałąź, której koniec znalazł się na obrazie południka. Korzenie krzewu, cokół instrumentu i skrzynia mają indywidualne punkty oparcia i cienie styku ze skałą. [Schronisko w Kricie](C:/AI2D/sprites/gran-oprawa-20261211-1837884/Schronisko.kra) · [Krzew i południk](C:/AI2D/sprites/gran-oprawa-20261211-1837884/Przyziemie.kra)

Dolna krawędź łupku ma nieregularny skalny uskok, a na górnej krawędzi widać wąski pas śniegu. Kopiec i dwie wychodnie odsunięto od konstrukcji mostu. Układ aktualizuje się również po wczytaniu zapisanej wyprawy. Snop światła zwierciadeł rozprasza się w powietrzu i przechodzi w rozświetloną plamę na śniegu. Miedziana Sowa ma osobne kołysanie obu nóg w locie i słabszy ruch w szybowaniu. [Projekt Blendera](C:/AI2D/animations/gran-oprawa-20261211-1837884/Miedziana-Sowa-walka.blend) · [Ujęcia z gry](C:/AI2D/pipeline/runs/gran-oprawa-20261211-1837884/Gran-Zacmienia.jpg) · [Lot patrolowy](C:/AI2D/pipeline/runs/gran-oprawa-20261211-1837884/Miedziana-Sowa-lot.webp)

W tle i bez dźwięku przeszły 334 kontrole Grani, 628 931 kontroli logiki i animacji oraz 12 457 kontroli zapisu. Na poprzedniej mapie obrysy trzech skał przecinały most. W aktualnej wersji wszystkie przechodzą kontrolę zarówno z właściwą maską mostu, jak i z jej poszerzonym obrysem. Render sekwencji Grani zajął 31,61 s, a osobny render 315 klatek Sowy 15,95 s. [Raport testów](C:/AI2D/pipeline/runs/gran-oprawa-20261211-1837884/report.json)

**Grań Zaćmienia — krok i ataki rysia oraz jeża**

Ryś przenosi ciężar między łopatkami a biodrami i po skoku ląduje najpierw na przednich łapach. Jeż chodzi krótszym krokiem. Przed salwą ugina nogi, a kolce poruszają się od nasady. W silniku oba cykle wynikają z przebytej drogi. [Krzywe w Blenderze](C:/AI2D/animations/gran-sprezysty-krok-20261211-005013/Krok-i-atak-Grani.blend)

Przeszło 315 kontroli Grani i 75 kontroli interfejsu. Silnik wyrenderował i zapisał 624 klatek gry w tle w 13,11 s. [Podgląd z gry](C:/AI2D/pipeline/runs/gran-sprezysty-krok-20261211-005013/Ruch-rysia-i-jeza.webp) · [Raport](C:/AI2D/pipeline/runs/gran-sprezysty-krok-20261211-005013/report.json)

**Grań Zaćmienia — połączenia łap rysia i jeża**

Obrys każdej z ośmiu łap łączy się bezpośrednio z futrem tułowia wzdłuż 26 krawędzi. Łopatki i biodra mają osobne profile ugięcia. Sierść po obu stronach połączenia pochodzi z tych samych warstw Krity. Atlas ma 1024 × 1280 px. [Rig 2D w Blenderze](C:/AI2D/animations/gran-lapy-20261211-001809/Lapy-Grani.blend) · [Malowania Krity](C:/AI2D/sprites/gran-lapy-20261211-001809/Nasady-lap.kra)

Sprawdzono cztery łapy każdego zwierzęcia w 32 pozach, w tym w skręcie, ataku i upadku na oba boki. Przeszło 301 kontroli Grani i 75 kontroli interfejsu. Render i zapis 564 klatek gry w tle zajął 11,91 s. [Podgląd z gry](C:/AI2D/pipeline/runs/gran-lapy-20261211-001809/Lapy-rysia-i-jeza.webp) · [Raport](C:/AI2D/pipeline/runs/gran-lapy-20261211-001809/report.json)

**Grań Zaćmienia — sierść rysia i kolce jeża, 10.12.2026**

Ryś szronny ma srebrzystopłową sierść z drobnymi pasmami na policzkach i łapach, nieregularne cętki oraz bursztynowe oczy. Jeż odłamkowy ma kasztanowy podszerstek i trzy malowania kolców. Żyły mineralne biegną od nasady po czubek. Wszystkie części mieszczą się w jednym atlasie 1024 × 1024 px. [Warstwy Krity](C:/AI2D/sprites/gran-siersc-i-krysztal-20261210-225023/Rys-i-jez-Grani.kra)

Sprawdzono tekstury na obu żywych zwierzętach i ich ciałach po upadku. Kontrole Grani (295) i interfejsu (75) zakończyły się powodzeniem. Render i zapis 564 klatek gry w tle zajął 12,02 s. [Podgląd z gry](C:/AI2D/pipeline/runs/gran-siersc-i-krysztal-20261210-225023/Rys-i-jez-w-grze.webp) · [Raport](C:/AI2D/pipeline/runs/gran-siersc-i-krysztal-20261210-225023/report.json)

**Grań Zaćmienia — upadki, ryś szronny i jeż odłamkowy, 10.12.2026**

Kozioróg ugina przednie nogi i przewraca się na bok w 0,58 s. Ćma próbuje podeprzeć się skrzydłem i osiada po 0,75 s. Przywołana Miedziana Sowa opada na bok w 0,73 s. W kampanii uwolniona Sowa siada przy kopule. Ostatnia poza upadku służy jako ciało z łupem.

Na śnieżnych półkach żyją cztery rysie szronne i cztery jeże odłamkowe. Ryś przysiada i skacze na bohatera, a jeż stroszy kolce i wyrzuca wachlarz pięciu odłamków. Każdy gatunek ma malowane części, osobne reakcje na trafienie i własną pozę pośmiertną. [Warstwy Krity](C:/AI2D/sprites/gran-rys-jez-20261210-220302/Rys-i-jez.kra) · [Animacje w Blenderze](C:/AI2D/animations/gran-rys-jez-20261210-220302/Ruch-Grani.blend)

Silnik wyrenderował i zapisał 564 klatki w 11,93 s w rozgrywce uruchomionej w tle bez dźwięku. Wszystkie kontrole Grani (294) i interfejsu (75) zakończyły się powodzeniem. Sprawdzono kontakt z podłożem, oba boki dla miniatur ciał, uniki i osłony oraz pojawianie się nowych gatunków w zapisach z poprzedniej wersji. [Podgląd z gry](C:/AI2D/pipeline/runs/gran-rys-jez-20261210-220302/Upadki-i-bestie-Grani.webp) · [Raport](C:/AI2D/pipeline/runs/gran-rys-jez-20261210-220302/report.json)

**Grań Zaćmienia — stabilny obrót kozioroga i ćmy, 10.12.2026**

Kozioróg łupkowy i Ćma zaćmieniowa korzystają z 15 malowanych części w jednym atlasie 1024 × 1024 px. Współrzędne sierści, przyrostów na rogach i wzorów skrzydeł są przypisane do anatomii w całym obrocie. Obie sylwetki korzystają z podpikselowego położenia i miejscowego wygładzenia krawędzi. Wykrok kozioroga wynika z przebytej drogi, ćma zachowuje fazę uderzenia skrzydeł podczas rzucania pyłku. Upadek zaczyna się w bieżącej pozie i kończy w pozycji ciała z łupem.

Weryfikacja obejmuje pełny obrót co jeden stopień, cykl w miejscu, kontakt kopyta z podłożem, przejście od ataku do upadku i zbieżność wskazywania z obrazem przy przesunięciu o pół piksela. Scena i pozostałe kontrole Grani przeszły 268 z 268 prób. Render i zapis 307 klatek gry z oboma stworzeniami zajął 9,03 s. Test działał w tle bez dźwięku. [Malowane warstwy Krity](C:/AI2D/sprites/gran-staly-rysunek-20261210-174450/Koziorog-i-cma.kra) · [Warstwy i krzywe Blendera](C:/AI2D/animations/gran-staly-rysunek-20261210-174450/Ruch-Grani-final.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/gran-staly-rysunek-20261210-174450/Koziorog-i-cma-w-ruchu.webp) · [Raport](C:/AI2D/pipeline/runs/gran-staly-rysunek-20261210-174450/report.json)

**Grań Zaćmienia — obrót bestii, Schody Astronomów i zwierciadła, 10.12.2026**

Kozioróg łupkowy i Ćma zaćmieniowa mają po 96 kierunków i 41 póz upadku. Śmiertelne trafienie zachowuje fazę wykroku, uderzenia rogami lub ruchu skrzydeł. Ostatnia poza służy również jako ciało z łupem. Warstwy Krity i półprzezroczyste włosy kozioroga sprawdzono na ciemnym tle. Klatki korzystają z dwóch atlasów 1920 × 1728 px. [Źródła Krity](C:/AI2D/sprites/gran-ruch-zwierciadla-20261210) · [Edytowalna animacja Blendera](C:/AI2D/animations/gran-ruch-zwierciadla-20261210/Obrot-i-upadek-Grani.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/gran-ruch-zwierciadla-20261210/Koziorog-i-cma.webp)

Schody mają trzy biegi, 18 stopni i łącznie 100,8 piksela dodatkowej wysokości w projekcji gry. Wysokość podłoża uwzględniają ruch, celowanie, dolna krawędź lodu i ustawienie słupków. Materiał pionowych ścianek przygotowano lokalnie w ComfyUI i wykończono w Kricie. Wszystkie trzy zwierciadła mają cień stykowy dopasowany do obrysu rumoszu i wspólne osadzenie podstawy, cienia kierunkowego, maski myszy i promienia. [Schody w grze](C:/AI2D/pipeline/runs/gran-ruch-zwierciadla-20261210/Schody-Astronomow.png) · [Zwierciadło](C:/AI2D/pipeline/runs/gran-ruch-zwierciadla-20261210/Zwierciadlo-sloneczne.png)

Na wszystkich 71 nazwanych punktach minimapy sprawdzono teleport przez dwuklik LPM w trybie deweloperskim. Sprawdzono także pojedyncze i spóźnione kliknięcia, przeciąganie, zmianę celu oraz zwykłą kampanię. Testy w tle z wyłączonym dźwiękiem zakończyły się powodzeniem. Przeszło 261 kontroli Grani i minimapy, 628 493 kontrole rozgrywki i animacji oraz 12 457 kontroli zapisu. Renderer ukończył 268 obrazów wraz z eksportem PNG w 21,59 s. [Raport odbioru](C:/AI2D/pipeline/runs/gran-ruch-zwierciadla-20261210/report.json)

**Grań Zaćmienia — podłoże, Schody Astronomów i rodzime bestie**

Śnieg i łupek korzystają ze wspólnych współrzędnych na całej trasie. Kamienne urwiska kończą się na przyczółkach wiszącego mostu. Schody Astronomów mają trzy rzeźbione podesty i zaporę z osobnych brył lodu. Kozioróg łupkowy szarżuje rogami, a ćma zaćmieniowa rozsiewa pył w dwóch oznaczonych miejscach. Oba gatunki mają własne malowane sylwetki, ruch, ataki i pośmiertne pozy. Na Grani występują po cztery osobniki każdego gatunku. [Projekty Krity](C:/AI2D/sprites/gran-bestie-i-schody-20261210-2) · [Animacja w Blenderze](C:/AI2D/animations/gran-bestie-i-schody-20261210-2/Bestie-Grani.blend)

W tle i bez dźwięku przeszły 94 kontrole Grani, 628 494 kontrole rozgrywki i animacji oraz 12 457 kontroli zapisu. Sprawdzono po 100 000 losowań łupu każdego gatunku. W ośmiu ujęciach trasy i obu animacjach silnik wyrenderował 138 obrazów w 17,92 s. Na dawnej granicy płatów Tarasu Zwierciadeł mediana skoku jasności spadła z 88 do 3,83 w skali 0–255. [Porównanie tarasu](C:/AI2D/pipeline/runs/gran-bestie-i-schody-20261210-2/Taras-przed-i-po.png) · [Bestie w grze](C:/AI2D/pipeline/runs/gran-bestie-i-schody-20261210-2/Bestie-Grani.webp) · [Raport](C:/AI2D/pipeline/runs/gran-bestie-i-schody-20261210-2/report.json)

**Miedziana Sowa — praca tułowia w locie**

Przy uderzeniu skrzydeł pierś Sowy podnosi się o blisko 12 px i wysuwa o 8 px w kierunku lotu. Tułów zmienia pochylenie o 19°, głowa o około 5°, a ogon podąża za piersią z lekkim opóźnieniem. Sowa przechyla się do środka zakrętu. Skręt lotek zachowuje widoczną szerokość skrzydła w ujęciach pod skosem. Dwa uderzenia po 0,62 s przechodzą w pół sekundy szybowania. [Edytowalne animacje w Blenderze](C:/AI2D/animations/sowa-praca-tulowia-20261210-005641/master/Miedziana-Sowa-walka.blend) · [Lot w grze](C:/AI2D/pipeline/runs/sowa-praca-tulowia-20261210-005641/Lot-Miedzianej-Sowy.webp)

Silnik przeszedł 69 kontroli grani i strażniczki, w tym testy połączeń tułowia w 96 kierunkach, chwili trafienia szponami i obu lądowań. Render 168 klatek lotu trwał 7,19 s. Pełne 315 klatek lotu i walki powstało w 13,32 s, a osobne 74 klatki kampanii i cztery widoki grani w 15,23 s. [Raport testów i renderowania](C:/AI2D/pipeline/runs/sowa-praca-tulowia-20261210-005641/report.json)

**Miedziana Sowa — zwisające nogi i nalot szponami**

Po dwóch uderzeniach skrzydeł Sowa przez chwilę szybuje. Nogi kołyszą się z lekkim opóźnieniem względem tułowia, a palce zginają się osobno. Podczas ataku Sowa dolatuje nad wybrane miejsce i uderza szponami z góry. Po ostatnim ciosie opuszcza jedno skrzydło. Przywołana Sowa osiada bokiem na śniegu, a strażniczka w kampanii odzyskuje równowagę i ląduje przy kopule. [Projekt Blendera](C:/AI2D/animations/sowa-szpony-i-lot-20261210-001910/final/Miedziana-Sowa-walka.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-szpony-i-lot-20261210-001910/Sowa-lot-szpony-i-upadek.webp)

Gra przeszła 63 kontroli. W każdym z 96 kierunków szpony sięgają górnej części ciała bohatera przy naliczaniu obrażeń. W ostatnich 30% pikowania obniżają się o co najmniej 43,17 px. Render 275 klatek lotu i walki zajął 11,70 s. Osobny render 74 klatek strażniczki w kampanii i czterech widoków grani zajął 15,21 s. [Wyniki testów rozgrywki, renderowania i zapisu](C:/AI2D/pipeline/runs/sowa-szpony-i-lot-20261210-001910/report.json)

**Miedziana Sowa — lot i walka**

Pełny obrót obejmuje 96 kierunków. Podczas pikowania Sowa składa skrzydła, wysuwa szpony i wyhamowuje po ciosie. Trafienie odchyla tułów zależnie od strony uderzenia. Pokonana strażniczka ląduje na półce przy kopule. Sowa przywołana w trybie deweloperskim pada na bok, a jej ciało zachowuje ostatnią pozę animacji. [Blender](C:/AI2D/animations/sowa-lot-i-walka-20261209222804/Miedziana-Sowa-walka.blend) · [Krita](C:/AI2D/sprites/sowa-lot-i-walka-20261209222804/Sowa-obrot-i-stawy.kra)

Gra przeszła 53 kontrole grani i strażniczki. Render 275 klatek lotu i walki zajął 11,68 s. Osobny render 74 klatek strażniczki w kampanii i czterech ujęć grani trwał 15,19 s. Testy rozgrywki i animacji przeszły 628 494 kontrole, a obsługa zapisu 12 457 kontroli. [Podgląd z gry](C:/AI2D/pipeline/runs/sowa-lot-i-walka-20261209222804/Miedziana-Sowa.webp) · [Raport](C:/AI2D/pipeline/runs/sowa-lot-i-walka-20261209222804/report.json)

**Grań Zaćmienia — piąta wyprawa**

Skalne półki, schronisko, wiszący most, heliostaty, skarbiec i obserwatorium otrzymały malowane grafiki 2D. Obiekty i Miedzianą Sowę przygotowano w GPT Image i Kricie, teksturę łupku w ComfyUI, a pozy lotu i lądowania w Blenderze. Lokalne Stable Audio 3 Small SFX oraz Audacity posłużyły do udźwiękowienia strażniczki. [Źródła i prompty](C:/AI2D/pipeline/runs/gran-zacmienia-20261209-223136/prompts.json) · [Projekt sowy](C:/AI2D/animations/gran-zacmienia-20261209-223136/Miedziana-Sowa.blend)

W silniku gry przeszło 37 kontroli grani, w tym dostęp do obu odnóg, przechwycenie nalotu, lądowanie, zebranie piątego odłamka i powrót na szczyt po finale. Render 78 ujęć i klatek trwał 15,38 s. Osobna próba uruchomienia ukończyła 180 klatek z pełnym HUD-em w ukrytym oknie bez dźwięku. Moduły rozgrywki i animacji przeszły 628 494 kontrole, a obsługa zapisu 12 457 kontroli. [Podgląd z rozgrywki](C:/AI2D/pipeline/runs/gran-zacmienia-20261209-223136/Gran-Zacmienia.webp) · [Raport](C:/AI2D/pipeline/runs/gran-zacmienia-20261209-223136/report.json)

**Wierzby Mokradeł, panorama i Eldrin — 8 grudnia 2026**

Wierzby odzyskały naturalny kolor na całym obwodzie korony i korzeni. Kontrola wykazała 11484 poprawionych pikseli i pełną zgodność obrysu alfa. [Wierzba z gry](C:/AI2D/pipeline/runs/wieza-eldrina-i-mokradla-20261208-190519/review-final/Wierzba-na-Mokradlach.png)

W panoramie Doliny Świtu przesuwają się dwie warstwy chmur i przelatują stada ptaków. Refleksy biegną w dół meandru i omijają stary most. Render 78 klatek z balkonu zajął 13,61 s. [Panorama z gry](C:/AI2D/pipeline/runs/wieza-eldrina-i-mokradla-20261208-190519/Dolina-Switu-ruch.webp)

Kominek wykorzystuje malowane polana i kilka warstw płomienia, które wyginają się niezależnie. Pod płomieniem widać żar i unoszące się iskry. Render 78 klatek zajął 1,78 s. [Kominek z gry](C:/AI2D/pipeline/runs/wieza-eldrina-i-mokradla-20261208-190519/Kominek-w-wiezy.webp) · [Blender](C:/AI2D/animations/wieza-eldrina-i-mokradla-20261208-190519/Wieza-Eldrina.blend)

Eldrin ma teksturę RGBA 256 × 416 px, nową maskę wskazywania postaci i dopasowany cień. W pobliżu postaci działa zwykły dialog. [Eldrin z gry](C:/AI2D/pipeline/runs/wieza-eldrina-i-mokradla-20261208-190519/review-final/Eldrin-w-wiezy.png) · [Krita](C:/AI2D/sprites/wieza-eldrina-i-mokradla-20261208-190519/Eldrin.kra)

W ukrytym oknie gry bez dźwięku przeszło 178 kontroli. Źródła graficzne utworzono w imagegen, a detale przygotowano lokalnym Real-ESRGAN i w Kricie. [Raport testów i zasoby](C:/AI2D/pipeline/runs/wieza-eldrina-i-mokradla-20261208-190519/report.json) · [Prompty](C:/AI2D/pipeline/runs/wieza-eldrina-i-mokradla-20261208-190519/prompts.json)

**Ostrzejsze źdźbła na Mokradłach — 8 grudnia 2026**

W Kricie powstała osobna warstwa z 391 konturami źdźbeł. W teksturze gry osobny zakres wysokości opisuje końcówki liści, które shader oświetla przy zwykłym oddaleniu kamery. [Krita](C:/AI2D/sprites/ostre-runo-mokradel-20261208-162142/Runo-Mokradel-ostre.kra) · [Porównanie z gry](C:/AI2D/pipeline/runs/ostre-runo-mokradel-20261208-162142/Porownanie-runa.png)

W tej samej scenie zbadano 29328 próbek suchego runa. Liczba wyraźnych krawędzi wzrosła z 2963 do 3439. W ukrytym oknie gry bez dźwięku przeszło 69 kontroli, w tym testy mgły, wody, grobli i oświetlenia latarni. Render ujęcia zajął 0,10 s. [Raport testów](C:/AI2D/pipeline/runs/ostre-runo-mokradel-20261208-162142/report.json)

**Ostrość minimapy, styk skał z piaskiem i rozbryzgi lawy — 8 grudnia 2026**

Strzałka minimapy ma mniejszą sylwetkę i cienką obwódkę. Shader oblicza pokrycie pikseli po obrocie. Przeszły 48 próby krawędzi w trzech skalach oraz 24 próby kierunku w terenie i w wieży. [Minimapa](C:/AI2D/pipeline/runs/ostrosc-piasek-lawa-20261208-154838/review-verified/Strzalka-na-minimapie.png)

Gładko zakrzywiony styk skał z piaskiem podkreśla wąski cień kontaktowy. Renderer sprawdził cztery strony pustyni i scalenie pasm w narożniku. [Krawędź](C:/AI2D/pipeline/runs/ostrosc-piasek-lawa-20261208-154838/review-verified/Granica-Morza-Piaskow.png) · [Narożnik](C:/AI2D/pipeline/runs/ostrosc-piasek-lawa-20261208-154838/review-verified/Przejscie-w-narozniku.png)

Rozbryzg otwiera się w chwili wyrzutu każdej z 93 kul w Kalderze. Korona rośnie, rozpada się w krople i opada na taflę. Render 78 klatek podglądu zajął 3,42 s. [Animacja z gry](C:/AI2D/pipeline/runs/ostrosc-piasek-lawa-20261208-154838/Rozbryzg-lawy-w-Kalderze.webp) · [Blender](C:/AI2D/animations/ostrosc-piasek-lawa-20261208-154838/Magma-i-rozbryzg.blend)

Na Mokradłach wzrósł kontrast cienkich źdźbeł i ich krawędzi. Pomiar drobnych detali na 24718 próbkach suchego runa wykazał wzrost o 61%. [Runo z gry](C:/AI2D/pipeline/runs/ostrosc-piasek-lawa-20261208-154838/review-verified/Runo-na-Mokradlach.png)

W ukrytym oknie gry bez dźwięku zaliczono 17 kontroli renderera i 24 testy jeziorek. [Raport testów](C:/AI2D/pipeline/runs/ostrosc-piasek-lawa-20261208-154838/report.json)

**Granica pustyni, strzałka minimapy, magma i runo — 8 grudnia 2026**

Pas skał stoi przy granicy ruchu. Gra nakłada teksturę skał po piasku i ogranicza nawiew przy podstawie gór. Przeszła kontrola wszystkich czterech krawędzi i 34627 z 34879 próbek pełnej klatki pokazało nieprzesłoniętą podstawę skał. [Ujęcie z gry](C:/AI2D/pipeline/runs/granice-magma-runo-20261208-151059/review-final/Granica-Morza-Piaskow.png)

Strzałka minimapy korzysta z aktualnego kąta animacji bohatera. Renderer potwierdził 24 kierunki w terenie i w wieży. [Minimapa](C:/AI2D/pipeline/runs/granice-magma-runo-20261208-151059/review-final/Strzalka-na-minimapie.png)

W Kalderze są 93 miejsca wyrzutu magmy położone na całej długości obu koryt, po 2–9 w badanych odcinkach. Kule rozpraszają się w iskry i gasną nad nurtem. Render 84 klatek zajął 7,00 s w ukrytym oknie gry bez dźwięku. [Animacja z gry](C:/AI2D/pipeline/runs/granice-magma-runo-20261208-151059/Rozpryski-magmy-w-Kalderze.webp) · [Blender](C:/AI2D/animations/granice-magma-runo-20261208-151059/Rozpryski-magmy.blend)

Na Mokradłach światło pada na malowane kępki trawy, mech i grudki torfu. Maska wysokości jest w kanale alfa istniejącej tekstury terenu. [Ujęcie z gry](C:/AI2D/pipeline/runs/granice-magma-runo-20261208-151059/review-final/Runo-na-Mokradlach.png) · [Krita](C:/AI2D/sprites/granice-magma-runo-20261208-151059/Runo-Mokradel.kra)

W ukrytym oknie gry bez dźwięku zaliczono 12 kontroli nowych efektów oraz 24 testy wody i życia jeziorek. [Raport testów](C:/AI2D/pipeline/runs/granice-magma-runo-20261208-151059/report.json)

**Sceneria czterech krain — 8 grudnia 2026**

W Wielkiej Kniei nowa faktura pokazuje ciemne zagłębienia pod źdźbłami i rozjaśnione końcówki. Trzy malowane kępki różnej wysokości wypiekają się w istniejącej teksturze terenu. Kontrast lokalny wzrósł z 4,67 do 7,88, a wszystkie 11 475 sprawdzonych próbek środka ścieżek zachowały kolor w granicach testu. [Trawa z gry](C:/AI2D/pipeline/runs/sceneria-czterech-krain-20261208-143445/final-review/Trawa-w-Wielkiej-Kniei.png) · [Krita](C:/AI2D/sprites/sceneria-czterech-krain-20261208-143445/Trawa-kniei.kra) · [Kępki](C:/AI2D/sprites/sceneria-czterech-krain-20261208-143445/Kepki-kniei.kra)

Na pustyni działa 32 odcinków toczenia we wszystkich 16 sektorach, także po wczytaniu starego zapisu. Średnice wzrosły z 27–34 do 42–53 px. W 7392 sprawdzonych próbkach biegacze poruszali się zgodnie z wiatrem. [Biegacze z gry](C:/AI2D/pipeline/runs/sceneria-czterech-krain-20261208-143445/Biegacze-na-pustyni.webp)

W Kalderze nasady korzeni wszystkich siedmiu zwęglonych drzewek opierają się na powierzchni. Dolne partie korzeni dopasowują się do spadku terenu, a cień i wykrywanie pod kursorem korzystają z tego samego ułożenia. [Drzewko z gry](C:/AI2D/pipeline/runs/sceneria-czterech-krain-20261208-143445/final-review/Korzenie-w-Kalderze.png)

Na 14 jeziorkach Mokradeł kołysze się 68 grup liści i kwiatów lilii wodnych. Na sześciu przesmykach mała żaba wyskakuje z jednego jeziora, ląduje na suchym brzegu i wskakuje do sąsiedniego z pluskiem. Animacja korzysta z 105 próbek kołysania i 61 próbek skoku z Blendera, a mgła przechodzi przed liśćmi i żabą. [Podgląd z gry](C:/AI2D/pipeline/runs/sceneria-czterech-krain-20261208-143445/Lilie-i-zaba-na-Mokradlach.webp) · [Krita](C:/AI2D/sprites/sceneria-czterech-krain-20261208-143445/Lilie-i-zaba.kra) · [Blender](C:/AI2D/animations/sceneria-czterech-krain-20261208-143445/Życie-jeziorek.blend)

Testy scenerii, migracji, kaczek i cieni przeszły w ukrytym oknie gry bez dźwięku. Czasy renderowania poszczególnych ujęć oraz sumy SHA-256 wydania są w raporcie. [Raport testów](C:/AI2D/pipeline/runs/sceneria-czterech-krain-20261208-143445/report.json)

**Biegacze pustynne w Morzu Piasków — 8 grudnia 2026**

Dwa malowane warianty suchych kłębów przecinają 12 odsłoniętych odcinków pustyni. Podmuch przyspiesza toczenie i od czasu do czasu unosi kłąb na kilka pikseli. Punkt styku zależy od konturu gałązek, kąta obrotu i wysokości piasku. Obie sylwetki i miękki cień mieszczą się w atlasie 448 × 192 px. [Atlas](../../assets/media/pustynne-biegacze/biegacze.png) · [Krita](C:/AI2D/sprites/pustynne-biegacze-20261208-135338/Biegacze-pustynne.kra) · [Blender](C:/AI2D/animations/pustynne-biegacze-20261208-135338/Biegacze-pustynne.blend) · [Prompt](C:/AI2D/pipeline/runs/pustynne-biegacze-20261208-135338/prompt.txt)

W ukrytym oknie gry bez dźwięku przeszło 11 kontroli, w tym 32 pozycje styku gałązek z piaskiem i 2772 próbki toczenia. Wszystkie 12 tras działało także po wczytaniu wcześniejszego zapisu. Render 108 klatek przy Bramie Piasków zajął 6,77 s. [Podgląd z gry](C:/AI2D/pipeline/runs/pustynne-biegacze-20261208-135338/Biegacz-na-pustyni.webp) · [Wyniki](C:/AI2D/pipeline/runs/pustynne-biegacze-20261208-135338/report.json)

**Wiewiórki w Wielkiej Kniei — 7 grudnia 2026**

Wiewiórki przebiegają między istniejącymi drzewami i zatrzymują się przy pniach. Trasy omijają przeszkody i korzystają z wysokości terenu. Gra sortuje wiewiórki, bohatera i drzewa według głębokości. Arkusz Sunburst dopracowano lokalnym RealESRGAN w ComfyUI i przygaszono futro w Kricie. Blender zaanimował pięć malowanych ujęć w 12 fazach biegu z osobną pracą łap i ogona. Silnik odbija ujęcia dla pozostałych kierunków. [Atlas](../../assets/media/wiewiorki-kniei/wiewiorki.png) · [Krita](C:/AI2D/sprites/wiewiorki-kniei-20261207-231245/Wiewiorki-kniei.kra) · [Blender](C:/AI2D/animations/wiewiorki-kniei-20261207-231245/rev2/Wiewiorki-kniei.blend) · [Prompt](C:/AI2D/pipeline/runs/wiewiorki-kniei-20261207-231245/prompt.txt)

W każdym z trzech sprawdzonych układów lasu wybrano 24 trasy. Wszystkie 17 280 próbek ruchu znalazły się na przechodnim terenie. Przeszło 12 kontroli wiewiórek i 1015 kontroli cieni. Render atlasu trwał 0,65 s, a przechwycenie 175 klatek w grze zajęło 4,44 s. [Podgląd z gry](C:/AI2D/pipeline/runs/wiewiorki-kniei-20261207-231245/Wiewiorki-w-Kniei.webp) · [Wyniki](C:/AI2D/pipeline/runs/wiewiorki-kniei-20261207-231245/report.json)

Wiewiórki pomniejszono o 12,5%. Cykl ma 24 fazy biegu, a łapy pracują z lekkim przesunięciem w czasie. Silnik wylicza położenie z dokładnością poniżej piksela i łagodnie zmienia tempo ruchu przy pniach. Średnia różnica sylwetki między klatkami spadła o 54%. Przeszło 13 kontroli wiewiórek i 1015 kontroli cieni. Render atlasu zajął 0,80 s, a przechwycenie 349 klatek z gry 8,59 s. [Blender](C:/AI2D/animations/wiewiorki-plynny-bieg-20261207-234318/Wiewiorki-kniei.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/wiewiorki-plynny-bieg-20261207-234318/Wiewiorki-plynny-bieg.webp) · [Wyniki](C:/AI2D/pipeline/runs/wiewiorki-plynny-bieg-20261207-234318/report.json)

Obrót korzysta z 64 kierunków i 24 faz kroku. W Blenderze dopasowano głowę, łapy i ogon sąsiednich ujęć przed wypaleniem wspólnego konturu. Każda z 792 klatek atlasu miała jeden połączony widoczny kontur. Największa różnica sylwetki między sąsiednimi kierunkami spadła o 74%. Przeszło 15 kontroli wiewiórek i 1015 kontroli cieni. Wypiek atlasu zajął 4,70 s, a zapis 176 klatek nawrotu z gry 3,50 s. [Blender](C:/AI2D/animations/wiewiorki-obrot-20261207-235246/rev3/Wiewiorki-obrot.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/wiewiorki-obrot-20261207-235246/Nawrot-wiewiorki.webp) · [Wyniki](C:/AI2D/pipeline/runs/wiewiorki-obrot-20261207-235246/report.json)

Leśny półcień z Krity obniżył średnią jasność futra o 21%. Przy półprzezroczystych krawędziach wykorzystano kolor sąsiedniej sierści i osłabiono jasną obwódkę. W teście 792 klatek sylwetka pozostała połączona, a w tym samym ujęciu gry zmieniły się tylko piksele przy wiewiórce. Przeszło 15 kontroli wiewiórek i 1015 kontroli cieni. Wypiek atlasu zajął 1,35 s, a przechwycenie podglądu z gry 3,49 s. [Krita](C:/AI2D/sprites/wiewiorki-paleta-20261208-002916/Wiewiorki-polcien.kra) · [Ujęcie z gry](C:/AI2D/pipeline/runs/wiewiorki-paleta-20261208-002916/Wiewiorka-w-polcieniu.png) · [Wyniki](C:/AI2D/pipeline/runs/wiewiorki-paleta-20261208-002916/report.json)

Z jasnego rantu futra usunięto także kryjące piksele przy samej krawędzi. Silnik filtruje atlas z kolorem przemnożonym przez alfę, dzięki czemu przezroczyste piksele nie rozjaśniają konturu przy skalowaniu. Wszystkie 792 klatki zachowały połączoną sylwetkę. W sześciu skalach i pod kursorem w leśnej scenerii test nie wykrył jasnej obwódki. Przeszło 17 kontroli wiewiórek i 1015 kontroli cieni. Wypiek atlasu zajął 1,38 s, a zapis 176 klatek z gry 3,49 s. [Ujęcie z gry](C:/AI2D/pipeline/runs/wiewiorki-bez-obwodki-20261208-004008/Wiewiorka-bez-obwodki.png) · [Wyniki](C:/AI2D/pipeline/runs/wiewiorki-bez-obwodki-20261208-004008/report.json)

Wiewiórki wskakują na pnie, znikają pod liśćmi na 2,35–6,23 s i zeskakują przed biegiem do kolejnego drzewa. Animację wybicia, wspinania i lądowania wypieczono z krzywych Blendera. Maska sosny, brzozy i dębu podąża za kołysaniem drzewa i zasłania futro tylko pod liśćmi. Sprawdzono pobyt w koronie i oba skoki na 107 trasach. Przeszło 25 kontroli wiewiórek i 1015 kontroli cieni. Render próby w Blenderze zajął 0,49 s, a przechwycenie 213 klatek w grze 6,37 s. [Blender](C:/AI2D/animations/wiewiorki-na-drzewach-20261208-014823/rev2/Wiewiorka-na-drzewie.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/wiewiorki-na-drzewach-20261208-014823/Wiewiorki-na-drzewach.webp) · [Wyniki](C:/AI2D/pipeline/runs/wiewiorki-na-drzewach-20261208-014823/report.json)

**Światło latarni groblowej — 7 grudnia 2026**

Ciepłe światło jest rzutowane spod klosza na torf i groblę. Rozjaśnia teksturę podłoża, miękko zanika na obrzeżu i pozostaje związane z położeniem latarni. [Ujęcie z gry](C:/AI2D/pipeline/runs/mokradla-swiatlo-latarni-20261207-223045/Latarnia-groblowa.png)

Przeszły 22 kontrole renderowania Mokradeł i 1015 kontroli cieni. Przy przesunięciu kamery wszystkie 4117 próbek zachowało położenie światła względem podłoża. Render ujęć kontrolnych zajął 0,11 s. [Wyniki](C:/AI2D/pipeline/runs/mokradla-swiatlo-latarni-20261207-223045/report.json)

Po dopracowaniu natężenie maleje wraz z odległością od klosza i kątem padania na ziemię. Słupek tłumi bezpośrednie światło, a ciepłe odbicie wypełnia miękki półcień. Przeszły 23 kontrole renderowania Mokradeł i 1015 kontroli cieni. Render ujęć zajął 0,11 s. [Ujęcie z gry](C:/AI2D/pipeline/runs/mokradla-naturalne-swiatlo-20261207-223634/Latarnia-groblowa.png) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-naturalne-swiatlo-20261207-223634/report.json)

Latarnia rozjaśnia też bohatera z wyposażeniem, przeciwników i obiekty w pobliżu. Jasność uwzględnia odległość od klosza, wysokość oświetlanego fragmentu i półcień słupka. W porównaniu ujęć z renderera ciepły odblask wykryto na bohaterze, ropusze i więcierzu. Po wyjściu bohatera z zasięgu odblask zanikł. Przeszło 29 kontroli Mokradeł i 1015 kontroli cieni. Render i zapis podglądu zajęły 0,04 s. [Ujęcie z gry](C:/AI2D/pipeline/runs/mokradla-swiatlo-na-postaciach-20261207-225013/Latarnia-oswietla-postacie.png) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-swiatlo-na-postaciach-20261207-225013/report.json)

**Zielona mgiełka na Mokradłach — 7 grudnia 2026**

Zielonkawe pasma dryfują nad groblami i torfem. Efekt korzysta z kompozycji wiatru pozostałych krain oraz z dwóch malowanych sylwetek oparów. Maska głębokości osłabia zielone pasma nad otwartą wodą. Krzywe Blendera sterują podmuchami, unoszeniem i gęstością. [Projekt Blendera](C:/AI2D/animations/mokradla-zielona-mgielka-20261207-215859/Zielona-mgielka.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-zielona-mgielka-20261207-215859/Zielona-mgielka-na-Mokradlach.webp)

Test potwierdził ruch niezależny od kamery, czytelność bohatera i ograniczenie efektu do widoku rozgrywki. Przeszło 16 kontroli mgły i 1015 kontroli cieni. Render ujęcia przy latarni groblowej zajął 3,72 s. [Wyniki](C:/AI2D/pipeline/runs/mokradla-zielona-mgielka-20261207-215859/report.json)

Po zagęszczeniu dodatkowe pasmo wypełnia przerwy między ławicami. Liczba próbek widocznej mgły nad lądem wzrosła z 35 346 do 51 404. Przeszło 16 kontroli mgły i 1015 kontroli cieni. Render porównywalnego ujęcia zajął 3,81 s. [Gęstsza mgła w grze](C:/AI2D/pipeline/runs/mokradla-gestsza-zielona-mgla-20261207-220641/Gestsza-zielona-mgla.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-gestsza-zielona-mgla-20261207-220641/report.json)

**Kaczki na jeziorach Mokradeł — 7 grudnia 2026**

Po 14 jeziorach pływają 24 małe ptaki. Na rozlewisku przy chacie rybackiej można zobaczyć razem krzyżówkę, cyraneczkę i czernicę. Każdy ptak płynie przodem, kołysze się w rytmie wiosłowania i zostawia na wodzie dwie zanikające smugi. Woda, ślady i ptaki korzystają z tych samych pasm mgły. [Podgląd z rozgrywki](C:/AI2D/pipeline/runs/mokradla-kaczki-20261207-174656/Kaczki-na-Mokradlach.webp)

Malowane widoki GPT Image opracowano lokalnym modelem Real-ESRGAN w ComfyUI i wyretuszowano na trzech warstwach w Kricie. Atlas 1904 × 264 px mieści 17 ujęć na gatunek, z których gra odtwarza 32 kierunki. Położenie dzioba, oka i obrys upierzenia prowadzą przejścia między widokami. Blender dostarcza 41 próbek cyklu pływania. [Projekt Krity](C:/AI2D/sprites/mokradla-kaczki-20261207-174656/Kaczki.kra) · [Projekt Blendera](C:/AI2D/animations/mokradla-kaczki-20261207-174656/Kaczki-plywanie.blend) · [Prompt](C:/AI2D/pipeline/runs/mokradla-kaczki-20261207-174656/prompt.txt)

W ukrytym oknie gry i bez dźwięku przeszło 25 kontroli tras, kierunku ruchu, grafiki, mgły, wody i grobli. Sprawdzono całe obiegi wszystkich ptaków oraz ślady przy brzegach. Render 112 klatek przy chacie zajął 3,72 s. [Wyniki](C:/AI2D/pipeline/runs/mokradla-kaczki-20261207-174656/report.json)

**Opary nad jeziorami Mokradeł — 7 grudnia 2026**

Nad taflą dryfuje niska warstwa chłodnej mgły. Pasma unoszą się na różnych wysokościach, ich krawędzie rozwiewa wiatr, a w prześwitach widać fale. Dwa malowane pasma mieszczą się w jednej teksturze 768 × 224 px. Grafikę przygotowano narzędziem GPT Image i w Kricie, a detale opracowano lokalnym modelem Real-ESRGAN w ComfyUI. Ruch korzysta z 61 próbek krzywych Blendera. [Projekt Krity](C:/AI2D/sprites/mokradla-opary-20261207-160057/Pasma-mgly.kra) · [Projekt Blendera](C:/AI2D/animations/mokradla-opary-20261207-160057/Opary-nad-tafla.blend) · [Prompt](C:/AI2D/pipeline/runs/mokradla-opary-20261207-160057/prompt.txt)

Test w ukrytym oknie gry z wyłączonym dźwiękiem potwierdził obecność mgły nad 14 z 14 jezior, nieruchome położenie względem świata przy przesuwaniu kamery, suchy ląd poza brzegiem i ciągłość pętli. Render 192 klatek przy chacie rybackiej zajął 21,37 s. Podgląd trwa 9,6 s i zachowuje wszystkie klatki w oryginalnym rozmiarze 744 × 566 px. Pełny test grafiki wykazał te same dwa wcześniejsze błędy mchu na barkach Dzwonnika. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-opary-20261207-160057/Opary-nad-jeziorem.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-opary-20261207-160057/report.json)

Po zagęszczeniu niskiej i środkowej warstwy odsetek próbek głębokiej wody z gęstą mgłą w obu badanych fazach wzrósł z 35,4% do 62,3%. Prześwity nadal odsłaniają fale. Test objął wszystkie 14 jezior i 6808 próbek suchego lądu. Render 192 klatek przy chacie rybackiej zajął 18,82 s. [Pętla z gry](C:/AI2D/pipeline/runs/mokradla-gestsze-opary-20261207-162811/Opary-nad-jeziorem.webp) · [Porównanie](C:/AI2D/pipeline/runs/mokradla-gestsze-opary-20261207-162811/porownanie-zwiekszenia.png) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-gestsze-opary-20261207-162811/report.json)

Po zbliżeniu pasm niska i wyższa warstwa mgły przecinają się pod lekkim kątem. W ujęciu przy chacie rybackiej mediana odległości między widocznymi ławicami spadła ze 118 do 93 px. Pomiar obejmuje 11 przekrojów przez wodę w 16 fazach ruchu. Gra potwierdziła efekt nad 14 jeziorami. Render 192 klatek zajął 18,44 s. [Pętla z gry](C:/AI2D/pipeline/runs/mokradla-rozstaw-mgly-20261207-163509/Opary-nad-jeziorem.webp) · [Przed i po](C:/AI2D/pipeline/runs/mokradla-rozstaw-mgly-20261207-163509/porownanie.png) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-rozstaw-mgly-20261207-163509/report.json)

**Gęsta mgła nad jeziorkami**

Jasnoszare kłęby gęstnieją nad głęboką wodą i dryfują wyżej nad taflą. Shader próbkuje maskę jeziora na trzech wysokościach rzutu, dzięki czemu mgła miękko wychodzi ponad linię brzegu i rozprasza się przy lądzie. [Krzywe ruchu w Blenderze](C:/AI2D/animations/mokradla-gesta-mgla-20261206-235716/Gesta-mgla-nad-jeziorkami.blend)

Test potwierdził gęstą mgłę w 20 499 z 20 515 próbek nad głębią w obu badanych fazach ruchu. Przeszło 1793 kontroli grafiki i 1015 kontroli cieni. Render podglądu zajął 9,08 s. [Wyniki](C:/AI2D/pipeline/runs/mokradla-gesta-mgla-20261206-235716/report.json)

Zmniejszenie i stratne kodowanie podglądu wprowadzały widoczne bloki w gradiencie mgły. Eksport bezstratny zachowuje 744 × 566 px, 96 klatek i pętlę 4,8 s. Po zdekodowaniu wszystkie klatki są zgodne piksel w piksel z renderem. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-mgla-czysty-podglad-20261207-000644/Gesta-mgla-bezstratnie.webp) · [Weryfikacja eksportu](C:/AI2D/pipeline/runs/mokradla-mgla-czysty-podglad-20261207-000644/report.json)

**Mgła nad wodą na Mokradłach**

Niskie, półprzezroczyste pasma dryfują nad taflą i stopniowo zanikają na płyciznach. Shader korzysta z istniejącej maski głębokości, a ruch pasm opisują zapętlone krzywe z Blendera. [Projekt Blendera](C:/AI2D/animations/mokradla-mgla-20261206-233724/Mgla-nad-woda.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-mgla-20261206-233724-odbior/Mgla-nad-mokradlami.webp)

Sprawdzono ruch względem kamery, suchy brzeg, ciągłość pętli i przejścia między pasmami. Przeszło 1793 kontroli grafiki i 1015 kontroli cieni. Render 96 klatek przy chacie rybackiej zajął 9,21 s. [Wyniki](C:/AI2D/pipeline/runs/mokradla-mgla-20261206-233724-odbior/report.json)

**Latarnia groblowa i Stary upust na Mokradłach**

Latarnia stoi przy grobli z Szepczących Szuwarów na Wyspę Wotywną. Dwa kamienne przyczółki upustu opierają się na płytkim brzegu stawu przy Martwym Młynie. Paletę obu sprite'ów Sunburst dopasowano do torfu i istniejącej osady przez lokalny ColorTransfer ComfyUI. Refleks w szybie wykonano w Kricie, a osadzenie wykorzystuje osobno wyznaczone punkty styku i cienie. [Atlas](../../assets/media/mokradla-latarnia-upust/latarnia-i-upust.png) · [Master KRA](C:/AI2D/sprites/mokradla-latarnia-i-upust-20261206-215920/Latarnia-i-upust.kra) · [Prompty](C:/AI2D/pipeline/runs/mokradla-latarnia-i-upust-20261206-215920/prompty.txt)

Do obu obiektów da się dojść z grobli. Zapis v42 dodaje je do wcześniej odwiedzonych Mokradeł z zapisów v41 i starszych. Gdy stary zapis ma zajęte miejsce, obiekt trafia na pobliskie wolne stanowisko. Przeszło 624 996 kontroli logiki i animacji, 11 393 zapisu, 1788 grafiki i 1015 cieni. Po przebudowie sprawdzono cichy start na Mokradłach. Render dwóch ujęć zajął 0,10 s. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-latarnia-i-upust-20261206-215920/Latarnia-i-upust-w-grze.jpg) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-latarnia-i-upust-20261206-215920/report.json)

**Układanie mchu razem z opuszczanymi rękawami**

Podczas opuszczania rąk pasma mchu podążają za obrysem rękawów. Najpierw osiadają pasma przy szwach, a potem luźne brzegi. W ujęciu z gry po utracie podparcia widoczne ugięcie powyżej jednego piksela modelu trwa najwyżej jedną klatkę przy próbkowaniu 60 Hz. [Krzywa w Blenderze](C:/AI2D/animations/dzwonnik-mech-z-rekawami-20261206-212311/Dzwonnik-mech-z-rekawami.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-mech-z-rekawami-20261206-212311/Wiezy-topieli-mech-z-rekawami.webp)

Stopniowe osiadanie potwierdzono na obu barkach we wszystkich 128 kierunkach. Maksymalne uniesienie po utracie podparcia wyniosło 1,89 px modelu. Przeszło 1786 kontroli grafiki i 1007 cieni. Render ujęcia Więzów topieli zajął 9,56 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-mech-z-rekawami-20261206-212311/report.json)

**Płynne unoszenie i osiadanie mchu Dzwonnika**

Po kontakcie z rękawem kolejne pasma uginają się wzdłuż jego toru. Gdy ramię opada, końcówki wracają na bark z lekkim opóźnieniem. W ujęciu z gry widoczny ruch trwa jeszcze przez około 0,12 s po utracie podparcia. Skrót perspektywiczny rękawa przy ruchu do kamery stopniowo zmniejsza rzut ramienia i ogranicza gwałtowne przesunięcie podpieranych pasm. [Krzywe w Blenderze](C:/AI2D/animations/dzwonnik-osiadanie-mchu-20261206-210008-final/Dzwonnik-osiadanie-mchu.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-osiadanie-mchu-20261206-210008-final/Wiezy-topieli-osiadanie.webp)

Sprawdzono oba barki w 128 kierunkach. Wszystkie próbki przed kontaktem zachowały spoczynkowe ułożenie mchu, a po geście wszystkie pasma wróciły na barki. Przeszło 1786 kontroli grafiki i 1007 cieni. Render ujęcia Więzów topieli zajął 9,50 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-osiadanie-mchu-20261206-210008-final/report.json)

**Początek unoszenia mchu podczas Więzów topieli**

Każdy bark reaguje na zetknięcie malowanego obrysu rękawa z krawędzią mchu. W ujęciu z gry lewy bark zaczął unosić mech w klatce kontaktu, a prawy w kolejnej klatce przy próbkowaniu 60 Hz. Oba zachowują maksymalne uniesienie około 37 px modelu. [Krzywa nacisku w Blenderze](C:/AI2D/animations/dzwonnik-mech-po-styku-20261206-204537/Dzwonnik-nacisk-na-mech.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-mech-po-styku-20261206-204537/Wiezy-topieli-mech.webp)

W ośmiu kierunkach sprawdzono 788 próbek przed kontaktem. Każda zachowała spoczynkowe ułożenie mchu względem barku. Przeszło 1786 kontroli grafiki i 1007 cieni. Render ujęcia Więzów topieli zajął 9,59 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-mech-po-styku-20261206-204537/report.json)

**Styk mchu z barkami w szczycie Więzów topieli**

Kształt uniesionego brzegu wynika z rzutu malowanego rękawa. Maksymalny ruch brzegu wzrósł z około 25 do 37 px modelu. Rękawy pozostają pod szwem kołnierza, a przedramiona wychodzą spod ruchomych pasm. [Projekt Blendera](C:/AI2D/animations/dzwonnik-styk-wiez-20261206-195209/Dzwonnik-styk-mchu.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-styk-wiez-20261206-195209/Wiezy-topieli-mech.webp)

Sprawdzono 4052 próbki kory przy szwie, także w prześwitach mchu, oraz 13 338 próbek mchu przed rękawami. W sprawdzonych miejscach nie wystąpiło przebicie. Przeszło 1786 kontroli grafiki i 1007 cieni. Render ujęcia Więzów topieli zajął 9,59 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-styk-wiez-20261206-195209/report.json)

**Mech nad ramionami podczas Więzów topieli**

Każdy rękaw unosi mech na swoim barku. Uniesienie zaczyna się wcześniej, a jego miejsce podąża za łokciem. Krawędź mchu pozostaje przed rękawem, a pasma osiadają po opuszczeniu rąk. Maksymalne uniesienie ruchomej krawędzi w skali modelu wzrosło z 6,17 do 24,92 px. [Projekt Blendera](C:/AI2D/animations/dzwonnik-mech-wiezy-20261206-194222/Dzwonnik-mech-nad-ramionami.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-mech-wiezy-20261206-194222/Wiezy-topieli-mech.webp)

W ośmiu ujęciach 23 609 próbek potwierdziło osłonięcie rękawów. W 2600 miejscach uniesiony mech przykrył korę powyżej barku, która wcześniej była odsłonięta. Przeszło 1786 kontroli grafiki i 1007 cieni. Render ujęcia Więzów topieli zajął 9,56 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-mech-wiezy-20261206-194222/report.json)

**Stabilne barki Dzwonnika w chodzie**

Nasady mchu poruszają się razem z płaszczem. Nacisk rękawa unosi wolne końcówki w pobliżu miejsca styku. W próbkach pełnego obrotu maksymalne boczne wychylenie końcówek spadło z 29,62 do 2,41 px modelu. [Projekt Blendera](C:/AI2D/animations/dzwonnik-stabilny-chod-20261206-181946/Dzwonnik-stabilny-chod.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-stabilny-chod-20261206-181946/Dzwonnik-chod.webp)

Odbiór mierzy ugięcie brzegu i częściowe odsłanianie kory między pasmami. Wszystkie 480 próbek przy szwach pozostało nieruchomych względem płaszcza. Żadna z 33 730 próbek nieprzezroczystego mchu nad rękawami nie wykazała przebicia. Przeszło 1785 kontroli grafiki i 1007 cieni. Render ujęć chodu zajął 6,99 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-stabilny-chod-20261206-181946/report.json)

**Chód Dzwonnika i uniesienie rąk przed Więzami topieli**

Przednie pasma mchu uginają się niezależnie pod naciskiem każdego rękawa. Ich nasady pozostają przy szwie płaszcza także przy skręcie. Przed wypuszczeniem korzeni Dzwonnik unosi obie dłonie ponad barki, a potem kieruje je ku ziemi. W ujęciu z gry oba nadgarstki znalazły się jednocześnie co najmniej 40,9 px modelu powyżej barków. [Projekt Blendera](C:/AI2D/animations/dzwonnik-chod-i-uniesienie-20261206-173018/Dzwonnik-chod-i-uniesienie.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-chod-i-uniesienie-20261206-173018/Dzwonnik-chod-i-wiezy.webp)

W 13 927 próbkach nieprzezroczystego mchu nad rękawami nie wystąpiło przebicie. Wszystkie 250 próbek przy szwach zachowało swoje położenie. Przeszło 1784 kontroli grafiki i 1007 cieni. Render ujęć chodu zajął 7,03 s, a Więzów topieli 9,37 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-chod-i-uniesienie-20261206-173018/report.json)

**Więzy topieli Dzwonnika**

Dzwonnik unosi obie ręce i wyznacza na ziemi krąg. Po 0,92 s korzenie wychodzą z torfu i zaciskają się wokół nóg bohatera, jeśli pozostał w kręgu. Przez 2,2 s blokują ruch, uniki i ataki. Umiejętność odnawia się przez 13 s aktywnej walki. W Blenderze zapisano gest i 32 klatki korzeni z osobnymi planami przed i za bohaterem. [Projekt Blendera](C:/AI2D/animations/dzwonnik-wiezy-topieli-20261206-180811/Wiezy-topieli.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-wiezy-topieli-20261206-180811/Wiezy-topieli.webp)

W scenie testowej sprawdzono 132 próby ruchu i ataku podczas unieruchomienia. Zapis zachowuje stan więzów, a po ich ustąpieniu ruch i ataki wracają. Przeszło 624 986 sprawdzeń logiki i animacji, 11 378 zapisu, 1783 grafiki i 1007 cieni. Render ujęcia z gry zajął 7,93 s, a render klatek w Blenderze 3,13 s. [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-wiezy-topieli-20261206-180811/report.json)

**05.12.2026 — kontakt rękawa z mchem Dzwonnika Topieli**

Krawędź mchu unosi się pod naciskiem malowanego obrysu barku i łokcia. Ugięcie przesuwa się w poprzek ramienia, a pozostałe liście przylegają do płaszcza. Przy ujęciu od tyłu ramię w skrócie perspektywicznym jest rysowane pod mchem przy barku. Próbki odbioru z sześciu ujęć potwierdzają widoczny styk liści z korą i brak oderwanych kępek. W tym samym fragmencie ataku od tyłu liczba próbek przebicia spadła z 1063 do zera. [Projekt Blendera](C:/AI2D/animations/dzwonnik-styk-ramienia-20261206-173358/Dzwonnik-krawedz-mchu.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-styk-ramienia-20261206-173358/Dzwonnik-ramie-pod-mchem.webp)

Przeszło 1784 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 48,43 s, a chodu 6,78 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-styk-ramienia-20261206-173358/report.json)

**05.12.2026 — uginanie liści na barkach Dzwonnika Topieli**

Nasada mchu i szwy przylegają do płaszcza przez cały cios. Pozycje łokcia i przedramienia wyznaczają, które krótkie odcinki liści uginają się w danej chwili. Przy powrocie ręki pasma układają się pojedynczo. W ujęciach na wprost i po skosie jedno pasmo ugina się obok spokojnego pasma przez odpowiednio 35 i 24 klatki. [Projekt Blendera](C:/AI2D/animations/dzwonnik-ugiecie-lisci-20261206-171407/Dzwonnik-ugięcie-liści.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-ugiecie-lisci-20261206-171407/Dzwonnik-liscie-na-barku.webp)

Przeszło 1783 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 47,98 s, a chodu 6,81 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-ugiecie-lisci-20261206-171407/report.json)

**05.12.2026 — pasma mchu na barkach Dzwonnika Topieli**

Sześć pasm z oryginalnego malowidła ma osobne punkty nacisku. Łokieć i przedramię odchylają najbliższe liście, kolejne pasma uginają się w miarę zamachu, a końcówki zwisają nad ramieniem. Przy opuszczaniu pięści liście stopniowo przykrywają bark. W ujęciach prawego ciosu na wprost i po skosie pierwsze oraz ostatnie pasmo przekroczyły 3 px samodzielnego ruchu w odstępie odpowiednio 15 i 11 klatek. [Projekt Blendera](C:/AI2D/animations/dzwonnik-pasma-mchu-20261206-022708/Dzwonnik-pasma-mchu.blend) · [Podgląd z rozgrywki](C:/AI2D/pipeline/runs/dzwonnik-pasma-mchu-20261206-022708/Dzwonnik-pasma-mchu.webp)

W sześciu ujęciach sprawdzono przyczepienie mchu. Oba barki przeszły kontrole zakrywania ramienia, widoczności dzwonu i ciągłości szwów. Przeszło 1784 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 48,06 s, a chodu 6,81 s. [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-pasma-mchu-20261206-022708/report.json)

**05.12.2026 — prawa ręka Dzwonnika podnosi mech**

Kępa na barku obraca się wokół wewnętrznego szwu kołnierza. Unoszące się ramię niesie całą kępę wraz z trzema pasmami liści. Przy opuszczaniu pięści mech dalej spoczywa na ramieniu i osiada po ciosie. W ujęciach prawej ręki od przodu i po skosie środek widocznego mchu w klatce zamachu podniósł się odpowiednio o 12 i 11 pikseli modelu względem poprzedniej wersji. [Projekt Blendera](C:/AI2D/animations/dzwonnik-podparcie-mchu-20261206-014949/Dzwonnik-prawy-bark-podpiera-mech.blend) · [Dwa ujęcia prawego ciosu z gry](C:/AI2D/pipeline/runs/dzwonnik-podparcie-mchu-20261206-014949/Dzwonnik-prawa-reka-pod-mchem.webp)

Na tych dwóch ujęciach sprawdzono 2987 próbek nowo uniesionego mchu nad ręką i 3215 próbek nad opuszczanym ramieniem. We wszystkich kępa zasłaniała korę. W sześciu próbach walki pięść trafiła gracza w tej samej klatce co przed korektą. Przeszło 1782 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 48,80 s, a chodu 6,86 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-podparcie-mchu-20261206-014949/report.json)

**05.12.2026 — widoczność uderzającej ręki Dzwonnika Topieli**

W obu ciosach odsłonięta część ręki przechodzi przed tułowiem i mchem. Podczas opuszczania pięści brzeg odsłonięcia przesuwa się od dłoni w stronę barku. Po trafieniu wraca wzdłuż ręki. Przy celowaniu na wprost i po skosie łokieć prowadzi uderzenie z boku. Pozycje barku i pięści porównano ze wcześniejszym nagraniem tej samej walki. [Projekt Blendera](C:/AI2D/animations/dzwonnik-reka-przy-trafieniu-20261206-012915/Dzwonnik-cios-przed-plaszczem.blend) · [Dwa uderzenia z gry](C:/AI2D/pipeline/runs/dzwonnik-reka-przy-trafieniu-20261206-012915/Dzwonnik-cios-przed-tulowiem.webp)

W sześciu ujęciach przez 14 klatek wokół trafienia sprawdzono 21 052 próbki malowanego ramienia i przedramienia na tle tułowia. Wszystkie były widoczne. W każdej próbie pięść trafiła gracza w tej samej klatce co poprzednio. Przeszło 1780 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 47,97 s, a chodu 6,81 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-reka-przy-trafieniu-20261206-012915/report.json)

**05.12.2026 — mech przy klatce piersiowej Dzwonnika Topieli**

W obu zamachach kępki odginają się na zewnątrz barku. Ich końcówki chowają się za nieruchomym brzegiem płaszcza tam, gdzie zachodzą na pierś. Obrys odtworzono z malowanych warstw obu barków w 64 kierunkach. [Projekt Blendera](C:/AI2D/animations/dzwonnik-mech-na-plaszczu-20261206-010748/Dzwonnik-mech-na-zewnatrz-barkow.blend) · [Dwa ciosy na mokradłach](C:/AI2D/pipeline/runs/dzwonnik-mech-na-plaszczu-20261206-010748/Dzwonnik-mech-na-barkach.webp)

W powiększeniu sprawdzono 82 próbki przy prawym barku i 163 przy lewym. We wszystkich kolor tułowia był prawidłowy. W sześciu ujęciach z gry pięść dosięgła celu w klatce trafienia. Przeszło 1778 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 47,87 s, a chodu 6,81 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-mech-na-plaszczu-20261206-010748/report.json)

**05.12.2026 — ruch mchu nad barkami Dzwonnika Topieli**

Przy unoszeniu ręki najpierw ustępuje kępka, której dotyka bark. Dłuższe końcówki zginają się chwilę później. Po ciosie mech stopniowo osiada na opuszczanym ramieniu. W Blenderze obie strony mają osobne warstwy z włóknami zamocowanymi przy kołnierzu. [Projekt Blendera](C:/AI2D/animations/dzwonnik-ruch-mchu-20261206-0045/Dzwonnik-darn-na-barkach.blend) · [Dwa uderzenia z gry](C:/AI2D/pipeline/runs/dzwonnik-ruch-mchu-20261206-0045/Dzwonnik-ruch-mchu.webp)

W sześciu ujęciach pięść dosięgła celu w klatce zadania obrażeń. Na obu barkach sprawdzono długość włókien podczas zginania i odsłanianie dzwonu. Przeszło 1776 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki zajął 48,20 s, a chodu 6,68 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-ruch-mchu-20261206-0045/report.json)

**05.12.2026 — łokcie Dzwonnika Topieli i widoczność dzwonu**

W obu ciosach Dzwonnika łokieć i nadgarstek poruszają się razem od zamachu nad czołem aż do trafienia. W Blenderze zapisano po 33 klatki opuszczania ręki dla 128 kierunków i obu torów zamachu. W dwóch ujęciach na wprost największa zmiana kąta łokcia między kolejnymi klatkami opuszczania ręki spadła z 81° i 87° do 3,9°. W sześciu ujęciach z rozgrywki pięść dosięgła celu w klatce zadania obrażeń. [Projekt Blendera](C:/AI2D/animations/dzwonnik-lokcie-i-dzwon-20261206-0016/Dzwonnik-cios-obiema-rekami.blend) · [Oba ciosy w grze](C:/AI2D/pipeline/runs/dzwonnik-lokcie-i-dzwon-20261206-0016/Dzwonnik-lokcie-i-dzwon.webp)

Mech odsuwa się nad barkiem i przepuszcza widoczny fragment dzwonu. W pełnym modelu wszystkie 14 284 sprawdzone piksele kryjącego brązu, przed którymi przechodziły kępki, zachowały kolor dzwonu. W ujęciu od tyłu pod kątem usunięto także przesłanianie dolnej krawędzi wystającej poza płaszcz. Przeszły 1774 kontrole grafiki i 1007 kontroli cieni. Render ujęć walki trwał 47,95 s, a chodu 6,90 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-lokcie-i-dzwon-20261206-0016/report.json)

**05.12.2026 — przedni widok barków Dzwonnika Topieli**

W ujęciu od przodu Dzwonnik unosi łokieć i pięść wzdłuż własnego barku, po czym prowadzi pięść nad czoło. Krzywe z Blendera obejmują 19 kierunków wokół osi frontalnej. Brzeg mchu jest częścią malowanego płaszcza i zakrywa górę ramienia. Po obu stronach jego półprzezroczyste włókna zachowują pojedynczy obrys. [Projekt Blendera](C:/AI2D/animations/dzwonnik-bark-od-przodu-20261205-2324/Dzwonnik-zamach-przy-barku.blend) · [Dwa ciosy od przodu w grze](C:/AI2D/pipeline/runs/dzwonnik-bark-od-przodu-20261205-2324/Dzwonnik-bark-od-przodu.webp)

Na odpowiadających sobie klatkach obu ataków wcześniejsza wersja pokazywała korę ramienia w 248 sprawdzonych miejscach nieruchomego brzegu. Po poprawce wynik wyniósł zero. W dodatkowej kontroli w powiększeniu wszystkie 6498 próbek kryjącego mchu i miękkich krawędzi miało oczekiwany kolor. Obie pięści dosięgły celu w klatce zadania obrażeń. Przeszły 1772 kontrole grafiki i 1007 kontroli cieni. Render serii ujęć walki zajął 47,76 s, a chodu 6,80 s. [Pomiary i wyniki](C:/AI2D/pipeline/runs/dzwonnik-bark-od-przodu-20261205-2324/report.json)

**05.12.2026 — oderwany fragment przed ręką Dzwonnika**

W obu rękawach trzy ruchome kępki mają wspólne, kryjące punkty mocowania z kołnierzem. Oczyszczone wycięcia zapisano jako warstwy Krity, a w Blenderze ustawiono obrót liści wokół szwów. Przy lewej pięści filtrowanie sięgało do sąsiedniego pasa tekstury. Gra próbkuje teraz każdą fazę chwytu w obrębie jej własnych pikseli. [Projekt Blendera](C:/AI2D/animations/dzwonnik-spojne-listowie-20261205-2255/Dzwonnik-szew-przy-uderzeniu.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-spojne-listowie-20261205-2255/Dzwonnik-uderzenie.webp)

W tych samych 200 klatkach czterech ciosów liczba osobnych fragmentów sylwetki spadła z 50 do zera. Sprawdzono także odsłonięcie barku w momencie trafienia i ponowne zakrycie po ciosie. Przeszło 1770 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki w grze trwał 31,17 s, chodu 6,81 s, a klatki źródłowej w Blenderze 3,31 s. [Pomiary i wyniki testów](C:/AI2D/pipeline/runs/dzwonnik-spojne-listowie-20261205-2255/report.json)

**05.12.2026 — darń nad unoszonym barkiem Dzwonnika**

Od początku zamachu łokieć podnosi środkowy płat mchu. Dwie boczne kępki trawy rozchodzą się z różnym opóźnieniem i opadają na bark po ciosie. Nasada zostaje przy płaszczu. Źdźbła zachowują długość i pobierają kolor z malowidła dla bieżącego kierunku. W czterech ujęciach z gry, po dwóch na każdą rękę, pięść dosięgła bohatera w klatce trafienia. [Zbliżenie z gry](C:/AI2D/pipeline/runs/dzwonnik-rozsuniecie-darni-20261205-2125/Dzwonnik-mech.webp) · [Projekt Blendera](C:/AI2D/animations/dzwonnik-rozsuniecie-darni-20261205-2125/Dzwonnik-ruch-darni.blend)

Test objął początek unoszenia, zgięty łokieć i półprzezroczyste brzegi źdźbeł na obu barkach. Przeszło 1767 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki w grze trwał 31,00 s, chodu 6,66 s, a klatki źródłowej w Blenderze 1,32 s. [Pomiary i wyniki testów](C:/AI2D/pipeline/runs/dzwonnik-rozsuniecie-darni-20261205-2125/report.json)

**05.12.2026 — przedni zamach Dzwonnika Topieli**

W Blenderze wyznaczono tor łokcia i pięści od biodra, przed klatką piersiową i nad czoło. Przy rozpoczęciu ciosu z chodu gra przejmuje ułożenie ręki z ostatniego kroku. Druga dłoń zostaje przy biodrze do czasu, aż miną się obie pięści. W czterech próbach walki, po dwóch na każdą rękę, pięść dosięgła bohatera w klatce zadania obrażeń. [Animacja z gry](C:/AI2D/pipeline/runs/dzwonnik-zamach-przed-soba-20261205-2054/Dzwonnik.webp) · [Źródło w Blenderze](C:/AI2D/animations/dzwonnik-zamach-przed-soba-20261205-2054/Dzwonnik-zamach-przed-soba.blend)

Przeszło 1765 kontroli grafiki i 1007 kontroli cieni. Render ujęć walki w grze trwał 26,76 s, chodu 6,80 s, a klatki źródłowej w Blenderze 1,06 s. [Pomiary i wyniki testów](C:/AI2D/pipeline/runs/dzwonnik-zamach-przed-soba-20261205-2054/report.json)

**05.12.2026 — mech rozchylany barkiem Dzwonnika podczas ciosu**

W ośmiu scenach Blendera kępki trawy przy uderzającym barku obracają się na osobnych nasadach. Druga kępka opada chwilę po pierwszej. Obie pochodzą z malowidła płaszcza dla danego kierunku. W grze bark leży pod źdźbłami, a łokieć i pięść mogą przejść przed nimi. Na 416 ustawieniach kępek maksymalna zmiana długości przekątnej wyniosła mniej niż 0,00001 piksela modelu. [Projekt Blendera](C:/AI2D/animations/dzwonnik-liscie-nad-barkiem-20261205-2025/Dzwonnik-rozchylanie-mchu.blend)

W klatce trafienia potwierdzono zakrycie 758 próbek prawego barku i 828 lewego. W miejscach odsłoniętych przez trawę było widać korę na 427 i 406 próbkach. Obrys i cień objęły wszystkie 177 sprawdzonych punktów na źdźbłach wystających poza ciało. Gra przeszła 1764 kontrole grafiki i 1007 kontroli cieni. Render ujęć walki trwał 26,55 s, chodu 6,88 s, a klatki źródłowej w Blenderze 1,03 s. [Zbliżenie z gry](C:/AI2D/pipeline/runs/dzwonnik-liscie-nad-barkiem-20261205-2025/Dzwonnik-mech.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-liscie-nad-barkiem-20261205-2025/report.json)

**05.12.2026 — lewy i prawy cios znad głowy Dzwonnika Topieli**

Dzwonnik wybiera rękę według położenia bohatera na ekranie w chwili rozpoczęcia ataku. Przy tej samej współrzędnej poziomej zachowuje ostatnio używaną rękę, a pierwszy taki atak wykonuje prawą. W Blenderze zapisano dwa tory unoszenia łokcia i pięści. W czterech próbach walki nadgarstek dochodził do bohatera w klatce zadania obrażeń. Test obejmował również zmianę strony przez bohatera i otrzymanie ciosu przez bossa podczas zamachu. [Projekt Blendera](C:/AI2D/animations/dzwonnik-obie-piesci-20261205-194648/Dzwonnik-cios-oburacz-naprzemiennie.blend)

Podczas unoszenia pięści w przebadanych ujęciach pozostawało widocznych co najmniej 58 pikseli jej sylwetki. Przeszło 1760 kontroli grafiki, 1007 cieni, 624986 rozgrywki i animacji oraz 11234 zapisów. Render prób walki w grze trwał 28,08 s, chodu 8,15 s, a klatki źródłowej w Blenderze 3,21 s. [Oba ciosy w grze](C:/AI2D/pipeline/runs/dzwonnik-obie-piesci-20261205-194648/Dzwonnik.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-obie-piesci-20261205-194648/report.json)

**05.12.2026 — ruch liści na barkach i cios znad czoła Dzwonnika Topieli**

W Blenderze rozdzielono listowie przy każdym barku na dwie kępki. Każda obraca się wokół własnej nasady i w swoim tempie wraca na ramię. W 5280 sprawdzonych pozach długość przekątnej każdego płata pozostała stała z dokładnością do 0,00002 piksela. W ujęciach z przodu i z tyłu pięść na szczycie zamachu znajduje się do 8 pikseli od środka kaptura, a w obu profilach przez cały cios pozostaje przed barkiem. [Projekt Blendera](C:/AI2D/animations/dzwonnik-listowie-i-cios-sprzed-czola-20261205-191020/Dzwonnik-zamach-i-listowie.blend)

Render ujęć chodu w grze trwał 6,55 s, prób walki 26,30 s, a klatki źródłowej w Blenderze 3,51 s. Przeszło 1758 kontroli grafiki i 1007 kontroli cieni. [Podgląd z rozgrywki](C:/AI2D/pipeline/runs/dzwonnik-listowie-i-cios-sprzed-czola-20261205-191020/Dzwonnik.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-listowie-i-cios-sprzed-czola-20261205-191020/report.json)

**05.12.2026 — pięść Dzwonnika i osłona barków**

Kora na ramieniu i przedramieniu tworzy jeden rysunek ze wspólnym łokciem. W Blenderze zapisano zamach, stopniowe zaciskanie pięści i odchylanie obu okryw przy barkach. Dolny brzeg każdej okrywy pochodzi z wyciętego mchu. Nasada pozostaje przy tułowiu, gdy pięść przechodzi przed listowiem i dzwonem. Materiał powstał w GPT Image, lokalnym ComfyUI i Kricie. [Projekt Blendera](C:/AI2D/animations/dzwonnik-piesc-i-okrywa-20261205-182518/Dzwonnik-piesc-i-ramie.blend) · [Warstwy Krity](<C:/AI2D/sprites/dzwonnik-piesc-i-okrywa-20261205-182518/Ramię Dzwonnika.kra>)

Gotowa gra przeszła 1757 kontroli grafiki i 1007 kontroli cieni. We wszystkich 3188 sprawdzonych punktach mocowania mchu widać właściwą warstwę płaszcza. Render ujęć chodu w grze trwał 6,93 s, prób walki 26,52 s, a klatki źródłowej w Blenderze 1,00 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-piesc-i-okrywa-20261205-182518/Dzwonnik.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-piesc-i-okrywa-20261205-182518/report.json)

**05.12.2026 — zamach Dzwonnika Topieli i mech na barkach**

W Blenderze przez lokalny MCP powiązano tor prawej pięści ze zgięciem łokcia. W 128 kierunkach największe zgięcie podczas unoszenia ręki zmalało ze 179,7° do 74,6°. W chwili trafienia łokieć pozostaje lekko ugięty. Podczas chodu nacisk ramienia unosi dwie końcówki mchu przy każdym barku. Ich nasady pozostają przy płaszczu. [Projekt Blendera](C:/AI2D/animations/dzwonnik-lokiec-i-mech-20261205-175521/Dzwonnik-lokiec-i-ukorzeniony-mech.blend) · [Chód i cios w grze](C:/AI2D/pipeline/runs/dzwonnik-lokiec-i-mech-20261205-175521/Dzwonnik.webp)

Zaliczono 1754 kontrole grafiki i 1007 kontroli cieni. Render ujęć chodu w grze trwał 6,85 s, prób walki 26,72 s, a osobnej klatki w Blenderze 1,29 s. [Wyniki i pomiary](C:/AI2D/pipeline/runs/dzwonnik-lokiec-i-mech-20261205-175521/report.json)

**05.12.2026 — mokry torf, groble i ruch barków Dzwonnika**

Gleba i ścieżka używają zapętlonych materiałów 1024 × 1024 z pełnym zestawem mipmap. Torf ma odrębną fakturę wilgotnych grudek ziemi, mchu i włókien trzcin. Na ścieżce ziarno, kolor i krawędzie kamyków pochodzą z tego samego fragmentu obrazu. Pierwowzory pochodzą z wbudowanego GPT Image, lokalnego RealESRGAN w ComfyUI i warstw Krity. [Torf w Kricie](<C:/AI2D/sprites/mokradla-torf-i-dzwonnik-20261205-172204/Mokry torf.kra>) · [Grobla w Kricie](<C:/AI2D/sprites/mokradla-torf-i-dzwonnik-20261205-172204/Ubita grobla.kra>) · [Kadr z gry](C:/AI2D/pipeline/runs/mokradla-torf-i-dzwonnik-20261205-172204/Grobla-i-torf.png)

W Blenderze przez lokalny MCP przygotowano boczną gardę lewej ręki, prowadzenie obu odcinków prawej ręki i ruch sztywnych płatów trawy pod karczkiem. Silnik korzysta z 49 kluczy zamachu dla każdego ze 128 kierunków. W ataku dzwonem obie ręce otwierają się względem własnego barku. [Projekt Blendera](C:/AI2D/animations/mokradla-torf-i-dzwonnik-20261205-172204/Dzwonnik-ramiona-i-mech.blend) · [Animacja z gry](C:/AI2D/pipeline/runs/mokradla-torf-i-dzwonnik-20261205-172204/Dzwonnik.webp)

Zaliczono 1751 kontroli grafiki i 1007 kontroli cieni. Render ujęć terenu trwał 0,59 s, przeglądu chodu i dzwonu 6,76 s, a prób walki 26,25 s. [Wyniki i pomiary](C:/AI2D/pipeline/runs/mokradla-torf-i-dzwonnik-20261205-172204/report.json)

**05.12.2026 — fontanny zdrowia i many na Mokradłach**

Fontanna zdrowia stoi przy Szepczących Szuwarach, a fontanna many przy grobli do Dzwonnicy Topieli. Każda odnawia cały właściwy zasób raz na wyprawę. Zapis v38 zachowuje zużycie i fazę opadania wody. Przy wczytaniu v37 obie nowe fontanny są dostępne.

Wbudowany GPT Image przygotował fakturę mokrego łupku i mchu. Lokalny RealESRGAN w ComfyUI dopracował drobny relief, a w Kricie dopasowano warstwę mchu i kolor kryształów. Atlas 256 × 320 zawiera dwie suche misy i dwie maski kamienia. Gra korzysta ze wspólnej animacji ruchu i odpływu wody. [Projekt Krity](C:/AI2D/sprites/mokradla-fontanny-20261205-023822/Fontanny-Mokradel.kra) · [Manifest i prompt](C:/AI2D/pipeline/runs/mokradla-fontanny-20261205-023822/asset-manifest.json)

W rendererze sprawdzono kliknięcie obu mis, ruch ich wody i wyschnięcie. Zaliczono 1745 kontroli grafiki, 1007 kontroli cieni oraz 11229 kontroli zapisu. Render i zapis sześciu ujęć trwały 0,17 s. [Ujęcia z gry](C:/AI2D/pipeline/runs/mokradla-fontanny-20261205-023822/Fontanny-na-Mokradlach.jpg) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-fontanny-20261205-023822/report.json)

**05.12.2026 — mocowania liści i osobna warstwa dzwonu Dzwonnika**

Płaty liści odchylają się wokół nasad w płaszczu i opadają z opóźnieniem względem wymachu. W Blenderze sprawdzono 1040 położeń mocowań, a w grze porównano sztywność malowidła z obróconą kartą. Dzwon jest lekko odchylony od piersi i nadal wisi na zarejestrowanym zaczepie. Silnik składa przednią część brązu po warstwach płaszcza i liści, a dalszą część przed rysowaniem tułowia. [Projekt Blendera](C:/AI2D/animations/dzwonnik-zawieszenie-lisci-20261205-021103/Dzwonnik-liscie-i-zawieszenie.blend)

Na dwóch profilach porównano 5598 kryjących próbek brązu z ujęciami samego dzwonu i płaszcza. Test obrotu sprawdza także zasłanianie dzwonu w widokach od tyłu. Zaliczono 1745 kontroli grafiki i 1007 kontroli cieni. Render dwóch klatek w Blenderze trwał 2,07 s. Przechwycenie podglądu z gry trwało 6,62 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-zawieszenie-lisci-20261205-021103/Dzwonnik-skret.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-zawieszenie-lisci-20261205-021103/report.json)

**05.12.2026 — sztywne liściaste płaty barków Dzwonnika**

Liściaste płaty są wycinankami 2D o stałym obrysie. W chodzie każdy płat unosi się i obraca w całości przy górnym mocowaniu, odsłaniając bark. Pod płatem pozostaje nieruchoma faktura kory. W Blenderze zmierzono 576 odcinków na liściach przy różnych fazach kroku. W silniku pozycja płata wynika z położenia barku, a jego próbki są pobierane jednym sztywnym przekształceniem w rzucie kamery. [Projekt Blendera](C:/AI2D/animations/dzwonnik-sztywne-platy-20261205-014650/Dzwonnik-sztywne-platy.blend)

W grze porównano 690 próbek liści z niezależnym obróceniem płaskiej karty z oryginalnym malowidłem. Wszystkie próbki mieszczą się w tolerancji dwóch poziomów koloru. Test potwierdził odsłonięcie obu barków i stałe mocowania. Zaliczono 1744 kontroli grafiki i 1007 kontroli cieni. Render dwóch klatek w Blenderze trwał 1,93 s. Przechwycenie podglądu z gry trwało 6,55 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-sztywne-platy-20261205-014650/Dzwonnik-sztywne-liscie.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-sztywne-platy-20261205-014650/report.json)

**05.12.2026 — ruch liściastych osłon barków Dzwonnika**

Każda osłona barku unosi się zgodnie z fazą własnej ręki i opada po kroku. W Blenderze zapisano 65 próbek ugięcia z zamknięciem cyklu. Silnik przesuwa fakturę i krawędź osłony razem, na istniejącej warstwie tułowia. W 72 pozach Blendera oraz w funkcji ruchu w grze zachowano ustawienia stawów. [Projekt Blendera](C:/AI2D/animations/dzwonnik-liscie-na-barkach-20261205-010152/Dzwonnik-liscie-na-barkach.blend)

Na stałej pozie porównano ten sam rękaw z opadniętymi i podniesionymi liśćmi. Na obu barkach odsłonięto odpowiednio 313 i 265 kryjących pikseli, wykazano osobno ruch pigmentu liści oraz potwierdzono 344 próbek przy górnym mocowaniu. Zaliczono 1743 kontroli grafiki i 1007 kontroli cieni. Render dwóch klatek w Blenderze trwał 1,97 s. Przechwycenie podglądu z gry trwało 6,65 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-liscie-na-barkach-20261205-010152/Dzwonnik-liscie.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-liscie-na-barkach-20261205-010152/report.json)

**05.12.2026 — głębokość całych rękawów Dzwonnika przy obrocie**

Bliższy rękaw jest rysowany przed płaszczem w całości. Płaszcz zakrywa dalszy rękaw i nasadę bliższego. Górna część rękawa i przedramię zmieniają głębokość razem. Przejście przy zmianie strony jest płynne. Przywrócono miejscowy retusz namalowanego rękawa z wcześniejszego projektu Krity. Zarejestrowano niezmienione położenie stawów w 112 pozach Blendera i zgodność funkcji ruchu w silniku. [Projekt Blendera](C:/AI2D/animations/dzwonnik-glebia-rekawow-20261205-001355/Dzwonnik-rekawy-i-plaszcz.blend) · [Pochodzenie retuszu](C:/AI2D/pipeline/runs/dzwonnik-spojne-ramiona-20261204-212036/retusz.json)

Odbiór porównuje gotowe klatki z osobnym narysowaniem całych rękawów i warstwy mchu. Wszystkie 150 sprawdzone ustawienia warstw są zgodne z wzorcem. Zaliczono 1741 kontroli grafiki i 1007 kontroli cieni. Render klatki w Blenderze trwał 1,07 s. Przechwycenie podglądu z gry trwało 6,74 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-glebia-rekawow-20261205-001355/Dzwonnik-skret.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-glebia-rekawow-20261205-001355/report.json)

**04.12.2026 — miejscowe osłonięcie barków Dzwonnika**

Przywrócono ruch rąk i tekstury z wersji sprzed korekt barków. W Blenderze dopasowano przesłonę mchu w lokalnych współrzędnych górnego rękawa. Przesłona wygasa przy łokciu i podąża za istniejącym stawem przy skręcie. W 112 pozach riga położenia części zgadzają się z oryginałem. [Projekt Blendera](C:/AI2D/animations/dzwonnik-osadzenie-ramion-20261204-214414/Dzwonnik-naramienniki.blend)

Test GPU odzyskał 7520 i 7885 pikseli okrycia przy obu barkach. Porównanie z pierwotną kompozycją potwierdza brak różnic większych niż jeden poziom barwy poza nasadą rękawa. Zaliczono 1740 kontroli grafiki i 1007 kontroli cieni. Render klatki w Blenderze trwał 1,14 s. Przechwycenie podglądu z gry trwało 6,62 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-osadzenie-ramion-20261204-214414/Dzwonnik-barki.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-osadzenie-ramion-20261204-214414/report.json)

**04.12.2026 — usunięcie śladu rękawa z płaszcza Dzwonnika**

Na bocznych powierzchniach malowanego płaszcza znajdowały się fałdy pochodzące z rękawów obecnych na ilustracji źródłowej. Pozostawały widoczne w widoku tułowia z ukrytymi ruchomymi ramionami. Wbudowany GPT Image przygotował fragment czystej kory i mchu. Lokalny RealESRGAN w ComfyUI dopracował pigment, a w Kricie złożono dwie łatki w układzie pasma płaszcza. Ten sam retusz zapisano w 512 rzutach i gęstych atlasach zapasowych. Alfa i współrzędne wszystkich wycinków są zgodne z oryginałem. [Próba samego płaszcza](C:/AI2D/pipeline/runs/dzwonnik-spojne-ramiona-20261204-212036/plaszcz-przed-i-po.jpg) · [Projekt Krity](C:/AI2D/sprites/dzwonnik-spojne-ramiona-20261204-212036/Plaszcz-Dzwonnika.kra) · [Manifest i prompt](C:/AI2D/pipeline/runs/dzwonnik-spojne-ramiona-20261204-212036/retusz.json)

W Blenderze zmniejszono odchylenie ramienia i przedramienia w profilu. Zaktualizowany rig korzysta z retuszowanego płaszcza. W silniku sprawdzono 192 pozy skrętu. Rękawy pozostają widoczne poza krawędzią płaszcza po obu stronach. Zaliczono 1739 kontroli grafiki i 1007 kontroli cieni. Render klatki w Blenderze trwał 1,11 s, a przechwycenie podglądów z gry 6,56 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-spojne-ramiona-20261204-212036/Dzwonnik-plaszcz-i-ramiona.blend) · [Skręt w grze](C:/AI2D/pipeline/runs/dzwonnik-spojne-ramiona-20261204-212036/Dzwonnik-ramiona.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-spojne-ramiona-20261204-212036/report.json)

**04.12.2026 — tor ramion Dzwonnika w profilu**

W Blenderze zapisano osobne krzywe ramienia i przedramienia przy przejściu do profilu. Łokieć prowadzi rękaw ku tylnej krawędzi płaszcza. W czasie chodu cały rękaw przechodzi pod malowaną warstwą tułowia, dzięki czemu zakres jej przysłaniania wynika z faktycznej sylwetki. Uniesienie pięści podczas zamachu jest nadal osobnym gestem. [Projekt Blendera](C:/AI2D/animations/dzwonnik-tor-barkow-20261204-205953/Dzwonnik-tor-barkow-final.blend) · [Skrypt wypieku](C:/AI2D/pipeline/runs/dzwonnik-tor-barkow-20261204-205953/tor-blender-final.py)

W 192 pozach skrętu porównano 1078167 kryjących pikseli tułowia i dzwonu z ujęciami bez rękawów. Kompozycja zachowała ich barwy, a w obu profilach łokieć i przedramię były widoczne poza płaszczem. Największy ruch nadgarstka pomiędzy próbkami pełnego obrotu wyniósł 7.97 piksela logicznego. Zaliczono 1739 kontroli grafiki i 1007 kontroli cieni. Render klatki w Blenderze trwał 0,87 s, a przechwycenie podglądów z gry 6,55 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-tor-barkow-20261204-205953/Dzwonnik-skret.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-tor-barkow-20261204-205953/report.json)

**04.12.2026 — osłonięcie barków Dzwonnika przy skręcie**

W Blenderze zapisano 65 próbek przesłony zależnych od kierunku. W chodzie płaszcz przykrywa nasadę i górną część rękawa, a część przy łokciu i przedramię pojawiają się stopniowo po stronie kamery. Odsłonięcie zależy od położenia pikseli na samym rękawie. Chód, reakcja na trafienie i zamach korzystają z tej samej przesłony, także na granicach póz. [Projekt Blendera](C:/AI2D/animations/dzwonnik-barki-przy-skrecie-20261204-203931/Dzwonnik-osadzenie-barkow.blend) · [Skrypt wypieku](C:/AI2D/pipeline/runs/dzwonnik-barki-przy-skrecie-20261204-203931/barki-blender.py)

W renderze silnika sprawdzono 207 próbek przy jednym barku i 170 przy drugim. Oba przedramiona pozostają widoczne w skosach, a pierwsza klatka i wirtualne domknięcie pętli chodu są identyczne. Zaliczono 1740 kontroli grafiki i 1007 kontroli cieni. Render klatki w Blenderze trwał 1,41 s, a przechwycenie podglądów z gry 6,70 s. [Chód ze skrętem](C:/AI2D/pipeline/runs/dzwonnik-barki-przy-skrecie-20261204-203931/Dzwonnik-barki.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-barki-przy-skrecie-20261204-203931/report.json)

**04.12.2026 — obrót dzwonu razem z tułowiem Dzwonnika**

Rzut metalowego korpusu zależy od kierunku tułowia i rzeczywistego wychylenia dzwonu. Owalny przekrój zwęża obręcz z 28 do 18 pikseli logicznych z obu stron. Zdobienie i patyna obracają się z powierzchnią metalu. Zawieszenie podąża za kołnierzem, a bark stopniowo przysłania dzwon. [Projekt w Blenderze](C:/AI2D/animations/dzwonnik-obrot-brazu-20261204-173856/Dzwonnik-obrot.blend) · [Warstwy w Kricie](C:/AI2D/sprites/dzwonnik-obrot-brazu-20261204-173856/Dzwon-obrot.kra)

Zaliczono 1739 kontroli grafiki, 1007 kontroli cieni oraz 180 klatek cichego startu na arenie. Podczas chodu bark obniżał widoczność metalu z 90% do 10% w trakcie obrotu o 33,75–36,56°. Render pięciu klatek w Blenderze trwał 6,51 s. Przechwycenie podglądu z gry trwało 9,75 s. [Obrót w grze](C:/AI2D/pipeline/runs/dzwonnik-obrot-brazu-20261204-173856/Dzwonnik-obrot.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-obrot-brazu-20261204-173856/report.json)

**04.12.2026 — osadzenie dzwonu w namalowanym kołnierzu**

W Blenderze zapisano położenie zagłębienia pod kołnierzem oraz przebieg przedniej krawędzi barku dla obrotu w obie strony. Silnik wiąże zaczep z animowaną siatką płaszcza. Krawędź przysłony porusza się razem z namalowaną korą, a przy profilu odsłonięty brąz wystaje poza obrys postaci. [Zaczep i krawędź płaszcza w Blenderze](C:/AI2D/animations/dzwonnik-osadzenie-20261204-163615/Dzwonnik-zaczep-plaszcz.blend)

Sprawdzono oznaczenia w 512 rysunkach kierunkowych oraz 256 przejść do chodu w bok. W teście GPU porównano 332 i 384 widoczne próbki metalu spoza obrysu po obu stronach, z maksymalną różnicą krycia jednego poziomu. Zaliczono 1738 kontroli grafiki, 1007 kontroli cieni i cichy start na arenie. Render trzech klatek w Blenderze trwał 4,19 s. Przechwycenie podglądu z gry trwało 9,91 s. [Pełny obrót w grze](C:/AI2D/pipeline/runs/dzwonnik-osadzenie-20261204-163615/Dzwonnik-obrot.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-osadzenie-20261204-163615/report.json)

**04.12.2026 — stałe mocowanie dzwonu Dzwonnika**

Zaczep ma jeden punkt na klatce piersiowej wyznaczany przez kierunek tułowia i animowaną siatkę płaszcza. Krzywe Blendera zmniejszają boczne kołysanie w chodzie z 12,9° do 4,3°. W identycznej próbie skrętu w lewo maksymalne przesunięcie obręczy względem klatki spadło z 34,0 do 20,4 piksela logicznego. Przy zamachu widzianym zza barku przechył wygasa, a płaszcz stopniowo zasłania brąz. [Mocowanie i krzywe w Blenderze](C:/AI2D/animations/dzwonnik-staly-zaczep-20261204-145831/Dzwonnik-staly-zaczep.blend)

Sprawdzono 256 przejść od pozycji frontalnej do chodu w bok. Żaden zaczep nie odbił się w przeciwnym kierunku. Zaliczono 1738 kontroli grafiki, 1007 kontroli cieni i cichy start na arenie Dzwonnika. Render trzech klatek w Blenderze trwał 3,94 s. Przechwycenie podglądu z gry trwało 9,51 s. [Pełny obrót w grze](C:/AI2D/pipeline/runs/dzwonnik-staly-zaczep-20261204-145831/Dzwonnik-obrot.webp) · [Pierwszy krok w lewo](C:/AI2D/pipeline/runs/dzwonnik-staly-zaczep-20261204-145831/Dzwonnik-pierwszy-krok.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-staly-zaczep-20261204-145831/report.json)

**03.12.2026 — matowa patyna dzwonu Dzwonnika**

Korpus i obręcz mają oliwkowo-brązowy kolor oraz nieregularne przetarcia. Wbudowany GPT Image przygotował próbkę powierzchni. Lokalny węzeł RealESRGAN w ComfyUI dopracował drobne detale, a w Kricie dopasowano oliwkowy ton. Ślady korozji są wypieczone na powierzchni dzwonu we wszystkich 512 rzutach. W trakcie obrotu pozostają w tych samych miejscach na metalu. [Projekt dzwonu w Kricie](C:/AI2D/sprites/dzwonnik-patyna-20261203-181102/Dzwon-z-patyną.kra) · [Próbka patyny](C:/AI2D/sprites/dzwonnik-patyna-20261203-181102/Patyna-dzwonu.kra) · [Prompt](C:/AI2D/pipeline/runs/dzwonnik-patyna-20261203-181102/prompt.txt)

Alfa nowego atlasu zgadza się piksel w piksel z poprzednią. W próbie z przodu od płaszcza odróżniały się 402 piksele dzwonu. Silnik sprawdził chód, skręt, zamach i obrys pod kursorem. Zapis klatek podglądu trwał 6,38 s. Zaliczono 1737 kontroli grafiki i 1007 kontroli cieni oraz 180 klatek cichego startu na arenie. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-patyna-20261203-181102/Dzwonnik-Topieli.webp) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-patyna-20261203-181102/report.json)

**03.12.2026 — widoczność dzwonu Dzwonnika Topieli**

Renderer rozjaśnia refleks na obręczy i korpusie. Wnętrze pozostaje ciemne, a kora przesłania dzwon w trakcie obrotu. Loader sprawdza format atlasu i w razie potrzeby wczytuje zapasowy. Próba z podstawioną teksturą stóp potwierdziła, że błędne powiązanie tekstury pozostawia płaszcz piksel w piksel zgodny z próbką bez dzwonu.

Sprawdzono chód, skręt, zamach, obrys kursora na arenie i cichy start z celowo uszkodzonym atlasem w odizolowanej kopii. Tor dzwonu przy skręcie w lewo zgadza się z poprzednią wersją. Zapis klatek z renderera trwał 6,32 s, a test uruchomienia gotowego EXE obejmował 180 klatek w ukrytym oknie bez dźwięku. Zaliczono 1737 kontroli grafiki i 1007 kontroli cieni. [Chód i zamach](C:/AI2D/pipeline/runs/dzwonnik-widoczny-dzwon-20261203-185427/Dzwonnik-Topieli.webp) · [Dzwonnica w grze](C:/AI2D/pipeline/runs/dzwonnik-widoczny-dzwon-20261203-185427/installed/bell-check.png) · [Pomiary](C:/AI2D/pipeline/runs/dzwonnik-widoczny-dzwon-20261203-185427/report.json)

**03.12.2026 — łagodniejsze fale przy brzegu Mokradeł**

Grzbiet wyhamowuje nad płycizną i rozpada się na krótkie refleksy. Piana powstaje w miejscu przełamania, po czym cofa się od brzegu i traci krycie. Kierunek ruchu wyznacza nachylenie pola brzegu zapisane w istniejącej teksturze terenu. Dwa kolejne napływy różnią się zasięgiem. Eksport krzywych z Blendera trwał 0,007 s. [Krzywe napływu i piany](C:/AI2D/animations/mokradla-naturalne-fale-20261203-173439/Mokradla-naturalne-fale.blend)

Test GPU wykazał ruch w 7064 z 9224 próbek wody. Piana zmieniła się w 59 próbkach płycizny, a poza nią nie pojawiła się w żadnej próbce. Skrajne klatki pętli dały identyczne próbki. Po przesunięciu kamery położenie fal zgadzało się w granicach tolerancji pomiaru. Zapis 192 klatek z dwóch ujęć gry trwał 21,08 s. Zaliczono 1735 kontroli grafiki i 1007 kontroli cieni. Pomiar lądowania ropuchy sprawdza widoczne podparcie brzucha w 16 kierunkach. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-naturalne-fale-20261203-173439/Mokradla-fale-przy-brzegu.webp) · [Pomiary](C:/AI2D/pipeline/runs/mokradla-naturalne-fale-20261203-173439/report.json)

**02.12.2026 — nawierzchnia grobli na Mokradłach**

Wbudowany GPT Image przygotował fakturę torfu z żwirem i suchymi źdźbłami. Lokalny RealESRGAN w ComfyUI wyostrzył drobne detale, a w Kricie dopasowano ich kontrast. Tekstura 512 × 512 ma zgodne próbki na przeciwległych krawędziach. Renderer miesza nawierzchnię z gruntem na nieregularnych poboczach, z plamami wilgoci i mchu. [Projekt Krity](C:/AI2D/sprites/mokradla-groble-20261202-004717/Groble-Mokradel.kra) · [Manifest i prompt](C:/AI2D/pipeline/runs/mokradla-groble-20261202-004717/asset-manifest.json)

W teście GPU materiał zmieniał 3386 z 5192 próbek na grobli. Poza poboczem żadna próbka nie zmieniła koloru. Zaliczono 1729 kontroli grafiki i 1007 kontroli cieni. Render i zapis trzech ujęć z silnika trwały 0,59 s. [Kadr z gry](C:/AI2D/pipeline/runs/mokradla-groble-20261202-004717/Nowe-groble-Mokradel.jpg) · [Raport testu](C:/AI2D/pipeline/runs/mokradla-groble-20261202-004717/report.json)

**02.12.2026 — paleta obiektów na Mokradłach**

Korekta w Kricie przyciemniła drewno, roślinność, ruiny, sprzęt i skrzynie o około 10% oraz przesunęła ich barwy w stronę oliwkowego podłoża. Eksport obu atlasów zachował dokładne wymiary i wartości alfy. [Projekt Krity](C:/AI2D/sprites/mokradla-paleta-20261202-002405/Mokradla-paleta.kra) · [Manifest zasobów](C:/AI2D/pipeline/runs/mokradla-paleta-20261202-002405/asset-manifest.json)

Sprawdzono drewno chaty, wierzbę, kamienną dzwonnicę i wózek w renderze gry. Zaliczono 1727 kontroli grafiki, 1007 kontroli cieni i 489 kontroli trybu deweloperskiego. Przechwycenie ujęcia znad jeziora trwało 10,88 s. [Kadr z gry](C:/AI2D/pipeline/runs/mokradla-paleta-20261202-002405/Mokradla-paleta.jpg)

**02.12.2026 — łagodniejsze brzegi Mokradeł**

Faktura torfu przechodzi z wilgotnej ziemi w dno płycizny. Odbicia i zmarszczki nabierają kontrastu wraz z głębokością. Szerokość przejścia różni się zależnie od faktury gruntu, a piana rozbija się nad płycizną.

Porównano odpowiadające sobie ujęcia znad jeziora. W próbce przy domku gradient barwy w poprzek brzegu spadł z 0,991 do 0,393 jednostki na piksel. Zaliczono 1727 kontroli grafiki i 1007 kontroli cieni. Przechwycenie ujęcia trwało 10,75 s. [Kadr z gry](C:/AI2D/pipeline/runs/mokradla-miekkie-brzegi-20261202-000302/Lagodny-brzeg-Mokradel.jpg)

**01.12.2026 — fale i piana przy brzegach Mokradeł**

W Blenderze zapisano napływ grzbietu fali, wzrost piany i jej cofanie w cyklu 2,4 s. Silnik prowadzi grzbiet wzdłuż kolejnych warstwic płycizny. Poszczególne odcinki brzegu mają przesuniętą fazę, a jasne pasma rozpadają się na wąskie nitki i pojedyncze pęcherzyki. Eksport krzywych trwał 0,035 s. [Projekt Blendera](C:/AI2D/animations/Mokradla-fale-brzeg-20261201-233258.blend)

Próba GPU wykazała pojawianie się i zanikanie piany w przybrzeżnym pasie oraz zgodność obrazu po zawinięciu czasu i przesunięciu kamery. Zaliczono 1727 kontroli grafiki i 1007 kontroli cieni. Przechwycenie ujęcia z gry trwało 10,69 s. [Ujęcie znad jeziora](C:/AI2D/pipeline/runs/mokradla-fale-brzeg-20261201-233258/Fale-przy-brzegu.webp)

**01.12.2026 — animowana woda Mokradeł**

Wbudowany GPT Image przygotował malowany materiał tafli. Lokalny RealESRGAN x2 w ComfyUI wyostrzył grzbiety fal. W Kricie dopasowano intensywność refleksów na osobnej warstwie. Tekstura 512 × 512 zawiera szczegóły tafli, smugi odbić i zmiany tonów. Próbki przeciwległych krawędzi są identyczne. [Źródło Krity](C:/AI2D/sprites/Mokradla-woda-20261201-230028/Mokradla-woda.kra) · [Manifest i prompt](C:/AI2D/pipeline/runs/mokradla-woda-20261201-230028/asset-manifest.json)

Krzywe wyeksportowane z Blendera prowadzą większe fale, zmarszczki i ruch przy brzegu w cyklu 4,8 s. W silniku wzór jest przypisany do świata. Test GPU potwierdził ruch w 7089 z 9224 próbek głębokiej wody, zgodność klatek zamykających pętlę i zachowanie położenia fal po przesunięciu kamery. Zaliczono 1725 kontroli grafiki i 1007 kontroli cieni. Eksport krzywych trwał 0,040 s, a przechwycenie ujęcia z gry 10,87 s. [Projekt Blendera](C:/AI2D/animations/Mokradla-woda-20261201-230028.blend) · [Ujęcie znad jeziora](C:/AI2D/pipeline/runs/mokradla-woda-20261201-230028/Woda-na-Mokradlach.webp)

**01.12.2026 — osiadanie ropuchy na podłożu**

Nowa krzywa z Blendera prowadzi brzuch do podłoża, a tułów zachowuje objętość w trakcie upadku. Rzut cienia skraca się przy lądowaniu. Cień kontaktowy przylega do brzucha i poduszek rozłożonych łap. Eksport krzywych trwał 0,039 s. [Projekt Blendera](C:/AI2D/animations/Ropucha-na-ziemi-20261201-223122.blend)

Obejrzano cztery widoki upadku z renderera gry. Sprawdzono kontakt cienia w 16 kierunkach przy upadku na obie strony. Zaliczono 1721 kontroli grafiki i 1007 kontroli cieni. Przechwycenie podglądu z gry trwało 4,65 s. [Podgląd z gry](C:/AI2D/pipeline/runs/ropucha-na-ziemi-20261201-223122/Ropucha-na-ziemi.webp)

**01.12.2026 — rozłożenie łap ropuchy przy upadku**

Nowa krzywa w Blenderze otwiera łapy podczas opadania tułowia. Przednie i tylne łapy poruszają się do osobnych punktów na podłożu i obracają palce na zewnątrz. Stawy zachowują długości odcinków. Eksport Blendera trwał 0,039 s. [Projekt Blendera](C:/AI2D/animations/ropucha-rozlozone-lapy-20261201-221203/Ropucha-rozlozone-lapy.blend)

W ujęciach bliskich osi ciała sprawdzono 48 łap. Wszystkie były widoczne poza tułowiem i zachowały pozycję po lądowaniu. Obejrzano cztery widoki upadku w grze. Zaliczono 1721 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 4,64 s. [Podgląd z gry](C:/AI2D/pipeline/runs/ropucha-rozlozone-lapy-20261201-221203/Ropucha-rozlozone-lapy.webp)

**01.12.2026 — szybsze upadki przeciwników z mokradeł**

Czas od śmiertelnego trafienia do kontaktu z podłożem wynosi teraz 0,38 s dla ropuchy, 0,37 s dla pijawki, 0,44 s dla Błędnika i 0,62 s dla Dzwonnika. Kontakt jest zapisany w klatkach Blendera i odczytywany przez silnik jako moment zatrzymania ciała i odtworzenia odgłosu upadku. Eksport Blendera trwał 0,041 s. [Projekt Blendera](C:/AI2D/animations/mokradla-szybsze-upadki-20261201-220114/Mokradla-szybsze-upadki.blend)

Porównano momenty lądowania w przechwyconych ujęciach. Końcowe pozy ciał zgadzają się piksel w piksel z poprzednią wersją. Zaliczono 1720 kontroli grafiki i 1006 kontroli cieni. Przechwycenie z gry trwało 4,63 s. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-szybsze-upadki-20261201-220114/Szybsze-upadki-mokradel.webp)

**01.12.2026 — upadki i ciała przeciwników z mokradeł**

Ropucha przechyla tułów w całości i układa osobno przednie i tylne łapy. Pijawka opuszcza przyssawkę i zwija ogon w płaszczyźnie podłoża, korzystając z tych samych segmentów co przy pełzaniu. Błędnik osiada pionowo i rozkłada wici na boki. Dzwonnik najpierw osiada na kolanach, po czym przewraca się z opóźnionym ruchem rękawów i dzwonu. Eksport czterech krzywych Blendera trwał 0,038 s. [Projekt Blendera](C:/AI2D/animations/mokradla-upadki-20261201-213914/Mokradla-upadki.blend)

Sprawdzono grubość tułowia ropuchy, opadanie przyssawki, rozłożenie wici i ugięcie kolan Dzwonnika w 32 kierunkach. Ciała zachowują końcową pozę po kontakcie z podłożem. Zaliczono 1720 kontroli grafiki i 1006 kontroli cieni. Przechwycenie podglądu z gry trwało 4,61 s. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-upadki-20261201-213914/odbior/Upadki-przeciwnikow-mokradel.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/mokradla-upadki-20261201-213914/odbior/graphics.txt)

**01.12.2026 — płynne prostowanie ręki Dzwonnika przy ciosie**

Łuk pięści i stopień wyprostu łokcia mają osobne krzywe w Blenderze. Podczas opuszczania pięści oba odcinki ręki podążają za wspólnym łukiem, zaczynając od ustalonej pozy nad barkiem. Przy trafieniu łokieć pozostaje lekko ugięty. Eksport Blendera trwał 0,062 s, a render kontrolny 0,016 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-luk-piesci-20261201-203241/Dzwonnik-luk-piesci.blend)

W 128 kierunkach zmierzono stopniowe zmniejszanie zgięcia w fazie ciosu z zachowaniem strony łokcia. Maksymalne zgięcie przy kontakcie wyniosło 24,9 stopnia. Obejrzano cztery ujęcia ataku w grze. Zaliczono 1716 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 25,70 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-luk-piesci-20261201-203241/odbior/Dzwonnik-luk-piesci.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-luk-piesci-20261201-203241/odbior/graphics.txt)

**30.11.2026 — stałe proporcje dolnej części płaszcza Dzwonnika**

Cały płaszcz pochyla się jednym obrotem i przesunięciem. Osobne mocowania nóg pozostawiają stopy na podłożu, a podudzia obracają się pod dolną krawędzią płaszcza i zachowują długość. Eksport parametrów Blendera trwał 0,044 s, a render kontrolny 0,006 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-sztywny-plaszcz-20261130-012143/Dzwonnik-ostry-plaszcz.blend)

Pomiar całego płaszcza w 128 kierunkach wykazał maksymalną zmianę skali 0,00013%. Stopy zachowały położenie, a każde z 5120 sprawdzonych połączeń podudzia zachowało zakrycie przez płaszcz. Dolna faktura zachowała 96,2% kontrastu na 4149 parach próbek z renderera przy trafieniu. Obejrzano pochylenie w czterech ujęciach rozgrywki. Zaliczono 1716 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 25,73 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-sztywny-plaszcz-20261130-012143/Dzwonnik-ostry-plaszcz.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-sztywny-plaszcz-20261130-012143/graphics.txt)

**30.11.2026 — pochylenie tułowia Dzwonnika bez rozciągania faktury**

Górna część tułowia pochyla się przez wspólny obrót i przesunięcie. Ugięcie przy podparciu stóp rozkłada się na dole płaszcza. Parametry pochylenia wyeksportowano z Blendera w 0,042 s. Render kontrolny w Blenderze trwał 0,006 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-obrot-tulowia-20261130-010136/Dzwonnik-obrot-tulowia.blend)

W 128 kierunkach maksymalna zmiana skali faktury górnej części płaszcza wyniosła 0,00013%. Dolna część siatki zachowała dodatnie pole trójkątów, a stopy pozostały w miejscu w próbach podparcia. Obejrzano trafienie z czterech stron w rozgrywce. Zaliczono 1714 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć z gry trwało 25,71 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-obrot-tulowia-20261130-010136/Dzwonnik-obrot-tulowia.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-obrot-tulowia-20261130-010136/graphics.txt)

**30.11.2026 — mech przykrywa bark po uderzeniu Dzwonnika**

Pod koniec cofania ręki brzeg mchu opada na bark i stopniowo przykrywa górę rękawa przez około ćwierć sekundy. Krzywe Blendera doprowadzają brzeg płaszcza i kolejność warstw do pozy spoczynkowej. Eksport trwał 0,042 s, a render kontrolny 0,005 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-mech-przy-opuszczaniu-20261130-005417/Dzwonnik-mech-przy-opuszczaniu.blend)

W 12 kierunkach końcowa klatka pasowała do pozy spoczynkowej. Kontrola renderera zarejestrowała 6266 przesuniętych pikseli mchu i 1165 pikseli pośrednich na przykrywanym rękawie. Obejrzano przejście z gry. Zaliczono 1713 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 25,70 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-mech-przy-opuszczaniu-20261130-005417/Dzwonnik-mech-przy-opuszczaniu.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-mech-przy-opuszczaniu-20261130-005417/graphics.txt)

**30.11.2026 — przeniesienie ciężaru przy uderzeniu Dzwonnika**

Krzywa w Blenderze obniża barki w chwili kontaktu i pozwala im opaść jeszcze nieco po trafieniu. Tułów odzyskuje wyprost, gdy ramię już opada. Prowadzenie łokcia zachowuje lekkie ugięcie ręki, a mocowanie stóp utrzymuje podporę podczas pochylenia. Eksport Blendera trwał 0,043 s, a kontrolne złożenie warstw 0,006 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-ciezar-uderzenia-20261130-004601/Dzwonnik-ciezar-uderzenia.blend)

W próbie bark obniżył się o 10,06 px przy trafieniu i o 11,50 px tuż po nim. Stopy zachowały położenie we wszystkich próbach podparcia. Najmniejszy odczyt zgięcia łokcia w testowanych profilach wyniósł 21,0 stopnia. Obejrzano animację z czterech stron w grze. Zaliczono 1711 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 25,72 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-ciezar-uderzenia-20261130-004601/Dzwonnik-ciezar-uderzenia.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-ciezar-uderzenia-20261130-004601/graphics.txt)

**30.11.2026 — odgarnianie mchu przy podnoszeniu ręki Dzwonnika**

Krzywe z Blendera prowadzą dwa ruchy. Brzeg mchu unosi się i odsuwa przy barku, a rękaw przechodzi stopniowo przed płaszcz. Przejście trwa około 0,3 s. Namalowane włókna i przesłaniająca je krawędź poruszają się razem w okolicy jednego barku. Eksport Blendera trwał 0,043 s, a kontrolny render warstw 0,006 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-odgarnianie-mchu-20261130-003528/Dzwonnik-odgarnianie-mchu.blend)

Sprawdzono 12 kierunków na początku zamachu. Pierwsza klatka zachowała pozę i kolejność warstw spoczynku. Kontrola renderera zarejestrowała 6517 przesuniętych pikseli mchu i 1634 piksele pośrednie na odsłanianej krawędzi. Obejrzano początek zamachu w rozgrywce. Zaliczono 1709 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 25,66 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-odgarnianie-mchu-20261130-003528/Dzwonnik-odgarnianie-mchu.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-odgarnianie-mchu-20261130-003528/graphics.txt)

**30.11.2026 — ustawienie przedramienia Dzwonnika przy trafieniu**

Krzywa z Blendera stopniowo ustawia łokieć względem linii od barku do pięści. Łuk dojścia utrzymuje długość widoczną obu części rękawa i kieruje pięść do celu. Przejście do cofnięcia wydłużono o około dwie klatki symulacji i powiązano kierunek obrotu z pozycją ręki w chwili kontaktu. Eksport Blendera trwał 0,040 s, a kontrolne złożenie warstw 0,006 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-ustawienie-przedramienia-20261130-000810/Dzwonnik-ustawienie-przedramienia.blend)

Sprawdzono pozycję trafienia i powrót w 128 kierunkach. Największe zgięcie łokcia przy kontakcie wyniosło 31,3 stopnia, a najkrótszy widoczny odcinek ręki w końcowej fazie ciosu mierzył 15,19 px przy skali testu. Obejrzano cztery ujęcia rozgrywki. Zaliczono 1706 kontroli grafiki i 1006 kontroli cieni. Przechwycenie ujęć trwało 25,14 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-ustawienie-przedramienia-20261130-000810/final/Dzwonnik-ustawienie-przedramienia.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-ustawienie-przedramienia-20261130-000810/final/graphics.txt)

**30.11.2026 — widoczny bark Dzwonnika podczas cofania ręki**

Bark pozostaje na wierzchu płaszcza. Przy nasadzie rękawa zachowano cień kontaktowy, który zmienia jasność materiału. Osobna krzywa Blendera prowadzi łokieć w dół wzdłuż boku i dopiero przy biodrze sprowadza rękę do spoczynku. Powrót zaczyna się od ustalonej pozy po trafieniu. Eksport Blendera trwał 0,042 s, a kontrolne złożenie warstw 0,006 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-powrot-reki-20261129-235301/Dzwonnik-powrot-reki.blend)

Sprawdzono powrót łokcia i nadgarstka w 128 kierunkach. Na ujęciach złożonych przez silnik wszystkie 43 108 sprawdzonych pikseli barku zachowało widoczność nad płaszczem. Obejrzano powrót ręki z czterech stron w rozgrywce. Zaliczono 1704 kontrole grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 25,94 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-powrot-reki-20261129-235301/final/Dzwonnik-powrot-reki.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-powrot-reki-20261129-235301/final/graphics.txt)

**29.11.2026 — stałe mocowanie barku Dzwonnika podczas zamachu**

Nasada prawego rękawa jest przypięta do tego samego punktu płaszcza w spoczynku i przez cały zamach. Łokieć trzyma wysokość zamachu, a krzywa nadgarstka prowadzi dłoń łukiem do trafienia i podczas opuszczania. Krawędź rękawa przy barku miękko przechodzi w pigment płaszcza. Rękaw i pięść zachowują kolejność przed dzwonem. Eksport Blendera trwał 0,040 s, a kontrolne złożenie warstw 0,005 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-bark-staly-20261129-204135/Dzwonnik-bark-staly.blend)

Sprawdzono 3136 prób mocowania oraz 149 308 pikseli łączenia rękawa z płaszczem. Obejrzano uniesienie ręki, trafienie i powrót z trzech stron w rozgrywce. Zaliczono 1701 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 19,89 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-bark-staly-20261129-204135/Dzwonnik-bark-staly.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-bark-staly-20261129-204135/graphics.txt)

**29.11.2026 — całe ramię Dzwonnika przed tułowiem i dzwonem**

Kompozycja 2D Blendera ma dwa kanały. Tułów i dzwon są na kanale 1, a prawe ramię atakujące jest na kanale 2. Gra pobiera priorytet z eksportu Blendera i rysuje rękaw z pięścią w ostatnim przebiegu postaci, podczas unoszenia, trafienia i opuszczania ręki. W projekcie Blendera zapisano 51 klatek referencyjnych z renderera gry na kanał. Eksport trwał 0,046 s, a kontrolny render nakładania warstw 0,007 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-ramie-na-przedzie-20261129-201905/Dzwonnik-ramie-na-przedzie.blend)

W dwunastu kierunkach renderer zachował wszystkie z 248 999 sprawdzonych pikseli ręki na tle płaszcza oraz wszystkie z 64 165 na tle dzwonu. Zweryfikowano trafienie w trzech ujęciach rozgrywki. Zaliczono 1700 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 19,87 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-ramie-na-przedzie-20261129-201905/Dzwonnik-ramie-na-przedzie.webp) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-ramie-na-przedzie-20261129-201905/graphics.txt)

**29.11.2026 — tor łokcia Dzwonnika przy zamachu i opadaniu ręki**

Łokieć prowadzi rękaw po zewnętrznym obrysie płaszcza i omija obręcz dzwonu. Pięść wznosi się nad kaptur i opada po łuku wokół łokcia do punktu trafienia. Eksport krzywych przez MCP Blendera trwał 0,039 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-lokiec-po-boku-20261129-195144/Dzwonnik-lokiec-i-luk.blend)

W dziewięciu kierunkach wszystkie 2025 próbek łokcia ominęły płaszcz i dzwon. Sprawdzono klatki unoszenia ręki, trafienia i powrotu w trzech ujęciach z gry. Zaliczono 1699 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 19,94 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-lokiec-po-boku-20261129-195144/Dzwonnik-lokiec-po-boku.webp) · [Wyniki przechwycenia](C:/AI2D/pipeline/runs/dzwonnik-lokiec-po-boku-20261129-195144/report.json) · [Kontrole grafiki](C:/AI2D/pipeline/runs/dzwonnik-lokiec-po-boku-20261129-195144/graphics.txt)

**29.11.2026 — przedni łuk ciosu Dzwonnika znad głowy**

Niezależne krzywe barku i nadgarstka prowadzą pięść przed obręczą i nad kapturem. Obie części rękawa dzielą tę samą głębokość na łokciu, dzięki czemu sposób przesłaniania przez tułów wynika z ustawienia ręki. Obręcz zachowuje własną maskę. Eksport krzywych przez MCP Blendera trwał 0,039 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-zamach-nad-glowa-20261129-192105/Dzwonnik-zamach-nad-glowa-final.blend)

Zweryfikowano kolejność rysowania rękawa w siedmiu kierunkach, trafienie z trzech stron i klatki z każdego kroku symulacji podczas ciosu. Zaliczono 1697 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 20,14 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-zamach-nad-glowa-20261129-192105/Dzwonnik-zamach-nad-glowa.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-zamach-nad-glowa-20261129-192105/report.json)

**29.11.2026 — tempo i grubość ramienia Dzwonnika**

Czas przygotowania zwykłego ciosu wzrósł z 0,78 s do 1,10 s, a powrót ręki trwa 0,56 s. Krzywa tempa przeznacza około 0,11 s na zejście pięści ze szczytu zamachu do trafienia. Ramię poszerzono o 23%, przedramię o 20%. Cieniowanie przebiega w poprzek rękawa i podkreśla jego obłość. Eksport krzywych przez MCP Blendera trwał 0,035 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-tempo-i-ramie-20261129-190940/Dzwonnik-tempo-i-ramie.blend)

W grze potwierdzono trafienie po 67 krokach symulacji w trzech ujęciach. Zaliczono 1699 kontroli grafiki i 1006 kontroli cieni, w tym ochronę pikseli obręczy i kołnierza. Render i przechwycenie ujęć trwały 11,46 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-tempo-i-ramie-20261129-190940/Dzwonnik-tempo-i-ramie.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-tempo-i-ramie-20261129-190940/report.json)

**29.11.2026 — zamach Dzwonnika wzdłuż prawego boku**

Łokieć i przedramię wznoszą się przy prawym boku płaszcza. Pięść pozostaje nad kapturem podczas skrętu w stronę celu. Kołnierz osłania nasadę rękawa w tej fazie. Wyeksportowano 181 próbek krzywej przez MCP Blendera w 0,036 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-reka-z-boku-20261129-184852/Dzwonnik-zamach-boczny.blend)

Sprawdzono obrys łokcia w pięciu kierunkach, widoczność pięści w ostatniej fazie przygotowania i trafienie bohatera w trzech ujęciach. Zaliczono 1698 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 11,44 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-reka-z-boku-20261129-184852/Dzwonnik-zamach-z-boku.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-reka-z-boku-20261129-184852/report.json)

**29.11.2026 — ramię Dzwonnika i obręcz dzwonu**

Krzywa barku prowadzi łokieć wyżej nad obręczą w profilu. Metal przesłania obie części rękawa w miejscu nałożenia sylwetek. Przezroczystość atlasu dzwonu wyznacza dokładną krawędź przesłaniania. Dzwon pozostaje na uchwycie, a pięść unosi się przed tułowiem. Eksport 61 próbek przez MCP Blendera trwał 0,045 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-ramie-i-dzwon-20261129-182955/Dzwonnik-ramie-i-dzwon.blend)

Sprawdzono 514 pikseli metalu w miejscu nałożenia rękawa i trafienie w trzech ujęciach z gry. Zaliczono 1696 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 11,50 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-ramie-i-dzwon-20261129-182955/Dzwonnik-ramie-i-dzwon.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-ramie-i-dzwon-20261129-182955/report.json)

**29.11.2026 — przedni zamach Dzwonnika znad głowy**

Dzwonnik wysuwa prawy bark i łokieć przed tułów. Zgina przedramię, unosi pięść nad głowę po stronie bohatera, a potem uderza w dół. W widoku pod skosem tor trzyma przedramię obok kaptura i dzwonu. Eksport 61 próbek przez MCP Blendera trwał 0,037 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-zamach-z-przodu-20261129-181526/Dzwonnik-zamach-z-przodu.blend)

Sprawdzono tor ręki, połączenie barku i trafienie w grze z trzech kierunków. Zaliczono 1695 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 11,50 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-zamach-z-przodu-20261129-181526/Dzwonnik-zamach-znad-glowy.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-zamach-z-przodu-20261129-181526/report.json)

**29.11.2026 — zamach Dzwonnika ponad kapturem**

Ręka zaczyna łuk za barkiem. Przedramię unosi się poza obrysem płaszcza, a pięść przechodzi ponad kapturem przed zejściem do ciosu. W ujęciach, w których ręka wypada za głową, kaptur i dzwon przesłaniają rękaw. Przeprojektowano łuk w Blenderze i wyeksportowano 61 próbek przez MCP w 0,052 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-luk-ciecia-20261129-173854/Dzwonnik-zamach-nad-kapturem.blend)

Próba potwierdziła trafienie z trzech kierunków. W teście kompozycji 3701 pikseli kaptura i dzwonu zachowało kolor w miejscu rzutowania rękawa. Zaliczono 1695 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 11,52 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-luk-ciecia-20261129-173854/Dzwonnik-zamach-znad-glowy.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-luk-ciecia-20261129-173854/report.json)

**29.11.2026 — tor ręki Dzwonnika przy zamachu**

Łokieć prowadzi pięść od boku płaszcza do pozycji nad głową. Rękaw i przedramię mają osobne płaszczyzny przesłaniania, więc płaszcz przykrywa nasadę rękawa, a uniesiony łokieć i nadgarstek pozostają czytelne od strony kamery. Eksport krzywych przez MCP Blendera trwał 0,036 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-tor-ramienia-20261129-173100/Dzwonnik-tor-ramienia.blend)

Zaliczono 1693 kontrole grafiki i 1006 kontroli cieni. Sprawdzono kompozycję łokcia i pięści od bliższej strony oraz trafienie bohatera z trzech kierunków. Render i przechwycenie ujęć trwały 10,76 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-tor-ramienia-20261129-173100/Dzwonnik-zamach.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-tor-ramienia-20261129-173100/report.json)

**29.11.2026 — zamach znad głowy Dzwonnika Topieli**

Prawy bark unosi ramię przed tułowiem, łokieć prowadzi przedramię nad głowę, a po krótkim zawieszeniu pięść schodzi do punktu trafienia. Sprawdzenie pozy kontroluje wysokość łokcia i pięści w przygotowaniu oraz zejście ręki w czasie ciosu. Eksport 61 próbek przez MCP Blendera trwał 0,036 s. [Krzywe w Blenderze](C:/AI2D/animations/dzwonnik-cios-znad-glowy-20261129-171811/Dzwonnik-cios-znad-glowy.blend)

W próbie rozgrywki Dzwonnik trafił bohatera. Zaliczono 1691 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 5,42 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-cios-znad-glowy-20261129-171811/Dzwonnik-cios-znad-glowy.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-cios-znad-glowy-20261129-171811/report.json)

**29.11.2026 — doskok Pijawki dennej i cios Dzwonnika Topieli**

Prędkość pełzania spadła z 2,85 do 2,05 jednostki na sekundę. Animacja ataku Pijawki prowadzi segmenty ku przyssawce ogonowej, a po skurczu wysuwa pysk w kierunku gracza. Ruch w świecie następuje w ostatnich 0,13 s przygotowania, a sprawdzenie trafienia uwzględnia pozycję po doskoku.

Zwykły cios Dzwonnika ma osobną krzywą zamachu prawą ręką. Łokieć cofa się, po czym przedramię prostuje się wraz z pochyleniem tułowia. Zasięg zwykłego ciosu wynosi 1,72 jednostki, a pięść schodzi do wysokości górnej części sylwetki bohatera. Silnik odczytuje po 61 próbek obu klipów z Blendera. Eksport trwał 0,037 s. [Krzywe w Blenderze](C:/AI2D/animations/mokradla-ataki-20261129-170322/Mokradla-ataki-kontakt.blend)

W próbie rozgrywki Pijawka stała w miejscu w fazie skurczu i przebyła 0,45 jednostki w ostatniej fazie przygotowania. Obaj przeciwnicy trafili bohatera zwykłym atakiem. Zaliczono 1691 kontroli grafiki i 1006 kontroli cieni. Render i przechwycenie ujęć trwały 5,42 s. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-ataki-20261129-170322/Pijawka-i-Dzwonnik.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-ataki-20261129-170322/report.json)

**29.11.2026 — dolna krawędź naramienników Dzwonnika**

Krawędź warstwy płaszcza przy barku zakrywa szerszy fragment górnego rękawa. Węższe przejście krycia ogranicza widoczność rękawa przez brzeg naramiennika podczas skrętu. Kontrola renderera obejmuje dodatkowo dolną krawędź po obu stronach.

Eksport przez MCP Blendera trwał 0,722 s, a render siedmiu klatek 1,226 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-krawedz-barkow-20261129-155910/Dzwonnik-krawedz-barkow.blend)

W teście złożonej klatki dolna krawędź zachowała kolor płaszcza w 135 punktach prawego i 123 punktach lewego naramiennika. Zaliczono 1689 kontroli grafiki, 1006 kontroli cieni, cichy start Mokradeł i domknięcie pętli. Render i przechwycenie klatek z gry trwały 3,68 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-krawedz-barkow-20261129-155910/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-krawedz-barkow-20261129-155910/report.json)

**29.11.2026 — malowane naramienniki Dzwonnika nad rękawami**

W bliższych profilach malowana część płaszcza przy barku trafia na własną warstwę przed rękawem. Maska jest określona we współrzędnych tekstury tułowia. Podąża wraz z jego siatką i zostawia zaokrągloną krawędź nad rękawem. Test grafiki porównuje piksele obu naramienników z renderem samego płaszcza w miejscach wcześniej przykrywanych przez górę rękawa.

Eksport przez MCP Blendera trwał 0,734 s, a render siedmiu klatek 1,908 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-naramienniki-20261129-155029/Dzwonnik-naramienniki.blend)

Kontrola renderera potwierdziła zgodność 114 punktów prawego naramiennika i 102 punktów lewego z osobnym renderem płaszcza. Zaliczono 1689 kontroli grafiki, 1006 kontroli cieni, cichy start Mokradeł i domknięcie pętli. Render i przechwycenie klatek z gry trwały 3,61 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-naramienniki-20261129-155029/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-naramienniki-20261129-155029/report.json)

**29.11.2026 — ramiona Dzwonnika i neutralny chwyt**

Barki przesuwają się z profilem płaszcza, a prowadzenie obu łokci odnosi się do obrysu tułowia w bieżącej pozie. Oba rękawy korzystają ze wspólnej zasady przechodzenia pod naramiennikiem. Osobne zarysy grzbietu i kciuka z Krity utrzymują dłonie w pozycji pośredniej, z lekko zgiętymi palcami. Wypiek zachowuje oryginalny pigment i obrys rękawów do nadgarstka, a używa 64 widoków dłoni zsynchronizowanych z kierunkiem tułowia.

Wypiek atlasu trwał 0,365 s. Eksport przez MCP Blendera trwał 0,601 s, a render siedmiu klatek 1,302 s. [Warstwy Krity](C:/AI2D/sprites/dzwonnik-neutralne-dlonie-20261129-151953/Dzwonnik-dlonie.kra) · [Projekt Blendera](C:/AI2D/animations/dzwonnik-neutralne-dlonie-20261129-151953/Odbior/Dzwonnik-dlonie-i-ramiona.blend)

W próbie 128 kierunków i 16 faz kroku maksymalny ruch nadgarstka między sąsiednimi kierunkami wyniósł 8,15 piksela logicznego. Każdy z 128 widoków dłoni zachował ciągłość z nadgarstkiem. Wszystkie 1688 kontroli grafiki, 1006 kontroli cieni, domknięcie pętli i cichy start Mokradeł przeszły. Render i przechwycenie klatek z gry trwały 3,59 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-neutralne-dlonie-20261129-151953/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-neutralne-dlonie-20261129-151953/report.json)

**29.11.2026 — połączenie lewego rękawa Dzwonnika przy barku**

Przedramię i ramię dzielą przesłonę w układzie lewego barku. W bliższym profilu widoczna część zaczyna się pod naramiennikiem i biegnie bez przerwy przez łokieć. W dalszym profilu płaszcz przysłania rękaw swoim właściwym obrysem. Uzupełniające się warstwy zachowują krycie źródłowe na krawędzi przesłony. Próba przy stałych fazach kroku mierzy osobno ciągłość rękawa i zasłonięcie dalszego ramienia.

Eksport przez MCP Blendera trwał 0,603 s, a render siedmiu klatek kontrolnych 2,123 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-spojny-rekaw-mcp-20261129-035441/Dzwonnik-spojny-rekaw.blend)

Render i przechwycenie klatek z gry trwały 3,54 s. Zaliczono 1687 kontroli grafiki, 1006 kontroli cieni, domknięcie pętli i cichy start Mokradeł. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-przeslanianie-rekawa-20261129-035228/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-przeslanianie-rekawa-20261129-035228/report.json)

**29.11.2026 — widoczność lewego rękawa Dzwonnika podczas skrętu**

Kolejność warstw ukrywała lewe przedramię w bliższym profilu. W przeciwnym profilu cały rękaw tracił widoczność przez osiem kolejnych klatek chodu. Maska zależna od kierunku odsłania przedramię przed płaszczem po stronie kamery, a w przeciwnym profilu zachowuje zacieniony mankiet w dolnych fałdach. Powierzchnia przy barku pozostaje pod naramiennikiem. Próbkowanie obu profili mierzy widoczność przedramienia i mankietu osobno.

W ośmiu problematycznych klatkach porównanie z poprzednim nagraniem wykazało od 21 do 72 zmienionych pikseli w obszarze mankietu. W bliższym profilu przedramię pozostaje czytelne przez pełny krok. Eksport przez MCP Blendera trwał 0,659 s, a render siedmiu ujęć 2,074 s. [Projekt Blendera](C:/AI2D/animations/dzwonnik-widocznosc-reki-mcp-20261129-034408/Dzwonnik-widocznosc-reki.blend)

Ponowiony test objął fragment mankietu razem z przezroczystymi przerwami między palcami. Zaliczono 1687 kontroli grafiki, 1006 kontroli cieni, domknięcie pętli i cichy start Mokradeł. Render i przechwycenie 166 klatek z gry trwały 3,62 s. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-widoczny-rekaw-20261129-034027/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-widoczny-rekaw-20261129-034027/report.json)

**29.11.2026 — anatomiczny tor lewej ręki Dzwonnika**

Lewy bark wyznacza stronę, po której rękaw wychodzi spod płaszcza. Przy profilu wymach stopniowo maleje. Gdy barki pokrywają się w rzucie kamery, płaszcz na chwilę zasłania lewy rękaw. W próbie 128 kierunków i 32 faz kroku liczba widocznych przypadków po niewłaściwej stronie spadła ze 160 do 0 dla przedramienia i ze 112 do 0 dla mankietu.

Eksport przez MCP Blendera trwał 0,512 s, a render czterech klatek kontrolnych 0,832 s. Render i przechwycenie klatek w grze trwały 3,60 s. Zaliczono 1685 kontroli grafiki, 1006 kontroli cieni, domknięcie pętli i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-lewa-strona-mcp-20261129-033420/Dzwonnik-lewa-strona.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-ciagly-tor-reki-20261129-033206/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-ciagly-tor-reki-20261129-033206/report.json)

**29.11.2026 — tor lewej ręki względem płaszcza Dzwonnika**

Renderer odczytuje krawędź płaszcza z malowanej sylwetki i przenosi ją przez siatkę bieżącej pozy. Lewy łokieć oraz mankiet prowadzą ruch wzdłuż tej krawędzi. Lewy rękaw jest rysowany pod płaszczem, więc w fazie przejścia między stronami sylwetka płaszcza zasłania rękę. W próbie 2048 póz lewego profilu i skosów liczba środków przedramienia trafiających na kryjący płaszcz spadła z 948 do 119. Wszystkie dziewięć wcześniej problematycznych póz przeszło kontrolę przedramienia i mankietu w silniku.

Eksport przez MCP Blendera trwał 0,513 s, a render czterech klatek kontrolnych 0,844 s. Render i przechwycenie klatek z gry zajęły 3,53 s. Zaliczono 1684 kontrole grafiki, 1006 kontroli cieni i domknięcie pętli. [Projekt Blendera](C:/AI2D/animations/dzwonnik-lewa-reka-mcp-20261129-032016/Dzwonnik-lewa-reka.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-lewa-reka-20261129-031509/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-lewa-reka-20261129-031509/report.json)

**29.11.2026 — prowadzenie rękawów Dzwonnika podczas chodu**

Przy powrocie z wymachu łokcie i mankiety łagodnie odchylają się na zewnątrz, zależnie od kierunku tułowia. Barki pozostają w tych samych punktach mocowania, a oba segmenty utrzymują stałą długość. Płaszcz odsłania bliższy rękaw od dołu podczas skrętu. W próbkach ukośnych liczba środków przedramienia wypadających wewnątrz obrysu płaszcza spadła z 947 do 470 na 1792 pozy. W grze sprawdzono chód od przodu, z profilu i w skosach.

Eksport przez MCP Blendera trwał 0,274 s, a render trzech klatek kontrolnych 1,184 s. Render i przechwycenie klatek z gry trwały 3,54 s. Zaliczono 1683 kontrole grafiki, 1006 kontroli cieni, domknięcie pętli i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-rekawy-mcp-20261129-025935/Dzwonnik-rekawy.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-rekawy-20261129-025657/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-rekawy-20261129-025657/report.json)

**29.11.2026 — pięty Dzwonnika w tylnych ujęciach**

Kierunkowy atlas stóp chowa zarys palców pod zaokrągloną piętą podczas obrotu od kamery. Punkt oparcia cienia przesuwa się razem z widoczną częścią stopy. Kontrola tylnych kierunków potwierdziła pełne krycie pięty i przezroczyste miejsce po dawnych palcach. Ujęcia z gry pokazują stopy prosto od tyłu i w obu tylnych skosach. Wypiek atlasu trwał 0,144 s, a eksport projektu przez MCP Blendera 0,211 s. Render trzech klatek kontrolnych zajął 1,049 s.

Render i przechwycenie 166 klatek z gry trwały 3,64 s. Zaliczono 1681 kontroli grafiki i 1006 kontroli cieni. [Projekt Blendera](C:/AI2D/animations/dzwonnik-piety-mcp-20261129-024901/Dzwonnik-piety.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-podeszwy-20261129-024739/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-podeszwy-20261129-024739/report.json)

**29.11.2026 — domknięcie chodu i stabilny cień Dzwonnika**

Pełne okrążenie ma stałą wagę chodu i zawija fazę kroku razem z kierunkiem. Renderer porównał początek z wirtualną klatką domykającą pętlę i potwierdził zgodność piksel w piksel. W grze cień korzysta ze wspólnego oparcia, kiedy stopy mijają się w rzucie kamery. Gdy znów się rozchodzą, wpływ obu stóp powraca płynnie. Przy przejściu między ostatnią a pierwszą klatką zmiana koloru w obszarze cienia spadła z 11,44 do 2,15 jednostki RGB8 w średnim maksimum kanałów.

Render i przechwycenie klatek z gry trwały 3,59 s. Podgląd zawiera 102 klatki chodu bez powtórzonej klatki domknięcia. Zaliczono 1680 kontroli grafiki, 1006 kontroli cieni i cichy start Mokradeł. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-stabilny-cien-20261129-022001/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-stabilny-cien-20261129-022001/report.json)

**29.11.2026 — stopniowe zasłanianie dzwonu podczas skrętu**

Krawędź płaszcza przesuwa się od zawieszenia i korpusu aż za obręcz dzwonu. Wygładzanie obejmuje jedynie linię styku, a odsłonięty metal zachowuje swoje krycie. W sześciu próbach z fazami chodu i zamachu test znalazł co najmniej osiem kolejnych częściowych odsłonięć z obu stron. Nagranie z gry potwierdziło stopniowe zwężanie widocznej obręczy.

Render i przechwycenie 166 klatek z gry trwały 3,58 s. Podgląd zawiera 102 klatki pełnego okrążenia podczas chodu. Zaliczono 1680 kontroli grafiki, 1005 kontroli cieni i cichy start Mokradeł. [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-przeslanianie-20261129-020015/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-przeslanianie-20261129-020015/report.json)

**29.11.2026 — bryła i obrót dzwonu Dzwonnika Topieli**

Dzwon ma wypukły korpus, grubą krawędź, głębsze wnętrze i cień kontaktowy na płaszczu. Silnik interpoluje 24 rzuty kierunkowe i 12 ujęć otworu. Kierunek pochodzi bezpośrednio z obrotu tułowia. Zaczep podąża za płaszczem, a obręcz może wystawać poza jego profil. Próbki kierunkowe sprawdzono przy tym samym otwarciu obręczy oraz w ujęciach chodu i zamachu z gry.

Wypiek 288 komórek trwał 5,30 s. Eksport przez MCP Blendera trwał 0,205 s, a render trzech klatek kontrolnych 0,788 s. Render i przechwycenie 166 klatek z gry trwały 3,55 s. Zaliczono 1679 kontroli grafiki, 1005 kontroli cieni i cichy start Mokradeł. [Warstwy Krity](C:/AI2D/sprites/dzwonnik-bryla-20261129-014716/Dzwon-bryla.kra) · [Projekt Blendera](C:/AI2D/animations/dzwonnik-zaczep-final-20261129-015031/Dzwonnik-zaczep-kierunek.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-obrot-i-bryla-20261129-014627/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-obrot-i-bryla-20261129-014627/report.json)

**29.11.2026 — zawieszenie dzwonu Dzwonnika Topieli**

Zaczep podąża za animowaną siatką płaszcza w każdym kierunku. Dzwon zachowuje sztywną sylwetkę i kołysze się wokół zaczepu zgodnie z kluczami chodu, zamachu i reakcji na trafienie. Podczas obrotu płaszcz stopniowo go zasłania. Kontrole obejmują położenie zawieszenia w 128 kierunkach, ciągłość na granicach kierunków i zamknięcie cyklu chodu.

Eksport przez MCP Blendera trwał 0,153 s, a render trzech klatek kontrolnych 1,183 s. Render i przechwycenie 166 klatek z gry zajęły 3,53 s. Zaliczono 1678 kontroli grafiki, 1005 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-zaczep-20261129-013847/Dzwonnik-zaczep.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/dzwonnik-zawieszenie-20261129-013635/Dzwonnik-Topieli.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-zawieszenie-20261129-013635/report.json)

**29.11.2026 — widoczny cień Pijawki i bestiariusz Mokradeł**

Miękki cień Pijawki wystaje spod sylwetki w kierunku padania światła i podąża za pierścieniami oraz przyssawkami. Porównanie klatek z rozgrywki wykazało co najmniej 366 widocznych pikseli przyciemnionego gruntu w ośmiu kierunkach podczas postoju i pełzania. Pokrycie maski zmieniało się o 0,046% przy przesunięciach mniejszych niż piksel.

Render i przechwycenie 166 klatek z gry trwały 11,87 s. Podgląd obejmuje okrążenie w ruchu, atak i śmierć Ropuchy torfowej, Pijawki dennej, Błędnika trzcinowego i Dzwonnika Topieli. Zaliczono 1678 kontroli grafiki, 1005 kontroli cieni i cichy start Mokradeł. [Podgląd z gry](C:/AI2D/pipeline/runs/bestiariusz-mokradel-20261129-011921/Przeciwnicy-Mokradel.webp) · [Wyniki](C:/AI2D/pipeline/runs/bestiariusz-mokradel-20261129-011921/report.json)

**29.11.2026 — cienie Pijawki dennej i Błędnika trzcinowego**

Ciągły, miękki cień Pijawki podąża za pierścieniami tułowia i przyssawkami. Cień Błędnika płynnie podąża za latarnią, także przy zmianie kierunku. Przy przesunięciach mniejszych niż piksel pokrycie maski cienia zmieniało się o 0,32% dla Pijawki i 0,49% dla Błędnika.

Render i przechwycenie 192 klatek z gry trwały 10,18 s. Zaliczono 1677 kontroli grafiki, 1005 kontroli cieni i cichy start Mokradeł. [Podgląd z gry](C:/AI2D/pipeline/runs/cienie-pijawki-i-blednika-20261129-005856/Cienie-Pijawki-i-Blednika.webp) · [Wyniki](C:/AI2D/pipeline/runs/cienie-pijawki-i-blednika-20261129-005856/report.json)

**29.11.2026 — prowadzenie tyłu Pijawki dennej podczas skrętu**

Pierścienie podążają po łuku wyznaczonym przez niedawne kierunki ruchu przodu. Odległość wzdłuż ciała określa opóźnienie obrotu każdego pierścienia. Podczas wysuwania przodu tylna przyssawka utrzymuje własny punkt oparcia. Podczas podciągania tyłu opiera się przednia. Cień korzysta z tego samego położenia pierścieni i obu przyssawek. W teście skrętu z lewego profilu w kierunek od kamery obrót ogona był rozłożony w czasie, a obie przyssawki utrzymały kontakt z tolerancją 0,004 piksela między próbkami fazy podparcia.

Eksport z Blendera przez MCP trwał 6,84 s, a render pięciu klatek kontrolnych 1,42 s. Przechwycenie 192 klatek z gry trwało 5,64 s. Zaliczono 1677 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/pijawka-tyl-po-sladzie-20261129-004339/Pijawka-chwyt.blend) · [Okrążenie z gry](C:/AI2D/pipeline/runs/pijawka-tyl-po-sladzie-20261129-004339/Pijawka-tyl-po-sladzie.webp) · [Wyniki](C:/AI2D/pipeline/runs/pijawka-tyl-po-sladzie-20261129-004339/report.json)

**29.11.2026 — chwyt przyssawki i cień Pijawki dennej**

Przednia przyssawka utrzymuje punkt oparcia przez pięć ósmych cyklu podczas podciągania tyłu. Obliczenia uwzględniają rzeczywistą skalę modelu i zmianę kierunku w świecie gry. Test skrętu sprawdzał przesunięcie przyssawki z tolerancją 0,004 piksela między próbkami. Silnik interpoluje położenie i obrót 29 sztywnych części między 128 kierunkami i 24 fazami. Wspólny rysunek pierścieni przefiltrowano w skali gry. Cień pod tułowiem i przyssawkami korzysta z ciągłych pozycji i płynnej zmiany siły kontaktu.

Eksport z Blendera przez MCP trwał 6,83 s, a render czterech klatek kontrolnych 1,11 s. Przechwycenie 192 klatek z gry trwało 5,67 s. Zaliczono 1675 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/pijawka-chwyt-i-cien-20261129-001413/Pijawka-chwyt.blend) · [Okrążenie z gry](C:/AI2D/pipeline/runs/pijawka-chwyt-i-cien-20261129-001413/Pijawka-chwyt-w-kolko.webp) · [Wyniki](C:/AI2D/pipeline/runs/pijawka-chwyt-i-cien-20261129-001413/report.json)

**29.11.2026 — model i pełzanie Pijawki dennej**

Obniżono tułów, zwężono tył i ograniczono odsunięcie cienia od sylwetki. Przednia przyssawka wysuwa się, gdy tylna trzyma podłoże. Potem przód przejmuje oparcie, a tył podciąga się za nim. Malowane pierścienie zachowują rozmiary, kiedy wzdłuż grzbietu przechodzi łagodne wygięcie. Wypieczono 512 widoków modelu i 1536 klatek pełzania. W każdej klatce ruchu test potwierdził co najmniej jeden widoczny punkt oparcia.

Render Blendera przez MCP trwał 30,96 s. Przechwycenie 192 klatek w grze zajęło 5,62 s. Zaliczono 1673 kontrole grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Blender](C:/AI2D/animations/pijawka-pelzanie-20261129-000159/Mokradla-chod-1.blend) · [Pełne okrążenie z gry](C:/AI2D/pipeline/runs/pijawka-pelzanie-20261129-000159/Pijawka-pelza-w-kolko.webp) · [Wyniki](C:/AI2D/pipeline/runs/pijawka-pelzanie-20261129-000159/report.json)

**28.11.2026 — podparcie i widoczność tylnych stóp Ropuchy**

Przy lądowaniu cała stopa rzutuje się na płaszczyznę gruntu. W tylnym ujęciu obrys pokazuje piętę, a rysunek palców odsłania się stopniowo przy skręcie. Punkt podparcia sprawdzono w 5376 próbkach. Schowanie palców od tyłu sprawdzono w 1152 próbkach obejmujących wybicie, lot i lądowanie. Scena 270° w Blenderze pokazuje ten sam układ tylnych stóp co renderer gry.

Wypiek w Blenderze przez MCP trwał 5,33 s. Render pięciu klatek kontrolnych trwał 0,85 s. Przechwycenie 492 klatek w grze zajęło 21,84 s. Zaliczono 1672 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Blender](C:/AI2D/animations/ropucha-plaskie-palce-20261128-234153/Ropucha-tylne-lapy.blend) · [Pełne okrążenie z gry](C:/AI2D/pipeline/runs/ropucha-plaskie-palce-20261128-234153/Ropucha-w-kolko.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-plaskie-palce-20261128-234153/report.json)

**28.11.2026 — kierunek palców tylnych łap Ropuchy**

Przy skoku od kamery palce tylnych stóp wskazują ukośnie do przodu. W pełnym podparciu i tylnych ujęciach kąt względem kierunku ruchu wynosi 25–26°. Płaszczyznę podparcia i położenie punktu oparcia sprawdzono w 5376 próbkach dla 128 kierunków. Porównano tylne ujęcia klatka po klatce oraz zmianę kierunku w jednym okrążeniu z gry.

Wypiek w Blenderze przez MCP trwał 5,12 s. Render pięciu kontrolnych klatek Blendera trwał 0,85 s. Przechwycenie 492 klatek w grze zajęło 21,78 s. Zaliczono 1671 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Blender](C:/AI2D/animations/ropucha-ulozenie-palcow-20261128-233240/Ropucha-tylne-lapy.blend) · [Pełne okrążenie z gry](C:/AI2D/pipeline/runs/ropucha-ulozenie-palcow-20261128-233240/Ropucha-w-kolko.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-ulozenie-palcow-20261128-233240/report.json)

**28.11.2026 — tylne łapy Ropuchy w widoku od tyłu**

Kostki rozchodzą się na boki podczas lądowania i wybicia. Podeszwy opierają się płasko, a palce wychodzą poza obrys podudzi. Przy skoku prosto od kamery środkowy palec wystaje poza środek kolana o co najmniej 4,12 piksela w skali zasobu. Sprawdzono 5376 próbek pełnego podparcia w 128 kierunkach. Klatki z renderera gry porównano podczas skoku od kamery i przy zmianie kierunku.

Wypiek w Blenderze przez MCP trwał 5,20 s. Render pięciu kontrolnych klatek Blendera trwał 1,04 s. Przechwycenie 492 klatek w grze zajęło 21,63 s. Zaliczono 1671 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Blender](C:/AI2D/animations/ropucha-oparcie-tylnych-lap-20261128-231625/Ropucha-tylne-lapy.blend) · [Skok z gry](C:/AI2D/pipeline/runs/ropucha-oparcie-tylnych-lap-20261128-231625/Ropucha-od-tylu.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-oparcie-tylnych-lap-20261128-231625/report.json)

**28.11.2026 — podparcie tylnych łap Ropuchy od kamery**

Grzbiet tylnej łapy pochodzi z malowanego widoku od tyłu pod skosem. Łapy obracają się w płaszczyźnie podłoża, a podczas podparcia punkt pod palcami kompensuje przesunięcie ropuchy. Ujęcia z tyłu mają szerszy rozstaw palców. Sprawdzono 5376 próbek pełnego podparcia w 128 kierunkach. Długości uda i podudzia podczas wybicia, lotu i lądowania wynoszą 18 i 21 pikseli w skali zasobu. W rendererze gry porównano ruch prosto od kamery i skręt pod skosem.

Wypiek przez MCP Blendera trwał 4,97 s. Render pięciu klatek kontrolnych zajął 1,11 s. Przechwycenie 492 klatek z gry trwało 21,58 s. Zaliczono 1671 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Krita](C:/AI2D/sprites/ropucha-tylne-podparcie-20261128-225045/Ropucha-tylne-grzbiety.kra) · [Blender](C:/AI2D/animations/ropucha-tylne-podparcie-20261128-225045/Ropucha-tylne-podparcie.blend) · [Skok od kamery](C:/AI2D/pipeline/runs/ropucha-tylne-podparcie-20261128-225045/Ropucha-od-kamery.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-tylne-podparcie-20261128-225045/report.json)

**28.11.2026 — przednie łapy Ropuchy w widoku do kamery i w lewo**

Rysunek grzbietu łapy pochodzi z przedniego widoku malowanej Ropuchy. Podczas podparcia renderer rzutuje go w płaszczyźnie ziemi. Palce lewej i prawej nogi zachowują swoją stronę w całym obrocie. Do kamery obie łapy rozstawiają palce. W lewym profilu wskazują kierunek ruchu. Punkt podparcia pod środkowym palcem sprawdzono w 3840 próbkach ze 128 kierunków. Oceniono oddzielne ujęcia ruchu do kamery i w lewo z renderera gry.

Wypiek przez MCP Blendera trwał 4,88 s. Render pięciu klatek kontrolnych zajął 0,84 s. Przechwycenie 432 klatek z gry trwało 19,16 s. Zaliczono 1670 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Krita](C:/AI2D/sprites/ropucha-kierunkowe-lapy-20261128-215420/Ropucha-lapy-kierunkowe.kra) · [Blender](C:/AI2D/animations/ropucha-kierunkowe-lapy-20261128-215420/Ropucha-kierunkowe-lapy.blend) · [Podgląd z gry](C:/AI2D/pipeline/runs/ropucha-kierunkowe-lapy-20261128-215420/Ropucha-przod-i-lewo.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-kierunkowe-lapy-20261128-215420/report.json)

**28.11.2026 — podparcie przednich łap Ropuchy**

Przy lądowaniu każda przednia łapa ustawia palce na zewnątrz i opiera podeszwę w rzucie podłoża. Długości ramienia i przedramienia pozostają stałe także podczas ugięcia po kontakcie. W 128 kierunkach sprawdzono 3840 próbek pełnego podparcia. Klatki z boku przechwycono podczas przesunięcia ropuchy po ziemi o 60 pikseli na cykl. Porównano także widoki od przodu i pod skosem.

Wypiek przez MCP Blendera trwał 4,77 s. Render pięciu klatek kontrolnych zajął 0,84 s. Przechwycenie 372 klatek z gry trwało 16,68 s. Zaliczono 1669 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-podparcie-20261128-213715/Ropucha-podparcie.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-podparcie-20261128-213715/Ropucha-podparcie.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-podparcie-20261128-213715/report.json)

**28.11.2026 — dalsze zwolnienie skoku Ropuchy**

Cykl odpowiada 60 pikselom ruchu po podłożu. Przy tej samej prędkości poruszania się animacja wykonuje o 20% mniej skoków w jednostce czasu, a pojedynczy skok trwa o 25% dłużej. Porównanie 60 ujęć bocznych potwierdziło zgodność póz w tych samych fazach. Zakodowany podgląd jednego skoku z boku trwa 1275 ms.

Zapis tempa przez MCP Blendera trwał 0,26 s. Render pięciu klatek kontrolnych zajął 0,83 s. Przechwycenie 372 klatek z gry trwało 16,70 s. Zaliczono 1668 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-wolniejsze-tempo-20261128-202438/Ropucha-wolniejsze-tempo.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-wolniejsze-tempo-20261128-202438/Ropucha-wolniejsze-tempo.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-wolniejsze-tempo-20261128-202438/report.json)

**28.11.2026 — wolniejszy i płynniejszy skok Ropuchy**

Cykl przypada na 48 zamiast 43 pikseli ruchu po podłożu. Przy tej samej prędkości trwa o 11,6% dłużej. Przednie nogi korzystają z 64 próbek cyklicznej krzywej, a łokcie łagodnie dochodzą do pełnego wyprostu. Porównanie 128 kierunków i 128 faz potwierdziło mniejsze zmiany tempa obrotu stawów. W obu widokach bocznych nadgarstek przemieszcza się o co najmniej 23,81 piksela w skali zasobu od podciągnięcia do wyprostu.

Wypiek przez MCP Blendera trwał 4,69 s. Render pięciu klatek kontrolnych zajął 0,85 s. Przechwycenie 372 klatek z gry trwało 16,62 s. Zaliczono 1668 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-plynniejszy-skok-20261128-201320/Ropucha-plynniejszy-skok.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-plynniejszy-skok-20261128-201320/Ropucha-plynniejszy-skok.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-plynniejszy-skok-20261128-201320/report.json)

**28.11.2026 — wyraźniejsza praca przednich łap Ropuchy**

Łapy mocniej składają się po wybiciu, sięgają do przodu wcześniej i dłużej pozostają wyprostowane przed lądowaniem. Barki prowadzą ruch, a bliższa noga stopniowo wychodzi przed tułów w miarę obrotu. Zmierzono co najmniej 25,85 piksela ruchu nadgarstka między podciągnięciem łapy a wyprostem w obu widokach bocznych w skali zasobu. Porównano klatki z gry z boku i z przodu.

Wypiek przez MCP Blendera trwał 4,76 s. Render pięciu ujęć kontrolnych zajął 0,73 s. Przechwycenie 372 klatek z gry trwało 16,51 s. Zaliczono 1667 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-wyrazne-przednie-lapy-20261128-195459/Ropucha-wyrazne-przednie-lapy.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-wyrazne-przednie-lapy-20261128-195459/Ropucha-wyrazne-przednie-lapy.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-wyrazne-przednie-lapy-20261128-195459/report.json)

**28.11.2026 — wybicie i lądowanie Ropuchy**

Przednie nogi składają się z osobno animowanych, płaskich części połączonych w barku, łokciu i nadgarstku. Ropucha podciąga łapy w locie, wysuwa je przed siebie i ugina łokcie przy kontakcie. W 128 kierunkach sprawdzono 64 fazy na skok, stałe długości ramienia i przedramienia, zakładki w stawach, zwrot palców i fazę podparcia. Porównano klatki z przodu, z boku i z tyłu w rendererze gry. [Nagrania i analiza kinematyki ropuch](https://pubmed.ncbi.nlm.nih.gov/26254325/)

Wypiek przez MCP Blendera trwał 4,78 s. Render czterech ujęć kontrolnych zajął 0,83 s. Przechwycenie 372 klatek z gry trwało 16,59 s. Zaliczono 1666 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Krita](C:/AI2D/sprites/ropucha-lapy-ladowanie-20261128-193845/Ropucha-przednie-nogi.kra) · [Blender](C:/AI2D/animations/ropucha-lapy-ladowanie-20261128-193845/Ropucha-lapy-ladowanie.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-lapy-ladowanie-20261128-193845/Ropucha-lapy-ladowanie.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-lapy-ladowanie-20261128-193845/report.json)

**28.11.2026 — praca przednich łap Ropuchy**

Przednie łapy mają własne fazy wybicia i lądowania. Palce podwijają się z przedramionami w locie i kierują się ku ziemi przy podparciu. W 128 kierunkach i 64 próbkach na skok największe wychylenie palców względem nadgarstka spadło z 75,6° do 66,3°. Przy lądowaniu największe odchylenie od kąta spoczynkowego spadło z 34,9° do 28,6°. Sprawdzono sylwetki z przodu i z boku w scenie Mokradeł.

Wypiek przez MCP Blendera trwał 4,63 s. Render czterech ujęć kontrolnych zajął 0,81 s. Przechwycenie 372 klatek z gry trwało 16,51 s. Zaliczono 1664 kontrole grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-praca-przednich-lap-20261128-192643/Ropucha-praca-przednich-lap.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-praca-przednich-lap-20261128-192643/Ropucha-praca-przednich-lap.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-praca-przednich-lap-20261128-192643/report.json)

**28.11.2026 — ustawienie tylnych stóp Ropuchy**

W skoku stopy płynniej podążają za podudziami i ustawiają palce ku podłożu przy dostawianiu łap. Każda tylna noga korzysta z własnej krzywej i zachowuje długości odcinków. W próbie 128 kierunków i 64 faz na cykl największa zmiana kąta między kolejnymi próbkami fazy spadła z 24,5° do 13,7°. Porównano ujęcia z przodu, z boku i z tyłu.

Wypiek przez MCP Blendera trwał 4,31 s. Render czterech ujęć kontrolnych zajął 0,73 s. Przechwycenie 372 klatek z gry trwało 16,54 s. Zaliczono 1663 kontrole grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-ustawienie-stop-20261128-181520/Ropucha-ustawienie-stop.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-ustawienie-stop-20261128-181520/Ropucha-ustawienie-stop.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-ustawienie-stop-20261128-181520/report.json)

**28.11.2026 — niezależne tylne nogi Ropuchy**

Udo, podudzie i stopa obracają się jako osobne części 2D. Lewa i prawa noga odtwarzają własny tor, a każda para połączonych stawów zachowuje długość 18 i 21 pikseli. Wydzielony tułów zawiera przednie łapy. Ten sam układ tylnych stawów trafia do obrazu, cienia i wykrywania kursora. Próba objęła 8192 ustawienia nóg w 128 kierunkach oraz klatki pośrednie. [Warstwy Krity](C:/AI2D/sprites/ropucha-osobne-nogi-20261128-174928/Ropucha-tylne-nogi.kra) · [Projekt Blendera](C:/AI2D/animations/ropucha-osobne-nogi-20261128-174928/Ropucha-osobne-nogi.blend)

Wypiek przez MCP Blendera trwał 4,25 s. Cztery ujęcia kontrolne renderowały się przez 1,26 s. Przechwycenie 372 klatek z gry zajęło 16,56 s. Zaliczono 1662 kontrole grafiki i 1001 kontroli cieni. [Skok w grze](C:/AI2D/pipeline/runs/ropucha-osobne-nogi-20261128-174928/Ropucha-osobne-nogi.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-osobne-nogi-20261128-174928/report.json)

**28.11.2026 — przednie łapy Ropuchy w skoku i przy lądowaniu**

Nadgarstki podwijają łapy w locie, otwierają je przed kontaktem i odciążają pod koniec podparcia. Przy lądowaniu łapy rozstawiają się i przyjmują ciężar na uginających się łokciach. W widokach bocznych obrót łapy wzrósł o około 9,6°, a ugięcie łokcia pod obciążeniem o 11,7–12,8°. Sprawdzono tor podparcia, wymiary tułowia i ciągłość 128 kierunków.

Wypiek przez MCP Blendera trwał 4,54 s. Przechwycenie 372 klatek z gry zajęło 16,65 s. Zaliczono 1660 kontroli grafiki i 1001 kontroli cieni. [Projekt Blendera](C:/AI2D/animations/ropucha-przednie-lapy-20261128-012009/Ropucha-przednie-lapy.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-przednie-lapy-20261128-012009/Ropucha-przednie-lapy.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-przednie-lapy-20261128-012009/report.json)

**28.11.2026 — pełniejsze wybicie Ropuchy**

Tylne nogi pozostają rozprostowane tuż po wybiciu i podciągają się przed lądowaniem. Przednie sięgają do przodu pod koniec lotu. W sześciu ujęciach bocznych i skośnych rzut wyprostu zyskał średnio 9,6 piksela z tyłu i 4,3 piksela z przodu. Sprawdzono ciągłość 128 kierunków i stabilność trójkątów siatki. [Referencja z nagrań szybkoklatkowych](https://onlinelibrary.wiley.com/doi/full/10.1002/ece3.7589)

Wypiek przez MCP Blendera trwał 4,49 s. Przechwycenie 372 klatek z gry zajęło 16,58 s. Zaliczono 1660 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-zabi-skok-20261128-011024/Ropucha-zabi-skok.blend) · [Skok w grze](C:/AI2D/pipeline/runs/ropucha-zabi-skok-20261128-011024/Ropucha-zabi-skok.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-zabi-skok-20261128-011024/report.json)

**28.11.2026 — wyraźniejszy wyprost nóg Ropuchy**

Tylne nogi prostują się przy wybiciu, a przednie wysuwają się przed przyjęciem ciężaru. W testowanych ujęciach z boku i pod skosem kąt stawu wzrósł średnio o 7,5° z tyłu i 4,3° z przodu. Wszystkie 128 kierunków przeszło kontrolę siatki, tułowia i płaszczyzny cienia.

Wypiek przez MCP Blendera trwał 4,23 s. Przechwycenie 372 klatek z gry zajęło 16,56 s. Zaliczono 1660 kontroli grafiki i 1001 kontroli cieni. [Projekt Blendera](C:/AI2D/animations/ropucha-wyprost-nog-20261128-010330/Ropucha-wyprost-nog.blend) · [Skoki w grze](C:/AI2D/pipeline/runs/ropucha-wyprost-nog-20261128-010330/Ropucha-wyprost-nog.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-wyprost-nog-20261128-010330/report.json)

**28.11.2026 — szybsze i bardziej sprężyste skoki Ropuchy**

Dystans jednego cyklu skrócono z 57 do 43 pikseli w rzucie na płaszczyznę gruntu. Po krótkim przysiadzie tułów podnosi przód przy wybiciu i pochyla się przy lądowaniu. Osobne tory łap prowadzą przednie podparcie i późniejsze dostawienie tylnych łap. Wypiek sprawdza geometrię tułowia oraz stabilność siatki we wszystkich 128 kierunkach.

Wypiek przez MCP Blendera trwał 3,64 s. Przechwycenie 372 klatek z gry zajęło 16,71 s. Zaliczono 1660 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-zwinniejsze-skoki-20261128-005610/Ropucha-zwinniejsze-skoki.blend) · [Skoki w grze](C:/AI2D/pipeline/runs/ropucha-zwinniejsze-skoki-20261128-005610/Ropucha-zwinniejsze-skoki.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-zwinniejsze-skoki-20261128-005610/report.json)

**28.11.2026 — skoki Ropuchy torfowej**

Ropucha ugina nogi, wybija się obiema tylnymi łapami i ląduje najpierw na przednich. W szczycie lotu tułów podnosi się o 19 pikseli w skali arkusza. Punkty rzutu cienia pozostają na płaszczyźnie gruntu. Zweryfikowano wszystkie 128 kierunków, pętlę skoku i stabilność siatki, a klatki z gry porównano z poprzednim chodem.

Wypiek przez MCP Blendera zajął 3,54 s. Przechwycenie 372 klatek z gry trwało 16,55 s. Zaliczone zostały 1660 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/ropucha-skoki-20261128-004359/Ropucha-skoki.blend) · [Skoki w grze](C:/AI2D/pipeline/runs/ropucha-skoki-20261128-004359/Ropucha-skoki.webp) · [Wyniki](C:/AI2D/pipeline/runs/ropucha-skoki-20261128-004359/report.json)

**28.11.2026 — wypukły dzwon Dzwonnika Topieli**

Malowany brąz ma wypukły korpus, grubą obręcz, zacienione wnętrze i widoczne serce dzwonu. Przy przechyle silnik dobiera jeden z 32 rzutów otworu. Atlas odtworzono z materiału źródłowego Dzwonnika i refleksu z Krity. Kontrola sprawdziła wspólne zawieszenie, marginesy komórek oraz zmianę powierzchni widocznego wnętrza.

Render dwóch ujęć kontrolnych w Blenderze trwał 0,37 s. Przechwycenie 372 klatek z gry zajęło 16,62 s. Zaliczone zostały 1660 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Krity](C:/AI2D/sprites/dzwonnik-dzwon-20261128-002226/Dzwon-Dzwonnika.kra) · [Projekt Blendera](C:/AI2D/animations/dzwonnik-dzwon-20261128-002226/Dzwon-Dzwonnika.blend) · [Chód i zamach w grze](C:/AI2D/pipeline/runs/dzwonnik-dzwon-20261128-002226/Dzwon-Dzwonnika.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-dzwon-20261128-002226/report.json)

**28.11.2026 — neutralny obrót przedramion Dzwonnika**

Tekstura i obrys przedramienia korzystają ze wspólnego rzutu od zakładki na łokciu do palców. Dzięki temu wymach i zgięcie łokcia zachowują neutralne ułożenie dłoni. Sprawdzono 128 ujęć atlasu obu rąk oraz osobno pełny krok i zmianę kierunku w grze.

Eksport Blendera przez MCP trwał 4,28 s. Przechwycenie 372 klatek z gry trwało 16,72 s. Zaliczono 1659 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-przedramiona-20261128-001722/Dzwonnik-bez-skretu-przedramion.blend) · [Chód w grze](C:/AI2D/pipeline/runs/dzwonnik-przedramiona-20261128-001722/Dzwonnik-bez-skretu-przedramion.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-przedramiona-20261128-001722/report.json)

**28.11.2026 — neutralne ustawienie dłoni Dzwonnika**

Dłonie są ustawione wnętrzem lekko ku tułowiowi i pokazują węższą stronę od przodu i od tyłu. Zmiana zaczyna się przy nadgarstku i zachowuje kierunkową pracę palców. Sprawdzono 64 widoki. W każdym porównano piksele przed nadgarstkiem i sprawdzono zasięg dłoni w profilu.

Eksport Blendera przez MCP trwał 4,26 s, a przechwycenie 372 klatek z gry 16,65 s. Zaliczono 1659 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-neutralne-dlonie-20261128-010828/Dzwonnik-neutralne-dlonie.blend) · [Chód i skręt](C:/AI2D/pipeline/runs/dzwonnik-neutralne-dlonie-20261128-010828/Dzwonnik-neutralne-dlonie.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-neutralne-dlonie-20261128-010828/report.json)

**28.11.2026 — kierunkowe rękawy i stopy Dzwonnika**

Wypieczono po 64 kierunki dla rękawów i stóp. Widok kończyn wyznacza kąt używany przez tułów. Palce stóp obracają się w rzucie podłoża wokół kostki, a wolne końce rękawów zmieniają ustawienie i odsłaniają bok lub tył materiału. Cień i wskazanie kursorem korzystają z tych samych wycinków atlasu. Kontrola wszystkich kierunków potwierdziła zakładkę przy barkach, łokciach i kostkach. W obrazie gry sprawdzono też ustawienie palców w czterech podstawowych kierunkach.

Eksport Blendera przez MCP trwał 4,45 s, a przechwycenie 372 klatek w grze 16,49 s. Zaliczono 1659 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-obrot-konczyn-20261128-005759/Dzwonnik-obrot-konczyn.blend) · [Zmiana kierunku podczas chodu](C:/AI2D/pipeline/runs/dzwonnik-obrot-konczyn-20261128-005759/Dzwonnik-obrot-konczyn.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-obrot-konczyn-20261128-005759/report.json)

**28.11.2026 — przenoszenie ciężaru i naturalniejszy chód Dzwonnika**

Dwa niezależne tory prowadzą stopy i kolana. Faza podparcia zajmuje 60% cyklu. Podparta stopa cofa się zgodnie z drogą postaci, a druga ugina kolano, przetacza się z palców i wraca piętą na podłoże. Kroki uwzględniają kierunek ruchu podczas skrętu. Ramiona pracują w przeciwnym rytmie do nóg, a tułów lekko kołysze się z przenoszeniem ciężaru. Przechwycone ujęcia pokazują pełny cykl w ruchu i krok przy stałym kierunku.

Wypiek póz przez MCP Blendera trwał 4,36 s. Przechwycenie 372 klatek z gry zajęło 16,69 s. Zaliczono 1658 kontroli grafiki i 1001 kontroli cieni. Test w silniku potwierdził ciągłe podparcie, zgodność kroku z przebytą drogą i połączenie podudzia ze stopą. [Projekt Blendera](C:/AI2D/animations/dzwonnik-naturalny-chod-20261128-003313/Dzwonnik-naturalny-chod.blend) · [Chód w grze](C:/AI2D/pipeline/runs/dzwonnik-naturalny-chod-20261128-003313/Dzwonnik-naturalny-chod.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-naturalny-chod-20261128-003313/report.json)

**28.11.2026 — ostrzejsze materiały Dzwonnika**

Kolor płaszcza i kory wypieczono ponownie bezpośrednio z większych arkuszy źródłowych. Podczas obrotu materiał jest próbkowany z dwukrotną gęstością i sprowadzany do rozdzielczości gry. W Kricie dopracowano włókna kory i refleksy brązu. W próbie wnętrza tekstur lokalny kontrast detali wzrósł o 41% na płaszczu, 40% na rękawach i 35% na dzwonie. Sprawdzono zgodność masek alfa w 512 widokach i zgodność indeksu atlasu.

Wypiek tekstur trwał 21,09 s. Przechwycenie 372 klatek z gry trwało 16,78 s. Zaliczono 1656 kontroli grafiki i 1001 kontroli cieni. [Projekt Krity](C:/AI2D/sprites/dzwonnik-tekstury-20261128-002018/Dzwonnik-tekstury.kra) · [Porównanie w skali gry](C:/AI2D/pipeline/runs/dzwonnik-tekstury-20261128-002018/Dzwonnik-tekstury-porownanie.png) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-tekstury-20261128-002018/report.json)

**28.11.2026 — czytelna praca rąk Dzwonnika**

Płaszcz zwęża się poniżej barków, dzięki czemu łokcie i przedramiona mają prześwit w obrysie sylwetki. Ręce poruszają się z przesunięciem o pół kroku. Łokieć zgina się mocniej podczas wymachu do przodu. Uwypuklenie ciepłych włókien i wąski cień krawędzi rozdzielają rękawy od płaszcza także tam, gdzie zasłaniają część tułowia. Próba w obrazie źródłowym wykazała prześwit o szerokości co najmniej trzech pikseli w 28 z 32 próbek od przodu i od tyłu. Wcześniejsza wersja miała zero takich próbek.

Eksport póz przez MCP Blendera trwał 4,18 s. Przechwycenie 372 klatek z gry zajęło 16,40 s. Zaliczono 1656 kontroli grafiki i 1001 kontroli cieni. Kontrole w silniku objęły prześwit w chodzie, kontakt z płaszczem na obu barkach, stałą długość ramion i pozycję po upadku. [Projekt Blendera](C:/AI2D/animations/dzwonnik-czytelne-rece-20261128-001028/Dzwonnik-czytelne-rece.blend) · [Chód i zamach w grze](C:/AI2D/pipeline/runs/dzwonnik-czytelne-rece-20261128-001028/Dzwonnik-czytelne-rece.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-czytelne-rece-20261128-001028/report.json)

**27.11.2026 — osadzenie barków Dzwonnika pod płaszczem**

Położenie barków wyznacza obrys płaszcza w każdym z 512 kierunków. W próbie 1024 punktów zaczepienia poprzednie położenia dawały 111 przypadków niepełnego krycia wokół barku. Po korekcie płaszcz pokrył wszystkie próby. Nasady rękawów mają zapas materiału i pozostają za płaszczem. Bliższe przedramię stopniowo wychodzi przed dolną część płaszcza wraz ze skrętem. Zmniejszono zamach podczas chodu.

Blender przez MCP wyeksportował pozy w 4,22 s. Przechwycenie 372 klatek z gry trwało 16,46 s. Zaliczono 1655 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. Próba 32 768 poz rąk sprawdziła zakładkę przy barkach, połączenie łokci, długość segmentów i ułożenie mankietów po upadku. [Projekt Blendera](C:/AI2D/animations/dzwonnik-barki-plaszcz-20261127-235243/Dzwonnik-barki-plaszcz.blend) · [Chód i zamach w grze](C:/AI2D/pipeline/runs/dzwonnik-barki-plaszcz-20261127-235243/Dzwonnik-barki-plaszcz.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-barki-plaszcz-20261127-235243/report.json)

**27.11.2026 — rękawy Dzwonnika o stałej długości**

W poprzedniej siatce największe wydłużenie między punktami kontrolnymi rękawa wyniosło 22,8%. Osobne ramię i przedramię obracają się teraz wokół barku i wspólnego łokcia. Przedramię jest podpięte do ramienia w Blenderze. W silniku obie warstwy mają wspólne punkty zaczepienia z płaszczem i działają tak samo w cieniu oraz przy wskazywaniu kursorem. Sprawdzono 32 768 poz rąk w czterech akcjach. Kontrola objęła stałą długość części, ciągłość krycia łokcia i ustawienie mankietów po upadku.

Przygotowanie 512 klatek kierunkowych zajęło 9,40 s. Eksport póz przez MCP Blendera trwał 4,40 s, a przechwycenie 372 klatek z gry 16,38 s. Zaliczono 1654 kontrole grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Blender](C:/AI2D/animations/dzwonnik-stale-dlugosci-20261127-233148/Dzwonnik-stale-dlugosci.blend) · [Chód i zamach w grze](C:/AI2D/pipeline/runs/dzwonnik-stale-dlugosci-20261127-233148/Dzwonnik-stale-dlugosci.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-stale-dlugosci-20261127-233148/report.json)

**27.11.2026 — wspólne punkty zaczepienia dla skrętu i kroku Ropuchy i Dzwonnika**

Układ części oparto na płaskim rigu Szakala wydmowego. W Ropusze projekcja tekstury i obrysu korzysta z tego samego przekroju korpusu. Blender prowadzi fazy czterech łap według punktów stosowanych przy składaniu rysunków. Dzwonnik korzysta z zamkniętego obrysu płaszcza i osobnych rękawów, których ruch zaczyna się w barkach i zgina przy łokciach. W 512 kierunkach skoki szerokości bocznego obrysu na wysokości rękawów spadły o 59%. W przechwyconej próbie skrętu średni skok jasności obrazu spadł o około 1% u Ropuchy i wzrósł o 0,4% w obszarze rękawów Dzwonnika.

Klatki kierunkowe przygotowano w 20,47 s, a eksport póz w Blenderze przez MCP trwał 8,96 s. Przechwycenie 372 klatek z renderera gry trwało 16,47 s. Zaliczono 1651 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-stawy-20261127-231815/Mokradla-stawy.blend) · [Chód w grze](C:/AI2D/pipeline/runs/mokradla-stawy-20261127-231815/Mokradla-stawy.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-stawy-20261127-231815/report.json)

**27.11.2026 — obrót Ropuchy i rękawów Dzwonnika z osobnych części 2D**

Ropucha ma korpus o stałej wysokości i cztery łapy osadzone względem niego. W teście 512 kierunków skoki szerokości obrysu korpusu spadły o 73%. Dzwonnik ma dwa osobne rękawy osadzone w barkach. Pomiar bocznego obrysu na wysokości rękawów poprawił się o około 1%. W obu przypadkach zweryfikowano geometrię 6144 poz.

Eksport w Blenderze przez MCP trwał 8,45 s. Przechwycenie 372 klatek z renderera gry trwało 16,18 s. Zaliczono 1651 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-czesci-2d-20261127-023415/Mokradla-czesci-2d.blend) · [Chód i skręt w grze](C:/AI2D/pipeline/runs/mokradla-czesci-2d-20261127-023415/Mokradla-czesci-2d.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-czesci-2d-20261127-023415/report.json)

**27.11.2026 — zgodny skręt dzwonu i stabilniejszy tułów Ropuchy**

Ruch dzwonu jest rzutowany względem przodu i boku Dzwonnika. Krawędź zasłaniania ma stałe położenie w układzie płaszcza. Test porównuje to samo wychylenie z przodu i z profilu. Ropucha korzysta z zamkniętej krzywej środka i szerokości przekroju tułowia. W kontroli 512 kierunków skoki szerokości spadły o około 47%. Pole całej sylwetki zmieniło się od −5,1% do +6,0% względem poprzednich klatek. Kontrola geometrii objęła 6144 pozy sztywnego tułowia.

Eksport w Blenderze przez MCP trwał 8,31 s, a przechwycenie 372 klatek z ukrytego renderera bez dźwięku 16,18 s. Zaliczono 1651 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-zgodny-skret-20261127-022557/Mokradla-zgodny-skret.blend) · [Chód i obrót przy zatrzymanym kroku](C:/AI2D/pipeline/runs/mokradla-zgodny-skret-20261127-022557/Mokradla-zgodny-skret.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-zgodny-skret-20261127-022557/report.json)

**27.11.2026 — barki, łokcie i przesunięcie dzwonu Dzwonnika**

Ramię i przedramię mają własne osie obrotu. Przedramię śledzi łokieć przeniesiony razem z ramieniem. W dwóch półkrokach na wprost punkt na rękawie przesuwa się o 11,64 piksela, a test zachowuje szerokość i wysokość klatki. Wygładzenie krzywej obrysu rękawów zmniejszyło skoki podczas skrętu o około 20%. W próbie ze stałym kierunkiem dzwon przesuwa się przy kroku w bok i w pionie. Osobny tor prowadzi go w bok i wyżej podczas zamachu.

Eksport w Blenderze przez MCP trwał 8,12 s, a przechwycenie 372 klatek z ukrytego renderera bez dźwięku 16,31 s. Zaliczono 1650 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/dzwonnik-barki-i-dzwon-20261127-020454/Dzwonnik-barki-i-dzwon-final.blend) · [Krok i zamach w grze](C:/AI2D/pipeline/runs/dzwonnik-barki-i-dzwon-20261127-020454/Dzwonnik-krok-i-zamach.webp) · [Wyniki](C:/AI2D/pipeline/runs/dzwonnik-barki-i-dzwon-20261127-020454/report.json)

**27.11.2026 — sztywny tułów i osobny ruch dzwonu**

Rig obu przeciwników prowadzi środek tułowia jako sztywną część, a odkształcenie kończyn wygasa w stawach. Eksport sprawdził stałe wymiary tułowia w 12 288 pozach chodu, ataku i reakcji na trafienie. Dopasowanie obrysu do zamkniętej krzywej skrętu zmniejszyło skoki jego szerokości o około 30% u Ropuchy i 51% u Dzwonnika. Dzwon ma osobną teksturę. W silniku kołysze się wokół zawieszenia w rytm kroku, unosi w zamachu i chowa za płaszczem. Kontrole geometrii i ruchu dzwonu są częścią eksportu i testów gry.

Eksport w Blenderze przez MCP trwał 7,46 s, a przechwycenie 372 klatek z ukrytego renderera gry bez dźwięku 16,40 s. Zaliczono 1649 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-sztywny-rig-20261127-015006/Mokradla-sztywny-rig.blend) · [Chód i atak w grze](C:/AI2D/pipeline/runs/mokradla-sztywny-rig-20261127-015006/Mokradla-krok-i-dzwon.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-sztywny-rig-20261127-015006/report.json)

**27.11.2026 — przestrzenny dzwon i dopasowanie tekstury przy skręcie**

Zasięg tekstury korpusu dopasowano do lewej i prawej krawędzi sylwetki. Przed zmianą skrajny obszar tekstury powtarzał się w najgorszym ujęciu na 11,2% widocznych pikseli Ropuchy i 10,3% Dzwonnika. Po zmianie kontrola 1024 klatek wykazała zero widocznych powtórzeń tego rodzaju. Dzwon wypieczono jako osobny kształt 2D z owalnym rantem i ciemnym otworem. Od przodu i z ukosa miał 26–27 pikseli szerokości, a od tyłu był całkowicie zasłonięty. W tej samej próbie skrętu mediana kontrastu detali zmieniła się o około −1% u Ropuchy i −4% u Dzwonnika.

Eksport w Blenderze przez MCP trwał 6,85 s, a przechwycenie 312 klatek w ukrytym rendererze bez dźwięku 13,64 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-dzwon-przestrzen-20261127-013601/Mokradla-przestrzenny-dzwon.blend) · [Chód i skręt w grze](C:/AI2D/pipeline/runs/mokradla-dzwon-przestrzen-20261127-013601/Mokradla-dzwon-chod.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-dzwon-przestrzen-20261127-013601/report.json)

**27.11.2026 — jedna tekstura w każdej klatce skrętu Ropuchy i Dzwonnika**

Kolor klatek pośrednich pochodzi z jednej tekstury powstałej z ośmiu namalowanych widoków. ComfyUI FILM wyznacza dopasowanie obrysu. Dzwon zajmuje jedno miejsce na przedzie tekstury. Dla 1024 klatek odtworzono RGB z samej tekstury z maksymalną różnicą jednego poziomu kwantyzacji. Sprawdzono alfę sylwetek oraz podparcie w chodzie. W przechwyconych klatkach kontrast detali był większy o 64% u Ropuchy i 53% u Dzwonnika. Zmienność względem tego kontrastu wzrosła o 8% i 2%.

Eksport Blendera przez MCP trwał 6,81 s. Przechwycenie 312 klatek w ukrytym rendererze gry bez dźwięku zajęło 13,77 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-jedna-tekstura-20261127-012254/Mokradla-jedna-tekstura-final.blend) · [Skręt w trakcie chodu](C:/AI2D/pipeline/runs/mokradla-jedna-tekstura-20261127-012254/Mokradla-jedna-tekstura.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-jedna-tekstura-20261127-012254/report.json)

**27.11.2026 — czytelniejsza faktura Ropuchy i Dzwonnika w trakcie skrętu**

Szczegóły skóry i kory wypieczono na wspólnej powierzchni z namalowanych widoków. Każdy fragment faktury korzysta głównie z najbliższego ujęcia, a jego kontrast przy samym brzegu sylwetki maleje. W tej samej próbie skrętu w silniku mediana kontrastu drobnych detali wzrosła o 80% u Ropuchy i 93% u Dzwonnika. Zmienność detali względem ich kontrastu wzrosła odpowiednio o 8% i 5%. Sprawdzono alfę 1024 sylwetek i zgodność geometrii chodu z poprzednim eksportem.

Eksport w Blenderze przez MCP trwał 7,13 s, a przechwycenie 312 klatek w ukrytym rendererze gry bez dźwięku 13,55 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-ostry-pigment-20261127-010724/Mokradla-ostry-pigment.blend) · [Chód i skręt w grze](C:/AI2D/pipeline/runs/mokradla-ostry-pigment-20261127-010724/Ostry-chod-Mokradel.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-ostry-pigment-20261127-010724/report.json)

**27.11.2026 — stabilniejsze podparcie Ropuchy i Dzwonnika przy skręcie**

Punkt podparcia w chodzie wyznacza cały obszar łapy lub stopy przy podłożu. W Blenderze dopasowano zamknięte krzywe przebiegu podpór, barków i głowy. Największy ruch punktu podparcia między sąsiednimi pozycjami skrętu spadł z 6,50 do 3,75 piksela u Ropuchy i z 4,75 do 1,69 piksela u Dzwonnika. W porównaniu obrotu z zamrożoną fazą kroku nadal widać drobną zmianę obrysu Ropuchy. Próbę z inną interpolacją rysunków odrzucono po pomiarze obrysu.

Eksport w Blenderze przez MCP trwał 7,14 s. Przechwycenie 312 klatek z ukrytego renderera bez dźwięku zajęło 13,85 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-ciagly-skret-20261127-005424/Mokradla-ciagly-krok.blend) · [Chód w grze](C:/AI2D/pipeline/runs/mokradla-ciagly-skret-20261127-005424/Mokradla-ciagly-krok.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-ciagly-skret-20261127-005424/report.json)

**27.11.2026 — Ropucha torfowa i Dzwonnik Topieli, obrót wspólnej powierzchni**

Lokalny ComfyUI FILM wyznacza przesunięcia w obu kierunkach między istniejącymi ujęciami. Większe formy podążają za tymi przesunięciami, a kolor powierzchni przesuwa się po jednym zamkniętym pasie 2D. Retusz kontrastu jest ograniczony do widocznego oka i dzwonu. W powtórzonej próbie skrętu w silniku skok detali między klatkami spadł o 15% u Ropuchy i 24% u Dzwonnika. Szybko zmienny składnik detalu spadł odpowiednio o 3% i 19%. Faktura w obrębie tułowia jest łagodniejsza.

Eksport w Blenderze przez MCP trwał 6,99 s, a przechwycenie 312 klatek z ukrytego renderera gry bez dźwięku 13,73 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-przeplyw-20261127-003043/Mokradla-wspolna-powierzchnia-retusz.blend) · [Chód i skręt w grze](C:/AI2D/pipeline/runs/mokradla-przeplyw-20261127-003043/Mokradla-chod.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-przeplyw-20261127-003043/report.json)

**27.11.2026 — 24 ujęcia kierunkowe Ropuchy torfowej i Dzwonnika Topieli**

Porównano chód Szakala z pustyni i Rogacza z Kaldery. Ropucha i Dzwonnik zyskali po osiem osobno namalowanych sylwetek z Sunburst, dopasowanych kolorystycznie w ComfyUI i zapisanych jako osobne warstwy w Kricie. Rysunki i ich odbicia zwiększyły liczbę kluczowych widoków z 8 do 24 na postać. Widoki są rozstawione co 15° i zachowują skalę oraz podparcie. W próbie w silniku przy zatrzymanej fazie kroku migotanie drobnych szczegółów na tułowiu zmalało o 21,6% u Ropuchy i o 11,4% u Dzwonnika. Drobna faktura została przy tym złagodzona. [Ropucha w Kricie](C:/AI2D/sprites/mokradla-gestsze-kierunki-20261127-000904/Ropucha-dodatkowe-kierunki.kra) · [Dzwonnik w Kricie](C:/AI2D/sprites/mokradla-gestsze-kierunki-20261127-000904/Dzwonnik-dodatkowe-kierunki.kra)

Eksport 1024 klatek i 16384 póz siatki w Blenderze przez MCP trwał 7,46 s. Przechwycenie 312 klatek w ukrytym rendererze gry bez dźwięku trwało 17,11 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni oraz cichy start Mokradeł. [Projekt Blendera](C:/AI2D/animations/mokradla-gestsze-kierunki-20261127-000904/Mokradla-24-kierunki.blend) · [Podgląd chodu w grze](C:/AI2D/pipeline/runs/mokradla-gestsze-kierunki-20261127-000904/Ropucha-Dzwonnik-chod.webp) · [Raport](C:/AI2D/pipeline/runs/mokradla-gestsze-kierunki-20261127-000904/report.json)

**27.11.2026 — stabilizacja pigmentu Ropuchy i Dzwonnika przy skręcie**

Drobne plamy skóry i kory filtruje się kątowo po zarejestrowaniu odpowiadających sobie miejsc na sylwetce. Największe formy zachowały odpowiednio 95,4% i 95,8% kontrastu. Alfa wszystkich 1024 ustawień kierunkowych i binarne dane ruchu mają identyczne wartości. W rendererze gry, przy zamrożonej fazie kroku, pomiar w obrębie tułowia wykazał spadek szybko zmiennego składnika detalu o 33,8% u Ropuchy i 31,2% u Dzwonnika.

Eksport w Blenderze przez MCP zajął 7,04 s, a przechwycenie 312 klatek z ukrytej gry bez dźwięku 14,54 s. Zaliczono 1646 kontroli grafiki, 1001 kontroli cieni i cichy start Mokradeł. [Projekt w Blenderze](C:/AI2D/animations/mokradla-stabilny-pigment-20261126-235539/Mokradla-stabilny-pigment.blend) · [Bezstratny podgląd z gry](C:/AI2D/pipeline/runs/mokradla-stabilny-pigment-20261126-235539/Ropucha-Dzwonnik-stabilny-obrot.webp) · [Porównanie](C:/AI2D/pipeline/runs/mokradla-stabilny-pigment-20261126-235539/report.json)

**26.11.2026 — płynny krok i skręt Ropuchy oraz Dzwonnika**

Krok interpoluje 16 kluczy jednej siatki według drogi przebytej na ziemi. Podpory i kołysanie sprawdzono osobno przy stałym kierunku. Skręt używa ciągłej krzywej obszaru sylwetki, punktu ciężkości i położenia oka lub dzwonu. Największe zmiany pola obrysu między sąsiednimi z 512 kierunków spadły z 1,85% do 0,66% u Ropuchy i z 1,93% do 0,71% u Dzwonnika. W dwóch niezależnych próbach z silnika wszystkie 60 klatek dla każdej postaci różniło się od siebie.

Finalny eksport w Blenderze przez MCP trwał 6,91 s. Przechwycenie 312 klatek chodu, kontroli kierunku i kontroli kroku z ukrytej gry bez dźwięku zajęło 16,56 s. Test grafiki zaliczył 1646 kontroli, test cieni 1001, a test logiki 588936. Cichy start Mokradeł doszedł do prezentacji gry. [Projekt Blender](C:/AI2D/animations/mokradla-plynny-chod-20261126-234116/Ropucha-i-Dzwonnik-final.blend) · [Skręt podczas chodu](C:/AI2D/pipeline/runs/mokradla-plynny-chod-20261126-234116/Plynny-chod-Ropuchy-i-Dzwonnika.webp) · [Pomiary](C:/AI2D/pipeline/runs/mokradla-plynny-chod-20261126-234116/report.json)

**26.11.2026 — nowe modele Ropuchy torfowej i Dzwonnika Topieli**

Zastąpiono rysunki obu postaci nowymi pełnymi sylwetkami kierunkowymi. Pozowanie do chodu, ataku, trafienia i śmierci prowadzi jedna siatka na sylwetkę. Sunburst przygotował rysunki, ComfyUI dopasował paletę do torfu, a [Ropucha w Kricie](C:/AI2D/sprites/mokradla-nowe-modele-20261126-232659/Ropucha.kra), [Dzwonnik w Kricie](C:/AI2D/sprites/mokradla-nowe-modele-20261126-232659/Dzwonnik.kra) oraz [projekt animacji w Blenderze](C:/AI2D/animations/mokradla-nowe-modele-20261126-232659/Ropucha-i-Dzwonnik-final.blend) zachowują edytowalne źródła.

Sprawdzono 3072 klatki chodu i 16384 pozy siatki obu postaci. Żadna poza nie odwraca trójkątów. Czas renderu w Blenderze wraz z poprawką upadku to 57,15 s. Przechwycenie 168 klatek z ukrytej gry bez dźwięku zajęło 9,72 s. Na finalnych zasobach zaliczono 1645 kontroli grafiki i 1001 kontroli cieni. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-nowe-modele-20261126-232659/Ropucha-Dzwonnik-animacje.webp) · [Raport](C:/AI2D/pipeline/runs/mokradla-nowe-modele-20261126-232659/report.json)

**26.11.2026 — obrót tułowia Ropuchy i Dzwonnika**

Obrót odsłania osobno malowany grzbiet, boki i przód tułowia. Skrót sylwetki i położenia głowy, barków oraz bioder korzystają z tego samego kąta. Edytowalne materiały, siatki i klucze chodu zapisano w [projekcie Blendera](C:/AI2D/animations/mokradla-obrot-tulowia-20261126-231701/Mokradla-chod-0-3.blend).

Sprawdzono wszystkie 3072 klatki chodu obu przeciwników oraz ich widoki spoczynkowe. Render w Blenderze trwał 85,80 s, przechwycenie 96 klatek w ukrytym rendererze gry bez dźwięku 4,52 s. Zaliczono 1645 kontroli grafiki i 1001 kontroli cieni. [Obrót podczas chodu](C:/AI2D/pipeline/runs/mokradla-obrot-tulowia-20261126-231701/Ropucha-i-Dzwonnik-obrot.webp) · [Raport](C:/AI2D/pipeline/runs/mokradla-obrot-tulowia-20261126-231701/report.json)

**26.11.2026 — ruch stawów przeciwników Mokradeł podczas skrętu**

Gra wybiera jedną kompletną klatkę chodu z 128 kierunków i 12 faz kroku. W Blenderze osadzono łapy Ropuchy w stawach, poruszono pierścieniami Pijawki wzdłuż jednej osi, wsunięto nasady wici Błędnika pod latarnię i przedłużono obie warstwy rękawa Dzwonnika przy łokciu. Klatka wyznacza kolor, kształt cienia i obrys pod kursorem. Źródła ruchu to [Ropucha i Pijawka](C:/AI2D/animations/mokradla-spojny-ruch-20261126-230218/Mokradla-chod.blend) oraz [Błędnik i Dzwonnik](C:/AI2D/animations/mokradla-spojny-ruch-20261126-230218/Mokradla-chod-2-3.blend).

Przez MCP Blendera wypalono i sprawdzono 6144 końcowe klatki chodu. Render wraz z dodatkową próbą dwóch gatunków trwał 266,48 s. Przechwycenie 96 klatek w ukrytej grze bez dźwięku trwało 5,98 s. Na finalnych atlasach zaliczono 1645 kontroli grafiki i 1001 kontroli cieni. [Próba chodu z gry](C:/AI2D/pipeline/runs/mokradla-spojny-ruch-20261126-230218/Chod-przeciwnikow-Mokradel.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-spojny-ruch-20261126-230218/report.json)

**26.11.2026 — zasłanianie części ciała przeciwników Mokradeł podczas obrotu**

W Blenderze łapy i boki ropuchy zachodzą pod grzbiet, kolejne pierścienie pijawki zasłaniają dalsze segmenty, wici Błędnika chowają się za latarnią, a płaszcz Dzwonnika przykrywa dalsze ramię i dzwon. Każda z 73 malowanych części zachowuje kształt. W klatkach pośrednich gra wybiera kolor widocznej części na podstawie trzech dodatkowych próbek kąta między sąsiednimi ujęciami. Maski są wczytywane do pamięci graficznej razem z atlasami. [Projekt Blendera](C:/AI2D/animations/mokradla-przeslanianie-20261126/Mokradła-128.blend) · [Odbudowa zasobów](../creatures/marsh-turn/README.md)

Przy 512 ustawieniach kierunku test wykrył niezamierzone przecięcie warstw w 425 ujęciach poprzedniej wersji i w żadnym ujęciu po poprawce. Drugi test obejmował 11 relacji anatomicznych, w tym kolejność płaszcza, naramiennika i ramienia. Render kierunków i masek w Blenderze trwał 27,94 s, kompilacja atlasów ruchu i przesłon 24,39 s, a przechwycenie 1720 klatek w ukrytej grze bez dźwięku 89,14 s. [Pomiary zasłaniania](C:/AI2D/pipeline/runs/mokradla-przeslanianie-20261126/layers/result.json) · [Obrót w grze](C:/AI2D/pipeline/runs/mokradla-przeslanianie-20261126/qa/final/mokradla-obrot-w-grze.webp)

**26.11.2026 — proporcje ciał podczas obrotu na Mokradłach**

Każde ze 128 ujęć kierunkowych korzysta ze stałych rozmiarów malowanych części. Stawy prowadzą ich położenie oraz obrót. Eksport Blendera sprawdza kształt wszystkich 73 części. W chodzie pijawki kolejne pierścienie zginają się wzdłuż grzbietu. U ropuchy, Błędnika i Dzwonnika animacja rozdziela ruch łap lub wici od pracy tułowia. [Źródło kierunków](C:/AI2D/animations/mokradla-stabilny-obrot-20261126/Mokradła-128.blend) · [Źródło ruchu](C:/AI2D/animations/mokradla-stabilny-obrot-20261126/Mokradla-stabilne-akcje-final.blend)

Render 512 rysunków w Blenderze trwał 22,84 s. Wypieczenie siatek animacji zajęło 26,80 s, a przechwycenie 1720 klatek w ukrytej grze bez dźwięku 87,31 s. Podczas obrotu w chodzie mediana lokalnej zmiany proporcji w okolicy dzwonu spadła z 14,4% do 4,8%, latarni z 7,7% do 4,4%, pyska ropuchy z 14,8% do 11,3%, a pośrodku pancerza pijawki z 14,7% do 10,0%. Pomiar obrazu obejmuje również odsłanianie części ciała, szczególnie przy przyssawce pijawki. Zęby na rysunku zachowują wzajemny rozstaw. Osobno sprawdzono zgodność wskazań kursora z widocznym obrysem w 568 520 punktach. [Obrót w chodzie](C:/AI2D/pipeline/runs/mokradla-stabilny-obrot-20261126/qa/final/mokradla-obrot-w-grze.webp) · [Pełne pomiary](C:/AI2D/pipeline/runs/mokradla-stabilny-obrot-20261126/qa/final/runtime-stability.json)

**26.11.2026 — 128 kierunków przeciwników Mokradeł**

Pełny obrót Ropuchy torfowej, Pijawki dennej, Błędnika trzcinowego i Dzwonnika Topieli ma po 128 osobnych ujęć co 2,8125°. W projekcie Blendera 73 malowane części mają własne pozycje i kolejność zasłaniania. Podczas skręcania gra zachowuje fazę kroku i płynnie rozpędza i wyhamowuje obrót na płaszczyźnie gruntu. W teście nagłej zmiany celu przy 60 krokach symulacji na sekundę największy obrót w jednym kroku wyniósł 3,63° wobec wcześniejszych 10,63°. Wszystkie cztery łapy ropuchy zachowują tożsamość przy zmianie podparcia.

Wypalenie 512 kierunkowych rysunków zajęło 19,47 s w Blenderze. Siatki chodu, ataku, trafienia i upadku korzystają z 16 kluczy każdej akcji oraz interpolacji w czasie. [Kierunki w Blenderze](C:/AI2D/animations/mokradla-128-20261126/Mokradła-128.blend) · [Edytowalne akcje](C:/AI2D/animations/mokradla-128-20261126/Mokradla-128-akcje.blend) · [Odbudowa materiałów](../creatures/marsh-turn/README.md)

W ukrytym rendererze bez dźwięku przechwycenie chodu z pełnym skrętem, ataku, trafienia i upadku trwało 93,78 s. Zbadano po 256 kątów każdego gatunku w czterech akcjach, a osobno wartości po obu stronach każdego rysunku i połowy odstępu do następnego. W połowie odstępu mediany kontrastu krawędzi dla czterech gatunków wyniosły od 99,1% do 99,8% w porównaniu z sąsiednimi rysunkami. W najtrudniejszym przejściu Dzwonnika miara przeskoku widocznej powierzchni spadła z 7 do 2 px. [Podgląd z gry](C:/AI2D/pipeline/runs/mokradla-pelny-obrot-20261126/qa/accepted/mokradla-obrot-w-grze.webp) · [Wyniki](C:/AI2D/pipeline/runs/mokradla-pelny-obrot-20261126/report.json)

**26.11.2026 — ostrość animacji podczas skręcania na Mokradłach.**

Podczas skrętu gra prowadzi detale między odpowiadającymi sobie punktami dwóch rysunków. Drugi rysunek odsłania się miejscowo, np. kiedy pysk zasłania dalsze oko. Poprzednia wersja nakładała półprzezroczyste sylwetki na całej powierzchni. Ponowne wypalenie 1280 klatek w Blenderze zajęło 15,07 s. Wszystkie 60 porównań wspólnej pozy początkowej chodu, ataku, trafienia i śmierci dało identyczne wartości RGBA.

Przechwycenie 1055 klatek sceny rozgrywki w ukrytym oknie bez dźwięku trwało 56,90 s. W 880 klatkach chodu korekta podparcia nie powodowała pionowych przeskoków tułowia. Przy podporach krawędź ciała znajdowała się najwyżej jeden piksel od cienia. We wszystkich 164 526 porównaniach wybór kursorem zgadzał się z renderowaną sylwetką. [Podgląd](C:/AI2D/pipeline/runs/mokradla-ostry-obrot-20261126/qa/mokradla-ostry-obrot.webp) · [Raport i pomiary](C:/AI2D/pipeline/runs/mokradla-ostry-obrot-20261126/report.json)

**26.11.2026 — płynne skręty i upadki na Mokradłach.**

Ropucha, Pijawka, Błędnik i Dzwonnik mają po pięć malowanych widoków. Trzy boczne widoki mają prawe odpowiedniki. Podczas skrętu gra wyznacza położenie pomiędzy sąsiednimi sylwetkami dla bieżącej fazy chodu, ataku, trafienia lub upadku. Śmierć utrwala kierunek postaci. Ropucha podkurcza łapę i zamyka oczy, pijawka zwija ogon, a Błędnik składa wici i przygasa. Dzwonnik osuwa się na bok ze zgiętymi kończynami.

Blender 5.3 wyrenderował 1280 klatek w 61,86 s. W projekcie ponownie otwarto 20 scen z kluczami kształtu i spakowanymi teksturami. Źródła i sposób odbudowy znajdują się w [katalogu rysunków kierunkowych](../creatures/marsh-turn/README.md). [Projekt Blender](C:/AI2D/animations/mokradla-kierunki-20261126/Mokradla-kierunki.blend) · [Projekt Krita](C:/AI2D/sprites/mokradla-kierunki-20261126/Mokradla-obroty.kra)

W ukrytym rendererze gry, bez dźwięku, przechwycenie trwało 21,01 s. Dla każdego z czterech gatunków i każdej z czterech akcji sprawdzono 128 kątów. Największa zmiana obrysu między sąsiednimi kątami zmalała o 67–92% względem wcześniejszej animacji. W ujęciu bocznym ciała mają po upadku od 38% do 61% więcej wysokości. W 530 klatkach sceny cień stykał się z postacią. [Podgląd obrotu i upadku](C:/AI2D/pipeline/runs/mokradla-kierunki-20261126/qa/mokradla-obrot-i-upadek.webp) · [Pomiary](C:/AI2D/pipeline/runs/mokradla-kierunki-20261126/qa/preview.json)

**26.11.2026 — przeciwnicy Mokradeł Cichych Dzwonów.**

Ropucha torfowa porusza łapami, Pijawka denna wydłuża i skraca tułów, Błędnik trzcinowy ciągnie za sobą pędy, a Dzwonnik Topieli przenosi ciężar między korzeniami. Każdy ma cztery klipy po 16 póz. Chód zależy od przebytej drogi. Zwykły atak i fala dzwonu mają pozę kontaktu, a promień Błędnika zaczyna się w jasnym rdzeniu aktualnej klatki. Ranny przeciwnik reaguje na trafienie, po śmierci pozostaje w ostatniej pozie upadku.

Blender 5.3 wyrenderował 256 póz w 17,13 s. Ponowne otwarcie potwierdziło cztery edytowalne sceny z teksturami spakowanymi w projekcie. Narzędzia `tools/media/marsh_actor_blender.py` i `tools/media/marsh_actor_pack.py` tworzą atlasy oraz punkty podparcia i rdzenia używane przez grę. Cień, obrys pod kursorem i ciało korzystają z tej samej klatki i odbicia. [Projekt Blender](C:/AI2D/animations/mokradla-ruch-20261126-wydanie/Mokradla-bestie.blend)

Przechwycenie sceny rozgrywki w ukrytym oknie bez dźwięku trwało 11,69 s. We wszystkich kadrach czterech akcji każdego gatunku cień stykał się z sylwetką, a jej dół pozostawał w odległości najwyżej jednego piksela od punktu osadzenia. Gra potwierdziła obrażenia i utrzymanie pozy po upadku. [Podgląd animacji](C:/AI2D/pipeline/runs/mokradla-animacje-20261126/qa/mokradla-chod-atak-trafienie-upadek.webp) · [Raport](C:/AI2D/pipeline/runs/mokradla-animacje-20261126/report.json)

**25.11.2026 — szybsze ugryzienie Szakala wydmowego.**

Przygotowanie ugryzienia trwa 0,47 s, a powrót do pozycji bojowej 0,30 s. Łączny czas skrócił się o 110 ms. Przy kroku symulacji 60 Hz trafienie nastąpiło po 29 krokach, w pozie kontaktu szczęk, a powrót zajął 18 kroków. Test potwierdził jednorazowe obrażenia i wyświetlenie wszystkich 15 póz ugryzienia.

Przechwycenie z renderera gry trwało 1,31 s. W ukrytym oknie bez dźwięku sprawdzono też 180 klatek po starcie na pustyni. Wdrożony `dist/Emberfall.exe` ma sumę SHA-256 zgodną z plikiem użytym w teście. [Podgląd](C:/AI2D/pipeline/runs/szakal-szybszy-atak-20261125/szakal-szybszy-atak.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-szybszy-atak-20261125/report.json)

**25.11.2026 — płynniejsze skręcanie Szakala wydmowego.**

Renderer wyznacza widok pośredni z dwóch sąsiednich klatek tej samej fazy chodu. Mapa przesunięć jest wyliczona z odpowiadających sobie punktów płaskiego modelu Blendera. Dzięki temu położenie łap zmienia się razem z obrysem. Zaznaczanie kursorem używa tego samego obrysu.

W czterech próbach największa zmiana maski między kolejnymi klatkami zmalała o 89–90%. Sprawdzono między innymi przejście między stronami atlasu i zawinięcie kierunku przez 360°. Zaznaczanie zgodziło się z odczytem GPU w 66 660 próbkach. Wydobycie geometrii w Blenderze trwało 4,81 s, przechwycenie z gry 1,54 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-plynny-skret-20261125/szakal-plynny-skret.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-plynny-skret-20261125/preview.json)

Test grafiki zaliczył 1487 kontroli w ukrytym oknie i bez dźwięku. Sumy SHA-256 wdrożonego pliku `Emberfall.exe` i mapy ruchu zgadzają się ze sprawdzonymi plikami. [Raport wdrożenia](C:/AI2D/pipeline/runs/szakal-plynny-skret-20261125/report.json)

**25.11.2026 — naturalniejszy chód Szakala wydmowego.**

Punkt podparcia łapy i rozwiązanie stawu są wyznaczane osobno. Przedni łokieć zgina się o maksymalnie 53° w cyklu chodu zamiast 101°. Tylna kończyna ma wyżej ustawiony staw skokowy, a przednie łapy podążają za tylnymi po tej samej stronie z płynniejszym przeniesieniem obciążenia. W 1814 próbkach podparcia współrzędna łapy względem podłoża pozostawała stała wzdłuż kierunku ruchu.

Blender przez MCP wyrenderował 12 atlasów w 57,09 s. Sprawdzono 3072 klatki RGBA i 1152 pozy chodu w 48 kierunkach. Gra potwierdziła obrót podczas chodu, trafienie ugryzieniem i osiadanie ciała po upadku. Przechwycenie scen z gry trwało 6,57 s. Test grafiki zaliczył 1487 kontroli w ukrytym oknie i bez dźwięku. [Podgląd](C:/AI2D/pipeline/runs/szakal-naturalny-chod-20261125/szakal-wydmowy.webp) · [Projekt Blender](C:/AI2D/animations/szakal-naturalny-chod-20261125/Szakal-wydmowy.blend) · [Raport](C:/AI2D/pipeline/runs/szakal-naturalny-chod-20261125/report.json)

**25.11.2026 — model głowy i kaptura Kobry piaskowej.**

Głowa ma zwężający się profil pyska z tarczkami czołowymi, nozdrzami, osobną żuchwą oraz bursztynowymi oczami z pionową źrenicą. Łukowaty kaptur ma ciągły obrys, żebra i dwa odrębne malowania. Nowy atlas 512 × 512 zawiera przód i tył kaptura, tarczki głowy i żuchwę, z ośmiopikselowym marginesem wokół pól.

Przechwycenie 282 klatek z gry trwało 4,75 s. Bezstratny eksport i kontrola zgodności pikseli trwały 14,48 s. Podgląd obejmuje pełzanie, obrót o 360°, wyrzut jadu i upadek. [Podgląd](C:/AI2D/pipeline/runs/kobra-model-20261125/kobra-piaskowa.webp) · [Źródło Krity](C:/AI2D/sprites/cobra-anatomy-20261125/kobra-glowa-kaptur.kra) · [Weryfikacja atlasu](C:/AI2D/pipeline/runs/kobra-model-20261125/compare.json)

Pustynny poziom zaliczył 152 kontrole w ukrytym oknie i bez dźwięku. Wdrożona kompilacja i obie tekstury mają sumy SHA-256 zgodne z testowanymi plikami. [Test pustyni](C:/AI2D/pipeline/runs/kobra-model-20261125/desert-tests.txt) · [Wdrożenie](C:/AI2D/pipeline/runs/kobra-model-20261125/deployment.json)

**25.11.2026 — relief i ostrość łusek Kobry piaskowej.**

Tekstura 512 × 512 ma osobne warstwy cieni między łuskami, refleksów i tarczek brzusznych. W Kricie zagęszczono tarczki w zakresie UV faktycznie widocznym na wydłużonej szyi. Mapy normalnych i odbić z Laigtera wypalono w gotowym kolorze. Tekstura korzysta z mipmap i filtrowania anizotropowego 4×. W próbce szyi z silnika wzrost lokalnego kontrastu między rzędami wyniósł 66%, przy pikselowo identycznej masce wygładzonego obrysu.

Test pustyni zaliczył 152 kontrole w ukrytym oknie i bez dźwięku. Przechwycenie 282 klatek trwało 5,42 s. Bezstratny eksport i kontrola pikseli trwały 15,56 s. [Podgląd](C:/AI2D/pipeline/runs/kobra-relief-20261125/kobra-piaskowa.webp) · [Źródło Krity](C:/AI2D/sprites/cobra-relief-release-20261125/kobra-relief-final.kra) · [Wypalenie światła](C:/AI2D/pipeline/runs/kobra-relief-20261125/relief-release.json) · [Odbiór](C:/AI2D/pipeline/runs/kobra-relief-20261125/deployment.json)

**25.11.2026 — tekstura i wygładzenie obrysu Kobry piaskowej.**

Przywrócono zachodzące na siebie łuski z oryginalnego materiału ComfyUI, z korektą barwy, pasm grzbietu i tarczek brzusznych w Kricie. Głowa i kaptur korzystają z tej samej tekstury 256 × 256. Rozłożenie wzoru uwzględnia wydłużoną szyję, a dziewięć poziomów mipmap ogranicza migotanie łusek przy obrocie. Renderer pobiera cztery próbki na piksel w obszarze kobry. Test brzegów wykazał 140 pikseli o częściowej przezroczystości przy zachowaniu powierzchni sylwetki.

Przechwycenie 282 klatek trwało 6,03 s, a bezstratny eksport z porównaniem pikseli 16,22 s. [Podgląd](C:/AI2D/pipeline/runs/kobra-luski-20261125/kobra-piaskowa.webp) · [Raport przechwycenia](C:/AI2D/pipeline/runs/kobra-luski-20261125/report.json) · [Źródło Krity](C:/AI2D/sprites/cobra-scales-fit-20261125/kobra-skora.kra)

Test pustyni ukończył 152 kontrole w ukrytym oknie i bez dźwięku. Sumy SHA-256 wdrożonej gry i tekstury zgadzają się ze sprawdzoną kompilacją i eksportem. [Test pustyni](C:/AI2D/pipeline/runs/kobra-luski-20261125/desert-tests.txt) · [Wdrożenie](C:/AI2D/pipeline/runs/kobra-luski-20261125/deployment.json)

**25.11.2026 — ostrość i ruch Kobry piaskowej.**

Łuski mają większy, czytelniejszy wzór namalowany w Kricie na bazie dotychczasowego materiału z ComfyUI. Ciągła siatka prowadzi teksturę od szyi do końca ogona. Układ współrzędnych tekstury zachowuje orientację, gdy szyja przechodzi przez pion. Krzywe opracowane w Blenderze ograniczają wychylenie głowy przy pełzaniu i łączą pozycje cofnięcia, wyrzutu jadu i powrotu.

Przechwycenie 282 klatek z renderera gry trwało 4,82 s. Bezstratny eksport i porównanie z oryginalnymi pikselami trwały 15,92 s. Próba obejmowała pełny obrót podczas pełzania, trzy pociski jadu, trafienie oraz upadek i spoczynek. Pozostałe pola atlasu mają te same piksele. [Podgląd](C:/AI2D/pipeline/runs/kobra-ostrosc-20261125/kobra-piaskowa.webp) · [Raport przechwycenia](C:/AI2D/pipeline/runs/kobra-ostrosc-20261125/report.json) · [Krzywe Blendera](C:/AI2D/animations/cobra-motion-20261125/kobra-krzywe.blend) · [Projekt Krity](C:/AI2D/sprites/cobra-skin-20261125/kobra-luski.kra)

Kompilacja zaliczyła 152 kontrole pustynnego poziomu. Wdrożony `dist/Emberfall.exe` ukończył 180 klatek w trybie deweloperskim na pustyni z ukrytym oknem i bez urządzenia audio. [Testy pustyni](C:/AI2D/pipeline/runs/kobra-ostrosc-20261125/desert-tests.txt) · [Wdrożenie](C:/AI2D/pipeline/runs/kobra-ostrosc-20261125/deployment.json)

**24.11.2026 — MCP z Blenderem 5.3.0.**

Zarejestrowano lokalny serwer `blender` w Codex. Osobna instancja Codex App Server odkryła narzędzia, a klient STDIO sprawdził dodatek i odczytał scenę. Przez MCP utworzono płaski emblemat z czterech warstw, dodano klatki kluczowe, zapisano i ponownie otwarto BLEND. Podgląd otrzymano przez `look`. Dwie klatki PNG RGBA potwierdziły ruch o 84 px i zachowanie przezroczystości. Ponowny render po otwarciu projektu trwał 0,60 s i dał piksele identyczne z pierwotnym eksportem. Dodatek działa na `127.0.0.1:9876` z wyłączoną telemetrią. [Próba MCP](C:/AI2D/pipeline/runs/blender-mcp-20261124-172642/report.json) · [Projekt testowy](C:/AI2D/pipeline/runs/blender-mcp-20261124-172642/Test-Blender-MCP.blend)

**24.11.2026 — ciągłe połączenie zadu z tylnymi nogami Szakala wydmowego.**

Dolny zarys miednicy wypełnia płytki prześwit pomiędzy nasadami tylnych nóg. Górna część widocznego uda pobiera malowidło i światło z odpowiadającego punktu na zadzie. Poniżej nasady pozostaje naturalne rozdzielenie nóg. W 312 klatkach od tyłu i pod skosem porównano obszar bezpośrednio przy nasadach. W nowym eksporcie wszystkie 15 wykrytych tam przezroczystych próbek jest wypełnionych. Porównanie 4608 pozycji palców potwierdziło zachowanie przebiegu kroków.

Sprawdzono 3072 klatki i 1152 pozy chodu w rendererze gry. Obie wersje gry przeszły test startu, a test grafiki zaliczył 1487 kontroli. Render w Blenderze przez MCP trwał 41,89 s. Przechwycenie sceny z gry trwało 7,25 s. [Projekt Blender](C:/AI2D/animations/szakal-ciagle-uda-20261124/Szakal-wydmowy.blend) · [Podgląd](C:/AI2D/pipeline/runs/szakal-ciagle-uda-20261124/szakal-ciagle-uda.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-ciagle-uda-20261124/report.json)

**24.11.2026 — mocowanie tylnych nóg i amortyzacja chodu Szakala wydmowego.**

Nasady ud prowadzone są z wnętrza zadu. Sprawdzono 2304 połączenia tylnej nogi z tułowiem w 48 kierunkach i 24 fazach chodu. Najmniejszy obszar, w którym udo zachodzi pod zad, wzrósł z 37,9 do 97,1 px² w rozdzielczości sprite'u. Po postawieniu łapy biodra i barki opadają, a stawy przejmują obciążenie w różnym czasie. Kontrola 2976 póz podparcia potwierdziła zachowanie współrzędnych palców.

Sprawdzono 3072 klatki atlasów, 1152 pozy chodu w rendererze gry, trafienie atakiem i 96 nieruchomych póz po upadku. Obie wersje gry przeszły test startu, a test grafiki zaliczył 1487 kontroli. Render w Blenderze przez MCP trwał 40,87 s. Przechwycenie sceny z gry trwało 7,27 s. [Projekt Blender](C:/AI2D/animations/szakal-osadzenie-lap-20261124/Szakal-wydmowy.blend) · [Podgląd chodu](C:/AI2D/pipeline/runs/szakal-osadzenie-lap-20261124/szakal-osadzenie-lap.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-osadzenie-lap-20261124/report.json)

**24.11.2026 — zaokrąglony model Szakala wydmowego.**

Nowy obrys prowadzi ciągłe krzywizny przez barki, grzbiet, klatkę piersiową i zad. Kark łagodniej łączy się z policzkami. Zaokrąglono zakończenia pyska, uszu i łap oraz obrysy stawów. Światło na przekrojach podkreśla objętość sierści podczas chodu i po upadku.

Sprawdzono 3072 klatki w 48 kierunkach, 1152 pozy chodu w rendererze gry, trafienie atakiem i 96 nieruchomych póz ciała po kontakcie z podłożem. Obie wersje przeszły test startu, a test grafiki zaliczył 1487 kontroli. Render w Blenderze przez MCP trwał 40,81 s. Przechwycenie sceny z gry trwało 7,29 s. [Projekt Blender](C:/AI2D/animations/szakal-zaokraglony-model-20261124/Szakal-wydmowy.blend) · [Podgląd](C:/AI2D/pipeline/runs/szakal-zaokraglony-model-20261124/szakal-zaokraglony-model.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-zaokraglony-model-20261124/report.json)

**24.11.2026 — krótszy upadek i praca szyi oraz łap Szakala wydmowego.**

Kontakt z ziemią następuje po 0,31 s zamiast 0,44 s. Ten sam zegar wyznacza rozpoczęcie spoczynku i wywołanie odgłosu upadku. W trakcie ataku przednie łapy kolejno podwijają się, sięgają do przodu i opierają na podłożu, a tylne wykonują odbicie i wracają pod tułów. Szyja wygina się między nasadą w klatce a głową, która przechyla się podczas wypadu i powrotu. Pozy spoczynkowe zweryfikowano we wszystkich 48 kierunkach i na obu bokach.

Przechwycenie z gry potwierdziło trafienie ugryzieniem, kontakt z ziemią w 19. kroku przy 60 Hz i nieruchome ciało od chwili kontaktu. Sprawdzono 3072 klatki atlasów. Obie kompilacje przeszły cichy test startu, a test grafiki zaliczył 1487 kontroli. Render atlasów w Blenderze przez MCP trwał 22,94 s. Przechwycenie z gry trwało 7,39 s. [Projekt Blender](C:/AI2D/animations/szakal-szybszy-upadek-20261124/Szakal-wydmowy.blend) · [Podgląd](C:/AI2D/pipeline/runs/szakal-szybszy-upadek-20261124/szakal-szybszy-upadek.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-szybszy-upadek-20261124/report.json)

**24.11.2026 — ugryzienie, upadek i bryła ciała Szakala wydmowego.**

W zamachu szakal przenosi ciężar na tylne łapy, po czym wysuwa przednie łapy i głowę. Żuchwa otwiera się i zamyka osobno. W trakcie upadku najpierw uginają się przednie łapy, potem osiada zad i policzek opiera się przy ziemi. Po zetknięciu z podłożem gra wyświetla tę samą końcową klatkę. Klatka piersiowa zachowuje wypukły obrys i ma cień od spodu. Teksturę tułowia nadal stanowi jedno malowidło.

Sprawdzono 3072 klatki atlasów, trafienie ugryzieniem oraz 96 końcowych póz po zetknięciu z ziemią. Obie kompilacje przeszły cichy test startu, a test grafiki zaliczył 1487 kontroli. Render atlasów w Blenderze przez MCP trwał 22,33 s. Przechwycenie z gry trwało 7,30 s. [Projekt Blender](C:/AI2D/animations/szakal-atak-upadek-20261124/wydanie/Szakal-wydmowy.blend) · [Podgląd](C:/AI2D/pipeline/runs/szakal-atak-upadek-20261124/szakal-atak-upadek.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-atak-upadek-20261124/report.json)

**24.11.2026 — osadzenie ogona i praca łap Szakala wydmowego.**

Nasada ogona jest osadzona w zadzie. Końcówka zatacza łagodny łuk i podąża za biodrami z opóźnieniem. Tor łapy ma zgodną prędkość po obu stronach granicy podparcia. Podczas ugryzienia przednie łapy podążają za wypadem, a przy upadku przednie i tylne łapy uginają się w różnym czasie. Gra korzysta z 24 klatek chodu oraz po 11 klatek ugryzienia i upadku w każdym kierunku. Dla tułowia i karku zachowano jeden malunek.

Sprawdzono 2784 klatki atlasów, 1152 pozy chodu z maską GPU, trafienie ugryzieniem i 96 końcowych póz upadku. Test grafiki zaliczył 1487 kontroli, a obie kompilacje przeszły cichy test startu. Render w Blenderze przez MCP trwał 20,57 s. Przechwycenie sceny z gry trwało 7,27 s. [Projekt Blender](C:/AI2D/animations/szakal-miekki-ruch-20261124/Szakal-wydmowy.blend) · [Podgląd](C:/AI2D/pipeline/runs/szakal-miekki-ruch-20261124/szakal-miekki-ruch.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-miekki-ruch-20261124/report.json)

**24.11.2026 — jedna tekstura tułowia Szakala wydmowego.**

Przy skręcie materiał mieszał osobne malowidło boku z malowidłem piersi lub zadu. Tułów i kark mają teraz jeden malunek ze współrzędnymi prowadzonymi po ciągłej krzywej. Klatka zasłania nasadę karku pod każdym kątem. Sprawdzono 768 póz chodu i porównano alfę 2112 klatek z poprzednimi atlasami. Każdy obrys pozostał identyczny. Nowe atlasy są w obu kompilacjach.

Render w Blenderze przez MCP trwał 15,21 s. Przechwycenie sceny z gry trwało 7,28 s w ukrytym oknie i z wyłączonym dźwiękiem. Kompilacje gracza i DEV przeszły test startu. Test grafiki zaliczył 1487 kontroli. [Projekt Blender](C:/AI2D/animations/szakal-jedna-tekstura-20261124/Szakal-wydmowy.blend) · [Skręt w chodzie](C:/AI2D/pipeline/runs/szakal-jedna-tekstura-20261124/szakal-skret.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-jedna-tekstura-20261124/report.json)

**24.11.2026 — skręt Szakala wydmowego z Blendera przez MCP.**

Płaski rig 2D korzysta z malowidła Krity i wspólnego obrysu tułowia. W każdym kierunku nasady łap pozostają pod tym samym obrysem, a widok od przodu i od tyłu zachowuje tę samą grubość tułowia. Gra wybiera gotowe klatki z 48 kierunków, zachowując fazę kroku w trakcie skrętu. Ugryzienie i upadek na obie strony korzystają z tych samych części. Sprawdzono 2112 klatek eksportu, 768 póz chodu z maską z renderera i 96 niezmiennych końcowych póz ciała. W czterech półprzezroczystych próbkach próg kursora obejmuje piksel, który nie rzuca cienia.

Render atlasów trwał 15,48 s. Przechwycenie z gry trwało 7,13 s w ukrytym oknie i z wyłączonym dźwiękiem. Test grafiki zaliczył 1487 kontroli, a kompilacje gracza i DEV przeszły test startu. [Projekt Blender](C:/AI2D/animations/szakal-blender-mcp-20261124/wydanie/Szakal-wydmowy.blend) · [Podgląd](C:/AI2D/pipeline/runs/szakal-blender-mcp-20261124/szakal-blender.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-blender-mcp-20261124/report.json)

**24.11.2026 — praca tułowia szakala podczas chodu.**

Krzywe Synfiga przenoszą obciążenie z podparcia tylnych łap na podparcie przednich. Różnica pionowego położenia łopatek i bioder zmienia się w cyklu chodu w zakresie 4,64 px, wobec 0 px we wcześniejszej animacji. Największa zmiana między próbkami cyklu wyniosła 0,49 px. Kark i nasada ogona podążają za grzbietem. Tekstura klatki i zadu wchodzi w widok na odpowiednim końcu tułowia w miarę skrętu. Kontrola pełnego obrotu wykazała minimum 1,08 px odstępu między obrysami głowy i tułowia. Sprawdzono 224 połączone pozy chodu oraz 32 końcowe pozy po upadku.

Render krzywych Synfiga trwał 6,25 s. Przechwycenie sceny z gry trwało 7,23 s. Obie wersje przeszły test startu. Test grafiki zaliczył 1488 z 1488 kontroli. [Projekt Synfiga](C:/AI2D/animations/szakal-tulow-chod-20261124/ruch-szakala.sif) · [Podgląd](C:/AI2D/pipeline/runs/szakal-tulow-chod-20261124/szakal-tulow-chod.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-tulow-chod-20261124/report.json)

**24.11.2026 — połączenia części szakala podczas skrętu.**

Klatka zasłania dolną część szyi i nasady kończyn. Górne mocowanie szyi jest punktem wspólnym z głową. Każda łapa ma jeden ciągły pas tekstury, a z geometrii tułowia wynika położenie jej nasady. Kontrola pełnego obrotu w pięciu fazach wykazała co najmniej 1,47 px pionowego odstępu między obrysami głowy i tułowia. Szyja zachowała połączenie z oboma obrysami. W 224 maskach z renderera nie znaleziono odłączonych fragmentów o powierzchni co najmniej siedmiu pikseli. Sprawdzono też ugryzienie i 32 końcowe pozy upadku.

Render krzywych Synfiga trwał 6,02 s. Przechwycenie sceny z gry trwało 6,78 s. Obie kompilacje przeszły test startu, a test grafiki zaliczył 1487 z 1487 kontroli. [Master Krity](C:/AI2D/sprites/szakal-spojne-czesci-20261124/Szakal-czesci.kra) · [Podgląd](C:/AI2D/pipeline/runs/szakal-spojne-czesci-20261124/szakal-spojne-czesci.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-spojne-czesci-20261124/report.json)

**24.11.2026 — nowy malowany rig 2D szakala.**

Tułów ma jeden obrys grzbietu i brzucha rzutowany z kąta obrotu. Malowane tekstury z Krity zmieniają kolor w granicach tej samej geometrii. Synfig dostarcza krzywe kroku, podnoszenia łapy, głowy, ogona, ugryzienia i upadku. Cztery nogi mają stałe długości odcinków i wspólne punkty mocowania. W pomiarze co 3° maksymalna zmiana szerokości wyniosła 2,03 px na tylnym półobrocie i 1,65 px na przednim. W próbach nie wystąpiło chwilowe odwrócenie kierunku zmiany szerokości. Sprawdzono 224 pozy z cieniem i maską kursora, trafienie ugryzieniem i 32 pozy końcowe po upadku.

Render 61 klatek Synfiga trwał 6,03 s. Przechwycenie sceny z gry trwało 6,90 s. Obie wersje przeszły test startu. Test grafiki zaliczył 1485 z 1485 kontroli. [Projekt Synfiga](C:/AI2D/animations/szakal-rig-2d-final-20261124/ruch-szakala.sif) · [Master Krity](C:/AI2D/sprites/szakal-rig-2d-20261124/Czesci-szakala-final.kra) · [Podgląd](C:/AI2D/pipeline/runs/szakal-rig-2d-20261124/gotowe/szakal-nowy-rig.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-rig-2d-20261124/gotowe/report.json)

**24.11.2026 — płynna szerokość szakala przy skręcie.**

Pas tułowia jest dopasowany do gładkiej krzywej szerokości na całym obrocie. Gdy biodro i łopatka zaczynają się nakładać, ich odległość przestaje rozciągać tylny obrys. Porównanie renderów wykazało zwężenie pasa tułowia od tyłu z 22,71 do 20,48 px. Największa zmiana w jednym kroku o 3° na tylnym półobrocie spadła z 2,84 do 2,39 px, a wcześniejsze ponowne poszerzenie o 1,11 px zniknęło w sprawdzonych fazach. Test regresji mierzy pełny obrót w spoczynku i w czterech fazach chodu.

Przechwycenie sceny trwało 6,84 s. Obie wersje przeszły test startu. Test grafiki zaliczył 1484 z 1484 kontroli. [Podgląd](C:/AI2D/pipeline/runs/szakal-plynny-tylny-obrys-20261124/odbior/szakal-plynny-tylny-obrys.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-plynny-tylny-obrys-20261124/odbior/report.json) · [Test grafiki](C:/AI2D/pipeline/runs/szakal-plynny-tylny-obrys-20261124/graphics-tests.txt)

**24.11.2026 — proporcje tułowia szakala podczas skrętu.**

W 64 kątach i 29 pozach renderer dopasowuje odcinek od biodra do łopatki do rzutu długości profilu. Głębokość klatki jest mierzona osobno na pionowych przekrojach tułowia. W porównaniu renderów błąd RMS długości spadł z 3,59 do 0,41 px, a głębokości z 3,00 do 0,58 px. W żadnej z 1856 skorygowanych póz przerwa między nasadą łapy a obrysem tułowia nie przekroczyła 2 px. Pomiar maski wskazania wykazał jedną rozbieżność w 135 650 próbkach pokrycia. Sprawdzono granice kierunków, ugryzienie i 32 końcowe pozy ciała.

Przechwycenie sceny trwało 6,68 s. Obie kompilacje przeszły test startu, a test grafiki zaliczył 1480 z 1480 kontroli. [Podgląd](C:/AI2D/pipeline/runs/szakal-proporcje-tulowia-20261123/odbior/szakal-proporcje-tulowia.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-proporcje-tulowia-20261123/odbior/report.json)

**23.11.2026 — stała skala szakala przy zmianie kierunku.**

Kalibracja wyrównuje położenie tułowia, wysokość sylwetki i podparcie łap w tej samej fazie kroku. W 1408 próbach renderera różnica wysokości środka tułowia między kierunkami spadła z 6,64 do 0,01 px. Maksymalne odchylenie pola obrysu od krzywej projekcji spadło z 22,92% do 14,76%. Szerokość bioder od tyłu wynosi średnio 22,69 px podczas chodu. Renderer odczytuje też starszą kalibrację i zachowuje kotwicę martwego ciała.

Przechwycenie sceny trwało 6,66 s. Obie kompilacje przeszły test startu, a test grafiki zaliczył 1480 z 1480 kontroli. [Podgląd](C:/AI2D/pipeline/runs/szakal-stala-skala-20261123/gotowe/szakal-stala-skala.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-stala-skala-20261123/gotowe/report.json)

**23.11.2026 — sylwetka szakala od tyłu.**

Korekta szerokości zwęża tylny obrys i płynnie zanika przy skręcie do profilu. W spoczynku średnia szerokość w pasie bioder od tyłu zmalała z 32,44 do 22,81 px. Podczas chodu różnica wysokości między kierunkami w tej samej fazie kroku wynosiła najwyżej 2 px w 1408 próbach renderera. Sprawdzono maskę wskazania, ugryzienie i 32 końcowe pozy po upadku.

Przechwycenie sceny z gry trwało 7,28 s. Testy startu obu wersji oraz 1480 kontroli grafiki zakończyły się powodzeniem. [Podgląd](C:/AI2D/pipeline/runs/szakal-smuklejszy-tyl-20261123/szakal-smuklejszy-tyl.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-smuklejszy-tyl-20261123/report.json)

**23.11.2026 — rozmiar szakala podczas skrętu.**

Kalibracja 64 kątów i 29 póz wyrównuje wysokość przy zachowaniu skrótu perspektywicznego. Osobne przekształcenia górnej i dolnej części sylwetki ograniczają wpływ wysuwanej łapy na skalę tułowia. W 1408 próbach renderera największa różnica wysokości przy tej samej fazie kroku spadła z 15 do 2 px. Różnica szerokości tułowia między widokiem od przodu i od tyłu spadła z 7 do 2 px. Ponownie sprawdzono granice kierunków, maskę kursora i 32 końcowe pozy ciała.

Przechwycenie sceny z gry trwało 6,81 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-staly-rozmiar-20261123/szakal-staly-rozmiar.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-staly-rozmiar-20261123/report.json)

**23.11.2026 — ciągły skręt Szakala wydmowego.**

Synfig wyeksportował tułów z ogonem osobno od kończyn. Lokalny model FILM z ComfyUI przygotował pola ruchu dla 1184 par póz. Renderer interpoluje tułów po polu ruchu i obrysie, a każdą z czterech łap prowadzi po wspólnych położeniach stawów. W grze kierunek wynika z ciągłego kąta obrotu na mapie. W 224 pozach pośrednich obrys wskazywania odpowiadał renderowi. W 32 parach przy granicach dawnych widoków największa różnica powyżej progu 22/255 objęła 14 pikseli. Po ugryzieniu i upadku sprawdzono wszystkie kierunki i 32 pozycje ciała.

Render Synfiga trwał 20,59 s, wyznaczenie pól FILM 16,10 s, przechwycenie sceny z gry 6,93 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-plynny-skret-20261123/szakal-plynny-skret.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-plynny-skret-20261123/report.json)

**23.11.2026 — 16 kierunków chodu Szakala wydmowego.**

Cztery nowe widoki z GPT Image po retuszu w Kricie dają osiem dodatkowych kierunków z odbiciami. Projekcja kątów i próg przełączania działają w płaszczyźnie mapy. Synfig wyrenderował 296 dodatkowych klatek dla chodu, spoczynku, ugryzienia i upadku. W spoczynku największa różnica szerokości między sąsiednimi widokami spadła z 46 do 25 pikseli atlasu. Sprawdzono 666 połączonych klatek z atlasów, 224 pozy z GPU i 32 końcowe pozy ciała. Gra pokazała wszystkie 16 kierunków w jednym okrążeniu. [Arkusz i polecenie](../desert/new-enemies/jackal-intermediate-prompt.md)

Render Synfiga trwał 17,76 s. Przechwycenie sceny z gry trwało 6,75 s. Obie wersje przeszły test uruchomienia. Test grafiki zakończył się wynikiem 1480/1480. [Podgląd](C:/AI2D/pipeline/runs/szakal-16-kierunkow-20261123/szakal-skret.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-16-kierunkow-20261123/report.json)

**23.11.2026 — klatkowy chód Szakala wydmowego.**

Synfig składa tułów, cztery niezależne łapy i ogon z istniejącej ilustracji Krity. Gra wybiera pojedynczą klatkę w stałej skali. Próg zmiany widoku stabilizuje kierunek podczas skrętu. Zapisano 370 klatek dla pięciu narysowanych kierunków i trzech odbić w grze. Wszystkie klatki mają połączoną sylwetkę. Górny obrys przy chodzie w danym kierunku przesuwa się najwyżej o trzy piksele atlasu. W 112 ujęciach z GPU maska kursora zgadzała się z renderem. Sprawdzono trafienie i unieruchomienie 16 końcowych póz po upadku.

Render Synfiga trwał 21,76 s. Przechwycenie scen z gry trwało 12,20 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-klatki-20261123/szakal-chod.webp) · [Pomiary](C:/AI2D/pipeline/runs/szakal-klatki-20261123/report.json)

**23.11.2026 — anatomia chodu szakala.**

Osobne krzywe Synfiga sterują łokciem i nadgarstkiem przedniej łapy oraz kolanem i stawem skokowym tylnej. Szakal stawia tylną łapę przed przednią po tej samej stronie. Ruch nasad i stawów przenoszą segmenty wspólnej siatki malowidła. Próby chodu objęły osiem kierunków i 480 próbek cyklu. Z przodu i z tyłu największy poprzeczny ruch czubka łapy wyniósł 1,11 px, a najmniejszy rozstaw łap w parze 21,53 px. W 32 maskach sylwetka zachowała ciągłość. Sprawdzono także ugryzienie i 16 końcowych póz po upadku. Test grafiki gry zakończył się wynikiem 1480/1480. [Materiał referencyjny University of Minnesota](https://vanat.ahc.umn.edu/mGaits/)

Synfig wyrenderował 61 próbek w 13,15 s. Przechwycenie obu ujęć w grze trwało 11,67 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-anatomia-chodu-20261123/szakal-chod.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-anatomia-chodu-20261123/report.json)

**23.11.2026 — płynniejszy chód i skręt szakala.**

Krzywe Synfiga prowadzą dłuższy cykl kroku, łagodne oderwanie i postawienie łapy oraz przenoszenie ciężaru z ruchem głowy i ogona. Lokalna korekta siatki zachowuje połączenie nóg i tułowia. Dopasowanie punktów głowy i podparcia między sąsiednimi widokami obniżyło średni przeskok mierzonego punktu głowy przy zmianie widoku z 12,27 do 0,72 px.

Sprawdzono 128 póz, kontakt z podłożem po upadku, trafienie ugryzieniem oraz 32 połączone maski sylwetki. Synfig wyrenderował 61 próbek w 11,56 s. Przechwycenie scen w grze trwało 11,52 s. [Podgląd chodu](C:/AI2D/pipeline/runs/szakal-plynny-chod-20261123/szakal-plynny-chod.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-plynny-chod-20261123/report.json)

**23.11.2026 — nowa ilustracja i animacje szakala.**

GPT Image przygotował nową ilustrację z puszystym ogonem, ciemnym grzbietem i fioletową chustą. Retusz w Kricie zachował alfę sylwetek. Łapy wyginają się wraz z malowidłem na wspólnej siatce. Nasady pozostają w tułowiu. Przy zmianie kierunku silnik prowadzi szerokość i środek sylwetki między widokami. Krzywe Synfiga prowadzą podparcie łap, ugryzienie i upadek na bok.

W 32 maskach z gry cała sylwetka pozostała jednym połączonym obszarem. Sprawdzono 128 póz we wszystkich kierunkach, ugryzienie i 16 końcowych póz po upadku. Synfig wyrenderował 61 próbek w 11,18 s. Przechwycenie sceny z gry trwało 6,09 s. [Grafika źródłowa i polecenie](../desert/new-enemies/jackal-repaint-prompt.md) · [Podgląd z gry](C:/AI2D/pipeline/runs/szakal-od-nowa-20261123/szakal-od-nowa.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-od-nowa-20261123/report.json)

**23.11.2026 — animowany rysunek 2D szakala.**

Szakal korzysta z rysunku o wspólnych punktach mocowania łap, grzbietu, ogona i głowy. Silnik wylicza położenie elementów z kierunku, fazy chodu i krzywych Synfiga. Sierść oraz chusta pobierają teksturę ze stałych miejsc atlasu z Krity. Filtrowanie drobnych włosów zależy od skali na ekranie. Ten sam rysunek obsługuje ugryzienie, upadek, ciało, cień i wybór kursorem.

W 128 próbkach skrętu renderer używał nowego rysunku. Wszystkie 16 sprawdzonych masek miało połączoną sylwetkę przy tolerancji 2 px. Sprawdzono rzeczywiste trafienie i 16 końcowych póz ciała w ośmiu kierunkach. Synfig wyrenderował 61 próbek w 11,10 s. Przechwycenie klatek z Morza Piasków trwało 6,14 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-rysowana-animacja-20261123/szakal-nowy-chod.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-rysowana-animacja-20261123/report.json)

**23.11.2026 — stabilna sylwetka szakala w chodzie.**

W 64 widokach wyrównano wysokość i dopasowano szerokość do kąta patrzenia. Ogon w tylnym skręcie ma osobne dopasowanie do tułowia. W 160-pikselowych klatkach zakres wysokości sylwetki spadł z 18 do 4 px, a największy skok dolnego obrysu w tylnym skręcie z 23 do 1 px. Podczas chodu stawy prowadzą łapy bez zmiany długości nóg, a krzywe Synfiga ograniczają kołysanie grzbietu i głowy w rytmie kroku.

Sprawdzono prosty chód, chód przez cztery kierunki, trafienie oraz kontakt ciała z ziemią. Synfig wyrenderował 61 próbek w 9,96 s. Przechwycenie dwóch sekwencji na Morzu Piasków trwało 5,81 s. [Podgląd](C:/AI2D/pipeline/runs/szakal-stabilny-chod-20261123/szakal-chod.webp) · [Raport](C:/AI2D/pipeline/runs/szakal-stabilny-chod-20261123/report.json)

**23.11.2026 — płynniejszy ruch szakala i żniwiarza.**

64 widoki na gatunek zastępują mieszanie sąsiednich sylwetek w grze. Geometria części zmienia się nadal z kątem obrotu. Krzywe Synfiga prowadzą osobne fazy podparcia łap szakala, wybicie do ugryzienia i amortyzację. U żniwiarza krok i zamach angażują kolana, obrót tułowia i całą rękę prowadzącą sierp. Po śmiertelnym ciosie kończyny uginają się przed przechyłem i oparciem ciała o grunt.

Sprawdzono wybór klatki i maskę kursora w 128 próbkach skrętu na gatunek, obrażenia zadawane w rzeczywistej walce i 32 końcowe pozy ciał. Synfig wyrenderował 61 próbek w 10,10 s. Render, odczyt i zapis 188 klatek z Morza Piasków trwał 4,97 s. [Podgląd z gry](C:/AI2D/pipeline/runs/pustynne-bestie-plynny-ruch-20261123/szakal-i-zniwiarz.webp) · [Raport](C:/AI2D/pipeline/runs/pustynne-bestie-plynny-ruch-20261123/report.json)

**23.11.2026 — chód, ataki i upadki pustynnych bestii.**

Przy skręcie Żniwiarz zachowuje pełny napierśnik pod unoszącym się ramieniem. Sierp ma osobny atlas z przezroczystym tłem i porusza się razem z dłonią przy zgięciu łokcia. Usunięto dawną smugę cięcia. Szakal stawia łapy z przesunięciem fazy, a jego głowa pozostaje połączona z karkiem podczas skoku i obrotu. W upadku zwierzę podkurcza łapy. Żniwiarz zgina kończyny i opiera broń przy ciele. Oba tułowie zachowują grubość, a zetknięcie z podłożem wyznacza obrys grafiki.

Sprawdzono osiem kierunków każdego gatunku, rzeczywiste trafienia i wybór ciała kursorem. W 64 próbkach ataku malowane części tworzyły po jednym połączonym obrysie przy tolerancji dwóch pikseli na krawędź. Synfig wyrenderował 61 klatek krzywych w 8,44 s. Przechwycenie 1184 klatek z gry wraz z symulacją i zapisem trwało 14,80 s. Testy startu wersji gracza i DEV wykonano w ukrytym oknie i z wyłączonym dźwiękiem. [Animowany podgląd](C:/AI2D/pipeline/runs/pustynne-bestie-ruch-20261123/pustynne-bestie-osiem-stron.webp) · [Pomiary](C:/AI2D/pipeline/runs/pustynne-bestie-ruch-20261123/report.json) · [Źródła](../desert/new-enemies/README.md)

**23.11.2026 — dwa nowe gatunki na pustyni.**

Szakal wydmowy przywiera do ziemi przed krótkim skokiem do ugryzienia. Szklany żniwiarz cofa zakrzywiony sierp, przenosi ciężar i wyprowadza szerokie cięcie. Każdy gatunek ma 32 widoki, osobne klucze ruchu i jeden atlas. W tle zarejestrowano chód ze zmianą kierunku, trafienia oraz upadki na piasku. Testy potwierdziły wystąpienie obu gatunków w każdym z sześciu sektorów oraz zachowanie pokonanych przeciwników przy migracji starszych zapisów i ponownym wczytaniu.

Synfig wyrenderował 61 próbek krzywych w 13,90 s. Przechwycenie 149 klatek z gry wraz z symulacją i zapisem trwało 10,66 s przy ukrytym oknie i wyłączonym audio. [Źródła i integracja](../desert/new-enemies/README.md) · [Podgląd z gry](C:/AI2D/pipeline/runs/pustynne-bestie-20261123/pustynne-bestie.webp) · [Wynik przechwycenia](C:/AI2D/pipeline/runs/pustynne-bestie-20261123/capture-receipt.json)

**23.11.2026 — celowanie pięścią Varkhora.**

Varkhor wybiera ramię przy rozpoczęciu zamachu. Tor pięści uwzględnia położenie bohatera z dokładnością do jego rzeczywistego kierunku i wysokości podłoża. W trakcie odtwarzania końca ciosu ramię zachowuje ostatni cel. Zapis w wersji 32 przechowuje ramię i cel, a zapis w wersji 31 nadal odtwarza stan walki. Sprawdzono trafienie, tor pięści i zachowanie celu po ciosie w ośmiu kierunkach. Przechwycenie czterech ujęć z Kaldery wraz z symulacją prób trwało 5,40 s. [Podgląd](C:/AI2D/pipeline/runs/varkhor-kierunek-ciosu-20261123/varkhor-kierunki-ciosu.webp) · [Raport](C:/AI2D/pipeline/runs/varkhor-kierunek-ciosu-20261123/report.json)

**23.11.2026 — boczne uniesienie ramienia Varkhora.**

Podczas zamachu łokieć odchodzi od tułowia i unosi się niemal na wysokość barku. Przy ciosie na wprost bark obraca się w kierunku środka sylwetki, a pięść trafia w górną część sylwetki bohatera. Oba odcinki ręki zachowują długość. Sprawdzono osiem kierunków oraz zarejestrowano cios od przodu i pod kątem. Render 61 klatek w Synfigu trwał 6,05 s. Przechwycenie dwóch ujęć z Kaldery trwało 2,61 s. [Projekt Synfiga](C:/AI2D/animations/varkhor-lokiec-w-bok-20261123/ruch/strike.sif) · [Podgląd z gry](C:/AI2D/pipeline/runs/varkhor-lokiec-w-bok-20261123/varkhor-lokiec-w-bok.webp) · [Raport](C:/AI2D/pipeline/runs/varkhor-lokiec-w-bok-20261123/report.json)

**23.11.2026 — wspólny ruch kończyny w ciosie Varkhora.**

Tor pięści z Synfiga prowadzi ramię i przedramię o stałych długościach. Łokieć pozostaje po dolnej stronie tego toru, a bark przesuwa się wraz z tułowiem. W ośmiu kierunkach sprawdzono, że pięść nie cofa się w fazie uderzenia, a przy trafieniu łokieć pozostaje lekko zgięty. Render 61 klatek w Synfigu trwał 6,09 s. Przechwycenie 37 klatek z Kaldery trwało 1,44 s. [Projekt Synfiga](C:/AI2D/animations/varkhor-naturalny-cios-20261123/ruch/strike.sif) · [Podgląd z gry](C:/AI2D/pipeline/runs/varkhor-naturalny-cios-20261123/varkhor-naturalny-cios.webp) · [Raport](C:/AI2D/pipeline/runs/varkhor-naturalny-cios-20261123/report.json)

**23.11.2026 — ruch barku w ciosie Varkhora.**

Bark i całe ramię cofają się w zamachu. Bark rusza do przodu, ramię obraca się w stronę celu, a łokieć osiąga wyprost przy trafieniu. Obrót ramienia między końcem zamachu a trafieniem wyniósł co najmniej 51° w ośmiu kierunkach. Render 61 klatek ciosu w Synfigu trwał 6,17 s, a przechwycenie 37 klatek w Kalderze 1,46 s. [Projekt Synfiga](C:/AI2D/animations/varkhor-ruch-barku-20261123/ruch/strike.sif) · [Podgląd z gry](C:/AI2D/pipeline/runs/varkhor-ruch-barku-20261123/varkhor-ruch-barku.webp) · [Raport](C:/AI2D/pipeline/runs/varkhor-ruch-barku-20261123/report.json)

**23.11.2026 — cios Varkhora z łokcia.**

Ramię i przedramię mają osobne osie obrotu. Łokieć zgina się w zamachu i prostuje w kierunku bohatera w momencie trafienia. Przetestowano obrys oraz wykrywanie kursora w czterech fazach ciosu i ośmiu kierunkach. Render 61 klatek ciosu w Synfigu trwał 5,94 s, a przechwycenie 37 klatek w Kalderze 1,56 s. [Projekt Synfiga](C:/AI2D/animations/varkhor-ciosem-z-lokcia-20261123/ruch/strike.sif) · [Podgląd z gry](C:/AI2D/pipeline/runs/varkhor-ciosem-z-lokcia-20261123/varkhor-ciosem-z-lokcia.webp) · [Raport](C:/AI2D/pipeline/runs/varkhor-ciosem-z-lokcia-20261123/report.json)

**23.11.2026 — pancerz i walka Varkhora.**

Atlas Varkhora zachowuje obrys wszystkich części. Pory, rysy i żar w pancerzu pochodzą z tekstur Sunburst przetworzonych lokalnie przez Real-ESRGAN x2plus w ComfyUI i retuszowanych w Kricie. Klucze Synfiga prowadzą przenoszenie ciężaru w chodzie, zamach pięścią i gest erupcji. Ostrzeżenia na podłożu używają promieni trafienia z gry. Sprawdzono uderzenie i kolejność zapłonu trzech szczelin w Kalderze. Synfig wyrenderował trzy przebiegi po 61 klatek w 17,51 s. Przechwycenie 107 klatek z gry trwało 5,33 s. [Projekt Krity](C:/AI2D/sprites/varkhor-odnowa-20261122/varkhor-pancerz.kra) · [Projekty Synfiga](C:/AI2D/animations/varkhor-odnowa-20261122/ruch) · [Podgląd z gry](C:/AI2D/pipeline/runs/varkhor-odnowa-20261122/varkhor-kaldera.webp) · [Raport](C:/AI2D/pipeline/runs/varkhor-odnowa-20261122/report.json)

**22.11.2026 — model Salamandry lawowej.**

Salamandra ma wydłużony pysk, wyraźniejsze łapy, grzbiet z dwoma rzędami płyt i zwężający się ogon. Materiały z Sunburst wyostrzono lokalnie w ComfyUI przez Real-ESRGAN x2plus. Kontrast łusek poprawiono na osobnej warstwie w Kricie. Chód, atak i upadek korzystają z tych samych powierzchni. W 36 kierunkach sprawdzono zgodność obrysu z wykrywaniem kursora. Render i zapis 71 klatek z Kaldery trwał 1,49 s. [Materiały w Kricie](C:/AI2D/sprites/kaldera-salamandra-model-20261122/salamandra-materialy.kra) · [Podgląd](C:/AI2D/pipeline/runs/kaldera-salamandra-model-20261122/salamandra-lawowa.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-salamandra-model-20261122/report.json)

**22.11.2026 — ogon Rogacza Żaru.**

Krótki ogon z sierścią jest osadzony w zadzie. W Synfigu dodano osobny przebieg wychylenia końcówki w rytmie chodu. Podczas upadku ogon obraca się z tułowiem i pozostaje widoczny na ciele. W 60 klatkach skrętu sylwetka pozostała połączona, a kontrola przesłaniania objęła 216 ujęć. Render 61 klatek w Synfigu trwał 2,85 s. Odczyt i zapis 66 klatek chodu z Kaldery trwał 3,37 s, a 18 klatek upadku 0,45 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-ogon-20261122/rogacz-ogon.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-ogon-20261122/report.json)

**22.11.2026 — chód Rogacza Żaru.**

W Synfigu ustawiono dłuższy krok, osobne wykresy przednich i tylnych kopyt oraz pochylenie racic w trakcie wymachu. Kolejne kopyta przejmują ciężar, a barki, zad i kark płynnie podążają za krokiem. W 1984 pomiarach prostego chodu w ośmiu kierunkach kopyto pozostawało przy punkcie oparcia. Sprawdzono też przesłanianie w 216 ujęciach. Synfig wyrenderował 61 próbek w 3,04 s, a odczyt i zapis 66 klatek z Kaldery trwał 3,43 s. [Projekt Synfiga](../volcano/cinderhorn/motion/rogacz-chod.sif) · [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-naturalny-chod-20261122/rogacz-chod.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-naturalny-chod-20261122/report.json)

**22.11.2026 — sierść na nogach Rogacza Żaru.**

Krótsze włosy na przednich i tylnych nogach są osadzone na powierzchni nad racicami. Podążają za zgięciem nóg i są przesłaniane podczas skrętu oraz upadku. Sprawdzono kolejność powierzchni w 216 ujęciach i ciągłość 60 klatek skrętu. Odczyt i zapis klatek z Kaldery podczas chodu trwał 3,40 s, a podczas upadku 0,42 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-futro-nog-20261122/rogacz-futro-nog.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-futro-nog-20261122/report.json)

**22.11.2026 — upadek i ciało Rogacza Żaru.**

Rogacz przewraca się od strony trafienia. Krzywe Synfiga prowadzą zgięcie przednich i tylnych nóg, przechył i oparcie boku o podłoże. Sierść, rogi i tułów pochodzą z tego samego modelu w walce, podczas upadku i po kontakcie z ziemią. Pozycja ciała, cień, obrys kursora i miniatura korzystają z końcowej pozy. [Projekt Synfiga](../volcano/cinderhorn/motion/rogacz-upadek.sif)

Sprawdzono osiem kierunków i oba boki upadku. Od kontaktu z ziemią klatki ciała i obrysu pokryły się piksel w piksel. Synfig wyrenderował 61 klatek w 2,97 s. Render podglądu z Kaldery wraz z odczytem i zapisem trwał 0,42 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-martwe-cialo-20261122/rogacz-upadek.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-martwe-cialo-20261122/report.json)

**22.11.2026 — proporcje tułowia Rogacza Żaru.**

Klatka piersiowa ma głębszy profil przy przednich nogach. Lędźwie są węższe, brzuch unosi się przed tylnymi nogami, a grzbiet opada ku zadowi. Mocowania nóg dopasowano do tych przekrojów. W przednim rzucie dopasowano również rozmiar ciała po upadku. Próbka klatek skrętu potwierdziła ciągłość sylwetki i przesłanianie w 216 ujęciach. Render 66 klatek z Kaldery wraz z odczytem i zapisem trwał 3,40 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-proporcje-20261122/rogacz-zaru.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-proporcje-20261122/report.json)

**22.11.2026 — pojedyncze włosy w sierści Rogacza Żaru.**

Matową sierść z Sunburst dopasowano do atlasu w lokalnym ComfyUI. W Kricie domalowano pojedyncze włosy i ich zwężające się końcówki. Dłuższe pasma na bokach, grzbiecie oraz karku są osadzone na obrysie i poruszają się wraz ze skórą. W 60 klatkach skrętu włosy były widoczne poza poprzednim obrysem, a sylwetka pozostała połączona. Ponownie sprawdzono przesłanianie w 216 ujęciach. Render 66 klatek z Kaldery wraz z odczytem i zapisem trwał 3,36 s. [Projekt Krity](C:/AI2D/sprites/kaldera-rogacz-wlosy-20261122/rogacz-wlosy.kra) · [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-wlosy-20261122/rogacz-zaru.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-wlosy-20261122/report.json)

**22.11.2026 — obrys tułowia, głowy i nóg Rogacza Żaru.**

Krzywe przekrojów prowadzą płynny obrys bioder, grzbietu, barków, karku i pyska. Nos i uszy mają łagodniejsze krawędzie. Nogi zwężają się ku racicom, a zaokrąglenia wokół kolan zachowują punkty podparcia. W 216 ujęciach sprawdzono przesłanianie części. W 60 klatkach skrętu sylwetka pozostała połączona. Render 66 klatek z Kaldery z odczytem i zapisem trwał 3,39 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-sylwetka-20261122/rogacz-zaru.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-sylwetka-20261122/report.json)

**22.11.2026 — przesłanianie rogów i nóg Rogacza Żaru.**

Każdy fragment rogu, kończyny i tułowia ma własną głębię w rzucie 2D. Nasady rogów wychodzą z czaszki na boki, a bliższe powierzchnie zasłaniają dalsze podczas skrętu. Porównano 216 ujęć chodu, przygotowania do szarży i biegu z odwróconą kolejnością przekazywania trójkątów do renderera. Żaden piksel nie przekroczył progu różnicy używanego w teście. Render 66 klatek z Kaldery wraz z odczytem i zapisem trwał 3,37 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-rogacz-przeslanianie-20261122/rogacz-zaru.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-przeslanianie-20261122/report.json)

**22.11.2026 — mocowania kończyn, głowa i ostrość sierści Rogacza Żaru.**

Nogi są osadzone wewnątrz barków i bioder. Tułów, szyja i głowa korzystają z jednego obrysu. Nasada czaszki wyznacza obrót głowy i ugięcie szyi. W lokalnym ComfyUI wyostrzono pasma istniejącej tekstury, a w Kricie dopracowano końce kępek. Synfig wyrenderował 61 próbek nowych krzywych w 3,07 s. [Projekt Krity](C:/AI2D/sprites/kaldera-rogacz-stawy-20261122/rogacz-stawy.kra) · [Projekt Synfiga](../volcano/cinderhorn/motion/rogacz-chod.sif)

Sprawdzono 8640 mocowań w różnych fazach chodu i szarży. Wszystkie 60 sprawdzonych sylwetek podczas skrętu pozostało połączonych. Średni kontrast sąsiednich pikseli w próbce futra na boku wzrósł z 10,8 do 20,3. Render 66 klatek z Kaldery wraz z odczytem i zapisem trwał 3,46 s. [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-rogacz-stawy-20261122/rogacz-zaru.webp) · [Wyniki i czasy renderu](C:/AI2D/pipeline/runs/kaldera-rogacz-stawy-20261122/report.json)

**22.11.2026 — sierść i ruch Rogacza Żaru.**

Kępki sierści z Sunburst wyostrzono lokalnie w ComfyUI i domalowano w Kricie. Zachowano wymiary atlasu 1024 × 512 px. Wspólne przekroje barków i karku prowadzą futro od grzbietu do głowy oraz uginają się podczas przygotowania do szarży. Klucze Synfiga rozdzielają podparcie i wymach przednich i tylnych nóg. [Projekt Krity](C:/AI2D/sprites/kaldera-rogacz-futro-20261122/rogacz-futro.kra) · [Projekt Synfiga](../volcano/cinderhorn/motion/rogacz-chod.sif)

Sprawdzono po 360 kątów w spoczynku, chodzie i przygotowaniu do szarży. W obu profilach szerokość wyniosła 120 px, a wysokość w spoczynku 117–120 px. Synfig wyrenderował 61 próbek w 3,13 s. Podgląd 66 klatek z gry powstał w 3,46 s wraz z odczytem i zapisem. [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-rogacz-futro-20261122/rogacz-zaru.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-rogacz-futro-20261122/report.json)

**22.11.2026 — profile skrzydeł Żarowego Draka i wspólny model Rogacza Żaru.**

Przebieg błony i grubsza krawędź skrzydeł draka eksponują większą powierzchnię od przodu i z boku. W porównaniu klatek pole widocznego pigmentu błony wzrosło z 472 do 1053 px od przodu oraz z 881 do 1203 px w prawym profilu i z 843 do 1158 px w lewym profilu.

Rogacz korzysta ze wspólnego szkieletu 2D i jednego zestawu proporcji podczas obrotu. W obu profilach ma 120 px szerokości na klatce testowej, a wysokość w spoczynku mieści się w zakresie 117–120 px. Malowanie bazaltu, sierści i rogów przygotowano w Sunburst, ComfyUI i Kricie. Render podglądu z odczytem i zapisem 66 klatek trwał 3,43 s. [Projekt Krity](C:/AI2D/sprites/kaldera-profile-20261122/rogacz-materialy-final.kra) · [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-profile-20261122/drak-i-rogacz.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-profile-20261122/report.json)

**22.11.2026 — objętość skrzydeł draka i ostrość skrętów rogacza.**

Błony Żarowego Draka są wypukłe i mają ciemniejszy spód przy krawędzi. Nasada, przedramię i żebra skrzydła korzystają z grubszych przekrojów. W 24 ujęciach sylwetka pozostała spójna.

Rogacz Żaru korzysta z dopasowanych konturów i pojedynczej próbki pigmentu na piksel. W próbie chodu z obrotem co 1° średni udział pikseli o częściowym kryciu spadł z 14,6% do 7,9%, a największa zmiana obrysu na krok z 6,7% do 5,0%. Render podglądu obu stworzeń z odczytem i zapisem 66 klatek trwał 3,54 s. [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-skrzydla-rogacz-20261122/drak-i-rogacz.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-skrzydla-rogacz-20261122/report.json)

**21.11.2026 — chód i ostrość łusek Żarowego Draka.**

Oddzielne krzywe przednich i tylnych łap prowadzą podparcie, ugięcie i przestawienie łap. Krok jest powiązany z dystansem na podłożu, a tułów, skrzydła i ogon przenoszą ciężar z przesunięciem fazy. Sprawdzono podparcie wszystkich łap w ośmiu kierunkach. Synfig wyrenderował 61 klatek kontrolnych w 3,45 s. [Projekt Synfiga](../volcano/quadruped-rigs/drake-ruch.sif)

Łuski tułowia i szyi mają indywidualne krawędzie oraz matowe powierzchnie. Pole 512 × 512 w dotychczasowym atlasie przygotowano w Sunburst, ComfyUI i Kricie. Render podglądu z gry z odczytem i zapisem 66 klatek trwał 3,47 s. [Projekt Krity](C:/AI2D/sprites/kaldera-drak-krok-20261121/drak-luski.kra) · [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-drak-krok-20261121/zarowy-drak.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-drak-krok-20261121/report.json)

**21.11.2026 — połączenie szyi i klatki Żarowego Draka.**

Nasada szyi zwęża się od klatki ku głowie, a gardło łagodnie wznosi się ku żuchwie. Szyja i tułów korzystają ze wspólnych przekrojów, współrzędnych tekstury i cieniowania. Zachowano atlas HD oraz kotwice głowy i łap.

W 24 ujęciach sylwetka pozostała spójna. Render podglądu z odczytem i zapisem 66 klatek trwał 3,68 s. [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-drak-szyja-20261121/zarowy-drak.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-drak-szyja-20261121/report.json)

**21.11.2026 — malowanie Żarowego Draka w wyższej rozdzielczości.**

Drak używa atlasu RGBA8 2048 × 1024 z polami 512 × 512 i filtrowaniem anizotropowym. Łuski klatki i pyska, skórę łap oraz błony skrzydeł przygotowano w Sunburst, przetworzono w lokalnym ComfyUI i wykończono w Kricie. W grze podkreślono oko i nozdrze. [Projekt Krity](C:/AI2D/sprites/kaldera-drak-hd-20261121/drak-hd.kra) · [Prompt](C:/AI2D/pipeline/runs/kaldera-drak-hd-20261121/prompt-sunburst.txt)

Kontury draka pokryły się w 24 kierunkach, a 90 porównanych ujęć pełzacza pokryło się piksel w piksel. Render podglądu z odczytem i zapisem 66 klatek trwał 3,47 s. [Podgląd z gry](C:/AI2D/pipeline/runs/kaldera-drak-hd-20261121/zarowy-drak.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-drak-hd-20261121/report.json)

**21.11.2026 — proporcje tułowia draka i pełzacza.**

Profil draka ma szerszą klatkę piersiową, wcięcie brzucha i osobną linię bioder. Pełzacz ma wydłużony, spłaszczony pancerz z zachodzącymi na siebie płytami i podwiniętym podbrzuszem. Przekroje są osadzone na istniejących kotwicach ruchu. Zachowano dotychczasowe malowanie atlasu.

W 48 próbkach z renderera sylwetki pozostały spójne, a ślad pozycji i kierunku chodu obu stworzeń pokrył się z poprzednią wersją. Render z odczytem i zapisem 66 klatek trwał 3,36 s. [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-tulowie-20261121/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-tulowie-20261121/report.json)

**21.11.2026 — nowe sylwetki i malowanie draka oraz pełzacza.**

Drak ma dłuższy pysk ze szczęką i osobnymi zębami, zwężający się ogon oraz skrzydła z łukowatymi wcięciami między żebrami. Pełzacz ma niższą, szerszą skorupę z nieregularnymi płytami i wyraźnym podbrzuszem. Osiem malowanych powierzchni z Sunburst przeskalowano lokalnie w ComfyUI i dopracowano w Kricie. [Projekt Krity](C:/AI2D/sprites/kaldera-anatomia-czworonogow-20261121/kaldera-anatomia.kra)

W 48 ujęciach z renderera nie wykryto oderwanych części sylwetki. Ślad ruchu obu stworzeń pokrywa się z poprzednią wersją. Render podglądu z odczytem i zapisem 66 klatek trwał 3,43 s. [Podgląd z Kaldery](C:/AI2D/pipeline/runs/kaldera-anatomia-czworonogow-20261121/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-anatomia-czworonogow-20261121/report.json)

**21.11.2026 — nowe malowanie draka i pełzacza.**

Sunburst przygotował osiem malowanych powierzchni. Lokalny ComfyUI przetworzył je modelem Real-ESRGAN x2plus. W Kricie rozdzielono części, skorygowano oświetlenie i domalowano przetarcia na łuskach, żyłkowanie błon i krawędzie płyt. Gra ładuje atlas RGBA 1024 × 512. Współrzędne malowania obracają się razem z pancerzem, a rysowanie ciała i efektów zachowuje tekstury przy zmianie materiału. [Master Krity](C:/AI2D/sprites/kaldera-czworonogi-malowanie-20261121/kaldera-retusz-czworonogow.kra) · [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.1)

Porównano 24 ujęcia każdego modelu w rzeczywistym rendererze. Wszystkie 48 masek alfa pokrywa się piksel w piksel. Oba potwory pokonały ten sam tor w podglądzie Kaldery. Odczyt i zapis 66 klatek renderu trwał 3,60 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-czworonogi-malowanie-20261121/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-czworonogi-malowanie-20261121/report.json)

**20.11.2026 — nowe animacje i rigi 2D draka oraz pełzacza.**

Każda łapa ma wspólny punkt mocowania uda do tułowia, kolana do podudzia i pazurów do stopy. Żarowy drak opiera błony i żebra skrzydeł na wspólnych konturach. Pancerz pełzacza ma jeden kontur i zachodzące na siebie płyty. Silnik rysuje te same części podczas chodu, ataku, upadku i spoczynku, a kąt obrotu przesuwa wspólne punkty wszystkich części. Cztery malowane materiały wygenerowano w Sunburst i rozdzielono na warstwy w Kricie. [Materiały](C:/AI2D/sprites/kaldera-nowe-rigi-czworonogow-20261120/materialy-czworonogow.kra)

Nowe klucze kroku, oddechu, ugryzienia, ognia i upadku zapisano w Synfigu. Render kontroli 122 klatek krzywych trwał 5,93 s. Render pełnego obrotu w chodzie z odczytem i zapisem 66 klatek Kaldery trwał 3,70 s. W zestawie 24 sprawdzonych sylwetek każdego stworzenia nie wykryto osobnych fragmentów po uwzględnieniu jednopikselowej krawędzi. [Projekty Synfiga](../volcano/quadruped-rigs/) · [Podgląd](C:/AI2D/pipeline/runs/kaldera-nowe-rigi-czworonogow-20261120/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-nowe-rigi-czworonogow-20261120/report.json)

**20.11.2026 — przejścia kierunkowe draka i pełzacza.**

Z ośmiu malowanych kierunków i istniejących ujęć pośrednich przygotowano po 128 gotowych póz kierunkowych RGBA. Silnik dobiera ujęcia bez mapy odkształceń i stosuje jedną kolejność warstw w obrębie każdej klatki. Atlas zasila kolor, wybór kursorem i cień. Klucze Synfiga prowadzą krok również w trakcie skrętu. [Eksport atlasu](../../tools/media/caldera_direction_cels.py)

W próbie co 1° udział półprzezroczystych pikseli spadł z 8,9% do 5,8% u pełzacza i z 11,7% do 9,2% u draka. Maksymalna różnica koloru kolejnych ujęć wzrosła u obu modeli. Render z gry z odczytem i zapisem 54 klatek trwał 2,79 s. [Podgląd](C:/AI2D/pipeline/runs/drak-pelzacz-czyste-przejscia-20261120/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/drak-pelzacz-czyste-przejscia-20261120/report.json)

**20.11.2026 — chód draka i pełzacza przy zmianie kierunku.**

W Synfigu poprawiono klucze spoczynku, chodu i przechyłu. Skrzydła i szyja draka poruszają się razem z tułowiem, a pancerz i nasada ogona pełzacza korzystają ze wspólnej osi przechyłu. Łapy zachowują stałe wymiary, a punkty podparcia podążają za krokiem.

Synfig wyrenderował 206 klatek w 59,53 s. Render ujęcia z Kaldery z odczytem i zapisem 54 klatek trwał 3,04 s. [Podgląd](C:/AI2D/pipeline/runs/drak-pelzacz-synfig-chod-20261120/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/drak-pelzacz-synfig-chod-20261120/report.json)

**20.11.2026 — stabilna bryła pancerza pełzacza i skala draka.**

Obrys pancerza pełzacza korzysta z ośmiu dopasowanych kierunków bazowych i wspólnego rzutu bryły 2D. Łapy i ogon korzystają z dotychczasowych kluczy ruchu. Różnicę wysokości draka skorygowano względem kotwicy na podłożu. Paszcza, obrys kursora i cień uwzględniają tę samą korektę.

Przy stałej fazie chodu wysokość draka w próbie co 1° mieści się w zakresie 95–102 px. Przed korektą zakres wynosił 81–107 px. W porównaniu samego pancerza pełzacza zmienność pola obrysu w kolejnych odcinkach obrotu spadła o 22%. Render podglądu chodu z odczytem i zapisem 54 klatek trwał 2,80 s. [Podgląd](C:/AI2D/pipeline/runs/drak-pelzacz-stabilne-bryly-20261120/drak-i-pelzacz.webp) · [Raport](C:/AI2D/pipeline/runs/drak-pelzacz-stabilne-bryly-20261120/report.json)

**20.11.2026 — ostrość ruchu Żarowego Draka i Żużlowego Pełzacza.**

Silnik dopasowuje detale sąsiednich kierunków, prowadzi jeden kontur między nimi i rysuje pigment z wybranego ujęcia. Paszcza draka ma osobne dopasowanie dla każdego stopnia otwarcia. Cień i wybór myszą korzystają z tego samego konturu co sylwetka. [Generator atlasu](../../tools/media/caldera_crisp_turn.py)

W teście chodu co 1° maksymalna zmiana obrysu spadła z 13,1% do 7,2% u draka oraz z 8,0% do 3,4% u pełzacza. Cztery ujęcia z Kaldery pokazują obrót w miejscu, chód, ugryzienie i ognisty oddech oraz upadek i końcową pozycję obu ciał. Render 233 klatek z odczytem i zapisem trwał 12,69 s. [Raport](C:/AI2D/pipeline/runs/drak-pelzacz-ostry-ruch-20261120/report.json)

**20.11.2026 — płynna zmiana kierunku Rogacza Żaru.**

Głowa, tułów i cztery nogi przechodzą pomiędzy 32 ujęciami. Synfig przygotował ruch kopyt i pochylenie głowy. Kąt biegu i obrotu zmienia się ciągle także w chwili rozpoczęcia szarży. W teście co 1° obraz w chodzie zmienił się 360 razy, wcześniej osiem. Największa zmiana obrysu spadła z 69,75% do 6,72%. [Źródła](../volcano/cinderhorn/README.md)

Render ujęć testowych gry z odczytem i zapisem trwał 1,90 s. Synfig wyrenderował 61 klatek w 4,04 s. Lokalny FILM wygenerował 33 ujęcia w 55,48 s. [Podgląd](C:/AI2D/pipeline/runs/rogacz-plynny-skret-20261120/rogacz-obrot.webp) · [Wyniki](C:/AI2D/pipeline/runs/rogacz-plynny-skret-20261120/report.json)

**20.11.2026 — retusz twarzy Ognistego Chochlika.**

Zewnętrzne cieniowanie policzków, czoła i brody wynika teraz z koloru czaszki. Warstwy Krity zachowują osobne światło wewnątrz oczu, nosa i ust. Ponowny eksport odtworzył oba atlasy bajt w bajt. Oba atlasy i 150 ujęć renderera zachowały istniejący kanał alfa.

Lokalne kompilacje gracza i DEV zaliczyły po 180 klatek startu. Zaliczone zostały 498 prób grafiki i ruchu w Kalderze, 1414 kontroli grafiki oraz 5906 kontroli śmierci. Render testu Kaldery z odczytem i zapisem klatek trwał 4,02 s. [Podgląd](C:/AI2D/pipeline/runs/chochlik-twarz-20261120/twarz-chochlika.webp) · [Raport](C:/AI2D/pipeline/runs/chochlik-twarz-20261120/report.json)

**20.11.2026 — animacje Ognistego Chochlika w Synfigu.**

Natywne klucze Synfiga sterują spoczynkiem, podparciem i przenoszeniem nóg, obrotem, przygotowaniem kuli ognia i upadkiem. Gra korzysta z kluczy wyeksportowanych z `klucze-chochlika.sif`. Próbkowanie koloru w grze ogranicza migotanie łusek. [Źródła i eksport](../volcano/puppets/README.md)

Synfig wyrenderował 365 klatek pięciu projektów. Render pełnego obrotu trwał 22,61 s. Sprawdzono sylwetki z Synfiga i z renderera gry na tych samych pozach. Podgląd został wykadrowany z renderera gry. [Podgląd](C:/AI2D/pipeline/runs/chochlik-synfig-20261120/chochlik-obrot-synfig.webp) · [Raport](C:/AI2D/pipeline/runs/chochlik-synfig-20261120/report.json)

**20.11.2026 — nowy obrót całego ciała Ognistego Chochlika.**

Atlas 360 ujęć łączy głowę i tułów. W grze wspólny kąt steruje całym ciałem, a oba segmenty przy każdym stawie korzystają ze wspólnego mocowania. Chód ma fazę podparcia i przenoszenia nóg. Punkt startowy kuli ognia podąża za dłońmi, a całe ciało przewraca się wokół wspólnej osi. [Źródła atlasu i animacji](../volcano/puppets/README.md)

Sprawdzono 3240 póz w trzech skalach w spoczynku, w chodzie i podczas rzutu. Maksymalna zmiana obrysu w próbie co 1° wyniosła 4,88%. Render wykadrowanego podglądu z odczytem i zapisem klatek trwał 0,85 s, render 60 klatek referencyjnych w Synfigu 3,08 s, a pełnego obrotu w scenie 3,61 s. Są to czasy ukończenia renderów. [Podgląd](C:/AI2D/pipeline/runs/chochlik-nowy-obrot-ciala-20261120/chochlik-obrot-calego-ciala.webp)

Zaliczono 498 prób przeciwników Kaldery, 1414 kontroli grafiki i 5906 kontroli śmierci. Obie lokalne kompilacje mają ten sam zweryfikowany atlas i przeszły po 180 klatek testu startu. [Raport](C:/AI2D/pipeline/runs/chochlik-nowy-obrot-ciala-20261120/report.json)

**20.11.2026 — głowa chochlika jako jeden sprite.**

Z oryginalnych wycinanek powstało 360 kompletnych dwuwymiarowych ujęć głowy. Malowanie oczu i pyska podąża za powierzchnią czaszki, a nasady rogów są osadzone pod jej krawędzią. Silnik obraca całą głowę w jednym kawałku i używa tego samego sprite’a do cienia, podświetlenia i wyboru kursorem. Zachowano geometrię tułowia i kończyn oraz tory chodu i rzutu. [Źródła atlasu](../volcano/puppets/README.md)

Maksymalna zmiana obrysu głowy między kolejnymi kątami w atlasie wyniosła 1,96%. W 361 ujęciach renderera głowa zachowała jeden obrys, a w 120 ujęciach w chodzie największy dodatkowy fragment miał jeden piksel. Render wykadrowanego podglądu wraz z odczytem i zapisem trwał 1,00 s. [Podgląd](C:/AI2D/pipeline/runs/chochlik-jedna-glowa-20261120/chochlik-pelna-glowa.webp)

Zaliczono 498 prób grafiki przeciwników Kaldery, 1414 kontroli grafiki i 5906 kontroli śmierci. Obie kompilacje zawierają zweryfikowany atlas i przeszły po 180 klatek testu startu. [Raport](C:/AI2D/pipeline/runs/chochlik-jedna-glowa-20261120/report.json)

**20.11.2026 — przywrócenie pierwszej animacji chochlika z wyostrzeniem koloru.**

Przywrócono kod geometrii i animacji zapisany przed pierwszą korektą ostrości. Suma kontrolna oryginalnego atlasu jest zgodna. Shader wzmacnia lokalny kontrast koloru wewnątrz wycinanek. Porównano 361 klatek obrotu w spoczynku i 120 klatek obrotu w chodzie z zapisanym renderem pierwszej wersji. Wszystkie klatki zachowały identyczne piksele alfa, w tym pierwotne odstępy między warstwami. Render podglądu z odczytem i zapisem klatek trwał 0,96 s. [Podgląd](C:/AI2D/pipeline/runs/chochlik-pierwsza-animacja-20261120/pierwsza-animacja-chochlika-wyostrzona.webp)

Zaliczono 496 prób przeciwników Kaldery, 1414 kontroli grafiki i 5906 kontroli śmierci. Lokalne kompilacje gracza i DEV przeszły po 180 klatek testu startu. [Raport](C:/AI2D/pipeline/runs/chochlik-pierwsza-animacja-20261120/report.json)

**20.11.2026 — spójna sylwetka chochlika przy obrocie.**

Nasady rogów i pysk mają punkty mocowania wewnątrz czaszki. Uda osadzono głębiej w biodrach, a uda i golenie mają wspólny punkt wewnątrz kolana. Zachowano poprzednie filtrowanie tekstury i fazy ruchu. Renderer przeszedł test 3240 póz w trzech skalach, obejmujący spoczynek, chód i rzut. Dodatkowa próba obrotu co 1° potwierdziła ciągłość sylwetki. Render wykadrowanego podglądu z odczytem i zapisem klatek trwał 0,38 s. [Podgląd](C:/AI2D/pipeline/runs/chochlik-spojna-sylwetka-20261120/obrot-chochlika.webp)

Zaliczono 496 prób obu modeli Kaldery, 1414 kontroli grafiki i 5906 kontroli śmierci. Lokalne kompilacje gracza i DEV przeszły po 180 klatek testu startu. [Raport](C:/AI2D/pipeline/runs/chochlik-spojna-sylwetka-20261120/report.json)

**20.11.2026 — ostrzejszy chochlik i naturalniejszy ruch Obsydianowego Wojownika.**

Tekstura chochlika korzysta z oddzielnie filtrowanych poziomów pomniejszenia i przezroczystych marginesów między częściami. Shader wzmacnia kontrast detali wewnątrz sylwetki. Dla 12 ujęć w skali gry średnia różnica względem obrazu wyrenderowanego w czterokrotnie wyższej rozdzielczości i pomniejszonego uśrednianiem pikseli spadła z 9,53 do 3,93 w skali kanałów RGBA od 0 do 255.

Wojownik wyżej unosi but przy przenoszeniu nogi i kołysze biodrami. Płaszcz i ramiona podążają z opóźnieniem, a przy cięciu napierśnik skręca mocniej. Po cięciu miecz i tarcza wyhamowują osobno. Synfig wyrenderował 41 klatek chodu w 18,51 s, 61 klatek zwykłego cięcia w 25,06 s i 97 klatek Rozłupującego ciosu w 35,74 s. [Źródła ruchu](../volcano/obsidian-sentinel/redesign/pochodzenie.json)

Zaliczono 495 prób obu przeciwników, 1414 kontroli grafiki i 5906 kontroli śmierci. Lokalne kompilacje gracza i DEV przeszły po 180 klatek testu startu. Render wykadrowanego podglądu w skali gry trwał 0,72 s wraz z odczytem i zapisem klatek. [Podgląd](C:/AI2D/pipeline/runs/kaldera-ostre-animacje-20261120/kaldera-chochlik-i-wojownik.webp) · [Raport](C:/AI2D/pipeline/runs/kaldera-ostre-animacje-20261120/report.json)

**20.11.2026 — nowe modele 2D Ognistego Chochlika i Popielnego Upiora.**

Sunburst przygotował nowe osobno malowane części. Atlasy powstały z dwóch warstwowych projektów Krity. Podczas obrotu silnik przesuwa i obraca wycinanki o stałych współrzędnych tekstury. Synfig wyrenderował sześć klipów po 60 klatek. Render poszczególnych klipów trwał od 2,44 s do 3,71 s. [Źródła i przygotowanie atlasów](../volcano/puppets/README.md)

W próbie co 1° największa zmiana obrysu chochlika spadła z 13,99% do 5,97%, a udział półprzezroczystych pikseli z 16,12% do 4,80%. Dla Upiora zmiana obrysu spadła z 3,98% do 2,54%. Pełna scena potwierdziła po jednym rzucie i trafieniu obu pocisków. Render pełnego obrotu w polu trwał 3,51 s. Render wykadrowanego podglądu w skali gry wraz z odczytem i zapisem klatek trwał 2,61 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-nowe-rigi-20261119/nowe-modele-kaldery.webp)

Zaliczono 494 kontrole chochlika i wojownika oraz 468 kontroli Upiora. Po odczytaniu zapisu ciała obu przeciwników zachowują te same piksele i kotwicę co w chwili zetknięcia z ziemią. Pełne wydanie przeszło 1414 kontroli grafiki i 5906 kontroli śmierci. Po rozpakowaniu obu wersji Windows sprawdzono po 752 zasoby i 180 klatek uruchomienia. [Raport wydania](C:/AI2D/pipeline/runs/kaldera-nowe-rigi-20261119/report.json)

**19.11.2026 — płynne obrysy Ognistego Chochlika i Popielnego Upiora.**

Silnik przesuwa kotwice i obrysy części pomiędzy 16 malowanymi pozami. Każdy detal zachowuje kolor jednego ujęcia. W porównaniu pełnych obrotów co 1° największa zmiana obrysu między sąsiednimi klatkami spadła z 82,45% do 13,99% u chochlika i z 32,75% do 3,98% u Upiora. Render dwusekundowego podglądu wraz z odczytem i zapisem klatek trwał 1,98 s. Render pełnego obrotu w scenie Kaldery trwał 4,07 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-ciagly-kontur-20261119/pelne-obroty.webp)

Zaliczono 479 kontroli chochlika i wojownika, 436 kontroli Upiora, 1414 kontroli grafiki oraz 5891 kontroli śmierci. W pełnej scenie sprawdzono rzuty i trafienia obu przeciwników. Po rozpakowaniu obu wydań Windows sprawdzono po 750 zasobów i 180 klatek uruchomienia. [Raport wydania](C:/AI2D/pipeline/runs/kaldera-ciagly-kontur-20261119/report.json)

**19.11.2026 — 16 malowanych kierunków obu przeciwników Kaldery.**

Chochlik korzysta z 16 pełnych pozycji zaczerpniętych z malowanych ujęć. Atlas zawiera jedynie ich ruchome warstwy. Wszystkie części, obrys i cień wybierają ten sam kierunek. Popielny Upiór ma cztery nowe ilustracje z Sunburst i ich odbicia. Każda została podzielona na kaptur, poły, tren i rękawy w projekcie Krity. Zasadnicze ruchy podczas ataku, lotu i upadku prowadzi istniejący rig. Przejście do sąsiedniego kierunku jest widocznym krokiem.

Testy z naprzemiennym kolorem całej postaci potwierdziły, że podczas obrotu silnik wybiera jedno ujęcie. Przeszło 479 kontroli chochlika i wojownika oraz 451 kontroli Upiora. Podgląd z nieruchomą kamerą obejmuje pełne 360° i trwa dwie sekundy. Render z odczytem i zapisem trwał 2,06 s. [Podgląd](C:/AI2D/pipeline/runs/kaldera-malowane-kierunki-20261119/pelne-obroty.webp) · [Projekt Krity i prompt Upiora](../volcano/ash-wraith/paint/turn-keys/)

W pełnej scenie Kaldery sprawdzono oba rzuty, trafienia i zmianę kierunku przeciwników. Gotowe wydanie przeszło 1414 kontroli grafiki i 5891 kontroli śmierci. Obie rozpakowane paczki Windows zweryfikowano na 746 zasobach i 180 klatkach uruchomienia. [Raport wydania](C:/AI2D/pipeline/runs/kaldera-malowane-kierunki-20261119/report.json)

**19.11.2026 — pojedyncze sylwetki w obrocie chochlika i Upiora.**

Każda część chochlika wybiera pełny obrys jednego z 96 ujęć. Rejestracja przesuwa ten obrys, a malowanie przechodzi na kolejny kierunek w różnym momencie na poszczególnych częściach. U Upiora pojedyncze ujęcie haftu i fałd pochodzi z nowego atlasu 96 kierunków. Rig nadal prowadzi obrys szaty podczas lotu, rzutu i opadania.

Do prób obu modeli dodano zamianę malowania na kontrastowe kolory. Test wykrywa nakładanie kilku ujęć także wtedy, gdy średnia ostrość całej sylwetki pozostaje wysoka. Przeszło 471 kontroli chochlika i wojownika oraz 429 kontroli Upiora. W teście chochlika największa zmiana wewnątrz obrysu pomiędzy kolejnymi stopniami wyniosła 17,40 punktu RGB przy limicie 18. Wykadrowany podgląd zawiera 120 klatek na postać i trwa dwie sekundy. Render z odczytem i zapisem trwał 2,18 s. [Podgląd obu obrotów](C:/AI2D/pipeline/runs/kaldera-czyste-pozy-20261119/pelne-obroty.webp)

Ponowne przechwycenie i spakowanie szaty odtworzyło sumę SHA-256. Gotowe wydanie przeszło 1414 kontroli grafiki i 5891 kontroli śmierci. W obu paczkach Windows sprawdzono zgodność 744 zasobów i po 180 klatek uruchomienia. [Raport wydania](C:/AI2D/pipeline/runs/kaldera-czyste-pozy-20261119/report.json)

**19.11.2026 — czytelny obrót całych sylwetek Ognistego Chochlika i Popielnego Upiora.**

Cztery nowe ilustracje kierunkowe z wbudowanego Sunburst zostały rozdzielone na głowę z tułowiem, ręce, nogi i ogon. Projekt Krity zachowuje te części w osobnych warstwach i zawiera dodatkowe malowanie pod stawami. Silnik korzysta z 96 gotowych ujęć. Dopasowuje sąsiednie klatki i utrzymuje ostre detale podczas krótkiego przejścia. Chochlik i Obsydianowy Wojownik przeszli 463 próby grafiki, ataków i upadku. [Projekt Krity](../volcano/fire-imp/paint/inbetweens/polobroty.kra) · [Źródło i prompt](../volcano/fire-imp/paint/inbetweens/source.json)

Upiór korzysta ze wspólnej tekstury ubrania z osobnymi pasami dla kaptura, rękawów i pół szaty. Wzór podąża za materiałem przez pełny obrót. Sprawdzono 428 przypadków, w tym obrys, cień i ułożenie szaty po upadku. Pełne obroty obu modeli sprawdzono co 1° w powiększeniu i co 3° w natywnej skali. Render 120 klatek każdego modelu z odczytem i zapisem trwał łącznie 2,42 s. [Raport Upiora](C:/AI2D/pipeline/runs/wraith-woven-turn-20261118/report.json) · [Dwusekundowy podgląd i pomiary](C:/AI2D/pipeline/runs/kaldera-ostrosc-ruchu-weryfikacja-20261118/v6/report.json)

Ponowny eksport atlasu chochlika i mapy ruchu odtworzył sumy kontrolne. Wydanie przeszło 1414 kontroli grafiki i 5891 kontroli śmierci. W obu rozpakowanych paczkach Windows sprawdzono 743 zasoby i po 180 klatek uruchomienia. [Raport wydania](C:/AI2D/pipeline/runs/kaldera-wyrazne-obroty-20261118/report.json)

**18.11.2026 — płynny obrót Popielnego Upiora i czytelny rzut Ognistego Chochlika.**

Kaptur, rękawy i poły szaty poruszają się przez cały obrót. W próbie z nieruchomą szatą silnik wyrenderował 360 różnych obrazów dla 360 kierunków, wcześniej 32. Przy zmianie kierunku o stopień największe przesunięcie brzegu rękawa spadło z 12 do 1 piksela. Największa zmiana obrysu spadła z 23,16% do 2,18%. Sprawdzono także przejście przez 0°, cień, obrys pod kursorem i ułożenie szaty po upadku. [420 kontroli Upiora](C:/AI2D/pipeline/runs/wraith-continuous-20261118/report.json)

Chochlik formuje kulę, zginając obie ręce w łokciach. Uzupełniono malowane detale odsłaniane przez ruch ramion. Przy pełnym naładowaniu płomień zajmuje 16,3% widocznego obszaru wokół dłoni, poprzednio 34,2%. W scenie walki kula opuszcza dłonie, trafia bohatera i wybucha. Synfig wyrenderował 61 klatek rzutu w 4,86 s. Render 108 klatek podglądu sceny z odczytem i zapisem PNG zajął 6,32 s. [462 kontrole chochlika i wojownika](C:/AI2D/pipeline/runs/imp-cast-clarity-20261118/pair-final/summary.json) · [Podgląd i pomiary](C:/AI2D/pipeline/runs/kaldera-kontrola-ruchu-20261118/report.json)

Pełne wydanie przeszło 1414 kontroli grafiki i 5891 kontroli animacji śmierci. Obie paczki Windows sprawdzono po rozpakowaniu, porównując 740 zasobów i uruchamiając po 180 klatek. [Raport wydania](C:/AI2D/pipeline/runs/kaldera-obrot-upiora-rzut-chochlika-20261118/report.json)

**18.11.2026 — obrót Ognistego chochlika i nowa szata Popielnego Upiora w Kalderze.**

Podczas obrotu chochlika położenia oczu, szczęki, rogów i kończyn zmieniają się płynnie. Każdy punkt zachowuje kolor i krycie z pojedynczej malowanej ilustracji. W próbie GPU obejmującej 360 kątów co 1° kontrast detali głowy na granicy najsłabszych 10% ujęć wzrósł z 78,0% do 96,2% kontrastu sąsiednich widoków głównych. Odczyt i zapis obrotu zajął 1,28 s. [Źródła i pomiary chochlika](../volcano/fire-imp/paint/receipt.json)

Płaszcz Upiora podzielono na tren, dwie przednie poły, kaptur z peleryną i dwa puste rękawy. Pięć ilustracji Sunburst posłużyło do opracowania 32 kierunków w Kricie i ComfyUI. Lokalny FILM wyrenderował 33 klatki materiału w 18,37 s. Synfig wyrenderował spoczynek, lot, rzut i opadanie szaty w 42,32 s (268 klatek). Podczas rzutu żar wydobywa się z prawego rękawa. Przy upadku tren pierwszy dotyka podłoża, po nim osiadają rękawy i kaptur. [Grafika i projekty Krity](../volcano/ash-wraith/paint/README.md) · [Animacje Synfiga](../volcano/ash-wraith/motion)

Upiór przeszedł 417 kontroli obrysu, rzutu, cienia i opadania szaty, a chochlik i wojownik 446 kontroli grafiki i walki. W pełnym wydaniu zaliczono 1414 kontroli grafiki i 5891 kontroli śmierci. W obu rozpakowanych wydaniach sprawdzono zgodność 738 zasobów i 180 klatek uruchomienia. Render sceny w Kalderze wraz z odczytem i zapisem 123 klatek trwał 3,61 s. [Podgląd z gry](C:/AI2D/pipeline/runs/kaldera-upior-i-chochlik-20261118/chochlik-i-upior.webp) · [Pomiary](C:/AI2D/pipeline/runs/kaldera-upior-i-chochlik-20261118/report.json)

**18.11.2026 — ostre krawędzie podczas obrotu, zamach mieczem i kula ognia w Kalderze.**
U chochlika i wojownika malowane detale podążają teraz za obrotem dzięki mapom przesunięć. W próbie z krokiem 1° udział częściowo przezroczystych pikseli zmalał z 31,7% do 17,6% u chochlika i z 20,8% do 10,9% u wojownika. Render, odczyt i eksport 720 klatek obu obrotów trwał 3,047 s. Pod napierśnikiem i przy biodrach wojownika uzupełniono fragmenty widoczne przy podniesieniu ręki. Zwykły atak i Rozłupujący cios mają osobne ruchy barku, łokcia i klingi.

Chochlik przez 0,66 s zbiera ogień między dłońmi. Centrum płomienia wyznacza początek lotu. Trafienie gracza lub osłony zapala wybuch dokładnie na końcu toru. Sprawdzono 56 torów w ośmiu kierunkach oraz ciągłość przy wczytaniu zapisu. Format v31 zapamiętuje biegnący pocisk i wygasający rozbłysk. Sprawdzono również zapis wykonany w poprzedniej grze (v30) podczas jednoczesnego lotu kuli chochlika i pocisku upiora. [Animacja rzutu](../volcano/fire-imp/motion/imp-cast.sif) · [Animacje miecza](../volcano/obsidian-sentinel/redesign/motion)

W zachodnim profilu droga ostrza od szczytu zamachu do wyhamowania wynosi 154,8 px, poprzednio 86,5 px. Synfig ukończył 61 klatek zwykłego cięcia w 24,643 s, 97 klatek Rozłupującego ciosu w 41,398 s i 61 klatek rzutu w 5,166 s. Kontrola obu przeciwników zaliczyła 445 prób. Render, odczyt i eksport 194 klatek zajęły 4,259 s. Bezstratny podgląd rzeczywistego pojedynku i wyniki są w `C:\AI2D\pipeline\runs\kaldera-ostry-obrot-i-ataki-20261118`.

**18.11.2026 — Ognisty chochlik i Obsydianowy wojownik w Kalderze Popiołu.**
Chochlik ugina nogi, przenosi ciężar między kopytami i prowadzi ruch ogonem. Żar zapala się w dłoni, z której wylatuje pocisk. Wojownik osłania się tarczą na lewym przedramieniu. Zwykłe cięcie jest krótkie, a przed Rozłupującym ciosem wojownik przenosi ciężar i unosi miecz. Po śmierci chochlik osiada na boku, a wojownik rozpada się na fragmenty pancerza z pozy, w której trafił go ostatni cios.

Ilustracje Sunburst opracowano w Kricie. Każda postać ma 32 widoki złożone z sześciu ruchomych części. Lokalny FILM w ComfyUI wyrenderował po 33 klatki, w 24,584 s dla chochlika i 25,242 s dla wojownika. Render w Synfigu trwał odpowiednio 13,504 s dla 207 klatek i 96,460 s dla 261 klatek. W próbie chodu sprawdzono po osiem faz w ośmiu kierunkach dla obu postaci. [Źródła chochlika](../volcano/fire-imp/README.md) · [Źródła i pomiary wojownika](../volcano/obsidian-sentinel/redesign/pochodzenie.json)

Renderer zaliczył 407 kontroli obu przeciwników. Render, odczyt i eksport 185 klatek zajęły 3,817 s. We wszystkich 32 kombinacjach kierunku i strony trafienia ostatnia klatka upadku była pikselowo identyczna z leżącym ciałem. Ogólne testy grafiki (1414) i śmierci (5891) zakończyły się bez błędów. W obu rozpakowanych wydaniach sprawdzono po 734 zasoby i 180 klatek uruchomienia. Raport i krótki podgląd są w `C:\AI2D\pipeline\runs\kaldera-chochlik-wojownik-20261118`.

**18.11.2026 — nowy wygląd i ruch [Żużlowego Pełzacza](../volcano/slag-crawler/README.md).**
Pięć oryginalnych ilustracji posłużyło do opracowania 32 widoków. Lokalny FILM w ComfyUI ukończył 33 klatki w 36,783 s. Z końcowego projektu Krity wyeksportowano 192 wycinki. Synfig wyrenderował 227 klatek siedmiu klipów w 126,925 s. Kontrola podparcia objęła 4016 próbek. Największe odchylenie podpartego pazura od zakładanego toru wyniosło 0,045 px.

W grze spoczywający Pełzacz zachował 94 × 53 px z boku i 52 × 61 px od przodu. Obrót w chodzie daje 360 zmian obrazu przy 360 kolejnych krokach o jeden stopień. Render 120 klatek z czterema Pełzaczami na ukrytym celu trwał 0,038 s. Osobny przebieg 2071 klatek z odczytem, eksportem i kontrolami trwał 3,550 s. Po rozpakowaniu wydań gracza i DEV sprawdzono po 732 zasoby i 180 klatek startu. Ukryte próby uruchomiono z wyłączonym dźwiękiem. [Animacja](../volcano/slag-crawler/obrot.gif) · [Pomiary i sumy kontrolne](../volcano/slag-crawler/qa.json)

**18.11.2026 — płynny obrót [Żarowego Draka](../volcano/ember-drake/README.md).**
Drak jest większy o 15%. Obrót wykorzystuje 32 widoki sześciu części ciała
i przechył skrzydeł oraz tułowia z nowego klipu Synfiga. Kierunek zmienia
się płynnie także podczas ugryzienia, a struga ognia zaczyna się przy pysku.
Lokalny FILM wykonał 33 klatki w 48,07 s. Synfig wyrenderował 17 klatek
przechyłu w 8,738 s. Eksport 192 wycinków z [projektu Krity](../volcano/ember-drake/turn/drake-turn.kra)
odtworzył dokładną sumę kontrolną atlasu używanego w grze.

Przy obrocie co 1° renderer odróżnił 360 kolejnych ujęć w spoczynku i chodzie.
Przy nagłym nawrocie największy krok zmalał z 55,25° do 6,68° w symulacji 60 Hz.
W ukrytym teście czterech Draków ukończenie renderu 120 klatek trwało 0,058 s.
Osobna próba ze zmianami kierunku, odczytem i eksportem obrazu zajęła 2,911 s
dla 2015 klatek. Łącznie obie próby funkcjonalne wykonały 444 pomyślne kontrole.
Po rozpakowaniu paczki gracza i paczki deweloperskiej sprawdzono po 731 zasobów
i po 180 klatek startu w ukrytym oknie bez dźwięku.
[Podgląd obrotu](../volcano/ember-drake/turn/obrot.gif) · [Wyniki](../volcano/ember-drake/turn/qa.json)

**18.11.2026 — [Żarowy Drak z Kaldery](../volcano/ember-drake/README.md).**
Pięć malowanych ujęć z wbudowanego generatora i faktury lokalnego DreamShapera 8
posłużyły do przygotowania w Kricie postaci w ośmiu kierunkach. Dwa projekty KRA
zawierają wycinanki ciała oraz czterdzieści ujęć ruchomej paszczy. Synfig
wyrenderował 217 klatek pięciu klipów w 79,493 s łącznie z kontrolą sekwencji.
W grze sprawdzono ugryzienie, chód, fazy żarowego oddechu, widoczność ognia
na stoku oraz osiadanie skrzydeł i ciała. Render, odczyt i eksport 146 kadrów
trwały 4,773 s. Wszystkie 227 kontroli draka zakończyło się pomyślnie.
Obie rozpakowane paczki miały po 730 zgodnych zasobów i wykonały po 180 klatek
bez dźwięku w ukrytym oknie. Deweloperska przeszła także 5891 kontroli śmierci
i osiem kontroli wyłączonego dźwięku. [Podgląd](../volcano/ember-drake/preview.gif)
i [wyniki](../volcano/ember-drake/qa.json).

**18.11.2026 — wyjmowanie strzały z kołczanu.** Prawa ręka Wędrowca
sięga za bark, wysuwa strzałę wzdłuż kołczanu i po wyjściu grotu
obraca ją w stronę łuku. Dłoń zakłada nasadkę w miejscu spoczynku
cięciwy danego łuku. Siła strzału zaczyna rosnąć po 0,60 s. Krótkie
kliknięcie kończy przygotowanie i wypuszcza jedną strzałę po krótkim naciągu.
[Edytowalny ruch w Synfigu](../hero/traveler-performance/bow-nock.sif)
ma 37 klatek. Natywny render trwał 1,503 s. W 156 384 próbkach pozy
sprawdzono wyjęcie grotu, położenie nasadki na cięciwie oraz przejście
do naciągu w spoczynku i ruchu. W grze sprawdzono, po której stronie
widać sięgającą rękę z przodu i z tyłu, także z hełmem i tarczą.
Render 1312 klatek w ośmiu kierunkach, w dwóch zestawach wyposażenia,
trwał 4,814 s. Testy geometrii objęły wszystkie 13 łuków.

**18.11.2026 — bieg Wędrowca i naciąganie łuku.** W cyklu biegu
pochylenie tułowia wzrosło średnio z 9,9° do 14,6°, a zakres ruchu dłoni
przód–tył o 21%. Rozbieg i wyhamowanie trwają po 0,42 s. Prędkość świata
i rytm nóg korzystają z tej samej krzywej. Zwolnienie i ponowne wciśnięcie
Shiftu oraz zapis i wczytanie zachowują fazę kroku. W 7080 pośrednich pozach
sprawdzono podparcie stóp. Synfig wyrenderował 48 klatek biegu w ośmiu
kierunkach w 3,309 s, a osobne 48 klatek ruchu ramion w 0,619 s.

Prawa dłoń łucznika naciąga cięciwę do policzka. Po wypuszczeniu ruch palców
i powrót cięciwy mają osobne tory. Zaktualizowano także przejście od biegu
do podniesienia łuku. Edytowalne tory obu dłoni i klipu wypuszczenia są w
[`bow-arms.sif`](../hero/traveler-performance/bow-arms.sif).
Natywny render 109 klatek trwał 0,454 s. Wcześniej w 13 z 24 próbek
naciągu dłoń znikała ze wszystkich ośmiu rzutów. Po zmianie była widoczna
z co najmniej sześciu kierunków w każdej próbce, także w zestawie z hełmem
i tarczą. Sprawdzono 73 zachowania łuku w wersji gry oraz 10 711 kontroli
zapisu. [Źródła i odtworzenie ruchu](../hero/traveler-performance/README.md)

**18.11.2026 — chód, bieg i obrót głowy Wędrowca.** W Synfigu zmieniono
podparcie pięty i noska, ugięcie nóg, przenoszenie ciężaru oraz ruch barków.
Render końcowych klipów w ośmiu kierunkach trwał 3,576 s dla chodu (60 klatek)
i 3,293 s dla biegu (48 klatek). Sunburst i Krita dostarczyły dodatkowe
ujęcia głowy. Lokalny FILM wyrenderował klatki pośrednie w 4,462 s.
Runtime interpoluje sąsiednie spośród 64 ujęć pełnego obrotu.

W diagnostyce renderera gry obraz samej głowy zmieniał się w 360 z 360
kroków po 1° w obu kierunkach. W poprzedniej wersji zmieniał się osiem razy.
Największa zmiana między klatkami spadła z 12,04 do 2,29 poziomu kanału
na piksel kadru. Próba 4122 klatek objęła też otwarty i zamknięty hełm,
kaptur, chód, przejście do sprintu i nawrót. Render z eksportem trwał
13,88 s w ukrytym oknie. Test logiki i animacji zaliczył 555 921 kontroli,
renderer postaci 868, a wyposażenie 820. Każda z dwóch rozpakowanych paczek
zawierała 729 zgodnych zasobów i wykonała 180 klatek bez dźwięku.
[Źródła obrotu](../hero/wayfarer/turn/README.md) · [Źródła ruchu](../hero/traveler-performance/README.md)

**17.11.2026 — nowy Wędrowiec.** Sunburst dostarczył widoki głowy,
projekt stroju i kirysu. Lokalny DreamShaper 8 dostarczył dziesięć materiałów.
Trzy edytowalne projekty Krity odpowiadają piksel w piksel trzem arkuszom gry.
Synfig wyrenderował sześć klipów w ośmiu kierunkach (302 plansze, 20,197 s)
i dwadzieścia gestów bojowych oraz przejść (500 klatek, 1,555 s).
Ekspozycja twarzy zależy od założonego hełmu. Broń, tarcza, ubranie
i dodatki podążają za mocowaniami animowanej postaci.

Renderer bohatera przeszedł 868 kontroli w 22,37 s, w tym 1536 ujęć
32 akcji specjalistycznych. Renderer wyposażenia przeszedł 755 kontroli
w 8,07 s, w tym założenie i zdjęcie 116 przedmiotów oraz obie sceny
z Eldrinem. Pełna diagnostyka grafiki przeszła 1414 kontroli. Obie
lokalne paczki po wypakowaniu zachowały wszystkie 728 zasobów i wykonały
po 180 klatek w ukrytym oknie bez dźwięku. Źródła i podgląd są w
[`art/hero/wayfarer`](../hero/wayfarer/README.md), a logi w
`C:/AI2D/pipeline/runs/emberfall-wayfarer-20261118`.

**17.11.2026 — nowy Ognisty chochlik.** Lokalny DreamShaper 8 przygotował
koncepcję i faktury, a natywna Krita zapisała sześć warstw wycinanki w ośmiu
kierunkach. Synfig dostarczył oddech, krok zależny od pokonanego dystansu,
zebranie żaru, wyrzut pocisku i stopniowy upadek na bok. Materiał ciała
przygasa po śmierci. Budżet atlasu, maski i materiału szczątków to nadal
16,5 MiB RGBA8.

PASS: 185 kontroli renderera i 112 klatek podglądu, 5891 kontroli śmierci
i 8 trybu bezdźwiękowego w ukrytej kompilacji. Render, odczyt i eksport
zadania podglądu trwały 0,76 s, a pełnego testu śmierci 32,65 s. Nowa
kompilacja jest w `dist/Emberfall.exe`. KRA, kopie i zgłoszenie ComfyUI są
w `C:/AI2D/sprites/emberfall-fire-imp-20261117`, projekty SIF w
`C:/AI2D/animations/emberfall-fire-imp-20261117`, a podgląd i raport w
`C:/AI2D/pipeline/runs/emberfall-fire-imp-20261117`.

**17.11.2026 — dźwięki 22 przeciwników Emberfall.** Stable Audio 3.0
Small SFX wygenerował niezależne ujęcia ataku, trafienia, umierania i
kontaktu ciała z podłożem oraz sześciu ataków specjalnych. Audacity 3.7.9
usunął składową stałą i skompresował trzy taśmy, zapisując otwarte AUP3.
Do bieżącej gry podłączono 94 sygnały i 282 warianty 48 kHz stereo PCM16.
Najwyższy true peak wyniósł −3,73 dBTP, a początek kontaktu z podłożem
następuje w ciągu 20,69 ms. Raylib potwierdził wszystkie 486 wariantów gry
w 1658 kontrolach bez otwierania urządzenia audio. Ukryty EXE przeszedł
5891 kontroli animacji śmierci oraz 8 kontroli trybu bez dźwięku. Test
renderowania, odczytu i eksportu klatek zajął 32,11 s.

Opisy brzmień są w `tools/media/presets/creature_sfx.txt`, generacja w
`tools/media/stable_creature_audio.py`, a montaż, kontrola i podpinanie w
`tools/media/master_creature_audio.py`. Grafy, pliki źródłowe FLAC, mastery,
receptury, raport WAV i potwierdzenia kopii są w
`C:/AI2D/audio/emberfall-creature-sfx-20261117`. Raport integracji znajduje się w
`C:/AI2D/pipeline/runs/emberfall-creature-sfx-20261117/report.json`.
[Warunki wykorzystania komercyjnego](https://kb.stability.ai/knowledge-base/stable-audio-commerical-and-usage-licensing).

**12.11.2026 — pięć włóczni.** Zachowano dostarczone ikony, materiały i
źródła łupu. Pięć projektów Synfig daje osobne przygotowanie i powrót
do gardy, ze wspólną klatką kontaktu. Dla czterech odmian Csound
wyrenderował 24 nowe pliki WAV PCM16 48 kHz stereo. Gra wybiera
osobny bank ruchu i kontaktu dla każdego modelu. Pchnięcie zatrzymuje
się na pierwszym celu lub przeszkodzie, w tym na skrzyni. Zapis v18
zachowuje stan pchnięcia przed kontaktem i podczas powrotu do gardy.

Źródła w `C:/AI2D/animations/emberfall-spear-finish-20261112` i
`C:/AI2D/audio/emberfall-spear-finish-20261112` można odtworzyć przez
`tools/media/spear_synfig.py` i `tools/media/spear_audio.py`.
Opcja `--export-only` przenosi zmienione klucze Synfig do gry.
150 klatek Synfig, 524 756 kontroli rozgrywki, 20 087 zapisu, 532
grafiki i 724 miksera offline. Czas ukrytego renderu i eksportu
PNG w teście gry wyniósł 6,06 s. Wyniki i podgląd są w
`C:/AI2D/pipeline/runs/emberfall-spear-finish-20261112`.

**11.11.2026 — wiatr niezależny od kamery.** Obie warstwy shadera
próbkują rzut współrzędnych mapy, a ich dryf zależy od czasu. Wygląd
pustynnego piasku zachowano. W lesie są smugi podmuchów i niesione listki,
w Kalderze osobne drobiny popiołu. Tekstury dwóch krain dopracowano w Kricie
na bazie wcześniejszych źródeł ComfyUI. Przeszło 30 kontroli renderera,
w tym porównanie tych samych miejsc mapy przy nieruchomym czasie oraz
przesunięciu kamery w obu osiach. Podgląd i raport są w
`C:/AI2D/pipeline/runs/wind-world-20261111`.

**11.11.2026 — wiatr w trzech krainach.** DreamShaper 8 w lokalnym ComfyUI
i trzy warstwowe pliki Krity dostarczyły maski mgiełki, piasku i popiołu.
Shader przesuwa dwie warstwy nad scenerią, ogranicza krycie przy bohaterze
i kończy pracę przed rysowaniem HUD. Wczytuje trzy tekstury 640 × 320
przy starcie. Przeszły 24 kontrole renderera bez dźwięku, w tym zmiana
podmuchów w czasie, pokrycie alfa i zgodność pikseli bocznego HUD.
Źródła KRA są w `C:/AI2D/sprites/region-wind-20261111`.
Graf ComfyUI, raport i zrzuty są w `C:/AI2D/pipeline/runs/region-wind-20261111`.

**11.11.2026 — dopracowanie wieży i dwóch przeciwników.** Źródło odnowy
przesunięto od schodów, Miron stoi na środku pracowni, a podpisy NPC
mają przejrzyste tło. Witraże obserwatorium osadzono w kamiennej ścianie
z otwartym wyjściem na balkon. Rogacz Żaru jest większy o 45%. Zarodnik
kniei ma widok od tyłu oraz poprawione kierunki chodu i ataku. Dwa
źródła KRA i 92 klatki Synfig zapisano lokalnie pod nazwą
`tower-finish-20261111`. Przeszło 49 kontroli obrazu, interakcji i kierunków,
239 handlu oraz 479 129 logiki i animacji. Obie paczki Windows zweryfikowano
po wypakowaniu. Testy grafiki i startu działały w ukrytym oknie bez dźwięku.
Zrzuty i odbiór są w
`C:/AI2D/pipeline/runs/tower-finish-20261111`.

**11.11.2026 — trzy gatunki przeciwników.** Zarodnik kniei, Oko Wydm
i Rogacz Żaru mają po cztery spotkania w swoich krainach, własne łupy
i osobne efekty ataku, trafienia oraz upadku. Lokalny DreamShaper 8
w ComfyUI i trzy projekty KRA dostarczyły wycinanki. Synfig wyrenderował
15 klipów i 138 klatek do trzech atlasów z maskami kursora. ACE-Step 1.5
Turbo w ComfyUI, nagrania Kenney CC0 i Audacity 3.7.9 dały 27 wariantów
PCM16 stereo 48 kHz. Mastery zachowano w katalogach `C:/AI2D/sprites`,
`C:/AI2D/animations` i `C:/AI2D/audio` pod nazwą `region-enemies-20261111`.
Zapis v18 dodaje spotkania do odwiedzonych krain v1–v17, zachowując łupy.
PASS: 479 129 kontroli rozgrywki, 19 034 zapisu, 100 renderera i 624
miksera offline. Każda rozpakowana edycja Windows przeszła 180 ukrytych
klatek bez urządzenia audio. Raporty i podglądy są w
`C:/AI2D/pipeline/runs/region-enemies-20261111`.
[Wagi ACE-Step 1.5](https://huggingface.co/Comfy-Org/ACE-Step-1.5)

**11.11.2026 — wyposażenie Wieży Eldrina.** Odmalowano 25 grafik na pięciu
piętrach, w tym schody, regały, kominek, kocioł, teleskop, witraże i stoisko
Mirona. Lokalny ComfyUI z DreamShaper 8 dodał szczegóły materiałów. Akcenty
rysowane w Kricie zapisano na osobnej warstwie. Zachowano obrysy,
projekcję i maski wskazywania. Usunięto tabliczki pod schodami i stopkę
sklepu. Przeszło 91 kontroli renderera, grafiki i interakcji w ukrytym
oknie bez audio. W obu rozpakowanych edycjach zweryfikowano 312 zasobów
i 180 klatek startowych w ukrytym oknie bez audio.
Pliki KRA i grafy są w `C:/AI2D/sprites/emberfall-tower-20261111`,
a metryki, skróty plików i zrzuty w `C:/AI2D/pipeline/runs/tower-paint-20261111`.

**11.11.2026 — porządek w HUD i zgodność noszonego wyposażenia z ikonami.**
Wprowadzono 17 zmian z listy użytkownika. Pasek PD jest ciemnozielony,
a Atak i Pancerz są pod nim. Obrysy noszonego sprzętu odpowiadają używanym
ikonom, w tym spiczaste tarcze, hełmy z nosalem i topory o łukowym ostrzu.
Sprawdzono 85 przedmiotów w 2040 ujęciach, po osiem kierunków w postoju,
chodzie i biegu. Przeszło 2170 kontroli HUD i renderera oraz 477 595 kontroli
logiki i animacji. Każda paczka Windows przeszła 180 ukrytych klatek
startowych bez otwierania urządzenia audio. Wyniki i zrzuty znajdują się w
`C:/AI2D/pipeline/runs/hud-equipment-consistency-20261111`.

**11.11.2026 — naprawiony natywny MCP Sprite Studio 0.3.3.** Usunięto
zagnieżdżone `block_on`; handler renderuje w `spawn_blocking`. Zbudowano
i zainstalowano lokalny plik release z kopią oryginału. 39 testów rigu,
16 MCP oraz rzeczywiste 12 PNG / powtórny render / błąd FPS / eksport
na zainstalowanym programie: PASS. [Naprawa i odbiór](SPRITE_MAKER_FIX.md).

**11.11.2026 — kroki, zbieranie i Weź wszystko.** Sześć wariantów foley
CC0 zmontowanych w lokalnym ComfyUI i rzeczywistym Audacity (AUP3, 48 kHz).
Kroki zgodne z fazą stóp, atomowe zbieranie całego łupu i zachowane fragmenty
fabularne. 477 595 kontroli logiki, 19 030 zapisu, 534 audio i 7 UI: PASS.
Oba EXE i ZIP-y odświeżone; 287 zasobów i 180 ukrytych, bezgłośnych klatek
startowych każdej rozpakowanej edycji: PASS (bez wniosku o FPS na pierwszym planie).
[Źródła i odbiór](../audio/steps-loot-20261111/README.md).

**11.11.2026 — próba Sprite Studio 0.3.3.** Natywny import, zapis rigu,
analiza i eksport PNG działają. Render przez MCP ujawnił błąd zagnieżdżonego
runtime Tokio; bez klatek z tego renderu i bez podmiany animacji gry.
[Raport próby](SPRITE_MAKER_TRIAL.md).

**11.11.2026 — bardziej pionowe trzymanie broni.** Boczne odchylenie
ograniczone do 6 stopni dzięki chwytowi bliżej ciała i zgięciu łokcia.
Omijanie rękawa zmienia pochylenie do przodu. Kontrola 32 broni i 476 734
kontrole logiki/animacji: PASS. [Źródła i wyniki](../hero/WALK_QA.md).

**10.11.2026 — broń omija ramiona podczas chodu.** Korekta chwytu,
łokcia i orientacji ostrza/jelca dla mieczy, toporów i sztyletów; osobny
chwyt łuku. Wszystkie 32 bronie, 1384 pozycje renderera i 442 174 kontrole
logiki oraz animacji: PASS. Sprawdzono również przejścia do ataku i chowanie
broni. [Źródła i wyniki](../hero/WALK_QA.md).

**10.11.2026 — wymach ramion bohatera w chodzie.** Większy ruch obu
ramion z zachowaniem długości kończyn, zapisany w natywnym Synfigu 1.4.5.
60 klatek silnika Synfig, 120 klatek renderera w ośmiu kierunkach oraz
338 477 kontroli logiki i animacji: PASS. Wykrywanie przenośnego Synfiga
w skryptach działa bez instalatora. [Źródła i wyniki](../hero/WALK_QA.md).

**10.11.2026 — cztery gatunki leśnego bestiariusza.** Osobne projekty FLUX
i 13 warstw Krity, ciągłe mapowanie nowych materiałów i ruch z 444 klatek
Synfig. PASS w 1189 kontrolach renderera i 345 804 kontrolach logiki.
[Źródła i odbiór](../creatures/forest-20261110/README.md).

**10.11.2026 — leśni rozbójnicy.** Wyprostowana poza spoczynkowa,
skórzana kurta i bordowy kaptur z lokalnego FLUX.1 Schnell oraz Krity.
Cztery klipy Synfig i 192 sprawdzone klatki. PASS w 323 kontrolach
renderera, wskazywania kursorem i eksportu ciał oraz w 345 308 kontrolach
logiki i animacji. [Źródła i wyniki](../creatures/bandit-20261110/README.md).

**09.11.2026 — nowy wygląd Wędrowca.** FLUX.1 Schnell i SDXL, 12 warstw
Krity oraz sześć klipów ruchu tkaniny z projektów Synfig, sprawdzonych na
354 klatkach. Atlas 512 × 384, mocowania i bazowe czasy ruchu z istniejącego
rigu. PASS: 452 kontrole renderera, 594 wyposażenia, 340 709 logiki i animacji
oraz 19 047 zapisu. Obie paczki po wypakowaniu przeszły po 180 klatek,
ukryte i bez dźwięku. [Źródła i odbiór](../hero/wanderer-20261109/README.md).

**09.11.2026 — lokalne modele AI:** Piper TTS, ACE-Step 1.5, SDXL,
FLUX.1 Schnell, AnimateDiff, AudioLDM 2 i TangoFlux przeszły próby
generowania. ComfyUI działa w trybie offline i low VRAM, generatory
efektów mają osobne środowisko Pythona. Własna LoRA odłożona.
[Konfiguracja i wyniki prób](AI_SUITE_SETUP.md).

**09.11.2026 — ComfyUI i Krita MCP:** trzy nowe modele w katalogu
współdzielonym, sumy wydawców sprawdzone i trzy renderowania 512 × 512
zakończone powodzeniem na RTX 3060 6 GB. Zainstalowana Krita 5.3.4.1
połączona przez przypięty lokalny MCP 0.2.0. Próba odczytu, rysowania dwóch
warstw, podglądu oraz zapisu KRA i PNG zakończona powodzeniem.
[Konfiguracja i ścieżki do raportu](COMFY_KRITA_SETUP.md).

**09.11.2026 — ataki specjalne Kaldery:** własne warstwy Krita, cztery
tekstury z drugiego przebiegu DreamShaper 8 w lokalnym ComfyUI i ruch 2D
Blendera. Cztery ścieżki efektów, trzy gesty postaci, 12 różnych renderów
podglądu i atlas 4 MiB. PASS: 514 kontroli gry, 109 klatek z ukrytych scen.
[Źródła i odbiór](../volcano/attacks-20261109/README.md).

**09.11.2026 — lekcje Eldrina:** po pierwszym bossie płatna nauka ognia,
lodu i pioruna (600 / 1500 / 3000 złota). Własne 2D Krita i trzy pętle
Synfig, 180 rzeczywistych klatek 60 Hz. Nagrane prawdziwe łuki i podmuch
płomienia; Csound/Audacity, 21 wariantów, źródła CC0 i CC BY 3.0 z atrybucją.
50 Cue / 150 WAV; muzyka i ustawienia zachowane. Zapis v15 czyta v1–v14.
PASS: 234931 logiki/animacji, 10646 zapisu, 534 AudioSystem i 22 natywnego UI.
Praca cicha, testy gry ukryte. [Źródła i końcowy odbiór](../gameplay/eldrin-spells-20261109/README.md).

**09.11.2026 — przeturlanie i pozostałe przedmioty:** trzy warianty Roll
z nagrań tkaniny/skóry/podłoża, po 0,52 s, native Csound i Audacity.
Własne 23 ilustracje 2D w warstwowym KRA i lokalnym ComfyUI, z korektą
monet i sierści po przeglądzie. Drugi preloadowany atlas 1024 × 384,
1,5 MiB RGBA8; dotychczasowe 85 ikon sprzętu bajtowo zachowane.
Zapis v14, 45 Cue / 135 WAV, muzyka i preferencje bez zmian.
[Źródła audio](../audio/ground-roll-20261109/README.md),
[ikony i końcowy odbiór](../items/loot-20261109/README.md).

**Kula ognia, teleport, łuk i ikony HUD — 08.11.2026:** cztery nowe Cue,
12 wariantów Csound/Audacity, 45 Cue / 135 WAV łącznie. Wyrzut ognia oraz
eksplozja osobno; pojawienie po teleportacji słyszalne w odsłonięciu sceny;
fizyczny naciąg łuku zatrzymywany przy puszczeniu/anulowaniu/pauzie.
85 modeli ikon wyrenderowano rzeczywistym Blenderem 5.2.2 LTS, następnie
wykończono lokalnym ComfyUI 0.44 / DreamShaper 8 w ośmiu udanych zadaniach.
Preload jednego atlasu 1536 × 1024, 6 MiB RGBA8; runtime wyłącznie 2D.
PASS: 234864 kontrole logiki, 10244 zapisu i 482 obsługi audio bez sprzętu.
[Audio](../audio/flame-20261108/README.md), [ikony](../equipment/icons-20261108/README.md).

**Korekta audio 08.11.2026:** nagrane foley CC0 (Kenney, artisticdude,
Darsycho), filtracja i montaż Csound, rzeczywisty eksport i AUP3 Audacity.
Przebudowano 28 gestów walki / 84 warianty; cały bank ma 41 Cue / 123 WAV.
Osobne brzmienia typów wrogów, rozbójnika i mocnego ciosu; zwykły cios wroga
brzmi przy uderzeniu. Kanały domyślnie włączone, muzyka 85%, efekty 95%,
master 90%; menu/pauza 65%. Muzyka po korekcie: −16 LUFS (wieża −17),
finalne OGG −2,05 do −1,90 dBTP. Użytkownik jawnie polecił włączyć dźwięk;
lokalne konfiguracje są włączone, późniejsze wybory nadal się zapisują.
PASS: 234852 kontroli logiki/animacji, 10202 zapisu i 435 AudioSystem/
dekodera. Zapis v13 czyta v1–v12; autentyczny fixture v12 zachowuje cały
payload. Praca i testy bez playbacku, gra ukryta. [Źródła i odbiór](../audio/physical-20261108/README.md).
Końcowe paczki PASS: 253 zasoby każda, gracz 180 klatek i 435 kontroli audio,
DEV 3 × 180 klatek krain i osiem kontroli Opcji. Zatwierdzone preferencje
zachowane; końcowe licencje/instrukcje i wszystkie wpisy ZIP zweryfikowano.

**Aktualizacja map 08.11.2026:** wszystkie trzy krainy 72 × 72 → 102 × 102,
czyli 2,00694 × dawna powierzchnia. Przeciwnicy: las 91, pustynia 55,
Kaldera 61; teren: 490 / 487 / 209 obiektów, łącznie 88 wzniesień.
Rozszerzona sieć dróg i cztery nowe przeprawy, przedłużona lawa i urwiska.
Istniejące zasoby 2D są ponownie użyte; bufory podłoża 6270 × 3285 mieszczą
się w limicie 8192 i zajmują około 8,7% więcej pamięci niż poprzednie.
Zapis v12 migruje v1–v11 z zachowaniem pierwotnych mieszkańców, ciał, łupu,
przedmiotów, postępu, pozycji i RNG. PASS: 234833 kontroli logiki/animacji,
10157 zapisu, trzy pomiary projekcji i 184 renderera. Nowe spotkania i dalekie
krańce map osiągalne przez rzeczywiste kolizje. 21 podglądów, cicho i w tle.
Ukończona aktualizacja + render: średnia 8,47 / p95 10,62 ms; bez deklaracji
foreground FPS. [Źródła, przegląd i odbiór paczek](../world-expansion/README.md).
Gotowe EXE i oba ZIP-y sprawdzone po wypakowaniu: po 228 zgodnych zasobów,
gracz — 180 klatek startu i ponownie 184 kontrole rozbudowy, DEV — 3 × 180
klatek krain. Okna ukryte, audio wyłączone argumentem, preferencje zachowane.

**Aktualizacja audio 08.11.2026:** cztery nowe, 32-taktowe kompozycje LMMS
dla lasu/pustyni/Kaldery/wieży, z płynną zmianą regionu. 33 efekty Csound
w trzech wariantach (99 WAV), obejmujące walkę obu stron, skrzynie,
broń/ekwipunek, zbieranie przedmiotów i turlanie oraz zdolności specjalne.
Obróbka Audacity: pogłos muzyki, normalizacja/DC; pięć rzeczywistych AUP3
z kontrolą SQLite i pozostawieniem otwartych projektów, bez Close/playback.
Całość lokalna, bez obcych sampli. Stereo 48 kHz; muzyka Vorbis q5,
−19 LUFS (wieża −20), PCM16 efekty. PASS: 200189 kontroli logiki/animacji,
5162 zapisu i 353 cichego odbioru AudioSystem z rzeczywistym dekoderem raylib
i wyjściem w pamięci. Nie otwierano urządzenia, nie oceniano przez odsłuch.
Mastery, pochodzenie i końcowy odbiór paczek: [oprawa dźwiękowa](../audio/suite-20261108/README.md).
Gotowe EXE i obie paczki ZIP przeszły weryfikację po wypakowaniu: po 228
zgodnych zasobów, gracz — 180 klatek startu i ponowne 353 kontrole audio,
DEV — 3 × 180 klatek krain. Osiem kontroli rzeczywistego menu Opcji — PASS,
ukryte i bez urządzenia. Cztery finalne OGG mają −18,97 do −19,98 LUFS
i −5,12 do −3,73 dBTP. Zapisane wyciszenie obu kanałów użytkownika zachowane.

**Aktualizacja 08.11.2026 — zdolności silnych gatunków:** kobra piaskowa
otrzymała Jadowity wachlarz, skarabeusz miedziany Miedzianą falę,
obsydianowy wojownik Rozłupujący cios, a żarowy drak Żarowy oddech.
Każdy atak ma zapowiedź, stały kierunek i odpoczynek; działa unik oraz osłona.
Efekty 2D i znaczniki korzystają z istniejących postaci i klipów Synfig,
bez nowej produkcji bitmap lub modeli. Zapis v11 zachowuje fazy i pociski,
odczyt v1–v10 pozostaje dostępny. Logika/animacje: 200119 kontroli,
zapis: 5162, renderer: 497 (cztery zdolności, osiem kierunków, 105 obrazów,
cztery spotkania w oryginalnej scenografii) — PASS, cicho i w tle.
Oba ZIP-y po wypakowaniu: zgodne EXE i po 147 zasobów; gracz — 180 klatek
startu i ponownie 497 kontroli zdolności, DEV — 3 × 180 klatek. Audio nie
zostało otwarte, preferencje użytkownika zachowane; bez pomiaru foreground FPS.
[Opis, podgląd i końcowy odbiór paczek](../gameplay/elite-abilities/README.md).

**Aktualizacja 08.11.2026 — 44 formy terenu i ciągłe drogi Kaldery:**
las 14 / pustynia 14 / Kaldera 16, o różnych wysokościach i promieniach.
Łączą się w grzbiety i łagodne siodła. Ścieżka otrzymała nowy, czterowarstwowy
materiał z lokalnej Krity i wspólną maskę całej wygładzonej sieci.
Miękkie brzegi i skrzyżowania nie nakładają osobnych pasów. Poprawione
mieszanie alfa podczas wypieku zachowuje pełne krycie gruntu i usuwa smugi
od odsłanianego tła. Mosty i przepaść zachowane; zapis bez migracji.
PASS: 1584 kontrole wysokości/dróg, 1063 renderera Kaldery i 13 źródeł KRA/PNG.
Logika i animacje: 200013 / zapis: 4513 / obsługa skrzyń: 115 — PASS.
Wszystkie testy ciche i ukryte. Ukończony render: średnia 4,11 / p95 4,85 ms;
nie jest to pomiar foreground FPS. [Źródła, podglądy i odbiór](../terrain/diversity-20261108/README.md).
Gotowe EXE i oba ZIP-y sprawdzono po wypakowaniu: po 147 zgodnych zasobów,
gracz — 180 klatek startu i 1584 kontrole podłoża/dróg, DEV — 3 × 180 klatek.
Audio wyłączone w testach, okna ukryte, preferencje użytkownika zachowane.

**Aktualizacja 08.11.2026 — dostępne wzniesienia trzech krain:** 13 profili
wysokości (las 4 / pustynia 4 / Kaldera 5), z łagodnymi wejściami i zejściami.
Ruch bohatera i przeciwników mierzy odległość po powierzchni. Podłoże,
obiekty, cienie, kamera i odwrotny rzut kursora korzystają z tej samej
wysokości. Istniejące ilustracje są rysowane na podniesionej siatce 2.5D;
bez nowych modeli, tekstur lub migracji zapisów. Wszystkie szczyty mają
dostęp z równiny przy rzeczywistej scenografii i kolizjach. PASS: 564
kontrole wysokości/ruchu/renderera, 1063 regresji Kaldery i 115 obsługi
skrzyń. Testy ukryte i ciche, preferencje audio zachowane.
Ukończony render próby wysokości: średnia 4,06 ms / p95 4,47 ms;
nie jest to pomiar FPS widocznego okna. [Podglądy i odbiór](../terrain/hills/README.md).
Logika: 199995 / zapis: 4513 — PASS. Zaktualizowane EXE oraz oba ZIP-y
przeszły odbiór po wypakowaniu (147 zgodnych zasobów w każdej paczce,
gracz: 180 klatek startu i 564 kontrole renderera, DEV: 3 × 180 klatek).

**Aktualizacja 08.11.2026 — przepaść i skrzynie krain:** kamienne obrzeże
zastąpiono urwiskiem schodzącym w mgłę. Powierzchnia kończy się na brzegu;
tło ma warstwy odległych skał, popiół i żar, a rzeki spływają do otchłani.
Trzy style skrzyń, po trzy stany: drewno i mech / piaskowe złoto / obsydian
i żar. Nowe źródła wykonano lokalnie w oficjalnej przenośnej Kricie 5.3.4,
przez natywne Python/Qt i kritarunner, bez nowego MCP, chmury i obcych grafik.
Zapisane projekty worker zachowuje w tle. PASS: 1063 kontroli renderera,
115 obsługi skrzyń i 31 niezależnych kontroli zasobów. Testy ukryte i ciche.
[Źródła, podglądy i raporty](../volcano/abyss/README.md).

**Aktualizacja 08.11.2026 — granice i teren Kaldery:** ciągłe skalne obrzeże
przy granicy ruchu, przyciemnione zewnętrze i kontur minimapy. Istniejące
ilustracje Krity wypiekane są raz w tym samym buforze; bez nowych zasobów GPU.
Nowe rozmieszczenie ogranicza tłok i puste obszary: minimalny odstęp
1,77 → 4,45 pola, największy pusty promień próbki 13,53 → 4,97 pola.
Zachowano przejścia i interakcje. Rewizja 4 aktualizuje także starsze zapisy,
z zachowaniem pozostałych danych bajt w bajt. PASS: 199995 kontroli logiki,
4513 zapisu i 820 renderera. Testy ciche i ukryte.
[Opis, podglądy i wyniki](../volcano/layout/README.md).

**Aktualizacja 07.11.2026 — jednolite włosy bohatera:** usunięto jasną
plamę nad czołem, dopasowano kolor przednich i tylnych pasm do korony,
zachowując ich delikatny detal. Korekta istniejącego materiału jest wykonywana
raz przy wczytywaniu; źródłowy PNG i KRA są niezmienione. 428 kontroli
renderera i 25 niezależnych kontroli obrazów — PASS. Wszystkie okna ukryte,
bez urządzenia audio. [Porównanie i raport](../hero/hair/README.md).

**Aktualizacja 04.11.2026 — przeciwnicy Kaldery / ComfyUI:** na wyraźne
zamówienie użytkownika i po potwierdzeniu lokalnego lekkiego modelu wykonano
56 rzeczywistych generacji img2img w ComfyUI 0.41.3 / DreamShaper 8.
Nowe malowanie wszystkich sześciu gatunków i Varkhora jest rzutowane na
istniejące części animowane przez Synfig. Osiem kierunków, dokładna alfa,
kotwice i stan rozgrywki są zachowane. Widoczne detale obejmują rysy twarzy,
łuski, błony skrzydeł, pancerze, fałdy szat i żar kamiennych szczelin.
PASS: 728 kontroli źródeł, grafów, wejść i atlasów oraz 787 renderera,
w tym 224 ujęcia chodu / bezruchu / ataku / szczątków. Testy pozostały
ukryte i ciche. Ukończony render: średnia 4,03 ms / p95 5,55 ms;
nie jest to pomiar foreground FPS. Atlasowe RGBA8 nadal 55 050 240 bajtów,
bez dodatkowych tekstur lub odczytu plików w klatce.
Zaktualizowano obie aktywne kopie zasobów i oba ZIP-y; każdy inny wpis
archiwum pozostał identyczny bajtowo, w tym oba pliki EXE. Rzeczywisty
EXE gracza przeszedł 180 klatek startu z zamkniętym audio i ukrytym oknem.
Źródła ComfyUI, oryginały i siedem warstwowych plików OpenRaster są
w `C:\AI2D\sprites\emberfall-caldera-comfy-20261104`. Na tym PC Krity
ani jej bridge nie ma, mimo historycznego opisu; nie deklarujemy zapisów KRA.
Pochodzenie modelu, komercyjne uprawnienia do obrazów, hashe, backupy,
workflow i wyniki: [ComfyUI](../volcano/comfy/README.md),
`../volcano/comfy/QA.json`. Nie użyto chmury ani płatnych węzłów.

**Aktualizacja 04.11.2026 — portal, ciągły grunt i ostrość:** cztery nowe
warstwowe KRA oraz natywny SIF. Kamienna brama ma runy i wirujący rdzeń,
120 klatek / 60 Hz / pętla 2 s. Grunt jest zawiniętą fakturą bez ciemnych
brzegów kafli, a duże pola popiołu mają miękkie przejścia. Poprawiono
podwójne mnożenie gotowej klatki przez alfę; obraz końcowy zachowuje RGB
piksel w piksel w DXGI i OpenGL. Kaldera korzysta z natywnego bufora świata.
Monitor 1920×1080 / 60 Hz, DPI 125%; rzeczywisty V-sync interval 1.
PASS: 293 kontrole źródeł/eksportów/prezentacji, 787 renderera, 194309
logiki i 4090 zapisu. Finalne paczki sprawdzono po wypakowaniu: po 143
zasoby; gracz — 180 klatek i 787 kontroli, DEV — 540 klatek trzech lokacji.
Testy ukryte, bez audio, preferencje zachowane. Ukończony render gracza:
średnia 5,53 ms / p95 6,17 ms; nie jest to pomiar FPS widocznych na ekranie.
Portal dodaje 14,07 MiB tekstur i nie generuje zasobów w klatce.
[Źródła, porównania i raport](../volcano/gateway/README.md),
`../volcano/gateway/QA.json`. Nowsze podłoże zastępuje dwa eksporty
terenowe z poprzedniej produkcji Krita/Laigter.

**Aktualizacja 04.11.2026 — przeciwnicy i otoczenie Krita/Laigter:**
6 gatunków, Varkhor i 32 odmiany scenografii korzystają z bardziej
szczegółowych natywnych ilustracji. Dopracowano 12 KRA; Laigter 1.14.0
wygenerował 48 map z profilem HeightMap. Oświetlenie wypalono w PNG,
z zachowaniem żaru i alfy, bez dodatkowych tekstur/przebiegów w grze.
Dodano osady mineralne, pory, odpryski, łuski i duże pola zastygłych potoków.
Poprawiono też głębokość rysowania miecza za hełmem podczas zamachu.
PASS: 811 kontroli źródeł/map/eksportów i 708 renderera, w tym 224 pozycje
w ośmiu kierunkach. Finalny ZIP gracza wypakowano i sprawdzono: 139 zasobów,
180 klatek startu oraz pełny test 708 kontroli. DEV: 139 zasobów i 540
klatek w trzech punktach Kaldery. Wszystkie testy gry ukryte, bez audio;
preferencje dźwięku pozostały niezmienione. Ukończony render paczki gracza:
średnia 4,41 ms / p95 4,84 ms; nie jest to foreground FPS ani pomiar V-sync.
12 zastępowanych tekstur zajmuje przed i po 82 014 208 bajtów RGBA8.
Źródła, profile, podglądy i wyniki: `../volcano/materials/README.md`
oraz `../volcano/materials/QA.json`. Starsze raporty dotyczą poprzedniej grafiki.

**Aktualizacja 04.11.2026 — koryta lawy, teren i zamach Wojownika:**
ukończono natywne materiały oraz integrację rozpoczętą 30.10. Lawa płynie
poniżej gruntu, między skalnymi ścianami, i wychodzi poza obie granice mapy.
Nowe powierzchnie, brzegi oraz 16 wariantów głównej scenografii pochodzą
z Krity; duży zamach Wojownika w ośmiu kierunkach i nurt lawy — z Synfiga.
Finalne źródła: 6 KRA, 9 SIF, 480 klatek ataku i 60 klatek lawy. PASS:
790 kontroli natywnych źródeł/eksportów, 708 renderera, 194309 logiki
i 4090 zapisu. Zaktualizowano EXE i oba ZIP-y. Wypakowana paczka gracza
przeszła 180 klatek startu i pełne 708 kontroli; DEV — 540 klatek w trzech
punktach Kaldery. Sprawdzono po 139 zasobów każdej paczki, brak natywnych
masterów w ZIP-ach i niezmienione preferencje audio. Wszystkie okna testów
były ukryte, audio wyłączone argumentem. Ukończony render paczki gracza:
średnia 4,79 ms, p95 5,18 ms; nie jest to pomiar foreground FPS ani V-sync.
Ściana dodaje 0,5 MiB tekstury bez kolejnego bufora mapy i bez I/O w klatce.
Źródła, podglądy i raport: `../volcano/depth/README.md`, `../volcano/depth/QA.json`.

**Aktualizacja 29.10.2026 — przepływ lawy i detal Kaldery:** 8 nowych
natywnych KRA, 15 SIF, dodatkowe 16 grafik dekoracji oraz detale wszystkich
sześciu gatunków i Varkhora w ośmiu kierunkach. Lawa faktycznie przesuwa się
o pełny kafel w zamkniętej pętli; renderer interpoluje i grupuje gotowe próbki.
Format zapisu nadal v10, rewizja scenografii 3; prawdziwy fixture v10 dowodzi
zachowania pozostałych pól. PASS: 194309 kontroli logiki/animacji, 4090
zapisów, 1102 źródeł/eksportów, 624 renderera i 257 DEV. Oba końcowe ZIP-y
wypakowano i uruchomiono w ukryciu bez audio, sprawdzono po 137 zasobów
i niezmienione preferencje dźwięku. Źródła, podgląd animacji i pełne wyniki:
`../volcano/river-detail/README.md` oraz `../volcano/river-detail/QA.json`.
Krita jest używana z zachowaniem zapisanych własnych dokumentów: po wykrytej
awarii zamykania KRA wznowienie sprawdza SHA i nie ponawia gotowych edycji.

**Aktualizacja 29.10.2026 — dopracowanie Kaldery:** bieżąca wersja zastępuje
poniższe pierwsze grafiki tej lokacji. 16 natywnych masterów Krita i 16
projektów Synfig, 16 wariantów dekoracji, siedem zestawów postaci w ośmiu
kierunkach, ciągłe podłoże/lawa i skupiska otoczenia z wolnymi szlakami.
Źródła, pochodzenie, migracja v9→v10 i wyniki: `../volcano/polish/README.md`
oraz `../volcano/polish/QA.json`. PASS: 194277 kontroli logiki/animacji,
4086 zapisów, 1200 źródeł/eksportów, 548 renderera i 257 DEV. Oba końcowe
ZIP-y wypakowano i uruchomiono w ukryciu bez audio; zweryfikowano 135
zasobów każdej paczki i niezmienione preferencje audio. Ukryty ukończony
render: średnio 6,30 ms / P95 8,32 ms; prezentacja obrazu nie była mierzona.

**Aktualizacja 29.10.2026 — Kaldera Popiołu:** trzecia grywalna kraina,
sześć nowych gatunków i Varkhor, Serce Kaldery. 11 warstwowych źródeł Krita,
14 klipów Synfig / 840 klatek oraz 12 klatek lawy. Grafika jest wycinanką
2D; bez nowego modelowania 3D i usług zewnętrznych. Dwie skrzynie i dwie
osobne jednorazowe kapliczki, podróż od Eldrina po zabiciu drugiego bossa,
powrót do wieży i trzeci fragment. Zapis v9 odczytuje v1–v8. 192804 kontrole
logiki/animacji i 4078 zapisów — PASS; 1133 kontroli źródeł i 515 integracji
renderera. Testy pozostają ukryte i ciche; ukończony render nie dowodzi
FPS wyświetlania. [Źródła, procedury i końcowe raporty](../volcano/README.md).

**Dalsza optymalizacja 28.10.2026:** bezpośrednie pakowanie wierzchołków,
wspólne próbki wiatru korony/cienia/obrysu, cache parametrów shaderów
i wstępna alokacja cieni. W ukrytym pomiarze A/B wypakowanej paczki średni
czas renderowania sześciu scen spadł o 13,03%. 813 kontroli renderera,
logika, zapisy oraz ZIP — PASS. Ten pomiar nie potwierdza FPS na ekranie.
[Aktualny raport i paczka](../performance/20261028/round2/README.md).

**Aktualizacja 28.10.2026 — optymalizacja wydajności:** bufory GPU modeli
i obrysów, ponowne używanie geometrii i pamięci, cache portretu, odrzucanie
zasłoniętego tła, usunięcie zbędnej głębi statycznych map oraz wspólne obliczenia
wiatru koron i cieni. Pustynia we wcześniejszych pomiarach ekranu: 46,17 →
58,45–59,91 FPS. Końcowe testy, zgodnie z nowym poleceniem, są ukryte i ciche;
ich czasy renderowania nie dowodzą stałych FPS wyświetlania. HUD pozostaje
natywny, świat otwarty przy 1080p korzysta z mniejszego bufora.
[Raport, porównania i ograniczenia](../performance/20261028/README.md).

**Aktualizacja 28.10.2026 — schody wewnątrz mapy i pełna kolizja:**
oba biegi na wszystkich piętrach przesunięto w głąb sali; wszystkie piksele
grafiki i 4320 kontrolowanych wierzchołków mieszczą się w obrysie podłogi.
Kolizja obejmuje stopnie, szyb, spoczniki i balustrady wraz z marginesem stóp.
Ruch w wieży ma podkroki zapobiegające przeskakiwaniu kolizji. Przejścia
prowadzą na wolne podejścia, a wczytywanie bezpiecznie naprawia pozycję
starszego zapisu wewnątrz przesuniętej konstrukcji. Bez zmiany formatu v7.
110 661 kontroli logiki/animacji, 3403 zapisów, 17 920 renderera i mechanik
oraz 46 niezależnych — PASS. 8100 klatek ruchu i 23 widoki bez dźwięku.
Nie dodano tekstur ani geometrii rysowanej w pętli gry. Pomiar GPU w tym
przebiegu przekraczał 16,67 ms; pełnych 60 FPS nie potwierdzono.
[Źródła, testy i wyniki](../scenery/tower-stairs-fit/README.md).
Końcowy ZIP również sprawdzony: 115 zgodnych zasobów, 180 klatek startu,
ponowione 17 920 + 46 kontroli — PASS. Audio zamknięte, preferencje zachowane,
brak DEV i źródeł natywnych. Czasy GPU zapisano bez deklaracji 60 FPS.

**Aktualizacja 27.10.2026 — balkon i panorama Doliny Świtu:** na piątym
piętrze obserwatorium dodano otwarty taras z fizyczną balustradą. Chód i bieg
prowadzą z sali na balkon i z powrotem bez teleportu. Trzy oryginalne,
warstwowe grafiki Krity przedstawiają panoramę gór, lasów i rzeki oraz taras
z balustradami i bluszczem. Minimapę dopasowano do nowego obrysu.
1337 kontroli ruchu, zapisu, warstw i dotychczasowych pięter — PASS;
97 niezależnych kontroli KRA, PNG, 12 widoków i minimapy — PASS.
P95 renderowania z ukończeniem GPU: 11,60 ms w obserwatorium i 11,77 ms
na balkonie, poniżej 16,67 ms. To pomiar renderowania, bez prezentacji FPS.
Wszystko bez dźwięku. [Źródła i procedury](../scenery/tower-balcony/README.md).
Pełna regresja: 110 661 kontroli logiki/animacji i 3403 zapisów — PASS.
Końcowy ZIP: 115 zgodnych zasobów, 180 klatek startu; po rozpakowaniu
ponownie 1337 + 97 kontroli — PASS. P95 renderowania paczki 13,37 / 13,75 ms.
Brak audio, DEV, źródeł natywnych i zmiany preferencji gracza.

**Aktualizacja 27.10.2026 — dopasowanie pochwy i przydział atrybutów:**
pochwa ma nowy wlot przy biodrze/pasie oraz krótsze mocowania. Nowe natywne
krzywe Synfig dopasowują chwyt i wsuwanie; 72 klatki oraz dokładny eksport C++
sprawdzone. W P dodano DODAJ 5 i opisy przy kursorze dla wszystkich sześciu
atrybutów, z działaniem, podglądem wartości i efektem pięciu punktów.
Zatwierdzanie, COFNIJ i blokada nauki zdolności pozostają zachowane.
110 661 kontroli logiki, 301 renderera, 233 niezależne — PASS. 485 856 póz
i 201 600 rzeczywistych klatek odwracania gestu: zero przecięć głowy i pancerza.
Sprawdzono 18 podpowiedzi w trzech skalach oraz 32 ujęcia postaci.
Końcowy ZIP również PASS po świeżym rozpakowaniu: 112 zgodnych zasobów,
180 klatek startu, ponowione 301 kontroli renderera i 233 niezależne.
Urządzenie audio zamknięte, preferencje zachowane, brak DEV i źródeł natywnych.
Źródła i procedury: [pochwa i atrybuty](../hero/sheath-fit/README.md).

**Aktualizacja 27.10.2026 — pełny wyprost kolan i dodatkowy łup:** miednica
Strażnika dopasowuje wysokość do nogi podporowej; stałe długości kończyn,
pełny wyprost i kontakt stopy są zachowane przez całą pętlę. Przejście do
zamachu wygasza korektę płynnie. Dodano 36 przedmiotów — po trzy na każdy
gatunek — według niezmiennych szans 60% / 15% / 4% / 1%. Łącznie 75 elementów
wyposażenia. Własne palety i zdobienia powstały w 36 warstwach Krity;
poprzednie materiały i identyfikatory zachowano. Bez nowych tekstur runtime.
110 661 kontroli logiki, 3403 zapisów, 1844 renderera, 856 kontroli ruchu
i 438 materiałów/wyprostu/ekwipunku — PASS. Sprawdzono 552 klatki ruchu,
240 faz wyprostu (minimalny kąt 179,9997°), każdą nową rzecz w świecie,
portrecie, rzeczywistym dropie, podwójnym LPM i podpowiedziach. Bez dźwięku.
Źródła i wyniki: [rozszerzenie łupu](../items/expansion/README.md).
Końcowy ZIP również PASS po świeżym rozpakowaniu: 112 zgodnych zasobów,
180 klatek startu, ponowione 1844 kontrole renderera i 856 + 438 kontroli
niezależnych. Brak audio, DEV i zmian preferencji gracza.

**Aktualizacja 27.10.2026 — chód Kamiennego Strażnika:** cykl jest kalibrowany
do drogi po kolizjach, projekcji i skali bossa, na istniejącej krzywej kontaktu
Synfig. Wykrok 18 i dopasowane kolana; tempo automatycznie odpowiada patrolowi,
pościgowi i zatrzymaniu. Prędkość w świecie i walka zachowane. 108 558 kontroli
logiki, 1553 renderera i 856 niezależnych — PASS. Sprawdzono 552 klatki
i 287 kontaktów stóp; maks. ruch stopy w podparciu 0,000214 px przy skali 2,2.
Wszystko bez dźwięku. [Wynik i procedury](../gameplay/guardian/gait/QA.md).
Końcowy ZIP sprawdzony po rozpakowaniu: 112 zgodnych zasobów, 180 klatek
rzeczywistego startu i powtórzony pełny test chodu — PASS. Preferencje
audio niezmienione, brak DEV i źródeł natywnych w paczce.

**Aktualizacja 26.10.2026 — czytelniejsze czcionki:** cały tekst interfejsu
i dialogów używa Lato Bold 700; nagłówki — prawdziwego Cinzel Bold 700,
lokalnie utrwalonego z dołączonego fontu zmiennego na licencji OFL.
Minimum drobnego tekstu interfejsu wzrosło z 14 do 15. Zachowano natywną
rasteryzację i siatkę pikseli; brak dodatkowych kopii liter lub rozmycia.
241 kontroli renderera, 57 widoków w trzech skalach, 552 istniejące kontrole
UI oraz 4074 niezależne kontrole fontów/zrzutów — PASS. Żaden z tych widoków
nie tworzy atlasu podczas rysowania. P95 renderowania z ukończeniem GPU
w pięciu scenach: 4,08–14,04 ms; poniżej 16,67 ms, bez pomiaru prezentacji.
Źródła, procedury i raport końcowej paczki: [typografia](../typography/README.md).
Świeże rozpakowanie ZIP-a: 112 zgodnych zasobów, 180 klatek startu EXE,
powtórzone 57 widoków i wszystkie kontrole typografii — PASS. Brak audio,
trybu DEV i zmian preferencji. [Wyniki i hashe](../typography/QA.md).

Końcowa paczka 26.10 (okna rozwoju/PD/strzały/szczątki): PASS po rozpakowaniu,
111 zgodnych zasobów i 180 klatek startu. Brak audio, trybu DEV i zmian
ustawień gracza. Wyniki i hashe: [QA.md](../gameplay/dune-fallen/QA.md).


Okna P / U przechowują nieruchomy świat w natywnej rozdzielczości na czas
przeglądania i przydzielania punktów. Bieżąca rozgrywka nadal jest rysowana
bez pośredniego skalowania. Cache jest odświeżany przy otwarciu, zmianie
rozmiaru, lokacji, pozycji lub zegara symulacji; HUD i akcje pozostają bieżące.
P95 renderowania z ukończeniem GPU: statystyki 4,4362 ms, szczątki Wydmy
7,8336 ms, Strażnik 13,0342 ms; wszystkie pięć scen poniżej 16,6667 ms.
To test renderowania, nie pełnej prezentacji FPS w tle.


**Aktualizacja 26.10.2026 — okna rozwoju, szczątki Wydmy, strzały i PD:**
Usunięto przyciski +/− z obu okien; tekstowe DODAJ / COFNIJ są widoczne tylko
przy dostępnej operacji. P: statystyki, U: umiejętności. Umiejętności nadal
wymagają przydziału i zatwierdzenia. Nowe szczątki drugiego bossa namalowano
w Kricie w ośmiu kierunkach, z maską kursora i cieniem z nowych pikseli.
Miron sprzedaje łącznie 20 strzał; pierwsza śmierć Wydmy przywraca zapas do 20.
Zapis v7 przechowuje zapas. Progi PD: 100L + 2L(L−1); starsze zapisy
zachowują poziom, rozdane punkty i procent postępu. Nagrody bestii bez zmian.
107 937 kontroli logiki i 1891 zapisów — PASS. 49 nowych kontroli UI,
22 wcześniejsze statystyk, 90 umiejętności i 48 niezależnych źródeł/obrazów — PASS.
Źródła i procedury: `art/gameplay/dune-fallen/README.md`.


Końcowy pakiet 26.10: wszystkie funkcje sprawdzone też po rozpakowaniu ZIP
(110 zgodnych zasobów, 180 klatek startu, bez audio i zmian preferencji).
Renderowanie z ukończeniem GPU: p95 10,28 ms / 11,36 ms dla fontann,
14,03 ms dla Strażnika; poniżej 16,67 ms. Pełnego FPS prezentacji w tle
nie potwierdzono: OpenGL/DXGI blokowały się w sterowniku AMD. Nie zmieniano
V-sync ani konfiguracji gracza. Szczegóły: `art/gameplay/fountains/QA.json`.


**Aktualizacja 26.10.2026 — tempo Strażnika, handel i fontanny:** zamach 1,5 s,
odnowienie 3,5 s, lot 11 pól/s; powrót kontroli po upadku 1,85 s. Cel rzutu
śledzi aktualną pozycję do wypuszczenia; w locie pozostaje ustalony. Nowe
źródła Krity/Synfiga: dwie jednorazowe fontanny pustyni, pełna mana lub HP,
24 klatki płynącej wody i 24 opróżniania na kolor. Tekstury są preładowane,
zużycie i faza opróżniania zapisane w v6; migracja v1–v5 zachowana. U Mirona
2× LPM kupuje lub sprzedaje jedną sztukę. MAX nadal handluje całym stosem.
104 688 kontroli logiki i 1723 zapisu — PASS.
Sprawdzone w rzeczywistym rendererze: 1163 kontrole, 4561 niezależnych
kontroli źródeł i obrazów, 96 natywnych klatek fontann i 96 ujęć z gry.
Testy bez dźwięku. [Fontanny i źródła](../gameplay/fountains/README.md),
[aktualne zachowanie Strażnika](../gameplay/guardian/QA.md).


**Aktualizacja 26.10.2026 — lot na plecy i spokojne wstawanie:** zastąpiono
poprzedni szybki upadek sekwencją 2,8 s z oderwaniem obu stóp, lądowaniem
plecami, odpoczynkiem twarzą do góry i podnoszeniem przez bok oraz kolano.
W Synfigu zapisano osobne tory kontaktów dłoni/stóp, 169 próbek i 168
rzeczywistych renderów. Kierunek patrzenia jest ustalony przed lotem.
112 655 kontroli logiki, 1552 zapisu, 1157 renderera i 5526 źródeł/obrazów
przeszło. Nowy format v5 przelicza fazę starszych zapisów; rzeczywiste pliki
v1–v4 działają. 39 elementów eq, cienie i kolizje zachowane; bez nowych tekstur.
Master: `C:\AI2D\animations\emberfall_backfall_20261026_v3`.
[Aktualny raport i zbliżenie ruchu](../gameplay/guardian/QA.md). Testy bez dźwięku.

**Aktualizacja 26.10.2026 — przewrócenie bohatera:** odrzut głazu prowadzi
do pełnej sekwencji utraty równowagi, upadku, chwili leżenia, podparcia rąk
i wstawania (1,2 s). Nowy natywny SIF z 72 renderami i 73 próbkami istniejącego
rigu, bez nowych modeli i tekstur. Cień korzysta z tej samej pozy, wszystkie
39 przedmiotów zachowują wygląd. Kolizje i chroniony unik pozostają aktywne.
Zapis v4 zachowuje fazę; rzeczywiste pliki v1–v3 nadal działają. 99 594
kontrole logiki, 1510 zapisu, 968 renderera i 3653 źródeł/obrazów — PASS.
Master: `C:\AI2D\animations\emberfall_knockdown_20261026_v2`.
[Aktualny raport i podgląd](../gameplay/guardian/QA.md). Testy bez dźwięku.

**Aktualizacja 23.10.2026 — odrzut od uderzenia głazu:** dodano radialny
impuls w promieniu 1,6 pola, silniejszy blisko środka, z wyhamowaniem przez
0,24 s. Uwzględnia osłony, drzewa, skrzynie, granice mapy i chronioną fazę
uniku. Pauza zatrzymuje odrzut, format zapisu v3 zachowuje jego stan;
rzeczywiste pliki v1 i v2 nadal się wczytują. 89 517 kontroli logiki,
1382 zapisu, 667 renderera i 2085 źródeł/obrazów — PASS. Weryfikacja
rozpakowanej paczki i podgląd: [aktualny raport](../gameplay/guardian/QA.md).
Nie dodano tekstur, audio ani zależności; testy pozostają bez dźwięku.

**Aktualizacja 23.10.2026 — rozpad głazu po uderzeniu:** sześć oryginalnych
fragmentów Krity z atlasu 288×192 rozlatuje się, obraca, odbija i osiada
zgodnie z animacją Synfig (1,2 s, 72 rendery, 438 próbek). Osobne cienie
i sortowanie, drobny gruz i pył; brak dodatkowych obrażeń. Zapis v2 zachowuje
fazę rozpadu, pauza zamraża ruch. 89 309 kontroli logiki, 1295 zapisu,
662 renderera i 2083 źródeł/obrazów — PASS. Dwie ostatnie grupy ponowiono
na świeżo rozpakowanym ZIP; zgodne hashe 106 zasobów, 180 klatek startu gracza.
Wszystkie uruchomienia bez dźwięku, ustawienia audio zachowane. Źródła:
`C:\AI2D\sprites\emberfall_guardian_fragments_20261023` oraz
`C:\AI2D\animations\emberfall_guardian_shatter_20261023`.
[Raport i podgląd](../gameplay/guardian/QA.md).

**Aktualizacja 23.10.2026 — kierunek zgięcia łokci Strażnika:** poprawiono
wybór strony zgięcia obu ramion w natywnym Synfigu oraz ustawienie barków,
aby wyeliminować odwrócone łokcie i blokowanie stawu przy unoszeniu głazu.
Kontrole obejmują cały gest i powrót, także interpolowane podklatki.
89 279 kontroli logiki i animacji, 1252 zapisu, 473 renderera oraz
867 źródeł i obrazów przeszło; ostatnie dwie grupy także po rozpakowaniu ZIP.
Źródło: `C:\AI2D\animations\emberfall_guardian_elbows_20261023_v2`.
Aktualny raport i podgląd: [QA rzutu](../gameplay/guardian/QA.md).

**Aktualizacja 23.10.2026 — oburęczny rzut dużym głazem:** Strażnik przykuca,
wyrywa skałę z ziemią i odłamkami, unosi ją przed twarzą, potem nad głowę
i rzuca obiema rękami. Nowa grafika Krity 192×192, 168 renderów Synfig,
169 próbek dziesięciu kontrolerów, 2,2 s przygotowania i 0,6 s dokończenia.
Wspólny środkowy punkt głazu i oba boczne chwyty, prześwit przy głowie,
cień oraz pasek zdrowia nad skałą. 87 933 kontrole logiki, 1252 zapisu oraz
425 + 513 kontroli renderera i źródeł — także po świeżym rozpakowaniu ZIP.
Pomiar 900 klatek lasu: 59,49 FPS, bez gwarancji stałych 60 FPS.
Aktualne wyniki i paczka:
[raport oburęcznego rzutu](../gameplay/guardian/QA.md).

**Aktualizacja 23.10.2026 — zachodni start i boss:** nowa wyprawa zaczyna
się na skrajnym zachodzie, ponad 67 pól od Strażnika. Pierwszy boss otrzymał
czytelny rzut kamieniem: grafika Krity, sterowanie ręką z Synfiga, oznaczony
cel, lot po łuku, osłony i unik. Format zapisu 2 zachowuje rzut i pociski,
a format 1 nadal działa. 87 595 testów logiki, 1252 zapisu, 35 prologu oraz
204 + 264 kontroli obrazu/źródeł przeszło; te ostatnie ponowiono po rozpakowaniu
nowego ZIP. [Raport i źródła](../gameplay/guardian/QA.md). Las: 55,03 FPS
w cichym teście 900 klatek; nie jest to potwierdzenie stałych 60 FPS.

**Aktualizacja 23.10.2026 — drzewa leśne:** trzy oryginalne, warstwowe grafiki
Krity (świerk, brzoza, dąb), bufory 2× i istniejący wiatr, cienie oraz maski
kursora. Weryfikacja 206 kontroli renderera i 121 kontroli źródeł/obrazów
przeszła także po rozpakowaniu nowego ZIP. [Źródła i wyniki](../scenery/TREES_QA.md).
Porównanie wydajności lasu: 54,40 FPS przed i 54,31 FPS po; pomiar nie oznacza
stałych 60 FPS. Wszystkie testy były bez dźwięku.

**Aktualizacja22.10.2026 — leśne menu i enty:** dodano własną warstwową
ilustrację Krity i12s animacji Synfig, zsynchronizowano chód entów oraz
zmniejszono liczbę grzybów do48. Rzeczywiste testy i nowy rozpakowany ZIP
przeszły kontrolę: [FOREST_QA.md](../menu/FOREST_QA.md).

**Aktualizacja 21.10.2026 — bestiariusz:** do gry i ZIP-a gracza podłączono
poprawione grafiki i ruch wszystkich 12 gatunków lasu i pustyni, z użyciem
Krity i Synfiga. [Aktualne wyniki testów i FPS](../creatures/QA.md),
[źródła i procedury](../creatures/README.md). Poniższa część opisuje
historyczny test konfiguracji środowiska z 19.10.

**Proces produkcji i importu działa.** Wszystkie sześć narzędzi sprawdzono
rzeczywistymi operacjami. Audacity ma opisane poniżej obejście awarii zamykania.
Gra nie była przebudowywana ani uruchamiana. Nie odtwarzano dźwięku, nie użyto
płatnych usług i nie wysłano projektu na serwery.

## Narzędzia

| Program | Wersja | Rzeczywiście sprawdzone |
| --- | --- | --- |
| Krita | 5.3.4.1 | istniejący MCP 0.2.0, state/preview, dokument, natywne rysowanie, warstwy, eksport KRA/PNG |
| Synfig | 1.4.5 | edytowalny SIF z ilustracją z Krity, interpolacja, 60 różnych PNG |
| Laigter | 1.14.0 | cztery mapy z nowego sprite'a, kontrola kanałów i wektorów |
| LMMS | 1.2.2 | nowa kompozycja MMP na bazie szablon.mmp, pięć instrumentów, render WAV |
| Csound | 6.18 | trzy nowe CSD i WAV: electric, weapon_hit, loot |
| Audacity | 3.7.9.0 | import, trim, efekty, normalizacja, cztery eksporty WAV i cztery AUP3 |

Krita używa już zainstalowanego, przypiętego serwera przez prawdziwe STDIO MCP.
Nie instalowano nowego MCP. Bridge działa tylko lokalnie; sekret pozostaje
w prywatnej konfiguracji i nie jest logowany. Pozostałe programy korzystają
z CLI, natywnych formatów i skryptów Python/PowerShell. Dostępne biblioteki
i narzędzia wystarczyły; nie instalowano dodatkowych usług.

FFmpeg z Krity dostarcza loudnorm; FFmpeg Synfiga ma libvorbis. Wykonano
rzeczywisty awaryjny render FFmpeg/Python z trim/gain/mix/Echo/fade/normalize.

## Pliki testowe i parametry

Zaimportowany pakiet:
[assets/media/media_20261019_175901_828feb](../../assets/media/media_20261019_175901_828feb).
Dziesięć plików runtime ma sprawdzone sumy i receipt z pochodzeniem.

- [Sprite](../../assets/media/media_20261019_175901_828feb/sprites/crystal.png):
  256×256 RGBA, przezroczyste tło. Master KRA ma sześć narysowanych warstw
  i przezroczystą bazę: C:\AI2D\sprites\media_20261019_175901_828feb.kra.
- Mapy normal/specular/occlusion/parallax: 256×256. Niezależna kontrola obejmuje
  wszystkie piksele i wektory normalnych. Jest także oświetlony wariant PNG.
- [Atlas](../../assets/media/media_20261019_175901_828feb/sprites/crystal_atlas.png):
  60 różnych klatek128×128, 60 Hz, pętla1s, atlas1056×1056,
  4 460 544 bajty RGBA8 (ok. 4,25 MiB). Stała sylwetka i kotwica, bez obcięcia.
  Obejrzano sprite i przekrój klatek animacji.
- [Muzyka OGG](../../assets/media/media_20261019_175901_828feb/audio/crystal_sanctum_loop.ogg)
  i master WAV: 10,000s, stereo48k, 480 000 ramek także po dekodowaniu OGG,
  -18,00 LUFS / -6,97 dBTP. Cztery takty D-moll przy96BPM; harfa, flet, pad,
  bas i bęben. Render trzech cykli, wycięcie środkowego i kontrola szwu pętli.
- [Zaklęcie](../../assets/media/media_20261019_175901_828feb/audio/spell.wav):2,4s;
  [uderzenie](../../assets/media/media_20261019_175901_828feb/audio/swing.wav):1,6s;
  [zdobycie przedmiotu](../../assets/media/media_20261019_175901_828feb/audio/pickup.wav):2,8s.
  Stereo48k PCM16, szczyt ok. -2dBFS, zero przesterowanych próbek.

KRA/SIF/MMP/CSD, partytury i parametry pozostają w C:\AI2D. Nie użyto
zewnętrznych sampli ani obrazów. Pochodzenie identyfikuje własne natywne
rysowanie i syntezę oraz dostarczony przez użytkownika szablon MMP.

## Wyniki testów

- [Pełny raport](C:/AI2D/pipeline/runs/media_20261019_175901_828feb/report.json): PASS.
  Po produkcji wznowiono etap QA po poprawieniu ścieżki assemblera;
  wykorzystano zapisane zasoby bez ponownego nakładania efektów.
- [15 niezależnych kontroli](C:/AI2D/pipeline/acceptance_c6301d9576/acceptance-report.json): PASS.
  Integracje, hashe, alfa, mapy, wszystkie klatki, pamięć atlasu, WAV/OGG,
  cztery AUP3, blokada Close, odmowa nadpisania/złego hasha/wyjścia poza katalog/
  nieznanego Cue, fallback i odmowa restore po zmianie docelowego pliku.
- [Cztery testy zachowania zapisanych projektów](C:/AI2D/pipeline/close_recovery_412b03e1a6/report.json): PASS.
  Zapisane projekty pozostają otwarte, istniejące okna są zachowane.
- Osobny helper z raylib5.5: **3PNG i 5plików audio — PASS**.
  LoadImage/LoadWave bez urządzenia audio i bez okna gry.
- Podpięcie music/spell/swing/pickup, backup i przywrócenie czterech plików
  w izolowanej kopii assets: PASS. Produkcyjne audio i EXE zachowały hashe
  snapshotu etapu integracji. Nie wykonywano kompilacji gry.

## Ograniczenia i sposób dalszej pracy

**Audacity 3.7.9:** zamykanie części przyciętych projektów potrafi zakończyć
cały program. Odtworzono błąd; zmiana pipe Close na zwykłe zamknięcie okna
nie rozwiązała wszystkich przypadków. Produkcja zapisuje AUP3/WAV i wywołuje
release_saved_project(), pozostawiając zapisane okno. Native Close jest
zablokowane. Po ośmiu takich projektach wspólny proces automatycznie używa
FFmpeg/Python dla obsługiwanych receptur WAV. Ten wariant zapisuje recepturę,
nie pozorny AUP3. AUP3 i inne efekty wymagają dostępnego budżetu Audacity.

**Silnik gry:** obecne postacie są proceduralne. Pakiet jest zaimportowany
i zgodny z dekoderami, a runtime_atlas.hpp dostarcza adapter renderowania.
Podłączenie konkretnej nowej postaci wymaga użycia adaptera w jej rendererze
podczas zadania dotyczącego tej grafiki. Test środowiska nie zmienia rozgrywki.
Mapy nie mają obecnie shadera runtime; oświetlenie wypieka się do PNG,
a parallax pozostaje w źródłach.

**Ocena:** test techniczny nie zastępuje odsłuchu i dopracowania artystycznego.
Eksport60Hz nie jest pomiarem FPS całej gry. Przykład sprawdza narzędzia,
nie stanowi finalnego zestawu artystycznego całej gry.

Przy kolejnych poleceniach agent dobiera potrzebne etapy, przygotowuje master,
animację lub kompozycję, eksportuje, sprawdza i podłącza zasób do wskazanej
mechaniki z backupem. Konfiguracji i ręcznej obsługi sześciu aplikacji nie
trzeba powtarzać. Nie publikowano ani nie commitowano zmian.

[Instrukcja](ASSET_PIPELINE.md), [styl i budżety](STYLE.md),
[AGENTS.md](../../AGENTS.md), [wejście PowerShell](../../tools/media/Run-MediaPipeline.ps1).
Lista skryptów, hashe i aktualne raporty: latest.json w tym katalogu.
