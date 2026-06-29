namespace WhackEngine
{
    /// <summary>
    /// Outcome of replaying a set of inputs against a schedule. Computed by
    /// <see cref="GameSimulator"/>. The server compares <see cref="Score"/>
    /// against <see cref="GameConfig.ScoreThreshold"/> to decide whether to
    /// release the flag.
    /// </summary>
    public struct GameResult
    {
        /// <summary>Total points (PointsPerHit * Hits).</summary>
        public int Score;

        /// <summary>Number of distinct moles successfully hit.</summary>
        public int Hits;

        /// <summary>Number of inputs that did not register a hit (wrong cell / no live mole / duplicate).</summary>
        public int Misses;
    }
}
