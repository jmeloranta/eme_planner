# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4- or 6-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain, topocentric geometric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **4- & 6-Character Maidenhead Grid Support:** Accepts either 4-character squares (e.g., `EM46`, centered on the 2° × 1° grid) or 6-character sub-squares (e.g., `EM46ab`, centered on the 5' × 2.5' sub-square) interchangeably for either station.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays.
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):**
    * **Formula:** `40 * log10(d / d_perigee)`
    * **Variables:** `d` is the instantaneous geocentric Earth–Moon distance (in km) and `d_perigee` is the lunar perigee reference distance (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):**
    * **Coordinates:** Converts topocentric Moon Right Ascension and Declination into Galactic coordinates `(l, b)`, where `l` is Galactic longitude (`0°`–`360°`, measured eastward from the Galactic Center) and `b` is Galactic latitude (`-90°` to `+90°`, measured north/south of the Galactic plane).
    * **Model:** Estimates 50.1 MHz brightness temperature across the Galactic disk, Sagittarius A center (`l ≈ 0°`), Cygnus X (`l ≈ 80°`), and the North Polar Spur, then computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain`):**
    * **Formula:** `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(theta))|)`
    * **Variables:** `h` is the antenna height above flat ground (in feet), `lambda` is the 50.1 MHz free-space wavelength (`~19.63 ft` / `5.98 m`), and `theta` is the Moon's topocentric elevation angle.
    * **Behavior:** Adds up to `+6.02 dB` per station (`+12.04 dB` combined) at constructive lobe peaks, applies a realistic `-8.0 dB` terrain null floor per station (with a `0.25°` atmospheric grazing floor for slight negative elevations), or returns `0.00 dB` when height is set to `0`. Automatically prints each station's constructive lobe peak elevations in the header.
  * **Topocentric Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):**
    * **Formulas:** `delta_theta = |q_my - q_dx|` (folded to `0°`–`90°`) and `Loss = -20 * log10(cos(delta_theta))`
    * **Variables:** `q_my` and `q_dx` are the topocentric parallactic angles at each station (the angle at the Moon between the North Celestial Pole and the local zenith), and `delta_theta` is the resulting geometric polarization mismatch angle (`0°`–`90°`) between horizontal linear antennas. Theoretical mismatch loss is capped at `20.0 dB`.
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):** Evaluates topocentric Sun elevation at both grids (`Night` when both stations have Sun elevation `<= -12°`, `Twil` when both are `<= 0°`, `Day` when either is `> 0°`) to indicate whether ionospheric Faraday rotation is active or quiet.
  * **Two-Way Doppler Shift (`DoppHz`):** Calculates exact 50.1 MHz path Doppler shift from topocentric lunar range rates (`+` = approaching, `-` = receding).
  * **Solar Noise Proximity (`SunSep`):** Tracks Sun–Moon angular separation and flags windows under `25.0°` with `SUN!`.
* **Automated Best-Window Pass Summary:** Groups contiguous visibility intervals into passes (automatically suppressing isolated below-horizon-only windows while retaining `-3°` to `0°` rise/set tails connected to normal above-horizon passes) and highlights optimal UTC timestamps across Faraday rotation regimes (**Peak**, **Avg -3dB**, **Worst -20dB**) and quiet nighttime **Steady (Low-TEC)** conditions.

---

## Building & Running

### Using `make`
```bash
make        # Build the eme_planner executable
make run    # Build and launch interactively
make clean  # Remove compiled binaries and object files
```

### Manual Compilation
```bash
gcc -O2 -Wall -Wextra -std=c11 eme_planner.c -o eme_planner -lm
./eme_planner
```

---

## Usage & Inputs

Run `./eme_planner` and follow the interactive prompts:

```text
Enter Your Call Sign: K5ABC
Enter Your 4- or 6-char Grid (e.g., EM46 or EM46ab): EM36ab
Your Minimum Moon Elevation (deg): 2
Your Maximum Moon Elevation (deg): 25
Your Antenna Height Above Ground in ft (0 for free-space): 45
Enter DX Call Sign: DL1XYZ
Enter DX 4- or 6-char Grid (e.g., JO62 or JO62cd): JO62
DX Minimum Moon Elevation (deg): 0
DX Maximum Moon Elevation (deg): 90
DX Antenna Height Above Ground in ft (0 for free-space): 0
Enter Start Date UTC (YYYY-MM-DD): 2026-12-05
Enter End Date UTC   (YYYY-MM-DD): 2026-12-07
Enter Step Interval in minutes (e.g., 5, 10, 15): 15
```

---

## Sample Output

```text
=== 6m (50.1 MHz) EME Planner: K5ABC (EM36AB) <-> DL1XYZ (JO62) ===
Window: 2026-12-05 00:00 UTC to 2026-12-07 23:45 UTC (Step: 15 min)
K5ABC: El 2.0-25.0°, Ant 45ft | DL1XYZ: El 0.0-90.0°, Ant 0ft | Night SunEl <= -12°
K5ABC Lobe Peaks (45ft): 6.3°, 19.1°, 32.8°, 48.5°, 71.3° (+6.02 dB each)
DL1XYZ Lobe Peaks (0ft): Free-space (0.00 dB)

