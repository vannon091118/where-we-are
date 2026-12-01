// Muster fuer NVIDIA-Tokens. Zusammengesetzt, damit die Zeichenkette selbst nicht im Baum steht.
const PRAEFIX = ['nvap', 'i-'].join('')

export const TOKEN_MUSTER = new RegExp(`${PRAEFIX}[A-Za-z0-9_-]{20,}`, 'g')
export const TOKEN_TEST = new RegExp(`${PRAEFIX}[A-Za-z0-9_-]{20,}`)
