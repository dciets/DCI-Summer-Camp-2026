using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.InputSystem;
using UnityEngine.UI;
using WhackEngine;

namespace WhackClient
{
    /// <summary>
    /// Drives one round: fetch a session, build the deterministic schedule from
    /// the seed with the shared engine, show/hide moles per their life windows,
    /// record taps, and submit to the server at the end.
    ///
    /// The score the player sees here is only a local preview computed by the
    /// same <see cref="GameSimulator"/> the server runs — the server's verdict
    /// is authoritative. Past the midpoint of a round, mole life drops below
    /// human reaction time, so reaching the flag threshold by hand is
    /// impossible. The intended solve is to instrument this very class with
    /// Frida (the schedule, the current time, and <see cref="RegisterTap"/> are
    /// all reachable from the running process).
    /// </summary>
    public sealed class GameController : MonoBehaviour
    {
        [Header("Config")]
        [Tooltip("Optional override. Leave EMPTY to auto-pick the URL by build type " +
                 "(see ResolveServerUrl). Set a value here only to force a specific server.")]
        public string serverUrl = "";

        // Compile-time defaults, chosen automatically so you never ship a build
        // pointing at the wrong server. Edit these to your servers.
        //   - In the Editor (Play mode): your PC is localhost.
        //   - A "Development Build" APK: the emulator's alias for your PC's localhost.
        //   - A real (non-development) release artifact: the production server.
        private const string EditorServerUrl   = "http://localhost:5080";
        private const string DevBuildServerUrl = "http://10.0.2.2:5080";
        private const string ReleaseServerUrl  = "https://CHANGE-ME.example.com";

        /// <summary>
        /// Pick the server URL. An explicit <see cref="serverUrl"/> in the Inspector
        /// always wins; otherwise the default is chosen by build type at compile time.
        /// </summary>
        private string ResolveServerUrl()
        {
            if (!string.IsNullOrWhiteSpace(serverUrl))
            {
                return serverUrl.Trim().TrimEnd('/');
            }
#if UNITY_EDITOR
            return EditorServerUrl;
#elif DEVELOPMENT_BUILD
            return DevBuildServerUrl;
#else
            return ReleaseServerUrl;
#endif
        }

        [Header("Scene wiring")]
        [Tooltip("One MoleView per grid cell, in row-major order (cell = row*columns + col).")]
        public MoleView[] cells = System.Array.Empty<MoleView>();

        public UnityEngine.UI.Text statusText;
        public UnityEngine.UI.Text scoreText;

        [Tooltip("Optional: wire a Replay button here. If left empty, one is created at runtime.")]
        public Button replayButton;

        // --- Live game state (intentionally reachable for the intended exploit) ---
        private ApiClient _api;
        private string _sessionToken;
        private GameConfig _config;
        private List<MoleSpawn> _schedule = new List<MoleSpawn>();
        private readonly List<InputEvent> _inputs = new List<InputEvent>();

        // Mole indices already claimed by a tap, so the tapped mole drops out of
        // view (whack-a-mole feel). Mirrors the claim logic in GameSimulator;
        // purely cosmetic — the server is still the authority on scoring.
        private readonly HashSet<int> _claimed = new HashSet<int>();

        private float _startTime;
        private bool _running;

        private void Start()
        {
            _api = new ApiClient(ResolveServerUrl());
            Application.targetFrameRate = 60;   // fewer dropped taps between frames

            // Non-interactive UI (the status / score labels) defaults to
            // raycastTarget=true, which silently swallows taps wherever it
            // overlaps the grid. Turn it off so only cells receive taps.
            if (statusText != null) statusText.raycastTarget = false;
            if (scoreText != null) scoreText.raycastTarget = false;

            EnsureReplayButton();
            SetStatus("Fetching session...");
            StartCoroutine(_api.GetSession(OnSession, OnError));
        }

        // --- Robust tap input -------------------------------------------------
        // uGUI samples input once per frame, so a fast tap (press+release between
        // frames) is dropped and never dispatched to a cell. We additionally read
        // pointer presses straight from the Input System — its 'performed'
        // callback fires per input event, independent of frame rate — and raycast
        // to the cell ourselves. MoleView.TriggerTap de-dupes with the uGUI path.
        private InputAction _pressAction;
        private readonly List<RaycastResult> _tapHits = new List<RaycastResult>();

