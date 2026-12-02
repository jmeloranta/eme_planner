# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4- or 6-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain, topocentric geometric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **4- or 6-Character Maidenhead Grids:** Accepts either 4-character squares (e.g., `EM46`, centered on the 2° × 1° square) or 6-character sub-squares (e.g., `EM46ab`, centered on the 5' × 2.5' sub-square) interchangeably for either station.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays.
* **Automatic Below-Horizon Filtering:** Keeps slight negative elevation rise/set tails (e.g., `-3.0°` to `0.0°`) attached to normal above-horizon passes while automatically suppressing isolated passes that never rise above `0.0°` at both stations simultaneously.
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):**
    * **Formula:** `40 * log10(d / d_perigee)`
    * **Variables:** `d` is the geocentric Earth–Moon distance in km; `d_perigee` is lunar perigee (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):**
    * **Coordinates:** `(l, b)` where `l` is Galactic longitude (`0°`–`360°`) and `b` is Galactic latitude (`-90°` to `+90°`).
    * **Model:** Estimates 50.1 MHz brightness temperature across the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur, computing SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain`):**
    * **Formula:** `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(theta))|)`
    * **Variables:** `h` is the station's antenna height above flat ground (in feet); `lambda` is the 50.1 MHz wavelength (`~19.63 ft` / `5.98 m`); `theta` is the Moon's topocentric elevation angle (clamped to a `0.25°` atmospheric grazing floor for slight negative elevations).
    * **Range:** Up to `+6.02 dB` per station (`+12.04 dB` combined) at lobe peaks, with nulls clamped to a realistic terrain floor of `-8.0 dB` per station (`-16.0 dB` combined). Set `h = 0` for `0.00 dB` free-space modeling.
  * **Topocentric Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):**
    * **Formula:** `delta_theta = |q_my - q_dx|` (folded to `0°`–`90°`), and `PolDeg = -20 * log10(cos(delta_theta))`
    * **Variables:** `q_my` and `q_dx` are the topocentric parallactic angles at each station; `delta_theta` is the geometric polarization mismatch angle (`0°`–`90°`). Capped at `20.0 dB`.
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):** Evaluates topocentric Sun elevation at both grids (`Night` when both stations have Sun elevation `<= -12°`, `Twil` when both are `<= 0°`, `Day` when either is `> 0°`) to indicate whether ionospheric Faraday rotation is active or quiet.
  * **Two-Way Doppler Shift (`DoppHz`):** Calculates exact 50.1 MHz path Doppler shift from topocentric lunar range rates.
  * **Solar Noise Proximity (`SunSep`):** Tracks Sun–Moon angular separation and flags windows under `25.0°` with `SUN!`.
* **Automated Best-Window Pass Summary:** Groups contiguous visibility intervals into passes and highlights optimal UTC timestamps across Faraday rotation regimes (**Peak**, **Avg -3dB**, **Worst -20dB**) and quiet nighttime **Steady (Low-TEC)** conditions.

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
Enter Your 4- or 6-char Grid (e.g., EM46 or EM46ab): EM36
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
=== 6m (50.1 MHz) EME Planner: K5ABC (EM36) <-> DL1XYZ (JO62) ===
Window: 2026-12-05 00:00 UTC to 2026-12-07 23:45 UTC (Step: 15 min)
K5ABC: El 2.0-25.0°, Ant 45ft | DL1XYZ: El 0.0-90.0°, Ant 0ft | Night SunEl <= -12°
K5ABC Lobe Peaks (45ft): 6.3°, 19.1°, 32.8°, 48.5°, 71.3° (+6.02 dB each)
DL1XYZ Lobe Peaks (0ft): Free-space (0.00 dB)

UTC Time         | My Az / El     | DX Az / El     | DistDeg | SkyDeg  | GndGain  | PolOff | PolDeg   | PathSky  | Tot+Pol  | DoppHz  | TEC   | SunSep     
-------------------------------------------------------------------------------------------------------------------------------------------------------------
2026-12-05 12:15 |  94.8 /   3.7  | 212.5 /  32.1  | -1.58dB | -0.00dB | +4.47dB |  41.2° | - 2.47dB |  +2.89dB |  +0.42dB |   +68Hz | Day   |  52.4°     
2026-12-05 12:30 |  97.1 /   6.5  | 216.8 /  30.4  | -1.58dB | -0.00dB | +6.01dB |  41.8° | - 2.55dB |  +4.43dB |  +1.88dB |   +64Hz | Day   |  52.3°     
2026-12-05 12:45 |  99.4 /   9.3  | 220.9 /  28.5  | -1.58dB | -0.00dB | +3.12dB |  42.3° | - 2.62dB |  +1.54dB |  -1.08dB |   +60Hz | Day   |  52.2°     
...

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)       | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 12:15 | 2026-12-05 14:00 | 2h00m  |     0% | 12:30 ( +4.43dB)     | 12:30 ( +1.43dB)     | 12:30 (-15.57dB)      | 12:30 ( +1.88dB)       |  51.8°     
#2   | 2026-12-06 13:00 | 2026-12-06 14:45 | 2h00m  |     0% | 13:15 ( +4.12dB)     | 13:15 ( +1.12dB)     | 13:15 (-15.88dB)      | 13:15 ( +1.64dB)       |  39.4°     
#3   | 2026-12-07 13:45 | 2026-12-07 15:30 | 2h00m  |     0% | 14:00 ( +3.79dB)     | 14:00 ( +0.79dB)     | 14:00 (-16.21dB)      | 14:00 ( +1.41dB)       |  27.1°     

-> Prime Window Overall: Pass #1 at 2026-12-05 12:30 UTC (0% Night | Peak Faraday: +4.43dB, Avg Faraday: +1.43dB, Worst Faraday: -15.57dB, Steady Low-TEC: +1.88dB)
```

