// Ein Modell, das in einer Schleife dieselbe Zeile schreibt, liefert kein Ergebnis,
// sondern einen haengenden Strom. Der Waechter bricht ab, ohne eine Frist zu setzen:
// er prueft Inhalt und Wiederholung, nicht Zeit.
export class StromWaechter {
  constructor({ maxInhalt = 200000, maxWiederholung = 50 } = {}) {
    this.maxInhalt = maxInhalt
    this.maxWiederholung = maxWiederholung
    this.groesse = 0
    this.letzte = ''
    this.wiederholt = 0
    this.rest = ''
  }

  // Gibt null zurueck oder den Grund des Abbruchs: 'laenge' | 'wiederholung'.
  schreibe(stueck) {
    const text = String(stueck ?? '')
    this.groesse += text.length
    if (this.groesse > this.maxInhalt) return 'laenge'
    const zeilen = (this.rest + text).split('\n')
    this.rest = zeilen.pop() ?? ''
    for (const zeile of zeilen) {
      const sauber = zeile.trim()
      if (!sauber) continue
      if (sauber === this.letzte) {
        this.wiederholt += 1
        if (this.wiederholt >= this.maxWiederholung) return 'wiederholung'
      } else {
        this.letzte = sauber
        this.wiederholt = 0
      }
    }
    return null
  }
}
