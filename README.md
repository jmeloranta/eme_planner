# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain, topocentric geometric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays.
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):** Two-way `40 * log10(d / d_perigee)` path loss relative to lunar perigee (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):** Estimates 50.1 MHz brightness temperature from Galactic coordinates (l, b)—accounting for the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur—and computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain` & Lobe Peaks):** Computes combined two-way ground-reflection lobe gain `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(el))|)` up to `+6.02 dB` per station (`+12.04 dB` combined), prints each station's exact lobe peak elevation angles in the report header, and supports `0` ft for free-space/elevated arrays.
  * **Topocentric Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):** Computes full topocentric Moon coordinates and parallactic angles for both grids to determine the geometric polarization mismatch angle (`0.0°`–`90.0°`, `|q_my - q_dx|`) and theoretical mismatch loss `-20 * log10(cos(PolOff))` (capped at `20.0 dB`).
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):** Evaluates topocentric Sun elevation at both grids (`Night` when both stations have Sun elevation `<= -12°`, `Twil` below `0°`, `Day` above `0°`) to indicate whether ionospheric Faraday rotation is active or quiet.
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
Enter Your 4-letter Grid (e.g., EM36): EM36
Your Minimum Moon Elevation (deg): 2
Your Maximum Moon Elevation (deg): 25
Your Antenna Height Above Ground in ft (0 for free-space): 45
Enter DX Call Sign: DL1XYZ
Enter DX 4-letter Grid (e.g., JO62): JO62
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

UTC Time         | My Az / El    | DX Az / El    | DistDeg | SkyDeg  | GndGain  | PolOff | PolDeg   | PathSky  | Tot+Pol  | DoppHz  | TEC   | SunSep     
-----------------------------------------------------------------------------------------------------------------------------------------------------------
2026-12-05 08:15 |  74.4 /   2.2 | 150.3 /  37.7 | -1.42dB | -0.00dB | -2.99dB |  41.8° | -2.55dB |  -4.42dB |  -6.97dB |  +110Hz | Night |  53.0°     
2026-12-05 08:30 |  76.8 /   5.1 | 154.9 /  39.0 | -1.41dB | -0.00dB | +5.64dB |  39.4° | -2.24dB |  +4.23dB |  +1.99dB |  +105Hz | Night |  52.9°     
2026-12-05 08:45 |  79.1 /   8.1 | 159.6 /  40.0 | -1.41dB | -0.00dB | +5.52dB |  36.9° | -1.94dB |  +4.11dB |  +2.17dB |   +99Hz | Night |  52.7°     
2026-12-05 09:00 |  81.5 /  11.1 | 164.5 /  40.8 | -1.40dB | -0.00dB | -3.65dB |  34.3° | -1.66dB |  -5.05dB |  -6.71dB |   +93Hz | Night |  52.6°     
2026-12-05 09:15 |  84.0 /  14.2 | 169.5 /  41.4 | -1.39dB | -0.00dB | -7.23dB |  31.6° | -1.39dB |  -8.62dB | -10.01dB |   +86Hz | Night |  52.5°     
2026-12-05 09:30 |  86.5 /  17.2 | 174.6 /  41.8 | -1.38dB | -0.00dB | +5.63dB |  28.8° | -1.15dB |  +4.25dB |  +3.10dB |   +79Hz | Night |  52.4°     
2026-12-05 09:45 |  89.2 /  20.3 | 179.7 /  41.9 | -1.37dB | -0.00dB | +5.81dB |  26.0° | -0.92dB |  +4.44dB |  +3.52dB |   +71Hz | Night |  52.2°     
2026-12-05 10:00 |  92.0 /  23.4 | 184.9 /  41.7 | -1.37dB | -0.00dB | -0.62dB |  23.2° | -0.73dB |  -1.99dB |  -2.72dB |   +64Hz | Night |  52.1°     
...

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)       | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 08:15 | 2026-12-05 10:00 | 2h00m  |   100% | 09:45 ( +4.44dB)     | 09:45 ( +1.44dB)     | 09:45 (-15.56dB)      | 09:45 ( +3.52dB)       |  52.1°     
#2   | 2026-12-06 09:15 | 2026-12-06 11:00 | 2h00m  |   100% | 10:45 ( +4.91dB)     | 10:45 ( +1.91dB)     | 10:45 (-15.09dB)      | 10:45 ( +4.18dB)       |  40.0°     
#3   | 2026-12-07 10:15 | 2026-12-07 12:00 | 2h00m  |    62% | 11:45 ( +5.33dB)     | 11:45 ( +2.33dB)     | 11:45 (-14.67dB)      | 11:45 ( +4.78dB)       |  27.8°     

-> Prime Window Overall: Pass #3 at 11:45 UTC (62% Night | Peak Faraday: +5.33dB, Avg Faraday: +2.33dB, Worst Faraday: -14.67dB, Steady Low-TEC: +4.78dB)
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
| **`GndGain`** | Combined two-way horizontal ground-reflection lobe gain (`+dB` boost at lobe peaks, negative in deep nulls, `0.00 dB` if height = `0`). |
| **`PolOff`** | Topocentric spatial polarization offset (`0.0°`–`90.0°`) between horizontal linear antennas (`|q_my - q_dx|`). |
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
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave 90° out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## Quick-Start Tips & Troubleshooting

* **Choosing the Right Antenna Height (`0` vs. Physical Height):**
  * **Elevating multi-Yagi arrays (e.g., 4×7 el on Az/El):** Enter **`0`** ft. Stacked arrays have a narrow vertical beamwidth (`15°–20°`) that suppresses ground reflections once elevated above `~10°–12°`, meaning they operate essentially in free space without ground-reflection lobe peaks or nulls.
  * **Single fixed-elevation Yagi (`0°–15°`) over flat ground:** Enter its **physical height in feet** above ground to accurately model ground-reflection lobe peaks and nulls.
* **Choosing Between `Avg Faraday` and `Steady (Low-TEC)`:**
  * Check **`Night%`** and the **`TEC`** column first. When `TEC` is `Night` (`100% Night`), ionospheric Faraday rotation usually slows or stops—rely on **`Steady (Low-TEC)`** and aim for timestamps where `PolOff` is small (`< 30°`).
  * When `TEC` shows `Day` or `Twil` (`Night% < 50%`), active Faraday rotation sweeps polarization randomly through peaks and nulls—use **`Avg Faraday (-3dB)`** as your realistic link-budget expectation rather than `Steady (Low-TEC)`.
* **Avoiding Ground-Reflection Nulls (`GndGain` < `-10 dB`):**
  * Fixed-elevation Yagis experience sharp constructive peaks (`+6.02 dB`) and destructive nulls (`-20.00 dB`) depending on antenna height. Check the **`Lobe Peaks`** line in the report header and schedule your QSO attempts within `±2°–3°` of those peak elevations while skipping timestamps where `GndGain` dips deeply negative (such as `09:15` in the sample output above).
* **Handling High Sky Noise (`SkyDeg`) & Solar Proximity (`SUN!`):**
  * When the Moon crosses the Galactic Plane or Galactic Center (`Sagittarius A`), `SkyDeg` can exceed `-6 dB` to `-10 dB`, severely degrading 50 MHz SNR. Favor passes where `SkyDeg` stays near `-0.00 dB` to `-1.50 dB`.
  * Avoid scheduling contacts when `SunSep` is flagged with **`SUN!`** (`< 25.0°`), as solar radio noise entering Yagi sidelobes will raise your receiver noise floor.
* **Troubleshooting Build or Empty Output:**
  * **`undefined reference to sin` / `log10`:** Ensure `-lm` is placed at the **end** of the `gcc` command (`gcc -O2 -std=c11 eme_planner.c -o eme_planner -lm`).
  * **`No mutual moon visibility found`:** Verify both stations' elevation windows overlap during the chosen UTC dates, and remember that `End Date UTC` covers `00:00` through `23:45 UTC` of that date.

---

## License

Open-source for amateur radio and educational use.