---

## Understanding the Output

### Report Header & Lobe Peaks
Before the interval table, `eme_planner` prints each station's elevation window, antenna height, and calculated **ground-reflection lobe peak elevation angles** (`+6.02 dB` each), or `Free-space (0.00 dB)` when height is set to `0`.

### Detailed Interval Table Columns

| Column | Description |
| :--- | :--- |
| **`UTC Time`** | Timestamp in UTC (`YYYY-MM-DD HH:MM`). |
| **`My Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at your grid. |
| **`DX Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at the DX grid. |
| **`DistDeg`** | Two-way path loss degradation relative to perigee (`0.00 dB` to `-2.29 dB`). |
| **`SkyDeg`** | Galactic sky noise SNR degradation at 50.1 MHz relative to `4,500 K` cold sky. |
| **`GndGain`** | Combined two-way horizontal ground-reflection lobe gain (`+dB` boost at lobe peaks, clamped at `-8.0 dB` per station in nulls, `0.00 dB` if height = `0`). |
| **`PolOff`** | Geometric topocentric spatial polarization offset (`0°`–`90°`) between horizontal linear antennas (`|q_my - q_dx|`). |
| **`PolDeg`** | Theoretical polarization mismatch loss from `PolOff` (capped at `-20.00 dB`). |
| **`PathSky`** | Net signal margin (`GndGain - DistDeg - SkyDeg`) assuming `0 dB` polarization loss (best-case Faraday alignment peak). |
| **`Tot+Pol`** | Net signal margin (`PathSky - PolDeg`) including fixed geometric polarization mismatch (steady-state low-TEC nighttime signal). |
| **`DoppHz`** | Total two-way EME Doppler shift at 50.1 MHz (`+` = approaching, `-` = receding). |
| **`TEC`** | Ionospheric regime based on local Sun elevation at both grids: `Night` (both `<= -12°`), `Twil` (both `<= 0°`), or `Day` (either `> 0°`). |
| **`SunSep`** | Angular separation between the Sun and Moon (`SUN!` warning when `< 25.0°`). |

### Best-Window Pass Summary Columns

| Column | Description |
| :--- | :--- |
| **`Pass`** | Sequential pass number within the requested date window (isolated below-horizon-only passes are automatically omitted). |
| **`Start UTC` / `End UTC`** | First and last mutually visible timestamps in the pass. |
| **`Dur`** | Total duration of mutual visibility (`XhYYm`). |
| **`Night%`** | Percentage of the pass where **both** stations are in astronomical/nautical darkness (`SunEl <= -12°`). High `Night%` favors stable `Steady (Low-TEC)` alignment. |
| **`Peak (Faraday)`** | Best net `PathSky` margin during active Faraday rotation—occurs when the ionosphere momentarily twists the wave into alignment (`~0 dB` polarization loss). |
| **`Avg Faraday (-3dB)`** | Realistic median margin (`PathSky - 3.0 dB`) expected during random Faraday rotation cycling (`cos^2(45°) = 0.5`). |
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave 90° out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## Quick-Start Tips & Troubleshooting

* **Choosing the Right Antenna Height (`0` vs. Physical Height):**
  * **Elevating multi-Yagi arrays (e.g., 4×7 el on Az/El):** Enter **`0`**. Stacked arrays have a narrow vertical beamwidth that suppresses ground reflections once elevated above `~10°`, operating essentially in free space (`0.00 dB` modifier).
  * **Single fixed-elevation Yagi (`0°`–`15°` elevation) over flat ground:** Enter its **physical height in feet** above ground to model constructive ground-reflection lobe peaks (`+6.02 dB`) and inter-lobe nulls.
* **Choosing Between `Avg Faraday` and `Steady (Low-TEC)`:**
  * Check **`Night%`** in the summary table (and **`TEC`** in the interval rows).
  * If **`Night%` is high (`> 70%`)**, both stations are in darkness, TEC is low, and Faraday rotation slows down—rely on **`Steady (Low-TEC)`** and aim for timestamps with a low **`PolOff`** (`< 30°`).
  * If **`Night%` is low (`0%–30%`)**, at least one station is in daylight/twilight with active Faraday cycling—plan around **`Avg Faraday (-3dB)`** rather than `Steady (Low-TEC)`.
* **Understanding Negative `GndGain` Nulls:**
  * Ground reflections produce constructive peaks (`+6.02 dB`) at the angles listed in the header, but cause destructive interference nulls (clamped at `-8.0 dB` per station) halfway between lobes. If a timestamp shows a sharp dip in `GndGain`, check the Moon elevation against your station's Lobe Peaks.
* **High Sky Noise (`SkyDeg`) & `SUN!` Warnings:**
  * When the Moon crosses the Galactic Center (Sagittarius) or Cygnus X, `SkyDeg` can degrade SNR by `-6 dB` to `-12 dB`. Favor dates when the Moon is in colder regions of the sky (`SkyDeg` near `-0.00dB`) and `SunSep` is well above `25.0°`.
* **Compilation or Empty Output:**
  * Always include `-lm` at the end of your `gcc` command to link the math library.
  * If `No mutual above-horizon moon visibility found` appears, widen your elevation bounds (`Min El` / `Max El`) or verify that your grid squares are valid 4- or 6-character Maidenhead locators (e.g., `EM46` or `EM46ab`).

---

## License

Open-source for amateur radio and educational use.
