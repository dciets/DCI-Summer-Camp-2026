import WordleGame from "@/src/games/wordle/WordleGame";
import { fetchLevel3Word } from "@/src/services/wordle.service";

export default function Level3Screen() {
  return <WordleGame fetchWord={fetchLevel3Word} gameId="level3" />;
}
