// Git-Hook-Einstieg der Werkbank. Die Hooks rufen nur diese Datei.
import { entferneFreigabe, leseStatus, pruefeFreigabe } from './checkpoint.mjs'

const art = process.argv[2] ?? ''

if (art === 'freigabe-entfernen') {
  // Nach Merge oder Pull gilt die alte Freigabe nicht weiter.
  entferneFreigabe()
  process.exit(0)
}

if (art !== 'pruefen') {
  console.error('BLOCK: unbekannte Hook-Art. Erwartet: pruefen | freigabe-entfernen')
  process.exit(2)
}

const ergebnis = pruefeFreigabe()
if (ergebnis.ok) process.exit(0)

const stand = leseStatus()
console.error(`BLOCK: ${ergebnis.grund}`)
console.error(
  `Stand: Status.0=${stand.status0 ? 'da' : 'fehlt'} Status.1=${stand.status1 ? 'da' : 'fehlt'} ` +
    `COMMIT.OK=${stand.commitOk.vorhanden ? (stand.commitOk.leer ? 'leer' : 'nicht leer') : 'fehlt'}`,
)
console.error('Git-Schreibzugriff gibt es nur mit Status.0 und leerem COMMIT.OK ohne Status.1.')
console.error('Die Freigabe setzt der Audit-Sub-Agent in der VM (leeres COMMIT.OK); der Finalizer setzt die Lauf-ID nach quittiertem Distill-Report.')
process.exit(1)
