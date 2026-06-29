'use server'

import { createCipheriv, createDecipheriv, createHash } from 'node:crypto'

const KEY = createHash('sha256').update('super_mot_de_passe_secret_et_beaucoup_trop_long_pour_deviner').digest()

const TEXT_TO_MORSE = {
  'A': '--.', 'B': '.-.', 'C': '..', 'D': '.---', 'E': '-...', 'F': '--..',
  'G': '.-', 'H': '-.-', 'I': '..-.', 'J': '....', 'K': '.--', 'L': '-.',
  'M': '---', 'N': '.--.', 'O': '.', 'P': '-.-.', 'Q': '...-', 'R': '--.-',
  'S': '-', 'T': '...', 'U': '-.--', 'V': '.-..', 'W': '..-', 'X': '--',
  'Y': '-..', 'Z': '-..-',
  '0': '.----', '1': '..---', '2': '...--', '3': '....-', '4': '.....',
  '5': '-----', '6': '--...', '7': '---..', '8': '----.', '9': '-....',
  'a': '..---.', 'b': '..----', 'c': '.-....', 'd': '.-...-', 'e': '.-..-.',
  'f': '.-..--', 'g': '.-.-..', 'h': '.-.--.', 'i': '.-.---', 'j': '.--...',
  'k': '.--..-', 'l': '.--.-.', 'm': '.--.--', 'n': '......', 'o': '.....-',
  'p': '....-.', 'q': '....--', 'r': '...-..', 's': '...-.-', 't': '...--.',
  'u': '...---', 'v': '..-...', 'w': '..-..-', 'x': '..-.-.', 'y': '..-.--',
  'z': '..--.-',
  '-': '.---..', '_': '.---.-',
}

const MORSE_TO_TEXT = Object.fromEntries(Object.entries(TEXT_TO_MORSE).map(([k, v]) => [v, k]))

function enmorse(text) {
  return [...text].map(c => TEXT_TO_MORSE[c] || '').filter(Boolean).join(' ')
}

function demorse(morse) {
  return morse.split(' ').map(m => MORSE_TO_TEXT[m] || '').filter(Boolean).join('')
}

function encrypt(text) {
  const iv = crypto.getRandomValues(Buffer.alloc(16));
  const cipher = createCipheriv('aes-256-cbc', KEY, iv)
  return Buffer.concat([cipher.update(text, 'utf8'), cipher.final(), iv])
    .toString('base64url')
}

function decrypt(enc) {
  const data = Buffer.from(enc, 'base64url')
  const iv = data.subarray(-16);
  const cipher = createDecipheriv('aes-256-cbc', KEY, iv)
  return Buffer.concat([cipher.update(data.subarray(0, -16)), cipher.final()])
    .toString('utf8')
}

export async function encodeMessage(data) {
  return enmorse(encrypt(data))
}

/*
export async function decodeMessage(data) {
  return decrypt(demorse(data))
}
*/