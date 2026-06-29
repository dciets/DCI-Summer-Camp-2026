using System.Security.Cryptography;
using System.Text;
using System.Text.Json.Serialization;
using WhackEngine;
using WhackServer;

var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

// ---------------------------------------------------------------------------
// Configuration (appsettings.json / environment).
//   Security:HmacKey   - server-only secret for signing session tokens.
//   Security:SessionTtlSeconds - how long a session is valid to submit.
//   Flag               - the CTF flag, released only on a passing score.
//   Game:*             - GameConfig fields (difficulty / threshold).
// ---------------------------------------------------------------------------
var cfg = app.Configuration;

// HS256 requires a key of at least 256 bits (32 bytes); the dev fallback is
// padded to satisfy that. Always override Security:HmacKey in production.
byte[] hmacKey = Encoding.UTF8.GetBytes(
    cfg["Security:HmacKey"] ?? "CHANGE-ME-dev-only-insecure-hmac-key-min-32-bytes");
int sessionTtlSeconds = cfg.GetValue("Security:SessionTtlSeconds", 600);
string flag = cfg["Flag"] ?? "flag{dev_placeholder_set_a_real_flag}";

GameConfig BuildGameConfig()
{
    // Start from engine defaults, override only what's present in config so the
    // author can retune difficulty without touching code.
    var g = new GameConfig();
    var s = cfg.GetSection("Game");
    g.Columns        = s.GetValue("Columns", g.Columns);
    g.Rows           = s.GetValue("Rows", g.Rows);
    g.MoleCount      = s.GetValue("MoleCount", g.MoleCount);
    g.SpawnIntervalMs= s.GetValue("SpawnIntervalMs", g.SpawnIntervalMs);
    g.StartLifeMs    = s.GetValue("StartLifeMs", g.StartLifeMs);
    g.DecayPerMoleMs = s.GetValue("DecayPerMoleMs", g.DecayPerMoleMs);
    g.MinLifeMs      = s.GetValue("MinLifeMs", g.MinLifeMs);
    g.PointsPerHit   = s.GetValue("PointsPerHit", g.PointsPerHit);
    g.MissPenaltyPoints = s.GetValue("MissPenaltyPoints", g.MissPenaltyPoints);
    g.ScoreThreshold = s.GetValue("ScoreThreshold", g.ScoreThreshold);
    return g;
}

const int MaxInputs = 100_000; // generous upper bound; guards against payload abuse

// ---------------------------------------------------------------------------
// POST /session  -> issue a fresh seed + signed session token + difficulty.
// The seed is returned as a string so JS-based clients keep full 64-bit range.
// ---------------------------------------------------------------------------
app.MapPost("/session", () =>
{
    Span<byte> seedBytes = stackalloc byte[8];
    RandomNumberGenerator.Fill(seedBytes);
    ulong seed = 0;
    foreach (byte b in seedBytes) seed = (seed << 8) | b;

    DateTime expiresUtc = DateTime.UtcNow.AddSeconds(sessionTtlSeconds);
    string token = SessionToken.Issue(seed, expiresUtc, hmacKey);

    var game = BuildGameConfig();
    return Results.Ok(new SessionResponse
    {
        SessionToken = token,
        Seed = seed.ToString(),
        DurationMs = game.RoundDurationMs,
        Config = GameConfigDto.From(game),
    });
});

