function getApiBaseUrl(): string {
  // Environment variable override - useful for physical device testing or production
  if (process.env.EXPO_PUBLIC_API_URL) {
    return process.env.EXPO_PUBLIC_API_URL;
  }

  // local default
  return `http://localhost:10000`;
}

export const API_BASE = getApiBaseUrl();
