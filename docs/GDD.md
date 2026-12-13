# Game Design Document (GDD): *The Record of Henry Dorian*

> **Genre:** Top-Down Oblique 2D Exploration & Punishing Atmospheric Survival-Narrative  
> **Reference Pillars:** *A Short Hike* (oblique elevation, intimate verticality, gentle clambering, scenic lookouts) · *Undertale* (emotional clarity, minimal diegetic intimacy) · *The Long Dark* (biting cold, firecraft reverence, isolation dread)  
> **Target Playtime:** 1–2 Hours (Zero Filler, High Polish)

---

## 1. Core Gameplay Loop

1. **Orient & Read the Terrain:** Move across stepped oblique alpine terraces (`x, y, z` elevation). Climb ridges to gain scenic camera pull-backs and spot smoke, shelter, or glowing crayon clues (**The Hint**).
2. **Manage Punishing Exposure:** Every expedition outside shelter drains **Core Warmth**, **Stamina**, and **Hunger**, while darkness/isolation elevates **Dread**. Windchill spikes sharply on high ridges.
3. **Forage, Shelter & Kindle Fire:** Gather dry birch bark, deadfall twigs, stone flint, and scarce food. Light sheltered campfires to restore warmth, calm dread, and record progress in **Henry's Journal**.
4. **Walk With Dhurwin (Acts II–III):** Press **`E` / `LB` (`Call Dhurwin`)** to ask for trail insight, learn firecraft, share campfire quiet, or steady Henry's breathing—building deep mechanical reliance before Act IV strips the button away.

---

## 2. Oblique 2D Traversal & Elevation (`x, y, z`)

- **Coordinate Space:** World entities store `(x, y)` ground coordinates plus `z` elevation (height in pixels above valley floor).
- **Screen Projection:** `screenX = x`, `screenY = y - z` (clean top-down oblique projection).
- **Ledges & Climbing:**
  - Terrain cells carry an integer elevation tier (`0` valley floor → `6` mountain pass).
  - Approaching a `+1` tier snow ledge allows Henry to **clamber/climb** while holding movement + interact/climb, draining Stamina & Warmth proportional to windchill.
  - Steep `>= +2` ice cliffs are impassable until Henry finds switchbacks, fallen-log bridges, or wind-carved snow ramps.
- **Vantage Lookouts:** Stepping onto designated ridge overhangs smoothly zooms out the integer camera framing (or pans the watercolor backdrop) to reveal distant peaks, cabin chimneys, and Monet clouds.

---

## 3. Punishing Yet Fair Survival Systems

All four survival metrics run deterministically in `dorian_core` at `60 Hz` and are communicated **diegetically** (zero ugly RPG bars on the HUD):

| Stat | Range | Drain Drivers | Recovery | Diegetic Visual / Audio Feedback |
| :--- | :--- | :--- | :--- | :--- |
| **Warmth** | `0.0 – 100.0` | Base cold (`-0.6/s`), Exposed Ridge Windchill (`×2.2`), Deep Snow / Bare State (`×1.6`) | Sheltered fire (`+14/s`), Makeshift Wraps (cuts windchill 45%), Hot broth/forage | Frost crystallization creeping inward at paper edges; trembling pixel sprite; breath clouds |
| **Stamina** | `0.0 – 100.0` | Clambering ledges (`-18/s`), Trudging deep drifts (`-7/s`), Sprinting (`-12/s`) | Standing still (`+22/s`), Walking packed trails (`+10/s`); capped when Hunger < 25 | Heavy snow-crunch cadence; ragged breath audio; slowed climb speed |
| **Hunger** | `0.0 – 100.0` | Slow steady drain (`-0.15/s`), spikes during climbing | Injured rabbit (Act I), pine-bark tea, trapper cache rations | Caps maximum Warmth recovery when `< 25` |
| **Dread** | `0.0 – 100.0` | Darkness, blizzard gusts, raven ambushes, prolonged isolation (`+1.2/s`) | **Deep Breath hold** (callback to Prologue), Firelight (`-12/s`), Dhurwin nearby (`-18/s`) | Scratchy charcoal vignette tremors; subtle heartbeat thump; peripheral silhouette flickers |

### Fair Stakes on Collapse (`Warmth == 0` or `Dread == 100`)
- Henry collapses into the snow with a soft watercolor fade-to-white (never a jarring arcade "GAME OVER" screen).
- He awakens clinging to life at the last sheltered landmark/fire pit, losing carried loose tinder and starting with a temporary **Frost Tremor** penalty until re-warmed.
- Story progress is **never soft-locked**, yet every foray into wind and darkness carries real weight and tension.

---

## 4. Companion Mechanic & Mechanical Subversion

- **Act I (Alone):** No companion prompt exists. Fire-starting fails repeatedly (shaking hands); movement feels heavy and vulnerable.
- **Act II–III (With Dhurwin):** Pressing `Call Dhurwin` triggers context-sensitive aid:
  - Highlights hidden windbreaks, dry tinder, and snow-buried paths with soft pastel crayon strokes.
  - Guides Henry's rhythm during flint-striking (turning an impossible struggle into a calm rhythmic prompt).
  - Lowers Dread passively and unlocks quiet optional dialogue at campfires and ridge lookouts.
  - **Crucial Physical Rule:** Dhurwin *never* directly pushes crates, unlocks latches, or picks up physical items—he points, demonstrates, and steadies Henry so Henry's own hands do the work.
- **Act IV (The Vanishing):** During the final Whiteout Ascent, pressing `Call Dhurwin` produces a faint pastel ripple and fading memory echo—then quiet wind. Henry must complete the hardest climb and kindle one final storm shelter completely on his own.
- **Act V (The Epilogue):** Inside Henry's warm study, one final subtle prompt appears: `Call Dhurwin`. Pressing it sends a warm pastel breeze rippling across the watercolor windowpane—no sprite, just grace.

---

## 5. Compact Interconnected Valley Map (1–2 Hours)

1. **Prologue Road (Isolated Vignette):** Moonlit gravel shoulder, sabotaged car with two flat tires, misty scrub plain.
2. **Hollow of the Ravens (Act I):** Snow bowl beneath jagged peaks, fallen spruce shelter, blood trail & snow rabbit burrow, scavenging torn tarp/bark wraps.
3. **The Fifth-Day Pine Basin (Act II):** Stepped oblique forest terraces where **The Hint** appears; first campfire with Dhurwin.
4. **Trapper's Ridge & Abandoned Cabin (Act III-A):** High windchill switchbacks, frozen lookout vista, cabin logbook (Foreshadowing Clue #2).
5. **The Cracked Glacial Tarn (Act III-B):** Thin reflective ice crossing (Foreshadowing Clue #3: single reflection), dry-stone shepherd cairns.
6. **The Whiteout Pass (Act IV):** Vertical stepped summit climb through brutal gusts overlooking distant golden town lights.
7. **Henry's Study (Act V Epilogue):** Quiet rain-speckled Monet window, desk with *The Record* notebook and one unanswered clue from the night of the sabotage.
