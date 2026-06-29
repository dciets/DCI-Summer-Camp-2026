namespace WhackEngine
{
    /// <summary>
    /// Tunable game parameters. The server is the source of truth for these and
    /// sends them to the client alongside the session seed, so author-side
    /// difficulty tweaks never require a new client build.
    ///
    /// Every field is an integer — the life-duration curve, timing and scoring
    /// are computed with integer math only, guaranteeing identical results on
    /// the IL2CPP client and the CLR server.
    /// </summary>
    public sealed class GameConfig
    {
        /// <summary>Grid columns. Cells are numbered row-major: cell = row * Columns + col.</summary>
        public int Columns = 3;

        /// <summary>Grid rows.</summary>
        public int Rows = 3;

        /// <summary>Total number of moles spawned in a round.</summary>
        public int MoleCount = 60;

        /// <summary>Milliseconds between consecutive mole spawns.</summary>
        public int SpawnIntervalMs = 600;

        /// <summary>Life duration of the very first mole, in ms (starts forgiving).</summary>
        public int StartLifeMs = 3000;

        /// <summary>
        /// Life duration is reduced by this many ms for each subsequent mole.
        /// With the defaults the life crosses ~100ms (the floor of fast human
        /// reaction) around mole #49 and bottoms out at <see cref="MinLifeMs"/>,
        /// so the tail of the round is unplayable even for a quick human.
        /// </summary>
        public int DecayPerMoleMs = 60;

        /// <summary>
        /// Floor for life duration, in ms. Kept below ~100ms (the fastest
        /// plausible human reaction) so the tail moles cannot be hit by hand.
        /// </summary>
        public int MinLifeMs = 50;

        /// <summary>Points awarded per successful hit.</summary>
        public int PointsPerHit = 1;

        /// <summary>
        /// Points subtracted per wasted tap (a tap that hits no fresh mole).
        /// This is the anti-spam rule: blindly tapping every cell to blanket the
        /// board racks up far more misses than hits, so the net score collapses.
        /// To clear <see cref="ScoreThreshold"/> a player can afford only a few
        /// stray taps, which means actually aiming at the right cell — and the
        /// cells are seed-derived, so that requires reading the schedule out of
        /// the client (the intended Frida solve). Final score is floored at 0.
        /// </summary>
        public int MissPenaltyPoints = 1;

        /// <summary>
        /// Minimum score the server requires before releasing the flag. Set
        /// above what the playable (life &gt; reaction time) prefix can yield,
        /// so the flag is only reachable by hitting moles in the sub-human tail.
        /// </summary>
        public int ScoreThreshold = 55;

        /// <summary>Total number of grid cells.</summary>
        public int CellCount => Columns * Rows;

        /// <summary>Wall-clock length of a round, in ms.</summary>
        public int RoundDurationMs => MoleCount * SpawnIntervalMs;

        public GameConfig Clone()
        {
            return new GameConfig
            {
                Columns = Columns,
                Rows = Rows,
                MoleCount = MoleCount,
                SpawnIntervalMs = SpawnIntervalMs,
                StartLifeMs = StartLifeMs,
                DecayPerMoleMs = DecayPerMoleMs,
                MinLifeMs = MinLifeMs,
                PointsPerHit = PointsPerHit,
                MissPenaltyPoints = MissPenaltyPoints,
                ScoreThreshold = ScoreThreshold,
            };
        }
    }
}
