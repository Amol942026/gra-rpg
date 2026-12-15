# Strój Wędrowca

Wzory dotyczą wyposażenia widocznego na postaci. Kolor metalu, skóry,
obszyć i kamieni pochodzi z palety założonego przedmiotu.

## Źródła

1. Wbudowany generator obrazów przygotował dla Emberfall planszę
   [metalwork.png](metalwork.png) według [tego opisu](sunburst.txt).
2. Lokalny ComfyUI opracował fakturę i patynę w trybie obrazu wejściowego.
   [Graf](local.json) używa DreamShaper 8 autorstwa Lykona i LCM-LoRA SD 1.5.
   Obraz wejściowy to `metalwork.png`. Ziarno 12151517, 6 kroków, siła zmiany 0,29.
   Zachowany [wynik](patina_00001_.png) ma 704 × 704 px.
3. [Wyprawa.kra](Wyprawa.kra) zawiera podkład, patynę i warstwę drobnych okuć.
   Do gry trafia [eksport z Krity](hero-attire.kra) w rozmiarze 256 × 256 px.
   [Potwierdzenie importu](../../../assets/media/hero-attire/import-receipt.json)
   zawiera sumy SHA-256 źródeł i pliku wynikowego.

## Układ arkusza

Każda komórka ma 64 × 64 px i pełne krycie. Kolejność od lewej odpowiada
wyliczeniu `hero_paint::Pattern`.

| Pas | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| Napierśnik | Żłobienia | Pikowanie | Łuski | Kora |
| Pancerz | Szewrony | Lamele | Słońce | Kryształ |
| Hełm i kaptur | Żebra | Liście | Szew | Tkanina |
| Obuwie | Pasy | Nagolennik | Sznurowanie | Futro |

Przy wczytywaniu gry cztery wolne pola atlasu bohatera mieszczą po cztery
wzory. Najpierw rezerwowane są maski twarzy. Powierzchnie odzieży korzystają
z tych samych punktów ruchu, oświetlenia i wygładzania co reszta postaci.
Pliki `src/hero_armor_variants.hpp`, `src/hero_headwear.hpp` oraz
`src/hero_boots.hpp` przypisują wykończenia elementom stroju.

Test `tests/equipment_qa.cpp` uruchamiany w tle z `--no-audio` sprawdza
położenie wzorów, zmianę wyposażenia w grze i portret. Pliki w katalogu
`qa-equipment` obejmują ujęcia 18 strojów z przodu, w kroku, od tyłu
i w skali gry (`wardrobe-0.png` do `wardrobe-3.png`). Kolejne arkusze
`equipment-01.png`, `equipment-02.png` itd. mieszczą po 40 przedmiotów.
