import { Link } from "expo-router";
import { Pressable, Text, StyleSheet, View } from "react-native";

interface GameButtonProps {
  href: string;
  title: string;
  variant?: "blue" | "green" | "yellow" | "orange";
}

const VARIANT_STYLES = {
  blue: { backgroundColor: "#0057A8", borderColor: "#004080" },
  green: { backgroundColor: "#00A83A", borderColor: "#008C30" },
  yellow: { backgroundColor: "#FFCD00", borderColor: "#D4A900" },
  orange: { backgroundColor: "#FF7E14", borderColor: "#D66A10" },
};

export default function GameButton({
  href,
  title,
  variant = "blue",
}: GameButtonProps): JSX.Element {
  return (
    <Link href={href} asChild>
      <Pressable>
        {({ pressed }) => (
          <View
            style={[
              styles.button,
              VARIANT_STYLES[variant],
              pressed && styles.pressed,
            ]}
          >
            <Text style={styles.buttonText}>{title}</Text>
          </View>
        )}
      </Pressable>
    </Link>
  );
}

const styles = StyleSheet.create({
  buttonContainer: {
    width: "100%",
    alignItems: "center",
    gap: 16,
  },
  button: {
    width: 240,
    paddingVertical: 18,
    paddingHorizontal: 32,
    borderRadius: 12,
    borderWidth: 4,
    borderBottomWidth: 8,
    alignItems: "center",
  },
  buttonText: {
    color: "#FFFFFF",
    fontSize: 22,
    fontWeight: "800",
    letterSpacing: 2,
  },
  pressed: {
    opacity: 0.7,
  },
});
