using System;
using System.IdentityModel.Tokens.Jwt;
using System.Security.Claims;
using Microsoft.IdentityModel.Tokens;

namespace WhackServer
{
    /// <summary>
    /// Stateless, tamper-proof session handle, encoded as a standard JWT (HS256).
    ///
    /// The server hands the client a token at /session and gets it back at
    /// /submit. Rather than keep server-side session state, the token *is* the
    /// state: it carries the game seed (a claim), a random nonce (<c>jti</c>),
    /// and an expiry (<c>exp</c>), all signed with a server-only HMAC key.
    ///
    /// Note: a JWT is *signed, not encrypted*. The seed is readable by anyone
    /// holding the token — which is fine and necessary, because the client needs
    /// the seed to run the engine. What the signature guarantees is that the
    /// client cannot forge a token for a seed of its choosing, nor extend the
    /// expiry: any tampering invalidates the MAC.
    /// </summary>
    public static class SessionToken
    {
        private const string SeedClaim = "seed";

        private static readonly JwtSecurityTokenHandler Handler = new JwtSecurityTokenHandler();

        public static string Issue(ulong seed, DateTime expiresUtc, byte[] key)
        {
            var creds = new SigningCredentials(
                new SymmetricSecurityKey(key), SecurityAlgorithms.HmacSha256);

            var token = new JwtSecurityToken(
                claims: new[]
                {
                    new Claim(SeedClaim, seed.ToString()),
                    new Claim(JwtRegisteredClaimNames.Jti, Guid.NewGuid().ToString("N")),
                },
                expires: expiresUtc,
                signingCredentials: creds);

            return Handler.WriteToken(token);
        }

        /// <summary>
        /// Validate the token's signature and expiry and recover the seed.
        /// Returns false (and seed = 0) on any tampering, malformed input, or
        /// expiry. The handler enforces the HS256 algorithm (no "alg: none"
        /// downgrade) and the lifetime with zero clock skew.
        /// </summary>
        public static bool TryValidate(string token, byte[] key, out ulong seed)
        {
            seed = 0;
            if (string.IsNullOrEmpty(token))
            {
                return false;
            }

            var parameters = new TokenValidationParameters
            {
                ValidateIssuer = false,
                ValidateAudience = false,
                ValidateLifetime = true,
                ClockSkew = TimeSpan.Zero,
                ValidateIssuerSigningKey = true,
                IssuerSigningKey = new SymmetricSecurityKey(key),
                ValidAlgorithms = new[] { SecurityAlgorithms.HmacSha256 },
            };

            try
            {
                ClaimsPrincipal principal = Handler.ValidateToken(token, parameters, out _);
                string? seedValue = principal.FindFirst(SeedClaim)?.Value;
                return seedValue != null && ulong.TryParse(seedValue, out seed);
            }
            catch
            {
                return false;
            }
        }
    }
}