// ---------------------------------------------------------------------------
// POST /submit  -> authoritative validation. The server re-runs the SAME engine
// over the submitted inputs; the client's own score is never trusted. The flag
// is released only when the recomputed score meets the threshold.
// ---------------------------------------------------------------------------
app.MapPost("/submit", (SubmitRequest req) =>
{
    if (req is null || string.IsNullOrEmpty(req.SessionToken))
    {
        return Results.BadRequest(new { error = "missing sessionToken" });
    }

    if (!SessionToken.TryValidate(req.SessionToken, hmacKey, out ulong seed))
    {
        return Results.BadRequest(new { error = "invalid or expired session" });
    }

    var inputs = new List<InputEvent>();
    if (req.Inputs is not null)
    {
        if (req.Inputs.Count > MaxInputs)
        {
            return Results.BadRequest(new { error = "too many inputs" });
        }
        foreach (var i in req.Inputs)
        {
            inputs.Add(new InputEvent(i.TimeMs, i.Cell));
        }
    }

    var game = BuildGameConfig();
    GameResult result = GameSimulator.Simulate(seed, game, inputs);
    bool passed = result.Score >= game.ScoreThreshold;

    return Results.Ok(new SubmitResponse
    {
        Score = result.Score,
        Hits = result.Hits,
        Misses = result.Misses,
        Threshold = game.ScoreThreshold,
        Passed = passed,
        Flag = passed ? flag : null,
    });
});

app.MapGet("/", () => Results.Text("whack-a-mole CTF server: POST /session then POST /submit"));

app.Run();

// ---------------------------------------------------------------------------
// DTOs. System.Text.Json source-gen friendly POCOs.
// ---------------------------------------------------------------------------
public sealed class SessionResponse
{
    [JsonPropertyName("sessionToken")] public string SessionToken { get; set; } = "";
    [JsonPropertyName("seed")] public string Seed { get; set; } = "";
    [JsonPropertyName("durationMs")] public int DurationMs { get; set; }
    [JsonPropertyName("config")] public GameConfigDto Config { get; set; } = new();
}

public sealed class GameConfigDto
{
    [JsonPropertyName("columns")] public int Columns { get; set; }
    [JsonPropertyName("rows")] public int Rows { get; set; }
    [JsonPropertyName("moleCount")] public int MoleCount { get; set; }
    [JsonPropertyName("spawnIntervalMs")] public int SpawnIntervalMs { get; set; }
    [JsonPropertyName("startLifeMs")] public int StartLifeMs { get; set; }
    [JsonPropertyName("decayPerMoleMs")] public int DecayPerMoleMs { get; set; }
    [JsonPropertyName("minLifeMs")] public int MinLifeMs { get; set; }
    [JsonPropertyName("pointsPerHit")] public int PointsPerHit { get; set; }
    [JsonPropertyName("missPenaltyPoints")] public int MissPenaltyPoints { get; set; }
    // ScoreThreshold is deliberately NOT part of the session payload so the
    // game UI doesn't advertise the bar up front. It is echoed back by /submit
    // as progress feedback ("score X, need Y").

    public static GameConfigDto From(GameConfig g) => new()
    {
        Columns = g.Columns,
        Rows = g.Rows,
        MoleCount = g.MoleCount,
        SpawnIntervalMs = g.SpawnIntervalMs,
        StartLifeMs = g.StartLifeMs,
        DecayPerMoleMs = g.DecayPerMoleMs,
        MinLifeMs = g.MinLifeMs,
        PointsPerHit = g.PointsPerHit,
        MissPenaltyPoints = g.MissPenaltyPoints,
    };
}

public sealed class SubmitRequest
{
    [JsonPropertyName("sessionToken")] public string SessionToken { get; set; } = "";
    [JsonPropertyName("inputs")] public List<InputDto>? Inputs { get; set; }
}

public sealed class InputDto
{
    [JsonPropertyName("timeMs")] public int TimeMs { get; set; }
    [JsonPropertyName("cell")] public int Cell { get; set; }
}

public sealed class SubmitResponse
{
    [JsonPropertyName("score")] public int Score { get; set; }
    [JsonPropertyName("hits")] public int Hits { get; set; }
    [JsonPropertyName("misses")] public int Misses { get; set; }
    [JsonPropertyName("threshold")] public int Threshold { get; set; }
    [JsonPropertyName("passed")] public bool Passed { get; set; }
    [JsonPropertyName("flag")] public string? Flag { get; set; }
}
