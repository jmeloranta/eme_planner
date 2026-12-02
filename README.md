# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain, topocentric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays.
* **Lobe Peak Elevation Calculation:** Automatically prints each station's constructive ground-reflection lobe peak elevation angles (`+6.02 dB` each) in the report header.
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):** Two-way `40 * log10(d / d_perigee)` path loss relative to lunar perigee (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):** Estimates 50.1 MHz brightness temperature from Galactic coordinates (l, b)—accounting for the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur—and computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain`):** Computes combined two-way ground-reflection lobe gain `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(el))|)` up to `+6.02 dB` per station (`+12.04 dB` combined), or `0.00 dB` when height is set to `0`.
  * **Topocentric Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):** Computes rigorous topocentric parallactic angles at both grids, derives the unsigned geometric polarization mismatch angle `|q_my - q_dx|` (`0°`–`90°`), and calculates theoretical mismatch loss `-20 * log10(cos(PolOff))` (capped at `20.0 dB`).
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
2026-12-05 08:30 |  80.2 /  4.0  | 162.1 / 53.7  | -2.23dB | -0.00dB |  +4.36dB |  56.9° |  -5.25dB |  +2.13dB |  -3.13dB |  +101Hz | Night |  52.6°     
2026-12-05 08:45 |  82.5 /  6.7  | 167.2 / 54.4  | -2.23dB | -0.00dB |  +6.01dB |  54.3° |  -4.68dB |  +3.78dB |  -0.90dB |   +90Hz | Day   |  52.5°     
2026-12-05 09:00 |  84.9 /  9.5  | 172.5 / 54.9  | -2.23dB | -0.00dB |  +4.75dB |  51.4° |  -4.10dB |  +2.52dB |  -1.58dB |   +79Hz | Day   |  52.4°     
...
2026-12-07 10:15 |  84.7 /  3.7  | 158.9 / 41.2  | -2.01dB | -0.23dB |  +4.04dB |  59.0° |  -5.76dB |  +1.79dB |  -3.97dB |  +110Hz | Day   |  27.8°     
2026-12-07 10:30 |  87.2 /  6.4  | 163.3 / 41.9  | -2.01dB | -0.23dB |  +6.02dB |  56.8° |  -5.23dB |  +3.78dB |  -1.45dB |   +99Hz | Day   |  27.6°     

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)       | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 08:30 | 2026-12-05 10:30 | 2h15m  |    11% | 08:45 (+3.78dB)      | 08:45 (+0.78dB)      | 08:45 (-16.22dB)      | 08:45 (-0.90dB)        |  51.8°     
#2   | 2026-12-06 09:30 | 2026-12-06 11:30 | 2h15m  |     0% | 09:45 (+3.84dB)      | 09:45 (+0.84dB)      | 09:45 (-16.16dB)      | 09:45 (-0.92dB)        |  39.4°     
#3   | 2026-12-07 10:15 | 2026-12-07 12:15 | 2h15m  |     0% | 10:30 (+3.78dB)      | 10:30 (+0.78dB)      | 10:30 (-16.22dB)      | 10:30 (-1.45dB)        |  26.8°     

-> Prime Window Overall: Pass #2 at 09:45 UTC (0% Night | Peak Faraday: +3.84dB, Avg Faraday: +0.84dB, Worst Faraday: -16.16dB, Steady Low-TEC: -0.92dB)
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
| **`PolOff`** | Unsigned topocentric spatial polarization offset (`0°`–`90°`) between horizontal linear antennas. |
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

* **Which summary column should I trust?**
  * Check **`Night%`** and the **`TEC`** column first. When `TEC` shows **`Night`** (`SunEl <= -12°` at both ends), ionospheric Faraday rotation typically slows or stops—use **`Steady (Low-TEC)`** as your expected signal margin.
  * During **`Day`** or **`Twil`** intervals, active Faraday rotation cycles polarization between peaks and nulls—plan around **`Avg Faraday (-3dB)`** for typical performance and expect brief fades toward **`Worst Faraday (-20dB)`**.
* **Why is `GndGain` showing a large negative value (e.g., `-15.00dB` to `-40.00dB`)?**
  * Horizontally polarized Yagis experience destructive interference (deep lobe nulls) between constructive ground-reflection peaks. Check the **`Lobe Peaks`** printout in the report header and try scheduling your window around those peak elevation angles, or set antenna height to `0` if operating over irregular/sloped terrain without clean ground reflection.
* **High `SkyDeg` degradation (`-4 dB` to `-10 dB`)?**
  * The Moon is passing near the Galactic Plane, Sagittarius A, or Cygnus X. Wait a few days for the Moon's declination/RA to move into colder sky (`SkyDeg` near `-0.00dB`).
* **`SUN!` warning appearing in `SunSep`?**
  * When the Moon passes within `25°` of the Sun (near New Moon), solar RF noise enters your Yagi's main lobe or sidelobes and degrades receive SNR. Schedule contacts when `SunSep > 25°` (ideally `> 40°`).
* **Compilation fails with `undefined reference to 'sin'` or `'log10'`:**
  * Make sure to include the `-lm` math library flag at the end of your `gcc` command (`gcc -O2 -std=c11 eme_planner.c -o eme_planner -lm`).
* **"No mutual moon visibility found" output:**
  * Check that your `Start Date` and `End Date` are in `YYYY-MM-DD` UTC format, `End Date >= Start Date`, and that both stations' elevation ranges overlap simultaneously during the chosen window.

---

## License

Open-source for amateur radio and educational use.
