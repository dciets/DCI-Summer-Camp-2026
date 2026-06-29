using System.Collections.Generic;

namespace WhackEngine
{
    /// <summary>
    /// Builds the deterministic mole schedule for a round from (seed, config).
    ///
    /// This is the heart of the shared engine: the client calls it to know what
    /// to render, and the server calls it with the same seed to know what the
    /// player *should* have seen. Because it is pure and integer-only, both
    /// sides produce a byte-identical list.
    /// </summary>
    public static class MoleSchedule
    {
        /// <summary>
        /// Produce the ordered list of mole spawns. Moles are spaced
        /// <see cref="GameConfig.SpawnIntervalMs"/> apart. Each mole's cell is
        /// drawn from the RNG; to avoid two consecutive moles landing on the
        /// same cell (which would make the auto-aim trivially ambiguous and the
        /// manual game feel stuck), a collision is reshuffled to a different
        /// cell deterministically.
        /// </summary>
        public static IReadOnlyList<MoleSpawn> Build(ulong seed, GameConfig config)
        {
            var rng = new DeterministicRng(seed);
            var spawns = new List<MoleSpawn>(config.MoleCount);

            int previousCell = -1;

            for (int i = 0; i < config.MoleCount; i++)
            {
                int cell = rng.NextRange(config.CellCount);
                if (cell == previousCell && config.CellCount > 1)
                {
                    // Deterministically pick a different cell.
                    cell = (cell + 1 + rng.NextRange(config.CellCount - 1)) % config.CellCount;
                }
                previousCell = cell;

                int life = config.StartLifeMs - (config.DecayPerMoleMs * i);
                if (life < config.MinLifeMs)
                {
                    life = config.MinLifeMs;
                }

                spawns.Add(new MoleSpawn
                {
                    Index = i,
                    SpawnMs = i * config.SpawnIntervalMs,
                    Cell = cell,
                    LifeMs = life,
                });
            }

            return spawns;
        }
    }
}
