import WordleGame from "@/src/games/wordle/WordleGame";
import { fetchLevel1Word } from "@/src/services/wordle.service";

export default function Level1Screen() {
  return (
    <WordleGame
      fetchWord={fetchLevel1Word}
      gameId="level1"
      nextLevel="/level2"
    />
  );
}