        private void OnEnable()
        {
            _pressAction = new InputAction("tap", InputActionType.PassThrough, "<Pointer>/press");
            _pressAction.performed += OnPressPerformed;
            _pressAction.Enable();
        }

        private void OnDisable()
        {
            if (_pressAction == null) return;
            _pressAction.performed -= OnPressPerformed;
            _pressAction.Disable();
            _pressAction.Dispose();
            _pressAction = null;
        }

        private void OnPressPerformed(InputAction.CallbackContext ctx)
        {
            if (!ctx.ReadValueAsButton()) return;   // act on press, ignore release
            Pointer pointer = Pointer.current;
            if (pointer == null || EventSystem.current == null) return;

            var ped = new PointerEventData(EventSystem.current)
            {
                position = pointer.position.ReadValue()
            };
            _tapHits.Clear();
            EventSystem.current.RaycastAll(ped, _tapHits);
            for (int i = 0; i < _tapHits.Count; i++)
            {
                var mv = _tapHits[i].gameObject.GetComponentInParent<MoleView>();
                if (mv != null)
                {
                    mv.TriggerTap();
                    return;
                }
            }
        }

        /// <summary>Fetch a fresh session and play another round.</summary>
        public void Restart()
        {
            if (replayButton != null) replayButton.gameObject.SetActive(false);
            StopAllCoroutines();   // cancel any in-flight submit on this object
            _running = false;
            SetStatus("Fetching session...");
            StartCoroutine(_api.GetSession(OnSession, OnError));
        }

        // Build a Replay button at runtime (so no scene/editor wiring is needed)
        // unless one was already assigned in the inspector. Hidden until the
        // round ends.
        private void EnsureReplayButton()
        {
            if (replayButton != null) { replayButton.gameObject.SetActive(false); return; }

            Canvas canvas = statusText != null
                ? statusText.GetComponentInParent<Canvas>()
                : FindObjectOfType<Canvas>();
            if (canvas == null) return;

            var go = new GameObject("ReplayButton",
                typeof(RectTransform), typeof(CanvasRenderer), typeof(Image), typeof(Button));
            go.transform.SetParent(canvas.transform, false);
            var rt = (RectTransform)go.transform;
            rt.anchorMin = rt.anchorMax = new Vector2(0.5f, 0.5f);
            rt.pivot = new Vector2(0.5f, 0.5f);
            rt.sizeDelta = new Vector2(360f, 120f);
            rt.anchoredPosition = new Vector2(0f, -160f);

            var img = go.GetComponent<Image>();
            img.color = new Color(0.20f, 0.55f, 0.28f, 1f);

            var btn = go.GetComponent<Button>();
            btn.targetGraphic = img;
            btn.onClick.AddListener(Restart);

            var labelGo = new GameObject("Text",
                typeof(RectTransform), typeof(CanvasRenderer), typeof(Text));
            labelGo.transform.SetParent(go.transform, false);
            var lrt = (RectTransform)labelGo.transform;
            lrt.anchorMin = Vector2.zero; lrt.anchorMax = Vector2.one;
            lrt.offsetMin = Vector2.zero; lrt.offsetMax = Vector2.zero;
            var label = labelGo.GetComponent<Text>();
            label.text = "Replay";
            label.alignment = TextAnchor.MiddleCenter;
            label.color = Color.white;
            label.fontSize = 48;
            label.font = statusText != null
                ? statusText.font
                : Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");

            replayButton = btn;
            go.SetActive(false);
        }

        private void ShowReplay()
        {
            if (replayButton != null) replayButton.gameObject.SetActive(true);
        }

        private void OnSession(SessionResponse session)
        {
            _sessionToken = session.sessionToken;
            ulong seed = ulong.Parse(session.seed);

            _config = new GameConfig
            {
                Columns = session.config.columns,
                Rows = session.config.rows,
                MoleCount = session.config.moleCount,
                SpawnIntervalMs = session.config.spawnIntervalMs,
                StartLifeMs = session.config.startLifeMs,
                DecayPerMoleMs = session.config.decayPerMoleMs,
                MinLifeMs = session.config.minLifeMs,
                PointsPerHit = session.config.pointsPerHit,
                MissPenaltyPoints = session.config.missPenaltyPoints,
            };

            _schedule = new List<MoleSpawn>(MoleSchedule.Build(seed, _config));

            // Wire each cell to report taps back here.
            for (int i = 0; i < cells.Length; i++)
            {
                int cell = i;
                if (cells[i] != null)
                {
                    cells[i].Initialise(cell, this);
                }
            }

            _inputs.Clear();
            _claimed.Clear();
            if (scoreText != null) scoreText.text = "Score: 0";
            if (replayButton != null) replayButton.gameObject.SetActive(false);
            _startTime = Time.time;
            _running = true;
            SetStatus("Whack!");
        }

