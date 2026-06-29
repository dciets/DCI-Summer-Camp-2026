import { createContext, type ReactNode } from "react";

import type { Theme } from "./types";
import { theme as defaultTheme } from "./tokens";

export const ThemeContext = createContext<Theme | null>(null);

interface ThemeProviderProps {
  children: ReactNode;
  theme?: Theme;
}

export function ThemeProvider({
  children,
  theme = defaultTheme,
}: ThemeProviderProps): ReactNode {
  return (
    <ThemeContext.Provider value={theme}>{children}</ThemeContext.Provider>
  );
}
