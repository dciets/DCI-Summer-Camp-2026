import { Dimensions } from "react-native";
import { Player, Block, LetterBoxes } from "./renderers";

const { width: SCREEN_WIDTH, height: SCREEN_HEIGHT } = Dimensions.get("window");

const PLAYER_WIDTH = 80;
const PLAYER_HEIGHT = 20;
const BLOCK_SIZE = 50;
const LETTER_BOX_SIZE = 45;
const LETTER_BOX_GAP = 8;

const ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// Fraction of blocks that are the "?" tile, so the server's hidden word (six "?")
// is actually collectible. Kept out of the A-Z distractor pool above so it drops
// at this controlled rate rather than ~1/27 of distractors.
const HIDDEN_LETTER = "?";
const HIDDEN_LETTER_CHANCE = 0.25;

function getRandomLetter(availableLetters: string): string {
  return availableLetters[Math.floor(Math.random() * availableLetters.length)];
}

// Pick a random uppercase letter that does NOT appear in the target word, used
// as a distractor block.
function getRandomNonWordLetter(targetWord: string): string {
  const wordLetters = new Set(targetWord.toUpperCase().split(""));
  const candidates = ALPHABET.split("").filter((c) => !wordLetters.has(c));
  // Fallback (target word covers the whole alphabet — not possible for 6-letter
  // words, but keep it safe): fall back to a letter from the word.
  if (candidates.length === 0) return getRandomLetter(targetWord);
  return candidates[Math.floor(Math.random() * candidates.length)];
}

export interface BlockEntity {
  position: { x: number; y: number };
  size: { width: number; height: number };
  color: string;
  letter: string;
  velocity: { x: number; y: number };
  renderer: typeof Block;
}

export interface GameEntities {
  player: {
    position: { x: number; y: number };
    size: { width: number; height: number };
    color: string;
    renderer: typeof Player;
  };
  letterBoxes: {
    position: { x: number; y: number };
    boxSize: number;
    letters: string[];
    renderer: typeof LetterBoxes;
  };
  [key: string]: unknown;
}

export function createEntities(): GameEntities {
  const totalBoxesWidth = 6 * LETTER_BOX_SIZE + 5 * LETTER_BOX_GAP;

  return {
    player: {
      position: {
        x: SCREEN_WIDTH / 2 - PLAYER_WIDTH / 2,
        y: SCREEN_HEIGHT - PLAYER_HEIGHT - 120,
      },
      size: { width: PLAYER_WIDTH, height: PLAYER_HEIGHT },
      color: "#4ade80",
      renderer: Player,
    },
    letterBoxes: {
      position: {
        x: SCREEN_WIDTH / 2 - totalBoxesWidth / 2,
        y: SCREEN_HEIGHT - LETTER_BOX_SIZE - 30,
      },
      boxSize: LETTER_BOX_SIZE,
      letters: [],
      renderer: LetterBoxes,
    },
  };
}

export function createBlock(letters: string): BlockEntity {
  const colors = ["#ef4444", "#3b82f6", "#eab308", "#8b5cf6", "#f97316"];
  const randomColor = colors[Math.floor(Math.random() * colors.length)];
  const randomX = Math.random() * (SCREEN_WIDTH - BLOCK_SIZE);

  // A fixed share of blocks are the hidden "?" tile; the rest split evenly between
  // distractors (a letter NOT in the target word) and real target-word letters.
  let letter: string;
  if (Math.random() < HIDDEN_LETTER_CHANCE) {
    letter = HIDDEN_LETTER;
  } else {
    letter =
      Math.random() < 0.5 ? getRandomNonWordLetter(letters) : getRandomLetter(letters);
  }

  return {
    position: { x: randomX, y: -BLOCK_SIZE },
    size: { width: BLOCK_SIZE, height: BLOCK_SIZE },
    color: randomColor,
    letter,
    velocity: { x: 0, y: 3 },
    renderer: Block,
  };
}

export const BLOCK_SIZE_EXPORT = BLOCK_SIZE;
