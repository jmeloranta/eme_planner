# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4-character Maidenhead grid squares, individual antenna elevation limits, antenna heights above ground, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, ground-reflection lobe gain and peak elevations, geometric polarization offset, Faraday rotation peak/average/worst losses, local solar TEC regimes, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **Independent Station Constraints & Ground Gain:** Supports separate elevation bounds and antenna heights (in feet) for both stations, accurately modeling fixed-elevation ground-gain Yagis alongside elevated Az/El arrays.
* **Lobe Peak Elevation Printout:** Automatically calculates and displays each station's constructive ground-reflection lobe peak angles (`+6.02 dB` each) in the report header whenever an antenna height `> 0` ft is specified (or `Free-space (0.00 dB)` when set to `0`).
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):** Two-way $40 \log_{10}(d / d_{\text{perigee}})$ path loss relative to lunar perigee (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):** Estimates 50.1 MHz brightness temperature from Galactic coordinates (l, b)—accounting for the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur—and computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Horizontal Ground-Reflection Gain (`GndGain`):** Computes combined two-way ground-reflection lobe gain $20 \log_{10}(2|\sin(\frac{2\pi h}{\lambda}\sin\theta)|)$ up to `+6.02 dB` per station (`+12.04 dB` combined), clamped at `-20.00 dB` per station in deep nulls, or disabled (`0.00 dB`) when height is set to `0`.
  * **Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):** Computes geometric polarization mismatch angle (0°–90°) from both stations' parallactic angles and theoretical mismatch loss $-20 \log_{10}(\cos\Delta\theta)$ (capped at `20.0 dB`).
  * **Local Solar Elevation & TEC Regime (`TEC` / `Night%`):** Evaluates topocentric Sun elevation at both grids (`Night` when both stations have Sun elevation ≤ -12°, `Twil` below 0°, `Day` above 0°) to indicate whether ionospheric Faraday rotation is active or quiet.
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

## Understanding the Output

### Report Header
* Displays the target frequency (`50.1 MHz`), call signs, grid squares, UTC date window, elevation limits, antenna heights, and the nighttime Sun elevation threshold (`<= -12°`).
* Lists **Lobe Peaks** for both stations (e.g., `K5ABC Lobe Peaks (45ft): 6.3°, 19.1°, 32.8°... (+6.02 dB each)` or `Free-space (0.00 dB)` if height is `0`).

### Detailed Interval Table Columns

| Column | Description |
| :--- | :--- |
| **`UTC Time`** | Timestamp in UTC (`YYYY-MM-DD HH:MM`). |
| **`My Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at your grid. |
| **`DX Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at the DX grid. |
| **`DistDeg`** | Two-way path loss degradation relative to perigee (`0.00 dB` to `-2.29 dB`). |
| **`SkyDeg`** | Galactic sky noise SNR degradation at 50.1 MHz relative to `4,500 K` cold sky. |
| **`GndGain`** | Combined two-way horizontal ground-reflection lobe gain (`+dB` boost at lobe peaks, negative in deep nulls, `0.00 dB` if height = `0`). |
| **`PolOff`** | Geometric spatial polarization offset ($0^\circ$–$90^\circ$) between horizontal linear antennas. |
| **`PolDeg`** | Theoretical polarization mismatch loss from `PolOff` (capped at `-20.00 dB`). |
| **`PathSky`** | Net signal margin (`GndGain - DistDeg - SkyDeg`) assuming `0 dB` polarization loss (best-case Faraday alignment peak). |
| **`Tot+Pol`** | Net signal margin (`PathSky - PolDeg`) including fixed geometric polarization mismatch (steady-state low-TEC nighttime signal). |
| **`DoppHz`** | Total two-way EME Doppler shift at 50.1 MHz (`+` = approaching, `-` = receding). |
| **`TEC`** | Ionospheric regime based on local Sun elevation at both grids: `Night` (both $\le -12^\circ$), `Twil` (both $\le 0^\circ$), or `Day` (either $> 0^\circ$). |
| **`SunSep`** | Angular separation between the Sun and Moon (`SUN!` warning when `< 25.0°`). |

### Best-Window Pass Summary Columns

| Column | Description |
| :--- | :--- |
| **`Pass`** | Sequential pass number within the requested date window. |
| **`Start UTC` / `End UTC`** | First and last mutually visible timestamps in the pass. |
| **`Dur`** | Total duration of mutual visibility (`XhYYm`). |
| **`Night%`** | Percentage of the pass where **both** stations are in astronomical/nautical darkness (`SunEl <= -12°`). High `Night%` favors stable `Steady (Low-TEC)` alignment. |
| **`Peak (Faraday)`** | Best net `PathSky` margin during active Faraday rotation—occurs when the ionosphere momentarily twists the wave into alignment (`~0 dB` polarization loss). |
| **`Avg Faraday (-3dB)`** | Realistic median margin (`PathSky - 3.0 dB`) expected during random Faraday rotation cycling ($\cos^2(45^\circ) = 0.5$). |
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky - 20.0 dB`) when Faraday rotation twists the wave 90° out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Best net `Tot+Pol` margin during low-TEC conditions (`Night`) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## License

Open-source for amateur radio and educational use.