UTC Time         | My Az / El     | DX Az / El     | DistDeg | SkyDeg  | GndGain  | PolOff | PolDeg   | PathSky  | Tot+Pol  | DoppHz  | TEC   | SunSep     
-------------------------------------------------------------------------------------------------------------------------------------------------------------
2026-12-05 12:30 |  88.0 /   2.2  | 200.9 /  35.9  | -2.14dB | -0.49dB | -1.49dB |  45.2° | - 3.07dB | -4.12dB  | -7.19dB  |   +43Hz | Day   |  52.6°     
2026-12-05 12:45 |  90.2 /   4.9  | 205.5 /  35.1  | -2.14dB | -0.49dB | +5.44dB |  47.1° | - 3.35dB | +2.81dB  | -0.54dB  |   +42Hz | Day   |  52.5°     
2026-12-05 13:00 |  92.4 /   7.7  | 210.0 /  34.2  | -2.14dB | -0.49dB | +5.52dB |  49.1° | - 3.65dB | +2.89dB  | -0.76dB  |   +41Hz | Day   |  52.4°     
2026-12-05 13:15 |  94.6 /  10.5  | 214.3 /  33.1  | -2.14dB | -0.49dB | -0.05dB |  51.0° | - 4.02dB | -2.68dB  | -6.70dB  |   +40Hz | Day   |  52.3°     
...
2026-12-07 14:45 | 102.7 /  17.4  | 217.5 /  25.2  | -1.78dB | -4.08dB | +5.80dB |  48.7° | - 3.59dB | -0.06dB  | -3.65dB  |   +33Hz | Day   |  29.5°     
2026-12-07 15:00 | 105.0 /  20.1  | 221.3 /  23.8  | -1.78dB | -4.08dB | +5.85dB |  50.1° | - 3.83dB | -0.01dB  | -3.84dB  |   +32Hz | Day   |  29.4°     
2026-12-07 15:15 | 107.4 /  22.8  | 225.0 /  22.3  | -1.77dB | -4.08dB | +1.71dB |  51.5° | - 4.09dB | -4.14dB  | -8.23dB  |   +31Hz | Day   |  29.3°     

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)       | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 12:30 | 2026-12-05 14:15 | 2h00m  |     0% | 13:00 ( +2.89dB)     | 13:00 ( -0.11dB)     | 13:00 (-17.11dB)      | 12:45 ( -0.54dB)       |  52.0°     
#2   | 2026-12-06 13:00 | 2026-12-06 15:00 | 2h15m  |     0% | 13:30 ( +1.50dB)     | 13:30 ( -1.50dB)     | 13:30 (-18.50dB)      | 13:30 ( -1.91dB)       |  40.5°     
#3   | 2026-12-07 13:30 | 2026-12-07 15:15 | 2h00m  |     0% | 15:00 ( -0.01dB)     | 15:00 ( -3.01dB)     | 15:00 (-20.01dB)      | 14:45 ( -3.65dB)       |  29.3°     

