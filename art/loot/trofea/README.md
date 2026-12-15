# Trofea z pięciu krain

Każdy z 33 rodzajów przeciwników ma jedno trofeum. Trafia ono do ciała
w chwili śmierci, zawsze w liczbie jednej sztuki. Ponowne otwarcie ciała
i wczytanie stanu gry zachowują jego zawartość. Wcześniej zapisane ciała
zachowują swój poprzedni łup. Przedmioty tego samego rodzaju łączą się
w stosy. Nie można ich założyć ani zużyć.

Przypisania są w `EnemyTrophies` w `src/items.hpp`. Dziewięć przedmiotów
zachowało dotychczasowe identyfikatory i ma [nowe ilustracje](klasyczne/README.md)
w tych samych polach arkusza łupów. Pozostałe materiały, ekwipunek, amunicja, złoto
i fragmenty Serca Świtu zachowują własne reguły. Za wycenę odpowiada
`trophyPrice` w `src/commerce.hpp`. Wykorzystuje siłę gatunku określoną
przez `encounterRating` w `src/entity_info.hpp`. Przeniesienie do innej
krainy i zmiana trybu trudności zachowują cenę już zebranych sztuk.

[Ceny skupu u Mirona i tabele gatunków](../../../LOOT.md) opracowano
na podstawie wyników testu `tests/trophy_tests.hpp`.

## Źródła graficzne pozostałych 24 trofeów

1. [Pełny prompt](prompt.txt) do wbudowanego generatora obrazów i pierwszy
   atlas RGBA [1536 × 1024 px](emberfall-trofea-20261215-5e0423.png).
2. [Lokalny graf ComfyUI](local.json) z DreamShaper 8 i LCM-LoRA SD 1.5
   tworzy warstwę faktury [trofea_00001_.png](trofea_00001_.png).
3. [Projekt warstwowy Krity](Trofea.kra) zawiera grafikę bazową, fakturę
   i poprawki światła. [Drugi projekt](trophies.kra) przechowuje skalę gry.
4. [Eksport Krity](trofea-20261215-5e0423-krita.png) i [graf oczyszczania alfy](clean.json)
   prowadzą do [atlasu gry](../../../assets/media/trofea/trophies.png).
   Komórki 128 × 128 px, sześć kolumn i cztery rzędy, w kolejności od
   `Kind::SlimePearl` do `Kind::OwlFeather`. Teksturę z mipmapami gra
   wczytuje raz. [Potwierdzenie importu](../../../assets/media/trofea/import-receipt.json)
   zawiera sumy SHA-256 źródeł i pliku wynikowego.
