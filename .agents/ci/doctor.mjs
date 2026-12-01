// Prueft die Umgebung: Node, .env, Schluessel, Modell. Ohne --ping kein Netzverkehr.
import { ladeEnv, schluessel } from './env.mjs'

const opt = process.argv.slice(2)
const ping = opt.includes('--ping')
const env = ladeEnv()

let liste = []
let fehler = ''
try {
  liste = await schluessel()
} catch (ausnahme) {
  fehler = ausnahme.message
}

console.log(`NODE=${process.version}`)
console.log(`ENV_DATEI=${env.vorhanden ? 'vorhanden' : 'fehlt'} (${env.eintraege} Eintraege)`)
console.log(`SCHLUESSEL=${liste.length}${fehler ? ` (Fehler: ${fehler})` : ''}`)
console.log(`BASIS=${process.env.AGENT_BASE_URL || 'https://integrate.api.nvidia.com/v1'}`)
console.log(`MODELL=${process.env.AGENT_MODEL || 'nvidia/nemotron-3.5-super-vl-120b-a12b'}`)

if (!liste.length) {
  console.log('HINWEIS: keine Schluessel. .agents/.env aus .env.example fuellen.')
  process.exitCode = 1
} else if (ping) {
  const basis = (process.env.AGENT_BASE_URL || 'https://integrate.api.nvidia.com/v1').replace(/\/$/, '')
  const modell = process.env.AGENT_MODEL || 'nvidia/nemotron-3.5-super-vl-120b-a12b'
  try {
    const antwort = await fetch(`${basis}/chat/completions`, {
      method: 'POST',
      headers: { 'content-type': 'application/json', authorization: `Bearer ${liste[0]}` },
      body: JSON.stringify({ model: modell, messages: [{ role: 'user', content: 'ping' }], max_tokens: 8 }),
      signal: AbortSignal.timeout(60_000),
    })
    console.log(`PING=HTTP ${antwort.status}`)
    process.exitCode = antwort.ok ? 0 : 1
  } catch (ausnahme) {
    console.log(`PING=FEHLER ${ausnahme.message}`)
    process.exitCode = 1
  }
}
