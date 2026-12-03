// Review-Batch: sammelt den Queue-Snapshot und startet genau einen
// Reviewer-Prozess. Die Queue selbst bleibt in reviews.mjs.
export function reviewBatch({ naechsteReview, dateiHash, queueAbschliessen, seitenlauf }) {
  function sammleReviewPfade() {
    const pfade = []
    for (;;) {
      const anfrage = naechsteReview()
      if (!anfrage) break
      if (dateiHash(anfrage.datei) !== anfrage.hash) {
        queueAbschliessen(anfrage)
        continue
      }
      pfade.push(anfrage.pfad)
    }
    return pfade
  }

  // --review: die Review-Queue ausserhalb eines Laufs abarbeiten. Ereignis ist
  // der Aufruf nach einer Dateiaenderung; kein Daemon, kein Polling.
  async function reviewsAbarbeiten() {
    const pfade = sammleReviewPfade()
    if (!pfade.length) {
      console.log('REVIEWS=0')
      return 0
    }
    // Der gesamte Queue-Snapshot laeuft in genau einem Reviewer-Prozess.
    const lauf = await seitenlauf('review.mjs', pfade)
    const anzahl = pfade.length
    console.log(`REVIEW ${anzahl} Anfragen exit=${lauf.exit}`)
    if (lauf.stdout.trim()) console.log(lauf.stdout.trim())
    if (lauf.stderr.trim()) console.error(lauf.stderr.trim())
    console.log(`REVIEWS=${anzahl}`)
    return lauf.exit === 0 ? 0 : lauf.exit
  }

  return { sammleReviewPfade, reviewsAbarbeiten }
}
