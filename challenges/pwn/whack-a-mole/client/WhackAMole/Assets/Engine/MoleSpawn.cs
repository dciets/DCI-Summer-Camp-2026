namespace WhackEngine
{
    /// <summary>
    /// One scheduled mole. Produced deterministically by <see cref="MoleSchedule"/>
    /// from (seed, config); the client renders these and the server replays them
    /// to validate inputs. A mole is "alive" for the half-open window
    /// [SpawnMs, SpawnMs + LifeMs).
    /// </summary>
    public struct MoleSpawn
    {
        /// <summary>0-based index in spawn order.</summary>
        public int Index;

        /// <summary>Spawn time from round start, in ms.</summary>
        public int SpawnMs;

        /// <summary>Grid cell index (row-major): row * Columns + col.</summary>
        public int Cell;

        /// <summary>How long the mole stays up, in ms.</summary>
        public int LifeMs;

        /// <summary>Exclusive expiry time, in ms.</summary>
        public int ExpiryMs => SpawnMs + LifeMs;

        public bool IsAliveAt(int timeMs)
        {
            return timeMs >= SpawnMs && timeMs < ExpiryMs;
        }
    }
}
