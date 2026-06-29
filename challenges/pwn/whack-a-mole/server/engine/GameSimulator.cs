using System.Collections.Generic;

namespace WhackEngine
{
    /// <summary>
    /// Replays a list of inputs against the schedule and scores them. This is
    /// the single source of truth for "what did the player achieve": the client
    /// uses it for a local preview score, and the server uses it as the
    /// authoritative check before releasing the flag. Identical inputs + seed +
    /// config always yield the same <see cref="GameResult"/>.
    /// </summary>
    public static class GameSimulator
    {
        public static GameResult Simulate(ulong seed, GameConfig config, IReadOnlyList<InputEvent> inputs)
        {
            return Simulate(MoleSchedule.Build(seed, config), config, inputs);
        }

        /// <summary>
        /// Overload taking a prebuilt schedule (used by callers that already
        /// have it, e.g. the client preview).
        /// </summary>
        public static GameResult Simulate(IReadOnlyList<MoleSpawn> schedule, GameConfig config, IReadOnlyList<InputEvent> inputs)
        {
            var result = new GameResult();
            if (inputs == null)
            {
                return result;
            }

            // Tracks which moles have already been claimed so a single mole
            // can't be scored twice by spamming taps in its window.
            var claimed = new HashSet<int>();

            foreach (var input in inputs)
            {
                int matchedIndex = -1;
                int bestExpiry = int.MaxValue;

                // Find the most-urgent (earliest-expiring) unclaimed mole that
                // is alive at this cell and time. Walking the full schedule is
                // O(moles) per input; moles-per-round is tiny so this stays cheap
                // and, more importantly, deterministic.
                for (int i = 0; i < schedule.Count; i++)
                {
                    MoleSpawn mole = schedule[i];
                    if (mole.Cell != input.Cell)
                    {
                        continue;
                    }
                    if (!mole.IsAliveAt(input.TimeMs))
                    {
                        continue;
                    }
                    if (claimed.Contains(mole.Index))
                    {
                        continue;
                    }
                    if (mole.ExpiryMs < bestExpiry)
                    {
                        bestExpiry = mole.ExpiryMs;
                        matchedIndex = mole.Index;
                    }
                }

                if (matchedIndex >= 0)
                {
                    claimed.Add(matchedIndex);
                    result.Hits++;
                }
                else
                {
                    result.Misses++;
                }
            }

            // Net score: hits earn points, wasted taps cost points (anti-spam).
            // Floored at 0 so a spray of misses can't drive the score negative.
            int net = result.Hits * config.PointsPerHit - result.Misses * config.MissPenaltyPoints;
            result.Score = net > 0 ? net : 0;
            return result;
        }
    }
}
