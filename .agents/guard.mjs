// Gemeinsamer Schreibschutz: eine Denylist, keine Sandbox.
export const SCHREIBVERBOT = [
  [/\.cloud-attachments/i, 'geschuetzte Datei'],
  [/\.env(?!\.example)\b/i, 'geschuetzte Datei'],
  [/(^|[;&|])\s*env\b/i, 'Umgebungsabfrage'],
  [/\bprintenv\b/i, 'Umgebungsabfrage'],
  [/^\s*set\s*$/i, 'Umgebungsabfrage'],
  [/\$(AGENT_KEYS|AGENT_KEYS_FILE|NVIDIA_API_KEY|NVIDIA_NIM_API_KEY)\b/, 'Umgebungsabfrage'],
  [/\bprocess\.env\b/, 'Umgebungsabfrage'],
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
  [/\b(cmd|powershell|pwsh)\b[^;&|]*\s(\/c|-c|-command)\b/i, 'Programmtext statt Datei (cmd/powershell)'],
  [/\b(node|bun)\s+(-e|--eval)\b/i, 'Programmtext statt Datei (node -e)'],
  [/\b(perl|ruby)\s+-e\b/i, 'Programmtext statt Datei'],
]

export function pruefeBefehl(befehl) {
  for (const [muster, grund] of SCHREIBVERBOT) {
    if (muster.test(befehl)) return grund
  }
  return null
}