-> Prime Window Overall: Pass #1 at 2026-12-05 13:00 UTC (0% Night | Peak Faraday: +2.89dB, Avg Faraday: -0.11dB, Worst Faraday: -17.11dB, Steady Low-TEC: -0.54dB)
```

---

## Understanding the Output

### Detailed Interval Table Columns

| Column | Description |
| :--- | :--- |
| **`UTC Time`** | Timestamp in UTC (`YYYY-MM-DD HH:MM`). |
| **`My Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at your grid. |
| **`DX Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at the DX grid. |
| **`DistDeg`** | Two-way path loss degradation relative to perigee (`0.00 dB` to `-2.29 dB`). |
| **`SkyDeg`** | Galactic sky noise SNR degradation at 50.1 MHz relative to `4,500 K` cold sky. |
| **`GndGain`** | Combined two-way horizontal ground-reflection lobe gain (`+dB` boost at lobe peaks, clamped at `-8.0 dB` per station in nulls, `0.00 dB` if height = `0`). |
| **`PolOff`** | Topocentric geometric spatial polarization offset (`0°`–`90°`) between horizontal linear antennas. |
| **`PolDeg`** | Theoretical polarization mismatch loss from `PolOff` (capped at `-20.00 dB`). |
| **`PathSky`** | Net signal margin (`GndGain - DistDeg - SkyDeg`) assuming `0 dB` polarization loss (best-case Faraday alignment peak). |
| **`Tot+Pol`** | Net signal margin (`PathSky - PolDeg`) including fixed geometric polarization mismatch (steady-state low-TEC nighttime signal). |
| **`DoppHz`** | Total two-way EME Doppler shift at 50.1 MHz (`+` = approaching, `-` = receding). |
| **`TEC`** | Ionospheric regime based on local Sun elevation at both grids: `Night` (both `<= -12°`), `Twil` (both `<= 0°`), or `Day` (either `> 0°`). |
| **`SunSep`** | Angular separation between the Sun and Moon (`SUN!` warning when `< 25.0°`). |

### Best-Window Pass Summary Columns

| Column | Description |
| :--- | :--- |
| **`Pass`** | Sequential pass number within the requested date window. |
| **`Start UTC` / `End UTC`** | First and last mutually visible timestamps in the pass. |
| **`Dur`** | Total duration of mutual visibility (`XhYYm`). |
| **`Night%`** | Percentage of the pass where **both** stations are in astronomical/nautical darkness (`SunEl <= -12°`). High `Night%` favors stable `Steady (Low-TEC)` alignment. |
| **`Peak (Faraday)`** | Best net `PathSky` margin during active Faraday rotation—occurs when the ionosphere momentarily twists the wave into alignment (`~0 dB` polarization loss). |
| **`Avg Faraday (-3dB)`** | Realistic median margin (`PathSky - 3.0 dB`) expected during random Faraday rotation cycling (`cos^2(45°) = 0.5`). |
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave `90°` out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## Quick-Start Tips & Troubleshooting

* **Choosing the Right Antenna Height (`0` vs. Physical Height):**
  * **Elevating multi-Yagi arrays (e.g., 4×7 el on Az/El):** Enter **`0`** ft. Stacked arrays have narrow vertical beamwidths (`~15°–20°`) that suppress ground reflections once elevated above `~10°–12°`, operating essentially in free space (`0.00 dB` ground-reflection modifier).
  * **Single fixed-elevation Yagi (`0°`–`25°` elevation) over flat ground:** Enter its **physical height in feet** above ground. A single horizontal 6m Yagi has a broad vertical pattern (`~40°–55°`), so it benefits from both its first and second ground-reflection lobes (for example, at `52 ft`, lobes peak at `5.4°` and `16.4°`, giving `+5` to `+6 dB` even at `18°` elevation).
* **Choosing Between `Avg Faraday` and `Steady (Low-TEC)`:**
  * Check **`Night%`** in the summary table and **`TEC`** in the interval table.
  * When **`Night%` is high (or `100%`)**, both stations are in darkness (`SunEl <= -12°`), ionospheric TEC is low, and Faraday rotation slows or stops—use **`Steady (Low-TEC)`** as your primary signal estimate.
  * When **`Night%` is `0%`** (e.g., near-antipodal paths where one end is always sunlit), active Faraday rotation continuously cycles polarization—plan around **`Avg Faraday (-3dB)`** rather than `Steady (Low-TEC)`.
* **Understanding Negative `GndGain` Values:**
  * Ground reflections create constructive lobe peaks (`+6.02 dB` per station) and destructive nulls (`-8.0 dB` realistic terrain floor per station) between lobes.
  * Check the **`Lobe Peaks`** printed in the report header to see which elevation angles maximize your signal, and avoid scheduling critical skeds right on the halfway null angles between lobes.
* **High Galactic Sky Noise (`SkyDeg`):**
  * When the Moon passes near the Galactic Center (`l ≈ 0°`, Sagittarius) or Cygnus X (`l ≈ 80°`), 50.1 MHz sky temperature rises sharply, degrading SNR by `-6 dB` to `-12 dB`. Schedule weak-signal contacts when `SkyDeg` is closer to `-0.00dB` (cold sky).
* **Solar Proximity (`SUN!`):**
  * Any timestamp with Sun–Moon separation `< 25.0°` is flagged with `SUN!`. Solar radio noise in a wide 6m Yagi beam can raise your noise floor significantly even outside the main lobe.
* **No Mutual Visibility Found:**
  * Ensure your minimum elevation is not set too high for long-distance DX paths, and verify that your start/end dates are in `YYYY-MM-DD` UTC format (year `>= 1970`).

---

## License

Open-source for amateur radio and educational use.