        /// <summary>Current round time in ms. Integer to match the engine.</summary>
        public int CurrentTimeMs()
        {
            return Mathf.RoundToInt((Time.time - _startTime) * 1000f);
        }

        private void Update()
        {
            if (!_running)
            {
                return;
            }

            int now = CurrentTimeMs();

            // Show a cell as "up" iff some mole is alive there right now.
            for (int cell = 0; cell < cells.Length; cell++)
            {
                cells[cell]?.SetUp(IsCellAlive(cell, now));
            }

            if (now >= _config.RoundDurationMs)
            {
                EndRound();
            }
        }

        private bool IsCellAlive(int cell, int now)
        {
            for (int i = 0; i < _schedule.Count; i++)
            {
                if (_schedule[i].Cell == cell
                    && _schedule[i].IsAliveAt(now)
                    && !_claimed.Contains(_schedule[i].Index))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>
        /// Index of the mole a tap on this cell/time should claim — the
        /// earliest-expiring unclaimed mole alive there, or -1 for a miss. Mirrors
        /// the matching in <see cref="GameSimulator"/> so the local view agrees
        /// with how the server will score.
        /// </summary>
        private int MatchMole(int cell, int now)
        {
            int matchedIndex = -1;
            int bestExpiry = int.MaxValue;
            for (int i = 0; i < _schedule.Count; i++)
            {
                MoleSpawn mole = _schedule[i];
                if (mole.Cell != cell || !mole.IsAliveAt(now) || _claimed.Contains(mole.Index))
                {
                    continue;
                }
                if (mole.ExpiryMs < bestExpiry)
                {
                    bestExpiry = mole.ExpiryMs;
                    matchedIndex = mole.Index;
                }
            }
            return matchedIndex;
        }

        /// <summary>
        /// Records a tap on a cell at the current round time. Called by
        /// <see cref="MoleView"/> on touch — and the intended Frida aimbot calls
        /// it too, which is exactly the point of the challenge.
        /// </summary>
        /// <returns>true if the tap landed on a live mole (a confirmed hit).</returns>
        public bool RegisterTap(int cell)
        {
            if (!_running)
            {
                return false;
            }

            int now = CurrentTimeMs();
            _inputs.Add(new InputEvent(now, cell));

            // Claim the mole this tap lands on (if any) so it visually drops.
            // Same rule the engine uses: earliest-expiring unclaimed alive mole.
            int matched = MatchMole(cell, now);
            if (matched >= 0)
            {
                _claimed.Add(matched);
            }

            // Local preview score only; the server has the final say.
            GameResult preview = GameSimulator.Simulate(_schedule, _config, _inputs);
            if (scoreText != null)
            {
                scoreText.text = "Score: " + preview.Score;
            }

            return matched >= 0;
        }

        private void EndRound()
        {
            _running = false;
            SetStatus("Submitting...");
            StartCoroutine(_api.Submit(_sessionToken, ToDto(_inputs), OnSubmitted, OnError));
        }

        private static List<InputDto> ToDto(List<InputEvent> inputs)
        {
            var list = new List<InputDto>(inputs.Count);
            foreach (var e in inputs)
            {
                list.Add(new InputDto { timeMs = e.TimeMs, cell = e.Cell });
            }
            return list;
        }

        private void OnSubmitted(SubmitResponse resp)
        {
            if (resp.passed && !string.IsNullOrEmpty(resp.flag))
            {
                SetStatus("CLEARED! " + resp.flag);
            }
            else
            {
                SetStatus($"Score {resp.score}/{resp.threshold} — not enough. Try harder. ;)");
            }
            ShowReplay();
        }

        private void OnError(string error)
        {
            _running = false;
            SetStatus("Error: " + error);
            ShowReplay();
        }

        private void SetStatus(string text)
        {
            if (statusText != null)
            {
                statusText.text = text;
            }
            Debug.Log("[Whack] " + text);
        }
    }
}
