# Dziewięć ikon trofeów

Nowe ilustracje zajmują te same pola w [arkuszu łupów](../../../../assets/sprites/loot-icons.png).
Identyfikatory przedmiotów, ceny i zasady zdobywania pozostają bez zmian.

| Przedmiot | ID | Pole od zera |
|---|---:|---:|
| Kieł wilka | 12 | 4 |
| Kieł dzika | 14 | 6 |
| Pajęcza nić | 16 | 8 |
| Kość szkieletu | 18 | 10 |
| Prastara kora | 20 | 12 |
| Odznaka rozbójnika | 22 | 14 |
| Żądło skorpiona | 31 | 19 |
| Pancerz skarabeusza | 32 | 20 |
| Łuska kobry | 33 | 21 |

## Źródła i eksport

1. [Pełny prompt](prompt.txt) i [arkusz źródłowy](legacy-base.png) pochodzą
   z wbudowanego generatora obrazów.
2. [Graf ComfyUI](patina.json) używa lokalnego DreamShaper 8 z LCM-LoRA SD 1.5.
   [Master Krity](Trofea-dawne.kra) zachowuje bazę, warstwę materiałów z ComfyUI
   z kryciem 24% oraz ręcznie rozmieszczone światła.
3. [Wersja zmniejszona w Kricie](trofea-male.kra) i jej [eksport](trofea-male.png)
   mają 354 × 354 px. [Graf oczyszczania alfy](clean.json) usuwa pozostałości
   pod progiem krycia 4,5%. Gotowe [dziewięć ilustracji](trofea.png)
   ma układ 3 × 3 zgodny z kolejnością tabeli.
4. Skrypt w PowerShell 7 dla Windows wstawia każdą ikonę do komórki 128 × 128 px
   według obrysu alfa. Pozostałe piksele arkusza kopiuje bez zmian.
   Użyj świeżej ścieżki wyjściowej. Przykład uruchomienia z katalogu gry

   ```powershell
   $art = 'art/loot/trofea/klasyczne'
   & "$art/Pack-Trophies.ps1" -NoAudio -InputAtlas 'assets/sprites/loot-icons.png' -Strip "$art/trofea.png" -OutputAtlas 'C:/AI2D/sprites/loot-icons-check.png'
   ```

[Potwierdzenie importu](import-receipt.json) dotyczy sprawdzonej kopii roboczej.
Do gry trafia tylko `assets/sprites/loot-icons.png`, również w `dist`.
Arkusz RGBA8 ma 1024 × 384 px i zajmuje 1 572 864 bajty w pamięci tekstury.
Po ponownym wygenerowaniu starszych ikon należy wykonać krok 4 przed wydaniem gry.
