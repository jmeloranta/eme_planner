cat << 'EOF' > README.md
# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4- or 6-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual above-horizon visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, horizontal ground-reflection lobe gain, topocentric geometric polarization offset, Faraday rotation peak/average/worst margins, local solar TEC regimes, two-way Doppler shift, and horizon-aware solar noise proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **4- & 6-Character Maidenhead Grid Support:** Accepts either 4-character grids (e.g., `EM46`, centered on the 2° × 1° square) or 6-character grids (e.g., `EM46ab`, centered on the 5' × 2.5' sub-square) interchangeably for either station.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays, and prints each station's constructive ground-reflection lobe peak elevation angles in the report header.
* **Automatic Below-Horizon Filtering:** Keeps slightly negative rise/set tails (e.g., `-3.0°` to `0.0°`) attached when connected to a normal above-horizon pass, while automatically suppressing isolated windows where the Moon never rises above `0.0°` at both stations simultaneously.
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):**
    * **Formula:** `40 * log10(d / d_perigee)`
    * **Variables:** `d` is the geocentric Earth–Moon distance (in km) at the timestamp, and `d_perigee` is the lunar perigee reference distance (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):**
    * **Coordinates:** `(l, b)` where `l` is Galactic longitude (`0°`–`360°`) and `b` is Galactic latitude (`-90°` to `+90°`), converted from topocentric lunar Right Ascension and Declination.
    * **Model:** Estimates 50.1 MHz sky brightness temperature accounting for the galactic plane, Sagittarius A galactic center, Cygnus X, and the North Polar Spur, then computes SNR degradation relative to a `4,500 K` cold-sky baseline and `75 K` (~1.0 dB NF) receiver noise temperature.
  * **Horizontal Ground-Reflection Gain (`GndGain`):**
    * **Formula:** `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(theta))|)`
    * **Variables:** `h` is the station's antenna height above ground (in feet), `lambda` is the 50.1 MHz wavelength (`~19.63 ft` / `5.98 m`), and `theta` is the Moon's topocentric elevation angle (clamped at a `0.25°` atmospheric grazing floor for slight negative elevations).
    * **Range:** Adds up to `+6.02 dB` per station (`+12.04 dB` combined) at lobe peaks, clamps deep terrain nulls at `-8.0 dB` per station (`-16.0 dB` combined), or evaluates to `0.00 dB` (free-space) when `h = 0`.
  * **Topocentric Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):**
    * **Formulas:** `delta_theta = |q_my - q_dx|` (folded into `0°`–`90°`) and `PolDeg = -20 * log10(cos(delta_theta))`
    * **Variables:** `q_my` and `q_dx` are the rigorous topocentric parallactic angles (in degrees) at your grid and the DX grid, and `delta_theta` is the geometric polarization mismatch angle between horizontal linear antennas (`PolDeg` capped at `20.0 dB`).
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):**
    * **Model:** Evaluates topocentric Sun elevation (`SunEl`) at both grids (`Night` when both stations have `SunEl <= -12°`, `Twil` when both have `SunEl <= 0°`, and `Day` when either station has `SunEl > 0°`) to indicate whether ionospheric Faraday rotation is active or quiet.
  * **Two-Way Doppler Shift (`DoppHz`):** Calculates exact 50.1 MHz path Doppler shift from topocentric lunar range rates (`+` = approaching, `-` = receding).
  * **Horizon-Aware Solar Noise Proximity (`SunSep`):** Tracks Sun–Moon angular separation and flags `SUN!` only when separation is `< 25.0°` **and** the Sun is above `-5.0°` elevation at either station (avoiding false alarms when the Sun is well below the horizon at both ends).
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
```cat << 'EOF' >> README.md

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
2026-12-05 12:15 |  96.3 /   2.5  | 163.0 /  34.6  | -1.78dB | -0.22dB | +1.76dB |  10.8° | - 0.16dB |  -0.25dB |  -0.40dB |   +44Hz | Day   |  52.6°     
2026-12-05 12:30 |  98.5 /   5.3  | 167.4 /  35.4  | -1.78dB | -0.22dB | +5.80dB |  12.4° | - 0.21dB |  +3.80dB |  +3.60dB |   +42Hz | Day   |  52.5°     
2026-12-05 12:45 | 100.7 /   8.2  | 171.8 /  36.0  | -1.78dB | -0.22dB | +5.44dB |  14.0° | - 0.26dB |  +3.44dB |  +3.18dB |   +40Hz | Day   |  52.4°     
...

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)       | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 12:15 | 2026-12-05 14:15 | 2h15m  |     0% | 12:30 ( +3.80dB)     | 12:30 ( +0.80dB)     | 12:30 (-16.20dB)      | 12:30 ( +3.60dB)       |  51.9°     
#2   | 2026-12-06 13:00 | 2026-12-06 15:00 | 2h15m  |     0% | 13:15 ( +4.47dB)     | 13:15 ( +1.47dB)     | 13:15 (-15.53dB)      | 13:15 ( +4.31dB)       |  40.9°     
#3   | 2026-12-07 13:45 | 2026-12-07 15:45 | 2h15m  |     0% | 14:15 ( +4.97dB)     | 14:15 ( +1.97dB)     | 14:15 (-15.03dB)      | 14:15 ( +4.81dB)       |  29.9°     

-> Prime Window Overall: Pass #3 at 2026-12-07 14:15 UTC (0% Night | Peak Faraday: +4.97dB, Avg Faraday: +1.97dB, Worst Faraday: -15.03dB, Steady Low-TEC: +4.81dB)
```

---

## Understanding the Output

### Detailed Interval Table Columns

