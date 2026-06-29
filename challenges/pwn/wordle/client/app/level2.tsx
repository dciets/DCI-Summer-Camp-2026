import WordleGame from "@/src/games/wordle/WordleGame";
import { fetchLevel2Word } from "@/src/services/wordle.service";

export default function Level2Screen() {
  return (
    <WordleGame
      fetchWord={fetchLevel2Word}
      gameId="level2"
      nextLevel="/level3"
    />
  );
}
