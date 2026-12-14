# Tekstury przeciwników z pięciu krain

Zestaw obejmuje 33 gatunki. Wspólny atlas zawiera 19 pól materiałów.
Tułów Kamiennego Strażnika zachowuje runę, a kończyny korzystają z osobnej
odmiany tej samej skały. Podobnie rozdzielone są piasek Żywej Wydmy i jej
kończyn. Wzór na korpusie porusza się razem z jego powierzchnią.

Pozostałe 51 arkuszy zachowuje wymiary, układ części i kanał alfa.
Na osobnych rysunkach kolejnych kierunków program wzmacnia istniejące
krawędzie i dobiera barwy do jasności farby. Dodatkowy deseń trafia tylko
na części mające stałe współrzędne tekstury. Dzięki temu drobne szczegóły
pozostają związane z postacią przy zmianie kierunku.

## Przygotowanie materiałów

1. [pigment.png](pigment.png) to 16 oryginalnych próbek z wbudowanego
   generatora obrazów OpenAI. [Opis do generatora](prompt.txt) podaje kolejność pól.
2. Załaduj obraz jako `pigment.png` do lokalnego ComfyUI i użyj [comfy.json](comfy.json)
   w formacie API. Model RealESRGAN_x2plus powiększa wzory, a filtr Lanczosa
   dopasowuje wynik do 2048 × 2048 px.
3. W Kricie kopia warstwy podmalówki w trybie miękkiego światła z kryciem
   22% podkreśla relief. Projekt `Materialy-bestii.kra` i eksport
   `Materialy-bestii.png` są w `C:\AI2D\sprites\faktury-bestii-1797180147319`.
4. [Lista wejść](inputs.txt) i [sumy kontrolne](provenance.json) odnoszą się do
   oryginałów **sprzed** obróbki. Ponowna obróbka gotowych arkuszy zwiększyłaby
   kontrast drugi raz. Lokalne oryginały są w podkatalogu `before` przebiegu
   `C:\AI2D\pipeline\runs\faktury-bestii-1797180147319`.

## Odtworzenie arkuszy

[Program przygotowujący tekstury](../../../tools/media/beast_surfaces.cpp)
korzysta z C++17 i raylib 5.5 z projektu. Zbuduj go w `dist/qa-local/`.
Uruchamiaj w ukrytym oknie z argumentami w tej kolejności.

```text
--no-audio <Materialy-bestii.png> <katalog oryginałów> <nowy katalog wyników> <inputs.txt>
```

Wyniki zawierają 51 arkuszy w dotychczasowych ścieżkach i nowy
`assets/media/faktury-bestii/skory.png` o wymiarach 1024 × 1280 px.
Każde pole ma 256 × 256 px z marginesem 24 px po każdej stronie.
Starszy `assets/sprites/creature-paints.png` pozostaje w grze na wypadek
braku nowego atlasu. Program produkcyjny zapisuje PNG bezstratnie.
Po ponownej kompresji plik może mieć inną sumę, więc porównuj również
zdekodowane piksele i przezroczystość. W przebiegu zachowano skrypt
`pakowanie.ps1` oraz manifesty importu `skins-pack.json` i `baked-pack.json`
dla [game_import.py](../../../tools/media/game_import.py).
