// Gemeinsamer Schreib- und Prozessschutz: Denylist plus kleine Befehlsanalyse.
// Nur Shell-Konstrukte, die die Tokenanalyse nicht sieht; Test-/Buildbefehle
// klassifiziert ausschliesslich klassifiziere(), damit es einen Pfad gibt.
export const SKRIPT_MUSTER = [
  /(?:^|[;&|]\s*)(?:source|eval|exec|xargs)\b/i,
  /(?:^|[;&|]\s*)(?:\.{0,2}\/)?[^\s;&|]+\.(?:sh|bash|ps1|py|mjs|js|cmd|bat)\b/i,
  /\bfind\b[^;&|]*\s-exec\b/i,
  /(?:^|[;&|]\s*)\.\s+[^\s;&|]+/i,
  /(?:^|[;&|]\s*)(?:bash|sh|zsh|dash)\s+-[A-Za-z]*c\b/i,
]
export const HINTERGRUND_MUSTER = [
  /(?:^|[;&|]\s*)(?:nohup|disown|setsid|start)\b/i,
  /(?:^|[^&|])&(?![&|])(?:\s*(?:$|[;&|])|\s+)/,
]

const TESTBIN = new Set(['jest', 'vitest', 'mocha', 'ava', 'tap', 'ctest', 'pytest', 'tox', 'nox', 'phpunit', 'rspec', 'playwright', 'cypress'])
const BUILDBIN = new Set(['tsc', 'tsc.cmd', 'eslint', 'prettier', 'prettier.cmd', 'biome', 'stylelint', 'next', 'vite', 'webpack', 'rollup', 'esbuild', 'gradle', 'gradlew', 'gradlew.bat', 'mvn', 'cmake', 'ninja', 'make', 'gcc', 'clang', 'cc', 'g++', 'dotnet', 'msbuild'])
const PM = new Set(['npm', 'npm.cmd', 'pnpm', 'pnpm.cmd', 'yarn', 'yarn.cmd', 'bun', 'bun.exe', 'npx', 'npx.cmd', 'pnpx', 'pnpx.cmd', 'bunx', 'bunx.cmd'])
const PM_VALUE = new Set(['--filter', '--filter-prod', '--prefix', '--cwd', '--dir', '--workspace', '--workspaces', '--package', '--scope', '-C', '-w'])
const WRAPPER = new Set(['sudo', 'doas', 'command', 'time', 'nice'])
const TESTWORT = new Set(['test', 'tests', 'e2e', 'check', 'verify'])
const SCRIPTWORT = new Set(['install', 'ci', 'i', 'run', 'exec', 'add', 'update', 'build', 'compile', 'package'])

const SCHREIBVERBOT = [
  [/\.cloud-attachments/i, 'geschuetzte Datei'],
  [/\.env(?!\.example)\b/i, 'geschuetzte Datei'],
  [/(^|[;&|])\s*env\b/i, 'Umgebungsabfrage'],
  [/\bprintenv\b/i, 'Umgebungsabfrage'],
  [/^\s*set\s*$/i, 'Umgebungsabfrage'],
  [/\$(AGENT_KEYS|AGENT_KEYS_FILE|NVIDIA_API_KEY|NVIDIA_NIM_API_KEY)\b/, 'Umgebungsabfrage'],
  [/\bprocess\.env\b/, 'Umgebungsabfrage'],
  [/\b(sudo|doas|pkexec)\b/i, 'Privilegieneskalation'],
  [/\bnode\s+(-p|--print)\b/i, 'Programmtext statt Datei (node -p)'],
  [/\bgit\b[^;&|]*\s(commit|push|reset|checkout|clean|merge|rebase|stash|add|apply|am|restore|switch|tag|remote)\b/i, 'git-Schreibbefehl'],
  [/\b(rm|rmdir|unlink)\s+-[rf]/i, 'rm -r/-f'],
  [/\b(cp|mv|mkdir|rmdir|touch|ln|chmod|chown|truncate|dd)\b/i, 'Schreibbefehl'],
  [/\bsed\b[^;&|]*\s-[a-z]*i\b/i, 'sed -i'],
  [/\b(tee|Set-Content|Add-Content|Out-File|New-Item|Remove-Item|Move-Item|Copy-Item)\b/i, 'Schreibwerkzeug'],
  [/(^|[^0-9&])>/, 'Umleitung'],
  [/[0-9]>>?/, 'Umleitung'],
  [/\b(python[0-9.]*|py)\b[^;&|]*\s-c\b/i, 'Programmtext statt Datei (python -c)'],
  [/\b(bash|sh|zsh)\s+-c\b/i, 'Programmtext statt Datei (bash -c)'],
  [/\b(cmd|powershell|pwsh)\b[^;&|]*\s(\/c|\/\/c|-c|-command)\b/i, 'Programmtext statt Datei (cmd/powershell)'],
  [/\b(node|bun)\s+(-e|--eval)\b/i, 'Programmtext statt Datei (node -e)'],
  [/\b(perl|ruby)\s+-e\b/i, 'Programmtext statt Datei'],
  [/\btimeout\b/i, 'Timeout ist verboten'],
]

function normalisiere(befehl) {
  let text = String(befehl)
  for (let i = 0; i < 4; i += 1) {
    const neu = text.replace(/^\s*(?:command(?:\s+--)?|time(?:\s+(?:--|-[A-Za-z]+))?)\s+/i, '')
    if (neu === text) break
    text = neu
  }
  return text
}

