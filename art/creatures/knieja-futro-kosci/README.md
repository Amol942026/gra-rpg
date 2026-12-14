# Wilk, dzik i szkielet Wielkiej Kniei

Wzór sierści biegnie od karku do zadu, osobno po obu bokach zwierzęcia.
Na łapach włos układa się wzdłuż kończyny. Sylwetka i szczegóły szkieleta
powstają w [rysunku postaci](../../../src/forest_skeleton.hpp).
[Wspólny rysunek okrywy](../../../src/forest_pelts.hpp) zachowuje kierunek
włosia podczas ruchu, ataku i upadku.

## Sierść i szczecina

Wierzch i boki wilka mają ciemny podszerstek oraz jaśniejsze końcówki
przy karku. U dzika włos jest krótszy i cieplejszy. Podczas przygotowania
atlasu usuwamy szerokie cienie z obrazu źródłowego i czerpiemy końcówki
włosów z jasnych fragmentów tego samego rysunku. Na łapach, ogonie
i pysku zmieniamy kierunek próbkowania. Cała obróbka odbywa się przed
wczytaniem grafiki do gry.

Na grzbiecie dzika [rysunek szczeciny](../../../src/forest_boar_art.hpp)
korzysta z profilu tułowia i tego samego pola atlasu co boki. Krótkie
włoski wyrastają tuż pod powierzchnią sierści i kładą się w stronę zadu.
Ich układ jest stały. Najdłuższe końcówki widać nad łopatkami. Wspólny
profil zachowuje połączenie z tułowiem także w szarży i podczas upadku.

## Odtwarzanie materiałów

1. Zachowaj dolną połowę wcześniejszego obrazu `Okrywa.png` z kością
   i metalem. Aby go odtworzyć, użyj [pierwszego obrazu](pigment.png)
   z [opisem](prompt.txt) i [grafu ComfyUI](comfy.json). W Kricie powiel
   warstwę, ustaw miękkie światło i krycie 31%, a następnie wyeksportuj
   PNG RGBA. Pierwotne pliki KRA i PNG znajdują się w
   `C:\AI2D\sprites\knieja-futro-kosci-1797185170744`.
2. [Próbka sierści](wlos.png) z wbudowanego generatora OpenAI powstała
   według [tego opisu](wlos-prompt.txt). W lokalnym ComfyUI uruchom
   [graf dla włosia](wlos-comfy.json). RealESRGAN_x2plus i filtr Lanczosa
   przygotowują obraz 2048 × 1024 px.
3. W Kricie otwórz kopię `Okrywa.png`. Wstaw nowy obraz na osobnej warstwie
   w lewym górnym rogu bez skalowania. Powiel tylko tę warstwę, ustaw
   tryb miękkiego światła i krycie 18%. Zapisz KRA i PNG RGBA 2048 × 2048 px.
   Pliki `Drobna-siersc.kra` i `Drobna-siersc.png` są w
   `C:\AI2D\sprites\knieja-wlos-1797190490960`.
4. Zbuduj [program przygotowujący atlas](../../../tools/media/forest_coats.cpp)
   w `dist/qa-local/` za pomocą C++17 i raylib 5.5 z projektu. Uruchom
   w ukrytym oknie z argumentami `--no-audio <Drobna-siersc.png> <nowy plik PNG>`.
   Do gry trafia wynik po imporcie za pomocą
   [game_import.py](../../../tools/media/game_import.py).

Atlas `assets/media/knieja-futro-kosci/okrywa.png` ma 1024 × 512 px.
Osiem pól po 256 × 256 px zawiera po 24 px zapasu przy każdej krawędzi.
Poziom podstawowy RGBA8 zajmuje 2 MiB. [Metryka](provenance.json)
zawiera kolejność pól, nazwy warstw i sumy kontrolne. Manifest importu
`paint.json`, kopie i ujęcia są w
`C:\AI2D\pipeline\runs\knieja-wlos-1797190490960`.
