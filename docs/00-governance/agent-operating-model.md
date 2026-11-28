# Agentenmodell

| Rolle | Darf | Darf nicht |
|---|---|---|
| Spezifikation | einen Vertrag ändern, das Register fortschreiben | eine zweite Wahrheit in einem Nachbardokument lassen |
| Simulation | Code nur gegen den benannten Owner | Rendering in die Tick-Rechnung ziehen |
| Inhalt | Rezepte und Entdeckungen in `content/` | Freischaltungen in Prosa erfinden |
| Zeichnung | JSON in `assets/drawings/` | PNG als Quelle, freie Hex-Werte in der Zeichnung |
| Prüfung | Preflight zweimal, Abweichung zitieren | einen nicht gelaufenen Lauf als bestanden bezeichnen |

Ein Agent, der eine Regel nicht mag, schreibt einen Eintrag mit Status `VORGESCHLAGEN`. Er ändert die Regel nicht nebenbei im System, das er gerade anfasst.
