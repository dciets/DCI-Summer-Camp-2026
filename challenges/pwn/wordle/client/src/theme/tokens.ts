import type { Theme } from "./types";

export const theme: Theme = {
  colors: {
    // Brand (Mario Party inspired - bright and playful)
    primary: "#E52521", // Mario red
    accent: "#FBD000", // Star/coin yellow

    // Backgrounds (light and cheerful)
    background: "#a2d1fd", // Light sky blue
    surface: "#FFFFFF", // Clean white
    surfaceHover: "#FFF5E6", // Warm cream on hover

    // Text (dark for readability)
    text: "#2D3436", // Soft black
    textSecondary: "#636E72", // Medium gray
    textDisabled: "#B2BEC3", // Light gray

    // Borders
    border: "#DFE6E9", // Soft gray border
    borderFocused: "#049CD8", // Mario blue

    // Semantic (bright and fun)
    success: "#00A651", // Luigi green
    warning: "#F5A623", // Warm orange
    error: "#E52521", // Mario red
    info: "#049CD8", // Mario blue
  },

  spacing: {
    xs: 4,
    sm: 8,
    md: 16,
    lg: 24,
    xl: 32,
    xxl: 48,
  },

  typography: {
    fontFamily: {
      regular: "System",
      medium: "System",
      bold: "System",
    },
    fontSize: {
      xs: 12,
      sm: 14,
      md: 16,
      lg: 20,
      xl: 28,
      xxl: 36,
    },
    lineHeight: {
      tight: 1.2,
      normal: 1.4,
      relaxed: 1.6,
    },
  },

  borderRadius: {
    none: 0,
    sm: 8,
    md: 16,
    lg: 24,
    full: 9999,
  },

  shadows: {
    sm: {
      shadowColor: "#2D3436",
      shadowOffset: { width: 0, height: 2 },
      shadowOpacity: 0.1,
      shadowRadius: 4,
      elevation: 2,
    },
    md: {
      shadowColor: "#2D3436",
      shadowOffset: { width: 0, height: 4 },
      shadowOpacity: 0.15,
      shadowRadius: 8,
      elevation: 4,
    },
    lg: {
      shadowColor: "#2D3436",
      shadowOffset: { width: 0, height: 6 },
      shadowOpacity: 0.2,
      shadowRadius: 12,
      elevation: 8,
    },
  },
};
