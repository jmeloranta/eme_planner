# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4- or 6-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain, topocentric geometric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **4- & 6-Character Maidenhead Grid Support:** Accepts either 4-character grids (`EM46`, centered on the 2° × 1° square) or 6-character grids (`EM46ab`, centered on the 5' × 2.5' sub-square) interchangeably for either station.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays.
* **Automated Lobe Peak Elevation Printout:** Displays each station's constructive ground-reflection lobe peak elevation angles (+6.02 dB each) right in the report header.
* **Full 6m RF & Topocentric Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):** Calculated as `40 * log10(d / d_perigee)`, where `d` is the geocentric Earth–Moon distance (in km) and `d_perigee` is the lunar perigee reference distance (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):** Estimates 50.1 MHz brightness temperature from Galactic coordinates `(l, b)`—where `l` is Galactic longitude (`0°`–`360°`) and `b` is Galactic latitude (`-90°` to `+90°`)—accounting for the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur, and computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain`):** Calculated per station as `20 * log10(2 * |sin((2 * pi * h / lambda) * sin(theta))|)`, where `h` is the antenna height above ground (in feet), `lambda` is the 50.1 MHz wavelength (`~19.63 ft` / `5.98 m`), and `theta` is the Moon's topocentric elevation angle (clamped at a `0.25°` atmospheric grazing floor for slightly negative elevations). Yields up to `+6.02 dB` per station (`+12.04 dB` combined) at lobe peaks, with deep terrain nulls capped at `-8.0 dB` per station (`-16.0 dB` combined), or `0.00 dB` when height is set to `0`.
  * **Topocentric Polarization Offset & Loss (`PolOff` / `PolDeg`):** Computes the geometric polarization mismatch angle `delta_theta = |q_my - q_dx|` (wrapped to `0°`–`90°`), where `q_my` and `q_dx` are the topocentric parallactic angles at each station, and theoretical mismatch loss `-20 * log10(cos(delta_theta))` (capped at `20.0 dB`).
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):** Evaluates topocentric Sun elevation at both grids (`Night` when both stations have Sun elevation `<= -12°`, `Twil` below `0°`, `Day` above `0°`) to indicate whether ionospheric Faraday rotation is active or quiet.
  * **Two-Way Doppler Shift (`DoppHz`):** Calculates exact 50.1 MHz path Doppler shift from topocentric lunar range rates.
  * **Solar Noise Proximity (`SunSep`):** Tracks Sun–Moon angular separation and flags windows under `25.0°` with `SUN!`.
* **Smart Below-Horizon Filtering & Best-Window Pass Summary:** Keeps `-3.0°` to `0.0°` rise/set tails attached to normal above-horizon windows while automatically suppressing isolated below-horizon-only passes (`<= 0.0°`), then highlights optimal UTC timestamps across Faraday rotation regimes (**Peak**, **Avg -3dB**, **Worst -20dB**) and quiet nighttime **Steady (Low-TEC)** conditions.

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
Enter DX 4- or 6-char Grid (e.g., JO62 or JO62ab): JO62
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

UTC Time         | My Az / El    | DX Az / El    | DistDeg | SkyDeg  | GndGain  | PolOff | PolDeg   | PathSky  | Tot+Pol  | DoppHz  | TEC   | SunSep     
-----------------------------------------------------------------------------------------------------------------------------------------------------------
2026-12-05 13:30 | 124.2 /  3.2  | 208.1 / 25.4  | -1.91dB | -2.14dB | +4.04dB |  41.8° | - 2.55dB |  -0.01dB |  -2.56dB |   +64Hz | Day   |  52.4°     
2026-12-05 13:45 | 126.8 /  5.9  | 211.9 / 23.8  | -1.91dB | -2.14dB | +6.00dB |  42.3° | - 2.61dB |  +1.95dB |  -0.66dB |   +60Hz | Day   |  52.3°     
2026-12-05 14:00 | 129.5 /  8.6  | 215.6 / 22.1  | -1.91dB | -2.14dB | +5.23dB |  42.7° | - 2.67dB |  +1.18dB |  -1.49dB |   +56Hz | Day   |  52.2°     
...

=== Best-Window Pass Summary (3 Passes Found) ===
Pass | Start UTC        | End UTC          | Dur    | Night% | Peak (Faraday)       | Avg Faraday (-3dB)   | Worst Faraday (-20dB) | Steady (Low-TEC)       | Min SunSep 
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------
#1   | 2026-12-05 13:30 | 2026-12-05 15:15 | 2h00m  |     0% | 13:45 ( +1.95dB)     | 13:45 ( -1.05dB)     | 13:45 (-18.05dB)      | 13:45 ( -0.66dB)       |  51.6°     
#2   | 2026-12-06 14:15 | 2026-12-06 16:00 | 2h00m  |     0% | 14:30 ( +2.41dB)     | 14:30 ( -0.59dB)     | 14:30 (-17.59dB)      | 14:30 ( -0.18dB)       |  39.8°     
#3   | 2026-12-07 15:00 | 2026-12-07 16:45 | 2h00m  |     0% | 15:15 ( +2.78dB)     | 15:15 ( -0.22dB)     | 15:15 (-17.22dB)      | 15:15 ( +0.21dB)       |  28.1°     

-> Prime Window Overall: Pass #3 at 2026-12-07 15:15 UTC (0% Night | Peak Faraday: +2.78dB, Avg Faraday: -0.22dB, Worst Faraday: -17.22dB, Steady Low-TEC: +0.21dB)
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
| **`GndGain`** | Combined two-way horizontal ground-reflection lobe gain (`+dB` boost at lobe peaks, down to `-8.00 dB` per station in terrain nulls, `0.00 dB` if height = `0`). |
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
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave 90° out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## Quick-Start Tips & Troubleshooting

* **Choosing the Right Antenna Height (`0` vs. Physical Height):**
  * **Single fixed-elevation Yagi (`0°`–`15°` elevation) over flat ground:** Enter its physical height in feet above ground to model ground-reflection lobe peaks (`+6.02 dB`) and nulls.
  * **Elevating multi-Yagi array (e.g., 4×7 el on Az/El):** Enter `0` ft. Stacked arrays have narrow vertical beamwidths that suppress ground reflections once elevated above `~10°`, operating essentially in free space (`0.00 dB`).
* **Choosing Between `Avg Faraday` and `Steady (Low-TEC)`:**
  * If **`Night%` is high (`70%–100%`)** and **`TEC` reads `Night`**, ionospheric Faraday rotation is minimal—rely on **`Steady (Low-TEC)`** and time your QSO when `PolOff` is small (`< 30°`).
  * If **`Night%` is `0%` or low** (such as trans-continental east–west paths where one station is always sunlit), Faraday rotation will continuously cycle polarization—use **`Avg Faraday (-3dB)`** as your realistic signal expectation.
* **Handling Negative `GndGain` Nulls:**
  * Check the **`Lobe Peaks`** printed in the header right below the window info. If `GndGain` drops to `-8.00 dB` (or `-16.00 dB` combined) mid-pass, the Moon is passing through a destructive ground-reflection null halfway between two lobe peaks. Wait 15–30 minutes for the Moon's elevation to move back into the next constructive lobe.
* **Working Around High Galactic Sky Noise (`SkyDeg`):**
  * When the Moon passes near the Galactic Center (Sagittarius) or Cygnus, `SkyDeg` can reach `-8 dB` to `-12 dB`, drowning out weak 6m signals. For difficult single-Yagi contacts, pick dates where `SkyDeg` is `-2.0 dB` or better (`0.00 dB` indicates cold galactic sky).
* **Solar Proximity (`SUN!` Warning):**
  * When `SunSep` drops below `25.0°`, solar radio noise enters your Yagi's forward lobes and raises the receiver noise floor. Avoid scheduling weak-signal skeds during `SUN!` windows.
* **No Mutual Visibility Found / Compilation Issues:**
  * Verify that `End Date UTC` is on or after `Start Date UTC`, and that your `Max El` is greater than `Min El`.
  * If `gcc` reports `undefined reference to sin` or `log10`, make sure you include `-lm` at the end of your compile command.

---

## License

Open-source for amateur radio and educational use.
