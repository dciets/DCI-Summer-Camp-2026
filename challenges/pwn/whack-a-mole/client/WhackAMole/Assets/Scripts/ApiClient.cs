using System;
using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Networking;

namespace WhackClient
{
    /// <summary>
    /// Thin wrapper over the two server endpoints. Uses UnityWebRequest so it
    /// works under IL2CPP on Android. All payloads are JSON via Unity's
    /// JsonUtility (no third-party deps).
    /// </summary>
    public sealed class ApiClient
    {
        private readonly string _baseUrl;

        public ApiClient(string baseUrl)
        {
            _baseUrl = baseUrl.TrimEnd('/');
        }

        public IEnumerator GetSession(Action<SessionResponse> onOk, Action<string> onError)
        {
            using var req = new UnityWebRequest($"{_baseUrl}/session", "POST")
            {
                downloadHandler = new DownloadHandlerBuffer(),
            };
            yield return req.SendWebRequest();

            if (req.result != UnityWebRequest.Result.Success)
            {
                onError?.Invoke(req.error);
                yield break;
            }

            SessionResponse parsed;
            try
            {
                parsed = JsonUtility.FromJson<SessionResponse>(req.downloadHandler.text);
            }
            catch (Exception e)
            {
                onError?.Invoke("parse error: " + e.Message);
                yield break;
            }
            onOk?.Invoke(parsed);
        }

        public IEnumerator Submit(string sessionToken, List<InputDto> inputs,
            Action<SubmitResponse> onOk, Action<string> onError)
        {
            var payload = new SubmitRequest { sessionToken = sessionToken, inputs = inputs.ToArray() };
            string json = JsonUtility.ToJson(payload);
            byte[] bytes = System.Text.Encoding.UTF8.GetBytes(json);

            using var req = new UnityWebRequest($"{_baseUrl}/submit", "POST")
            {
                uploadHandler = new UploadHandlerRaw(bytes),
                downloadHandler = new DownloadHandlerBuffer(),
            };
            req.SetRequestHeader("Content-Type", "application/json");
            yield return req.SendWebRequest();

            if (req.result != UnityWebRequest.Result.Success)
            {
                onError?.Invoke(req.error + " | " + req.downloadHandler.text);
                yield break;
            }

            SubmitResponse parsed;
            try
            {
                parsed = JsonUtility.FromJson<SubmitResponse>(req.downloadHandler.text);
            }
            catch (Exception e)
            {
                onError?.Invoke("parse error: " + e.Message);
                yield break;
            }
            onOk?.Invoke(parsed);
        }
    }

    // --- Wire DTOs (JsonUtility requires plain serializable fields) ----------

    [Serializable]
    public sealed class SessionResponse
    {
        public string sessionToken;
        public string seed;       // 64-bit, carried as string
        public int durationMs;
        public ConfigDto config;
    }

    [Serializable]
    public sealed class ConfigDto
    {
        public int columns;
        public int rows;
        public int moleCount;
        public int spawnIntervalMs;
        public int startLifeMs;
        public int decayPerMoleMs;
        public int minLifeMs;
        public int pointsPerHit;
        public int missPenaltyPoints;
    }

    [Serializable]
    public sealed class InputDto
    {
        public int timeMs;
        public int cell;
    }

    [Serializable]
    public sealed class SubmitRequest
    {
        public string sessionToken;
        public InputDto[] inputs;
    }

    [Serializable]
    public sealed class SubmitResponse
    {
        public int score;
        public int hits;
        public int misses;
        public int threshold;
        public bool passed;
        public string flag;
    }
}
