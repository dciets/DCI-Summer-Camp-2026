import { View, Text, StyleSheet } from "react-native";

interface BlockProps {
  position: { x: number; y: number };
  size: { width: number; height: number };
  color: string;
  letter?: string;
}

interface PositionProps {
  position: { x: number; y: number };
  size: { width: number; height: number };
  color: string;
}

interface LetterBoxesProps {
  position: { x: number; y: number };
  boxSize: number;
  letters: string[];
}

export function Block({ position, size, color, letter }: BlockProps) {
  return (
    <View
      pointerEvents="none"
      style={[
        styles.block,
        {
          left: position.x,
          top: position.y,
          width: size.width,
          height: size.height,
          backgroundColor: color,
        },
      ]}
    >
      <Text style={styles.blockLetter}>{letter}</Text>
    </View>
  );
}

export function Player({ position, size, color }: PositionProps) {
  return (
    <View
      style={[
        styles.player,
        {
          left: position.x,
          top: position.y,
          width: size.width,
          height: size.height,
          backgroundColor: color,
        },
      ]}
    />
  );
}

export function LetterBoxes({ position, boxSize, letters }: LetterBoxesProps) {
  return (
    <View style={[styles.letterBoxesContainer, { left: position.x, top: position.y }]}>
      {[0, 1, 2, 3, 4, 5].map((index) => (
        <View
          key={index}
          style={[
            styles.letterBox,
            {
              width: boxSize,
              height: boxSize,
              backgroundColor: letters[index] ? "#4ade80" : "#333",
            },
          ]}
        >
          <Text style={styles.letterBoxText}>{letters[index] || ""}</Text>
        </View>
      ))}
    </View>
  );
}

const styles = StyleSheet.create({
  block: {
    position: "absolute",
    borderWidth: 2,
    borderColor: "#000",
    justifyContent: "center",
    alignItems: "center",
  },
  blockLetter: {
    color: "#fff",
    fontSize: 24,
    fontWeight: "900",
  },
  player: {
    position: "absolute",
    borderWidth: 2,
    borderColor: "#000",
    borderRadius: 4,
  },
  letterBoxesContainer: {
    position: "absolute",
    flexDirection: "row",
    gap: 8,
  },
  letterBox: {
    borderWidth: 3,
    borderColor: "#555",
    borderRadius: 4,
    justifyContent: "center",
    alignItems: "center",
  },
  letterBoxText: {
    color: "#fff",
    fontSize: 28,
    fontWeight: "900",
  },
});
