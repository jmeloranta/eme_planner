# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain, topocentric geometric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays (enter `0` ft for free-space/elevated arrays).
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):** Computes two-way path loss relative to lunar perigee (`356,500 km`) using `40 * log10(d / d_perigee)`, where `d` is the geocentric Earth–Moon distance in kilometers and `d_perigee` is `356,500 km`.
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):** Estimates 50.1 MHz brightness temperature from Galactic coordinates `(l, b)`—where `l` is Galactic longitude (`0°`–`360°`) and `b` is Galactic latitude (`-90°` to `+90°`)—accounting for the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur, and computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain`):** Computes combined two-way ground-reflection lobe gain via `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(theta))|)`—where `h` is the antenna height above ground, `lambda` is the wavelength at 50.1 MHz (`~19.63 ft` / `5.98 m`), and `theta` is the Moon's topocentric elevation angle—delivering up to `+6.02 dB` per station (`+12.04 dB` combined), or `0.00 dB` when `h` is set to `0`.
  * **Topocentric Polarization Offset & Loss (`PolOff` / `PolDeg`):** Computes topocentric Right Ascension, Declination, and parallactic angles (`q_my`, `q_dx`) at both grids to determine the geometric polarization mismatch angle `delta_theta = |q_my - q_dx|` (`0°`–`90°`) and theoretical mismatch loss `-20 * log10(cos(delta_theta))` (capped at `20.0 dB`).
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):** Evaluates topocentric Sun elevation (`SunEl`) at both grids (`Night` when both stations have `SunEl <= -12°`, `Twil` below `0°`, `Day` above `0°`) to indicate whether ionospheric Faraday rotation is active or quiet.
  * **Two-Way Doppler Shift (`DoppHz`):** Calculates exact 50.1 MHz path Doppler shift from topocentric lunar range rates.
  * **Solar Noise Proximity (`SunSep`):** Tracks Sun–Moon angular separation and flags windows under `25.0°` with `SUN!`.
* **Automated Best-Window Pass Summary:** Groups contiguous visibility intervals into passes, prints each station's constructive ground-reflection lobe peak elevation angles (`+6.02 dB`), and highlights optimal UTC timestamps across Faraday rotation regimes (**Peak**, **Avg -3dB**, **Worst -20dB**) and quiet nighttime **Steady (Low-TEC)** conditions.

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
2026-12-05 07:30 |  80.9 /  2.8  | 162.4 / 45.7  | -1.61dB | -0.22dB |  +2.00dB |  36.1° |  -1.85dB |  +0.17dB |  -1.69dB |  +101Hz | Twil  |  47.8°     
2026-12-05 07:45 |  83.3 /  5.8  | 167.2 / 46.2  | -1.60dB | -0.22dB |  +5.96dB |  34.6° |  -1.68dB |  +4.14dB |  +2.46dB |   +94Hz | Day   |  47.6°     
2026-12-05 08:00 |  85.7 /  8.9  | 172.1 / 46.5  | -1.59dB | -0.22dB |  +4.61dB |  33.1° |  -1.53dB |  +2.80dB |  +1.27dB |   +86Hz | Day   |  47.5°     
2026-12-05 08:15 |  88.1 / 11.9  | 177.0 / 46.7  | -1.58dB | -0.22dB |  -7.86dB |  31.6° |  -1.38dB |  -9.66dB | -11.04dB |   +79Hz | Day   |  47.3°     
2026-12-05 08:30 |  90.6 / 15.0  | 182.0 / 46.6  | -1.57dB | -0.22dB |  +1.45dB |  30.1° |  -1.24dB |  -0.34dB |  -1.58dB |   +71Hz | Day   |  47.2°     
2026-12-05 08:45 |  93.2 / 18.0  | 186.9 / 46.4  | -1.56dB | -0.22dB |  +5.91dB |  28.6° |  -1.11dB |  +4.13dB |  +3.02dB |   +64Hz | Day   |  47.1°     
2026-12-05 09:00 |  95.8 / 21.1  | 191.8 / 45.9  | -1.55dB | -0.22dB |  +4.75dB |  27.1° |  -0.99dB |  +2.98dB |  +1.99dB |   +56Hz | Day   |  47.0°     
2026-12-05 09:15 |  98.6 / 24.1  | 196.6 / 45.3  | -1.54dB | -0.22dB |  -6.77dB |  25.6° |  -0.88dB |  -8.53dB |  -9.41dB |   +48Hz | Day   |  46.8°     
...

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)     | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 07:30 | 2026-12-05 09:15 | 2h00m  |     0% | 07:45 (+4.14dB)      | 07:45 (+1.14dB)      | 07:45 (-15.86dB)      | 08:45 (+3.02dB)      |  46.8°     
#2   | 2026-12-08 08:30 | 2026-12-08 10:15 | 2h00m  |     0% | 09:45 (+4.97dB)      | 09:45 (+1.97dB)      | 09:45 (-15.03dB)      | 09:45 (+4.67dB)      |  12.0° SUN!
#3   | 2026-12-08 21:00 | 2026-12-08 21:30 | 0h45m  |     0% | 21:00 (+4.02dB)      | 21:00 (+1.02dB)      | 21:00 (-15.98dB)      | 21:00 (-10.67dB)     |   6.5° SUN!

-> Prime Window Overall: Pass #2 at 09:45 UTC (0% Night | Peak Faraday: +4.97dB, Avg Faraday: +1.97dB, Worst Faraday: -15.03dB, Steady Low-TEC: +4.67dB)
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
| **`PolOff`** | Topocentric geometric spatial polarization offset (`0°`–`90°`) between horizontal linear antennas (`|q_my - q_dx|`). |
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
| **`Avg Faraday (-3dB)`** | Realistic median margin (`PathSky - 3.0 dB`) expected during random Faraday rotation cycling (`cos²(45°) = 0.5`). |
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave `90°` out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## Quick-Start Tips & Troubleshooting

* **Choosing the Right Antenna Height (`0` vs. Physical Height):**
  * **Elevating multi-Yagi arrays (e.g., 4×7 el on Az/El):** Enter **`0`** ft. Stacked arrays have a narrow vertical beamwidth (`~15°–20°`) that points above the ground reflection zone once elevated above `~10°`, operating essentially in free space (`0.00 dB` ground modifier).
  * **Single fixed-elevation Yagi (`0°–15°` elevation) over flat ground:** Enter its **physical height in feet** above ground to model constructive lobe peaks (`+6.02 dB`) and destructive nulls.
* **Choosing Between `Avg Faraday` and `Steady (Low-TEC)`:**
  * Check the **`TEC`** column and **`Night%`** summary metric. When `Night%` is high (both stations in darkness, `SunEl <= -12°`), ionospheric TEC drops and Faraday rotation slows or stops—rely on **`Steady (Low-TEC)`**.
  * During **`Day`** or **`Twil`** (`Night% = 0%`), active Faraday rotation randomly cycles polarization through peaks and nulls—use **`Avg Faraday (-3dB)`** for realistic expectations.
* **Avoiding Ground-Reflection Nulls (`GndGain < 0 dB`):**
  * Notice in the sample output above how `K5ABC` (`45 ft`) hits `+5.96 dB` near its `6.3°` lobe peak (`07:45 UTC`), then drops to `-7.86 dB` in the destructive null at `11.9°` (`08:15 UTC`) before rising again toward its `19.1°` lobe peak (`08:45 UTC`). Check the **`Lobe Peaks`** header line and target timestamps near those elevations.
* **High Sky Noise (`SkyDeg`) & Solar Warnings (`SUN!`):**
  * When the Moon crosses the Galactic Center (Sagittarius A), `SkyDeg` can exceed `-6 dB` on 6m. Wait a few days for the Moon to move into cold sky (`SkyDeg` near `0.00 dB`).
  * Any window with **`SUN!`** (`SunSep < 25.0°`) indicates elevated solar noise entering Yagi sidelobes; wider beamwidth single-Yagi setups should avoid passes with `SunSep < 15°`.
* **No Mutual Visibility Found:**
  * If the program prints `No mutual moon visibility found`, widen your `Minimum/Maximum Moon Elevation` bounds or extend the `End Date UTC` across a full 28-day lunar declination cycle.
* **Compilation Errors (`undefined reference to sin` / `log10`):**
  * Ensure `-lm` is placed at the **end** of your `gcc` command (`gcc -O2 -std=c11 eme_planner.c -o eme_planner -lm`).

---

## License

Open-source for amateur radio and educational use.