* **`UTC Time`:** Timestamp in UTC (`YYYY-MM-DD HH:MM`).
* **`My Az / El`:** Topocentric Moon Azimuth and Elevation (degrees) at your grid.
* **`DX Az / El`:** Topocentric Moon Azimuth and Elevation (degrees) at the DX grid.
* **`DistDeg`:** Two-way path loss degradation relative to perigee (`0.00 dB` to `-2.29 dB`).
* **`SkyDeg`:** Galactic sky noise SNR degradation at 50.1 MHz relative to `4,500 K` cold sky.
* **`GndGain`:** Combined two-way horizontal ground-reflection lobe gain (`+dB` boost at lobe peaks, negative in nulls down to `-8.0 dB` per station, `0.00 dB` if height = `0`).
* **`PolOff`:** Geometric spatial polarization offset (`0.0°`–`90.0°`) between horizontal linear antennas.
* **`PolDeg`:** Theoretical polarization mismatch loss from `PolOff` (capped at `-20.00 dB`).
* **`PathSky`:** Net signal margin (`GndGain - DistDeg - SkyDeg`) assuming `0 dB` polarization loss (best-case Faraday alignment peak).
* **`Tot+Pol`:** Net signal margin (`PathSky - PolDeg`) including fixed geometric polarization mismatch (steady-state low-TEC nighttime signal).
* **`DoppHz`:** Total two-way EME Doppler shift at 50.1 MHz (`+` = approaching, `-` = receding).
* **`TEC`:** Ionospheric regime based on local Sun elevation at both grids: `Night` (both `<= -12°`), `Twil` (both `<= 0°`), or `Day` (either `> 0°`).
* **`SunSep`:** Angular separation between the Sun and Moon (`SUN!` warning when `< 25.0°` and Sun elevation is `> -5.0°` at either station).

### Best-Window Pass Summary Columns

* **`Pass`:** Sequential pass number within the requested date window.
* **`Start UTC` / `End UTC`:** First and last mutually visible timestamps in the pass.
* **`Dur`:** Total duration of mutual visibility (`XhYYm`).
* **`Night%`:** Percentage of the pass where **both** stations are in astronomical/nautical darkness (`SunEl <= -12°`). High `Night%` favors stable `Steady (Low-TEC)` alignment.
* **`Peak (Faraday)`:** Best net `PathSky` margin during active Faraday rotation—occurs when the ionosphere momentarily twists the wave into alignment (`~0 dB` polarization loss).
* **`Avg Faraday (-3dB)`:** Realistic median margin (`PathSky - 3.0 dB`) expected during random Faraday rotation cycling (`cos^2(45°) = 0.5`).
* **`Worst Faraday (-20dB)`:** Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave 90° out of alignment with a linear Yagi.
* **`Steady (Low-TEC)`:** Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`.
* **`Min SunSep`:** Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°` while the Sun is above `-5.0°` at either station).

---

## Quick-Start Tips & Troubleshooting

* **Choosing Between `Avg Faraday` and `Steady (Low-TEC)`:**
  * Check the **`TEC`** and **`Night%`** columns. When `Night%` is high (`70%`–`100%`), ionospheric Faraday rotation typically slows or stops, so **`Steady (Low-TEC)`** is your best indicator.
  * When `Night%` is `0%` (e.g., nearly antipodal paths where one station is always in daylight), Faraday rotation remains active and **`Avg Faraday (-3dB)`** gives the most realistic expected signal margin.
* **Choosing the Right Antenna Height (`0` vs. Physical Height):**
  * **Single fixed-elevation horizontal Yagi (`0°`–`25°` elevation):** Enter your physical antenna height in feet above flat ground. A single 6m Yagi has a broad vertical pattern (`~40°`–`55°`) that benefits from ground-reflection lobes across low and medium-low elevations (for example, a `52 ft` Yagi hits its first lobe peak at `5.4°` and its second lobe peak at `16.4°`, still delivering `+5` to `+6 dB` gain at `18°`).
  * **Elevating multi-Yagi stacked array (e.g., `4×7 el` on Az/El):** Enter **`0`** ft. Stacked arrays have narrow vertical beamwidths (`~15°`–`20°`) that suppress ground reflections once elevated above `~10°`–`12°`, operating essentially in free space (`0.00 dB` ground-reflection modifier).
* **Understanding Negative `GndGain` Nulls:**
  * If `GndGain` dips to `-8.00 dB` or `-16.00 dB`, the Moon is passing through an elevation null halfway between your ground-reflection lobe peaks (check the **`Lobe Peaks`** line in the report header and aim for timestamps near those peak angles).
* **Handling High Galactic Noise (`SkyDeg`) & Solar Proximity (`SUN!`):**
  * When the Moon crosses the Galactic Center or Cygnus, `SkyDeg` can reach `-8 dB` to `-12 dB`. If both `SkyDeg` and `PolDeg` are large during a pass, wait a few days for the Moon to move into a colder region of the sky (`SkyDeg` near `-0.00 dB`).
  * Passes flagged with **`SUN!`** indicate the Sun is within `25.0°` of the Moon while above `-5.0°` elevation at one or both stations, which can raise the noise floor on wide-beamwidth 6m Yagis.
* **Build & Input Troubleshooting:**
  * **`undefined reference to 'sin' / 'log10'`:** Make sure `-lm` is placed at the **end** of your `gcc` command (`gcc ... eme_planner.c -o eme_planner -lm`).
  * **`No mutual above-horizon moon visibility found`:** Verify your `Start Date` / `End Date` are in `YYYY-MM-DD` format and widen your minimum/maximum elevation limits (for example, `0` to `90` degrees) to confirm when both stations can see the Moon simultaneously.

---

## License

Open-source for amateur radio and educational use.
EOF
