import {
  initializeSslPinning,
  isSslPinningAvailable,
  disableSslPinning,
} from "react-native-ssl-public-key-pinning";

// To get your server's public key hashes, run:
// openssl s_client -connect YOUR_DOMAIN:443 | openssl x509 -pubkey -noout | openssl pkey -pubin -outform der | openssl dgst -sha256 -binary | openssl enc -base64
//
// Or use: https://www.ssllabs.com/ssltest/

function getHostname(apiUrl: string): string {
  // Handle both "host:port" and "https://host:port" formats
  const withProtocol = apiUrl.includes("://") ? apiUrl : `https://${apiUrl}`;
  const url = new URL(withProtocol);
  return url.hostname;
}

function buildSslConfig() {
  const apiUrl = process.env.EXPO_PUBLIC_API_URL;
  const hash1 = process.env.EXPO_PUBLIC_SSL_PIN_HASH_1;
  const hash2 = process.env.EXPO_PUBLIC_SSL_PIN_HASH_2;

  if (!apiUrl || !hash1 || !hash2) {
    throw new Error(
      "Missing SSL pinning env vars: EXPO_PUBLIC_API_URL, EXPO_PUBLIC_SSL_PIN_HASH_1, EXPO_PUBLIC_SSL_PIN_HASH_2",
    );
  }

  const hostname = getHostname(apiUrl);

  return {
    [hostname]: {
      includeSubdomains: true,
      publicKeyHashes: [hash1, hash2],
    },
  };
}

let initialized = false;

export async function initSslPinning(): Promise<boolean> {
  if (initialized) return true;

  if (!isSslPinningAvailable()) {
    console.warn("SSL pinning not available (web or unsupported platform)");
    return false;
  }

  try {
    const config = buildSslConfig();
    await initializeSslPinning(config);
    initialized = true;
    return true;
  } catch (error) {
    console.error("Failed to initialize SSL pinning:", error);
    return false;
  }
}

export async function resetSslPinning(): Promise<void> {
  if (!initialized) return;

  if (!isSslPinningAvailable()) {
    return;
  }

  try {
    await disableSslPinning();
    initialized = false;
  } catch (error) {
    console.error("Failed to disable SSL pinning:", error);
  }
}
