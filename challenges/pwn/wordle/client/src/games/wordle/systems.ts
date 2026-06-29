import { Dimensions } from "react-native";
import { createBlock, type GameEntities, type BlockEntity } from "./entities";

const { width: SCREEN_WIDTH, height: SCREEN_HEIGHT } = Dimensions.get("window");

interface Touch {
  id: string;
  type: string;
  event: {
    pageX: number;
    pageY: number;
  };
}

interface SystemArgs {
  touches: Touch[];
  time: { delta: number };
  dispatch: (event: { type: string; [key: string]: unknown }) => void;
}

let blockId = 0;
let lastSpawnTime = 0;
const SPAWN_INTERVAL = 600; // ms between spawns
const MAX_LETTERS = 6;

export function resetGameState() {
  blockId = 0;
  lastSpawnTime = 0;
}

// Move player based on touch position
function TouchSystem(entities: GameEntities, { touches }: SystemArgs) {
  const player = entities.player;

  touches
    .filter((t) => t.type === "move" || t.type === "start")
    .forEach((t) => {
      const touchX = t.event.pageX;
      // Move player to follow touch, centered on touch
      player.position.x = Math.max(
        0,
        Math.min(
          touchX - player.size.width / 2,
          SCREEN_WIDTH - player.size.width,
        ),
      );
    });

  return entities;
}

// Move blocks downward
function PhysicsSystem(entities: GameEntities, { time }: SystemArgs) {
  const delta = time.delta;

  Object.keys(entities).forEach((key) => {
    if (key === "player" || key === "letterBoxes") return;

    const entity = entities[key] as BlockEntity;
    if (entity.velocity) {
      entity.position.y += entity.velocity.y * (delta / 16);
    }
  });

  return entities;
}

// Spawn new blocks periodically
function SpawnSystem(targetWord: string) {
  return function SpawnSystem(entities: GameEntities, { time }: SystemArgs) {
    // Don't spawn if game is complete
    if (entities.letterBoxes.letters.length >= MAX_LETTERS) {
      return entities;
    }

    lastSpawnTime += time.delta;

    if (lastSpawnTime >= SPAWN_INTERVAL) {
      lastSpawnTime = 0;
      const id = `block_${blockId++}`;
      entities[id] = createBlock(targetWord);
    }

    return entities;
  };
}

// Check collisions and remove off-screen blocks
function createCollisionSystem(targetWord: string, hiddenWord?: string) {
  return function CollisionSystem(
    entities: GameEntities,
    { dispatch }: SystemArgs,
  ) {
    const player = entities.player;
    const letterBoxes = entities.letterBoxes;
    const toRemove: string[] = [];

    Object.keys(entities).forEach((key) => {
      if (key === "player" || key === "letterBoxes") return;

      const block = entities[key] as BlockEntity;

      // Check if block is off screen (missed)
      if (block.position.y > SCREEN_HEIGHT) {
        toRemove.push(key);
      }

      // Check collision with player (caught)
      if (
        block.position.x < player.position.x + player.size.width &&
        block.position.x + block.size.width > player.position.x &&
        block.position.y < player.position.y + player.size.height &&
        block.position.y + block.size.height > player.position.y
      ) {
        toRemove.push(key);

        // Add letter to boxes if there's room
        if (letterBoxes.letters.length < MAX_LETTERS) {
          letterBoxes.letters = [...letterBoxes.letters, block.letter];

          // Check if game is complete
          if (letterBoxes.letters.length >= MAX_LETTERS) {
            const word = letterBoxes.letters.join("");
            // The hidden word counts as a win too: the server returns a clue
            // (instead of the flag) when the client submits it.
            if (word === targetWord || (hiddenWord && word === hiddenWord)) {
              dispatch({ type: "win", letters: letterBoxes.letters });
            } else {
              dispatch({ type: "game-over", letters: letterBoxes.letters });
            }
          }
        }
      }
    });

    // Remove collected/missed blocks
    toRemove.forEach((key) => {
      delete entities[key];
    });

    return entities;
  };
}

export function createSystems(targetWord: string, hiddenWord?: string) {
  return [
    TouchSystem,
    PhysicsSystem,
    SpawnSystem(targetWord),
    createCollisionSystem(targetWord, hiddenWord),
  ];
}
