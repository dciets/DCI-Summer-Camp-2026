namespace WhackEngine
{
    /// <summary>
    /// A single tap recorded by the client: when it happened (ms from round
    /// start) and which grid cell was hit. The client collects these during
    /// play and submits the whole list to the server, which replays them
    /// against the schedule. This is the *only* gameplay data the server trusts
    /// — never a client-computed score.
    /// </summary>
    public struct InputEvent
    {
        /// <summary>Tap time from round start, in ms.</summary>
        public int TimeMs;

        /// <summary>Grid cell tapped (row-major): row * Columns + col.</summary>
        public int Cell;

        public InputEvent(int timeMs, int cell)
        {
            TimeMs = timeMs;
            Cell = cell;
        }
    }
}
