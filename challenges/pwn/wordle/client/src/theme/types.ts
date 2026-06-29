export interface ColorTokens {
  // Brand
  primary: string;
  accent: string;

  // Backgrounds
  background: string;
  surface: string;
  surfaceHover: string;

  // Text
  text: string;
  textSecondary: string;
  textDisabled: string;

  // Borders
  border: string;
  borderFocused: string;

  // Semantic
  success: string;
  warning: string;
  error: string;
  info: string;
}

export interface SpacingTokens {
  xs: number;
  sm: number;
  md: number;
  lg: number;
  xl: number;
  xxl: number;
}

export interface FontFamilyTokens {
  regular: string;
  medium: string;
  bold: string;
}

export interface FontSizeTokens {
  xs: number;
  sm: number;
  md: number;
  lg: number;
  xl: number;
  xxl: number;
}

export interface LineHeightTokens {
  tight: number;
  normal: number;
  relaxed: number;
}

export interface TypographyTokens {
  fontFamily: FontFamilyTokens;
  fontSize: FontSizeTokens;
  lineHeight: LineHeightTokens;
}

export interface BorderRadiusTokens {
  none: number;
  sm: number;
  md: number;
  lg: number;
  full: number;
}

export interface ShadowValue {
  shadowColor: string;
  shadowOffset: { width: number; height: number };
  shadowOpacity: number;
  shadowRadius: number;
  elevation: number;
}

export interface ShadowTokens {
  sm: ShadowValue;
  md: ShadowValue;
  lg: ShadowValue;
}

export interface Theme {
  colors: ColorTokens;
  spacing: SpacingTokens;
  typography: TypographyTokens;
  borderRadius: BorderRadiusTokens;
  shadows: ShadowTokens;
}
