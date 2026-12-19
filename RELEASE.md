## Gamepad Calibration by Paker 0.4.12

- Pomiar programowy wymaga standardowego mapowania. Oba drążki muszą mieć odpowiednie pokrycie kierunków, a oba triggery zmierzony ruch; profil nie jest zapisywany z niepełnych danych.
- Kreator przerywa pomiar po zmianie/odłączeniu kontrolera i ukryciu okna. Profile importowane są walidowane.
- Profile zapisane dla modelu wymagają potwierdzenia po ponownym podłączeniu. Historia modelu pozostaje wskazówką i nie zmienia automatycznie martwej strefy.
- Zapis przez WebHID: ograniczenie dostępu do wskazanych modeli Sony, potwierdzenie dostępu w desktopie, blokada wielokrotnych operacji, ostrzeżenie o niepewnym stanie zapisu przy przerwaniu. Nie zmieniano komend kalibracji sprzętowej.
- Mniej zbędnych aktualizacji DOM; izolacja pamięci podręcznej PWA; testy algorytmów i zgodności wersji web/desktop.
- Instalator usuwa wyłącznie własne pliki, używa dotychczasowej nazwy i identyfikatora oraz sumy SHA-256.

Progi pomiaru są heurystyczne, nie stanowią diagnozy uszkodzenia. Zapis sprzętowy wymaga osobnego testu na oryginalnym padzie; nowe zabezpieczenia nie gwarantują możliwości odwrócenia zmiany ustawień sprzętowych.
