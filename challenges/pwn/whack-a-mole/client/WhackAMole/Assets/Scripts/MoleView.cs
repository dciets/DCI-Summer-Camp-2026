using System.Collections;
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace WhackClient
{
    /// <summary>
    /// Visual + touch handling for a single grid cell. Toggles a child "mole"
    /// object when up, and forwards taps to the <see cref="GameController"/>.
    ///
    /// Attach to a UI Image (with a raycast target) or any object with a
    /// collider/EventSystem; wire <see cref="moleVisual"/> to the popped-up art.
    /// </summary>
    public sealed class MoleView : MonoBehaviour, IPointerDownHandler
    {
        [Tooltip("Object shown while a mole is up in this cell.")]
        public GameObject moleVisual;

        private int _cell;
        private GameController _controller;
        private Vector3 _baseScale = Vector3.one;
        private Vector3 _moleBaseScale = Vector3.one;
        private Coroutine _tapFx;
        private bool _whacking;

        // Mole art loaded once from Resources/mole.png and applied to every
        // cell's visual, replacing the plain red square. Drop/replace that PNG
        // to change it — no scene/editor work needed. Missing file => the
        // moleVisual keeps whatever it was set to in the scene (e.g. red).
        private static Sprite _moleSprite;
        private static bool _moleLoadTried;

        private static Sprite MoleSprite()
        {
            if (!_moleLoadTried)
            {
                _moleLoadTried = true;
                var tex = Resources.Load<Texture2D>("mole");
                if (tex != null)
                {
                    _moleSprite = Sprite.Create(
                        tex, new Rect(0, 0, tex.width, tex.height), new Vector2(0.5f, 0.5f));
                }
            }
            return _moleSprite;
        }

        // Before a round starts (and before Initialise applies the mole sprite),
        // neutralize the scene's red placeholder so the idle grid shows plain
        // white cells instead of red squares.
        private void Awake()
        {
            _baseScale = transform.localScale;

            if (moleVisual == null) return;
            _moleBaseScale = moleVisual.transform.localScale;
            var img = moleVisual.GetComponentInChildren<Image>(true);
            if (img != null) img.color = Color.white;
            var sr = moleVisual.GetComponentInChildren<SpriteRenderer>(true);
            if (sr != null) sr.color = Color.white;
        }

        public void Initialise(int cell, GameController controller)
        {
            _cell = cell;
            _controller = controller;
            ApplyMoleArt();
            SetUp(false);
        }

        // Swap the red box for the mole sprite. Works whether the visual is a UI
        // Image or a world-space SpriteRenderer; tint reset to white so the
        // sprite shows its true colors.
        private void ApplyMoleArt()
        {
            var sprite = MoleSprite();
            if (sprite == null || moleVisual == null) return;

            var img = moleVisual.GetComponentInChildren<Image>(true);
            if (img != null)
            {
                img.sprite = sprite;
                img.color = Color.white;
                img.preserveAspect = true;
                return;
            }

            var sr = moleVisual.GetComponentInChildren<SpriteRenderer>(true);
            if (sr != null)
            {
                sr.sprite = sprite;
                sr.color = Color.white;
            }
        }

        public void SetUp(bool up)
        {
            // While a whack animation is playing, let it own the visual (it hides
            // the mole when it finishes) so the squash isn't cut off mid-frame.
            if (_whacking) return;
            if (moleVisual != null && moleVisual.activeSelf != up)
            {
                moleVisual.SetActive(up);
            }
        }

        public void OnPointerDown(PointerEventData eventData)
        {
            TriggerTap();
        }

        // Process a tap on this cell. Called both from the uGUI event system and
        // from GameController's direct Input System polling (which catches fast
        // taps the event system drops at low frame rates). The two paths fire for
        // the SAME physical tap up to a few frames apart, so de-dupe with a short
        // time window (a single-frame guard misses the cross-frame case and the
        // tap gets counted twice — hit then a bogus miss on the now-claimed mole).
        // Consecutive moles in one cell are >= SpawnIntervalMs (600 ms) apart, so
        // this window never blocks a legitimate tap.
        private const float TapDedupeSeconds = 0.20f;
        private float _lastTapTime = -1f;
        public void TriggerTap()
        {
            if (Time.unscaledTime - _lastTapTime < TapDedupeSeconds) return;
            _lastTapTime = Time.unscaledTime;

            bool hit = _controller != null && _controller.RegisterTap(_cell);
            if (!isActiveAndEnabled) return;

            if (_tapFx != null) StopCoroutine(_tapFx);
            _whacking = false;   // clear in case we interrupted a whack mid-animation
            transform.localScale = _baseScale;
            if (moleVisual != null) moleVisual.transform.localScale = _moleBaseScale;

            // Confirmed hit -> the mole reacts (gets squashed). Miss / empty cell
            // -> a small cell punch just to show the tap registered.
            _tapFx = StartCoroutine(hit && moleVisual != null ? WhackMole() : TapPunch());
        }

        // Miss feedback: quick scale "punch" on the whole cell.
        private IEnumerator TapPunch()
        {
            const float dur = 0.12f;
            const float dip = 0.82f;   // shrink to 82%
            Vector3 small = _baseScale * dip;
            float t = 0f;
            while (t < dur)
            {
                t += Time.unscaledDeltaTime;
                float k = 1f - Mathf.Abs(2f * (t / dur) - 1f);   // 0 -> 1 -> 0
                transform.localScale = Vector3.LerpUnclamped(_baseScale, small, k);
                yield return null;
            }
            transform.localScale = _baseScale;
            _tapFx = null;
        }

        // Hit feedback: the mole gets "whacked" — squashed flat as it drops — then
        // hidden. _whacking suppresses SetUp() so the animation isn't interrupted.
        private IEnumerator WhackMole()
        {
            _whacking = true;
            Transform tr = moleVisual.transform;
            const float dur = 0.13f;
            float t = 0f;
            while (t < dur)
            {
                t += Time.unscaledDeltaTime;
                float p = Mathf.Clamp01(t / dur);
                float sx = Mathf.Lerp(1f, 1.3f, p);    // splat wider
                float sy = Mathf.Lerp(1f, 0.1f, p);    // squash flat
                tr.localScale = new Vector3(
                    _moleBaseScale.x * sx, _moleBaseScale.y * sy, _moleBaseScale.z);
                yield return null;
            }
            moleVisual.SetActive(false);
            tr.localScale = _moleBaseScale;            // reset for the next pop
            _whacking = false;
            _tapFx = null;
        }
    }
}
