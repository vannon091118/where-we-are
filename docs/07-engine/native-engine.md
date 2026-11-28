# Engine

Festgelegt, nicht gebaut.

| Teil | Wahl |
|---|---|
| Sprache | Java 21 |
| Fenster und Eingabe | LWJGL 3 |
| Grafik | OpenGL 3.3 Core |
| Build | Maven |
| Test | JUnit 5 |
| Art | native Desktop-Anwendung |

Die Simulation läuft headless in Tests, ohne Fenster. Der Renderer liest einen Snapshot nach COMMIT. Er ruft keine Systemphase auf.

Eingabe wird zu Commands mit Tick-Stempel des zuletzt abgeschlossenen Ticks plus eins, also wirksam im nächsten INTAKE. Ein Klick mitten im Tick verändert nicht die Phase, die schon rechnet.

Pause ist Geschwindigkeit 0. Sie hält den Tick an. Sie ist kein eigener Zustandsspeicher.

Es gibt in diesem Repository noch kein Maven-Modul. Ein Modul anzulegen, das nicht übersetzt, wäre eine Kulisse.
