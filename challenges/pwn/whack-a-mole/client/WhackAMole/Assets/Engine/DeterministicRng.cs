namespace WhackEngine
{
    /// <summary>
    /// SplitMix64 pseudo-random generator.
    ///
    /// Chosen because it is tiny, fast, and produces *identical* output from
    /// integer state on every platform — unlike <c>System.Random</c> (impl
    /// differs across runtimes) or <c>UnityEngine.Random</c> (engine global
    /// state, float based). The whole CTF rests on the Unity IL2CPP client and
    /// the .NET server agreeing bit-for-bit on the mole schedule, so the RNG
    /// must be reproducible by construction.
    ///
    /// All arithmetic is on <see cref="ulong"/> with wrap-around (unchecked),
    /// which is well defined and identical under IL2CPP and the CLR.
    /// </summary>
    public sealed class DeterministicRng
    {
        private ulong _state;

        public DeterministicRng(ulong seed)
        {
            _state = seed;
        }

        /// <summary>Next 64-bit value. Reference SplitMix64.</summary>
        public ulong NextU64()
        {
            unchecked
            {
                _state += 0x9E3779B97F4A7C15UL;
                ulong z = _state;
                z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9UL;
                z = (z ^ (z >> 27)) * 0x94D049BB133111EBUL;
                return z ^ (z >> 31);
            }
        }

        /// <summary>
        /// Uniform integer in [0, bound). Uses rejection sampling so the result
        /// is unbiased and, crucially, deterministic across platforms (no
        /// floating point). <paramref name="bound"/> must be positive.
        /// </summary>
        public int NextRange(int bound)
        {
            if (bound <= 0)
            {
                return 0;
            }

            ulong ubound = (ulong)bound;
            // Largest multiple of ubound that fits in 2^64, used as a rejection
            // threshold to remove modulo bias.
            ulong limit = ulong.MaxValue - (ulong.MaxValue % ubound);
            ulong x;
            do
            {
                x = NextU64();
            }
            while (x >= limit);

            return (int)(x % ubound);
        }

        /// <summary>
        /// Uniform integer in [minInclusive, maxExclusive).
        /// </summary>
        public int NextRange(int minInclusive, int maxExclusive)
        {
            int span = maxExclusive - minInclusive;
            if (span <= 0)
            {
                return minInclusive;
            }

            return minInclusive + NextRange(span);
        }
    }
}