function basisWort(wort) {
  return String(wort).replace(/\\/g, '/').split('/').pop().toLowerCase()
}

// Grobe, aber wrappertaugliche Klassifikation pro Befehlsteil. Kein Shell-Parser:
// Ziel ist, Tests/Builds nicht an einer dekorativen Schreibweise scheitern zu lassen.
function klassifiziere(text) {
  const ergebnis = { test: false, script: false }
  for (const roh of text.split(/&&|\|\||[;|]/)) {
    const woerter = roh.trim().split(/\s+/).filter(Boolean)
    let i = 0
    while (i < woerter.length) {
      const exe = basisWort(woerter[i])
      if (WRAPPER.has(exe)) {
        i += 1
        if (exe === 'nice' && woerter[i] === '-n') i += 2
        else while (i < woerter.length && /^-\S+$/.test(woerter[i])) i += 1
        while (woerter[i] === '--') i += 1
        continue
      }
      if (/^[A-Za-z_][A-Za-z0-9_]*=/.test(woerter[i])) {
        i += 1
        continue
      }
      break
    }
    if (i >= woerter.length) continue
    if (woerter[i] === '--') i += 1
    if (i >= woerter.length) continue
    const exe = basisWort(woerter[i])
    if (exe === 'timeout') {
      ergebnis.script = true
      continue
    }
    if (PM.has(exe)) {
      let j = i + 1
      const rest = []
      while (j < woerter.length) {
        const wort = woerter[j]
        if (wort === '--') {
          j += 1
          continue
        }
        if (/^--?\S+/.test(wort)) {
          const name = wort.split('=')[0]
          j += PM_VALUE.has(name) && !wort.includes('=') ? 2 : 1
          continue
        }
        rest.push(wort)
        j += 1
      }
      let offset = 0
      if (rest[0] === 'workspace') offset = 2
      else if (rest[0] === 'workspaces') offset = 1
      const aktion = rest[offset]
      if (aktion === 'run' || aktion === 'exec') {
        const ziel = basisWort(rest[offset + 1] ?? '')
        if (TESTBIN.has(ziel) || TESTWORT.has(ziel)) ergebnis.test = true
        else if (ziel && (BUILDBIN.has(ziel) || SCRIPTWORT.has(ziel))) ergebnis.script = true
        else if (ziel) ergebnis.script = true
      } else if (TESTWORT.has(aktion)) ergebnis.test = true
      else if (SCRIPTWORT.has(aktion)) ergebnis.script = true
      else if (rest.length && (TESTBIN.has(basisWort(rest[offset])) || BUILDBIN.has(basisWort(rest[offset])))) {
        if (TESTBIN.has(basisWort(rest[offset]))) ergebnis.test = true
        else ergebnis.script = true
      }
      continue
    }
    if (TESTBIN.has(exe)) {
      ergebnis.test = true
      continue
    }
    if (BUILDBIN.has(exe)) {
      if (exe === 'dotnet') {
        const unter = (woerter[i + 1] ?? '').toLowerCase()
        if (unter === 'test') ergebnis.test = true
        else if (['run', 'build', 'publish', 'restore', 'pack', 'msbuild'].includes(unter)) ergebnis.script = true
      } else if (exe === 'gradlew' || exe === 'gradlew.bat' || exe === 'gradle') {
        const unter = (woerter[i + 1] ?? '').toLowerCase()
        if (unter === 'test' || unter === 'check' || unter === 'verify') ergebnis.test = true
        else if (unter === 'build' || unter === 'assemble' || unter === 'compile') ergebnis.script = true
      } else if (exe === 'make') {
        if (woerter.slice(i + 1).some((w) => TESTWORT.has(w.toLowerCase()))) ergebnis.test = true
        else ergebnis.script = true
      } else ergebnis.script = true
      continue
    }
    if (exe === 'powershell' || exe === 'powershell.exe' || exe === 'pwsh' || exe === 'pwsh.exe') {
      if (woerter.slice(i + 1).some((w) => /^-(file|f)$/i.test(w))) ergebnis.script = true
      continue
    }
    if (exe === 'go' || exe === 'cargo' || exe === 'python' || exe === 'py' || exe === 'node' || exe === 'bun' || exe === 'deno' || exe === 'bash' || exe === 'sh' || exe === 'zsh') {
      const rest = woerter.slice(i + 1).map((w) => w.toLowerCase())
      if (rest.includes('test') || rest.includes('--test') || rest.includes('pytest') || rest.includes('unittest')) ergebnis.test = true
      else if (rest.length && !rest.every((w) => w.startsWith('-'))) ergebnis.script = true
    }
  }
  return ergebnis
}

export function pruefeBefehl(befehl, freigaben = {}) {
  for (const [muster, grund] of SCHREIBVERBOT) {
    if (muster.test(befehl)) return grund
  }
  const text = normalisiere(befehl)
  for (const muster of HINTERGRUND_MUSTER) {
    if (muster.test(text)) return 'Hintergrundprozess ohne Main-Freigabe'
  }
  const art = klassifiziere(text)
  if (!freigaben.tests && art.test) {
    return 'Test ohne Main-Freigabe'
  }
  if (!freigaben.scripts && art.script) return 'Skript/Build ohne Main-Freigabe'
  if (!freigaben.scripts && !(freigaben.tests && art.test) && SKRIPT_MUSTER.some((muster) => muster.test(text))) {
    return 'Skript/Build ohne Main-Freigabe'
  }
  return null
}
