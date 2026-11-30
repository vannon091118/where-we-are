# Definition of Done

Eine Änderung an der Grundlage ist fertig, wenn:

1. ein Owner genannt ist
2. Commands, Events und Queries nur im Katalog stehen
3. Zahlen nur in `content/` geändert wurden und die Prosa sie nicht anders behauptet
4. Preflight zweimal gelaufen ist und der zweite Lauf nicht schlechter ist als der erste
5. kein zweiter Modus, keine zweite Phasenliste und keine zweite Währung entstanden ist
6. der Index die neue Datei führt
7. Skills, Plugins und Settings sind auf Global, CCR und Projekt konsistent (keine C:/D:-Getrenntheit, keine defekten Plugin-Cache-Pfade)

Eine Änderung an späterem Code ist zusätzlich fertig, wenn ein headless Test denselben Zustandshash zweimal erzeugt und ein Save inmitten einer Lieferung die Lieferung behält. Die Kern-Roundtrips und M6-Transport-/Save-Tests existieren; der Desktop-SaveStore mit atomarem Schreiben, Korruptions- und Abbruchtest ist über `--save-check` und `scripts/verify_save_store.py` belegt. Android-/Browser-Save bleiben offen. Einen nicht gelaufenen Adaptertest zu behaupten, ist ein Fehler.
