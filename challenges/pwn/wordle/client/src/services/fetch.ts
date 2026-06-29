import { Result } from "./types";

interface FetchOptions extends RequestInit {
  /**
   * Description of the request type shown in error messages.
   * Examples: "HTTP cleartext request", "HTTPS with SSL pinning"
   * This helps users understand why a request failed (e.g., cleartext blocked, SSL pin mismatch)
   */
  requestDescription?: string;
}

export async function fetchApi<T>(
  url: string,
  options?: FetchOptions,
): Promise<Result<T>> {
  const { requestDescription, ...fetchOptions } = options || {};

  try {
    const response = await fetch(url, fetchOptions);
    if (!response.ok) {
      let serverMessage = "";
      try {
        const data = await response.json();
        if (data && typeof data.error === "string") {
          serverMessage = ` - ${data.error}`;
        }
      } catch {
        // Response body wasn't JSON, ignore
      }
      const message = requestDescription
        ? `${requestDescription} failed: HTTP ${response.status}${serverMessage}`
        : `HTTP ${response.status}${serverMessage}`;
      return {
        ok: false,
        error: { code: "FETCH_ERROR", message },
      };
    }
    const data = await response.json();
    return { ok: true, data };
  } catch (error) {
    const rawMessage = error instanceof Error ? error.message : "Unknown error";
    const message = requestDescription
      ? `${requestDescription} failed: ${rawMessage}`
      : rawMessage;
    return {
      ok: false,
      error: {
        code: "NETWORK_ERROR",
        message,
      },
    };
  }
}
