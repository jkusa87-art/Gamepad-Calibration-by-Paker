# Gamepad Calibration by Paker

[English](README.en.md)

Darmowe narzędzie w przeglądarce do testu i kalibracji padów Xbox 360/One/Series, PS3, PS4, PS5, Switch Pro i innych (Gamepad API). Działa jako strona i jako instalowana aplikacja (PWA).

- test na żywo: drążki, triggery, przyciski, surowe osie, wibracje,
- kreator: środek, szum (drift), pełny zakres, okrągłość, martwa strefa, zakres triggerów,
- profil kalibracji: zapis w przeglądarce, eksport/import .json, gotowy kod JS,
- 14 języków interfejsu (nowe komunikaty PL/EN), wygląd zgodny z rodziną Paker.

Kalibracja programowa zapisuje profil w aplikacji, nie zmienia ustawień systemu ani firmware. Istniejąca osobna zakładka WebHID dla wybranych modeli DualShock 4/DualSense może zmienić ustawienia sprzętowe po świadomej decyzji użytkownika. Nie używaj jej na klonach ani przy niestabilnym połączeniu.

Profile modelu nie identyfikują fizycznego egzemplarza – po ponownym podłączeniu wymagane jest potwierdzenie. Wynik i progi są orientacyjną oceną pomiaru, nie diagnozą zużycia sprzętu. Surowe osie można badać na niestandardowym mapowaniu; kreator programowy wymaga standardowego mapowania i analogowych triggerów.

Licencja: GPL-3.0. Nazwa „Paker” i grafiki nie są objęte GPL.

## Standard

Program trzyma się [standardu programów Paker](https://jkusa87-art.github.io/STANDARD.md): instalator, ikona i animacja, 14 języków, motyw, pasek banerowy.

## Testy i wydanie

`node tests/calibration.cjs` i `node tests/sync.cjs` sprawdzają obliczenia, poprawność profili, synchronizację kopii i izolację cache. Wydanie Windows publikowane po testach i kompilacji, z plikiem SHA256SUMS.txt. Test prawdziwego pada, zwłaszcza zapisu WebHID, pozostaje wymagany.
