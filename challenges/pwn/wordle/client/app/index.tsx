// app/index.tsx
import { useCallback } from "react";
import { View, Text, ImageBackground, StyleSheet } from "react-native";
import { useFocusEffect } from "expo-router";
import GameButton from "@/src/home/GameButton";
import { useTheme, type Theme } from "@/src/theme";
import { resetSslPinning } from "@/src/services/ssl";

export default function HomeScreen() {
  const theme = useTheme();
  const styles = useStyles(theme);

  useFocusEffect(
    useCallback(() => {
      resetSslPinning();
    }, []),
  );

  return (
    <ImageBackground
      source={require("@/assets/background_sky.png")}
      style={styles.container}
      resizeMode="cover"
    >
      {/* Title Banner */}
      <View style={styles.titleBanner}>
        <Text style={styles.titleText}>WORDLE</Text>
      </View>

      {/* Game Buttons */}
      <View style={styles.buttonContainer}>
        <GameButton href="/level1" title="Level 1" variant="blue" />
        <GameButton href="/level2" title="Level 2" variant="green" />
        <GameButton href="/level3" title="Level 3" variant="yellow" />
      </View>
    </ImageBackground>
  );
}

function useStyles(theme: Theme) {
  return StyleSheet.create({
    container: {
      flex: 1,
      justifyContent: "center",
      alignItems: "center",
      backgroundColor: theme.colors.background,
      padding: theme.spacing.lg,
    },
    titleBanner: {
      backgroundColor: theme.colors.primary,
      paddingVertical: theme.spacing.md,
      paddingHorizontal: theme.spacing.md,
      borderRadius: theme.borderRadius.md,
      borderWidth: 4,
      borderColor: "#B8000A",
      borderBottomWidth: 8,
      marginBottom: theme.spacing.xxl,
    },
    titleText: {
      color: theme.colors.surface,
      fontSize: theme.typography.fontSize.xxl,
      fontWeight: "900",
      letterSpacing: 3,
    },
    buttonContainer: {
      width: "100%",
      alignItems: "center",
      gap: theme.spacing.md,
    },
  });
}
