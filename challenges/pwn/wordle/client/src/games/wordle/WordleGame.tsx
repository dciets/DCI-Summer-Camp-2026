import { useState, useRef, useEffect } from "react";
import {
  View,
  Text,
  TouchableOpacity,
  StyleSheet,
  Dimensions,
  ActivityIndicator,
} from "react-native";
import { GameEngine } from "react-native-game-engine";
import { useRouter } from "expo-router";

import { createEntities } from "./entities";
import { createSystems, resetGameState } from "./systems";
import { CanvaRenderer, type CanvaData } from "@/src/components/CanvaRenderer";
import { validateWord } from "@/src/services/wordle.service";
import { Result, LevelWordResponse, AppError } from "@/src/services/types";

const { width: SCREEN_WIDTH, height: SCREEN_HEIGHT } = Dimensions.get("window");

export const GAME_WIDTH = SCREEN_WIDTH;
export const GAME_HEIGHT = SCREEN_HEIGHT;

interface WordleGameProps {
  fetchWord: () => Promise<Result<LevelWordResponse>>;
  gameId: string;
  nextLevel?: string;
}

export default function WordleGame({
  fetchWord,
  gameId,
  nextLevel,
}: WordleGameProps) {
  const router = useRouter();
  const engineRef = useRef<GameEngine>(null);
  const [targetWord, setTargetWord] = useState<string | null>(null);
  const [hiddenWord, setHiddenWord] = useState<string | undefined>(undefined);
  const [wordToken, setWordToken] = useState<string | null>(null);
  const [loadError, setLoadError] = useState<AppError | null>(null);
  const [showFetchingOverlay, setShowFetchingOverlay] = useState(true);
  const [running, setRunning] = useState(false);
  const [showWin, setShowWin] = useState(false);
  const [showLose, setShowLose] = useState(false);
  const [collectedWord, setCollectedWord] = useState("");
  const [gameKey, setGameKey] = useState(0);
  const [fetchKey, setFetchKey] = useState(0);
  const [flagData, setFlagData] = useState<CanvaData | null>(null);
  const [flagError, setFlagError] = useState<AppError | null>(null);
  const [loadingFlag, setLoadingFlag] = useState(false);

  // Fetch target word and reset game state on mount or restart
  useEffect(() => {
    resetGameState();
    setShowFetchingOverlay(true);
    setLoadError(null);
    setRunning(false);

    async function loadWord() {
      const minDelay = new Promise((resolve) => setTimeout(resolve, 3000));
      const fetchPromise = fetchWord();

      const [result] = await Promise.all([fetchPromise, minDelay]);

      if (result.ok) {
        setTargetWord(result.data.word);
        setHiddenWord(result.data.hiddenWord);
        setWordToken(result.data.token);
        setShowFetchingOverlay(false);
        setRunning(true);
      } else {
        setLoadError(result.error);
        setShowFetchingOverlay(false);
      }
    }
    loadWord();
  }, [fetchWord, fetchKey]);

  const fetchFlag = async (word: string) => {
    if (!wordToken) {
      setFlagError({ code: "NO_TOKEN", message: "No word token available" });
      return;
    }
    setLoadingFlag(true);
    setFlagError(null);
    const result = await validateWord(gameId, word, wordToken);
    if (result.ok) {
      setFlagData(result.data);
    } else {
      setFlagError(result.error);
    }
    setLoadingFlag(false);
  };

  const handleEvent = (event: { type: string; letters?: string[] }) => {
    if (event.type === "win") {
      setRunning(false);
      setShowWin(true);
      fetchFlag(event.letters?.join("") || "");
    } else if (event.type === "game-over") {
      setRunning(false);
      setCollectedWord(event.letters?.join("") || "");
      setShowLose(true);
    }
  };

  const handleRestart = () => {
    setShowLose(false);
    setShowWin(false);
    setCollectedWord("");
    setFlagData(null);
    setFlagError(null);
    setGameKey((k) => k + 1);
    setFetchKey((k) => k + 1);
  };

  const handleDevWin = () => {
    setRunning(false);
    setShowWin(true);
    fetchFlag(targetWord || "");
  };

  if (loadError) {
    return (
      <View style={styles.loadingContainer}>
        <Text style={styles.errorTitle}>Failed to load level</Text>
        <Text style={styles.errorCode}>[{loadError.code}]</Text>
        <Text style={styles.errorText}>{loadError.message}</Text>
      </View>
    );
  }

  const systems = targetWord ? createSystems(targetWord, hiddenWord) : null;

  return (
    <View style={styles.container}>
      {systems && (
        <GameEngine
          key={gameKey}
          ref={engineRef}
          style={styles.game}
          systems={systems}
          entities={createEntities()}
          running={running}
          onEvent={handleEvent}
        />
      )}

      {showFetchingOverlay && (
        <View style={styles.overlay}>
          <View style={styles.fetchingPopup}>
            <ActivityIndicator size="large" color="#4ade80" />
            <Text style={styles.fetchingText}>Fetching secret word...</Text>
          </View>
        </View>
      )}

      {__DEV__ && running && (
        <TouchableOpacity style={styles.devWinButton} onPress={handleDevWin}>
          <Text style={styles.devWinText}>WIN</Text>
        </TouchableOpacity>
      )}

      {showWin && (
        <View style={styles.overlay}>
          <View style={styles.popup}>
            <Text style={styles.winTitle}>YOU WIN!</Text>

            <View style={styles.flagContainer}>
              {loadingFlag ? (
                <ActivityIndicator size="small" color="#4ade80" />
              ) : flagError ? (
                <View style={styles.flagErrorContainer}>
                  <Text style={styles.flagErrorCode}>[{flagError.code}]</Text>
                  <Text style={styles.flagErrorText}>{flagError.message}</Text>
                </View>
              ) : flagData ? (
                <CanvaRenderer data={flagData} scale={0.5} color="#ffffff" />
              ) : (
                <Text style={styles.winSubtitle}>{targetWord}</Text>
              )}
            </View>

            <TouchableOpacity
              style={[styles.button, styles.homeButton]}
              onPress={() => router.replace("/")}
            >
              <Text style={styles.buttonText}>Home</Text>
            </TouchableOpacity>

            {nextLevel && (
              <TouchableOpacity
                style={[styles.button, styles.nextButton]}
                onPress={() => router.replace(nextLevel)}
              >
                <Text style={styles.buttonText}>Next Level</Text>
              </TouchableOpacity>
            )}
          </View>
        </View>
      )}

      {showLose && (
        <View style={styles.overlay}>
          <View style={styles.popupLose}>
            <Text style={styles.loseTitle}>WRONG WORD</Text>
            <Text style={styles.loseSubtitle}>{collectedWord}</Text>

            <TouchableOpacity
              style={[styles.button, styles.restartButton]}
              onPress={handleRestart}
            >
              <Text style={styles.buttonText}>Restart</Text>
            </TouchableOpacity>

            <TouchableOpacity
              style={[styles.button, styles.homeButton]}
              onPress={() => router.replace("/")}
            >
              <Text style={styles.buttonText}>Home</Text>
            </TouchableOpacity>
          </View>
        </View>
      )}
    </View>
  );
}

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: "#1a1a2e",
  },
  loadingContainer: {
    flex: 1,
    backgroundColor: "#1a1a2e",
    justifyContent: "center",
    alignItems: "center",
  },
  loadingText: {
    color: "#fff",
    fontSize: 18,
    marginTop: 16,
  },
  errorTitle: {
    color: "#ef4444",
    fontSize: 24,
    fontWeight: "700",
    marginBottom: 12,
  },
  errorCode: {
    color: "#fca5a5",
    fontSize: 14,
    fontFamily: "monospace",
    marginBottom: 8,
  },
  errorText: {
    color: "#fff",
    fontSize: 16,
    textAlign: "center",
    paddingHorizontal: 20,
  },
  game: {
    flex: 1,
  },
  overlay: {
    position: "absolute",
    top: 0,
    left: 0,
    right: 0,
    bottom: 0,
    backgroundColor: "rgba(0, 0, 0, 0.7)",
    justifyContent: "center",
    alignItems: "center",
  },
  popup: {
    backgroundColor: "#2d2d44",
    borderRadius: 20,
    padding: 30,
    alignItems: "center",
    borderWidth: 4,
    borderColor: "#4ade80",
  },
  fetchingPopup: {
    backgroundColor: "#2d2d44",
    borderRadius: 20,
    padding: 30,
    alignItems: "center",
    borderWidth: 4,
    borderColor: "#3b82f6",
  },
  fetchingText: {
    color: "#fff",
    fontSize: 20,
    fontWeight: "700",
    marginTop: 16,
  },
  winTitle: {
    fontSize: 36,
    fontWeight: "900",
    color: "#4ade80",
    marginBottom: 10,
  },
  flagContainer: {
    minHeight: 50,
    justifyContent: "center",
    alignItems: "center",
    marginBottom: 20,
  },
  flagErrorContainer: {
    alignItems: "center",
    paddingHorizontal: 10,
  },
  flagErrorCode: {
    color: "#fca5a5",
    fontSize: 12,
    fontFamily: "monospace",
    marginBottom: 4,
  },
  flagErrorText: {
    color: "#ef4444",
    fontSize: 14,
    textAlign: "center",
  },
  winSubtitle: {
    fontSize: 28,
    fontWeight: "800",
    color: "#fff",
    letterSpacing: 8,
    marginBottom: 30,
  },
  button: {
    paddingVertical: 15,
    paddingHorizontal: 40,
    borderRadius: 12,
    marginVertical: 8,
    minWidth: 180,
    alignItems: "center",
    borderWidth: 3,
    borderBottomWidth: 6,
  },
  homeButton: {
    backgroundColor: "#3b82f6",
    borderColor: "#2563eb",
  },
  nextButton: {
    backgroundColor: "#4ade80",
    borderColor: "#22c55e",
  },
  restartButton: {
    backgroundColor: "#f97316",
    borderColor: "#ea580c",
  },
  buttonText: {
    color: "#fff",
    fontSize: 20,
    fontWeight: "800",
  },
  popupLose: {
    backgroundColor: "#2d2d44",
    borderRadius: 20,
    padding: 30,
    alignItems: "center",
    borderWidth: 4,
    borderColor: "#ef4444",
  },
  loseTitle: {
    fontSize: 36,
    fontWeight: "900",
    color: "#ef4444",
    marginBottom: 10,
  },
  loseSubtitle: {
    fontSize: 28,
    fontWeight: "800",
    color: "#fff",
    letterSpacing: 8,
    marginBottom: 30,
  },
  devWinButton: {
    position: "absolute",
    top: 50,
    right: 20,
    backgroundColor: "#f97316",
    paddingVertical: 8,
    paddingHorizontal: 16,
    borderRadius: 8,
    borderWidth: 2,
    borderColor: "#ea580c",
  },
  devWinText: {
    color: "#fff",
    fontSize: 14,
    fontWeight: "800",
  },
});
