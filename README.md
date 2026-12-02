# 6m (50.1 MHz) EME Planner (`eme_planner`)

A lightweight, zero-dependency C command-line tool for scheduling **6-meter (50.1 MHz) Earth–Moon–Earth (Moonbounce)** amateur radio contacts.

Given two stations' call signs, 4-character Maidenhead grid squares, individual antenna elevation limits, and a UTC date range, `eme_planner` calculates every mutual visibility window along with Earth–Moon path loss, 50 MHz galactic sky noise degradation, geometric polarization offset, Faraday rotation peak/average/worst losses, two-way Doppler shift, and solar proximity warnings.

---

## Features

* **Zero External Dependencies:** Written in standard C11 using only the standard C library and `<math.h>`.
* **Independent Station Constraints:** Supports separate minimum and maximum elevation bounds for both stations (ideal for pairing fixed-elevation ground-gain Yagi setups with full Az/El arrays).
* **Full 6m RF & Geometric Modeling:**
  * **Earth–Moon Distance Degradation (`DistDeg`):** Two-way \(40 \log_{10}(d / d_{\text{perigee}})\) path loss relative to lunar perigee (`356,500 km`).
  * **Galactic Sky Temperature & Degradation (`SkyDeg`):** Estimates 50.1 MHz brightness temperature from Galactic coordinates (l, b)—accounting for the galactic plane, Sagittarius A center, Cygnus X, and the North Polar Spur—and computes SNR degradation relative to a `4,500 K` cold-sky baseline.
  * **Spatial Polarization Offset & Loss (`PolOff` / `PolDeg`):** Computes geometric polarization mismatch angle (0°–90°) from both stations' parallactic angles and theoretical mismatch loss \(-20 \log_{10}(\cos\Delta\theta)\) (capped at `20.0 dB`).
  * **Two-Way Doppler Shift (`Dopp(Hz)`):** Calculates exact 50.1 MHz path Doppler shift from topocentric lunar range rates.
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
Enter DX Call Sign: DL1XYZ
Enter DX 4-letter Grid (e.g., JO62): JO62
DX Minimum Moon Elevation (deg): 0
DX Maximum Moon Elevation (deg): 90
Enter Start Date UTC (YYYY-MM-DD): 2026-12-05
Enter End Date UTC   (YYYY-MM-DD): 2026-12-07
Enter Step Interval in minutes (e.g., 5, 10, 15): 15
```

---

## Understanding the Output

### Detailed Interval Table Columns

| Column | Description |
| :--- | :--- |
| **`UTC Time`** | Timestamp in UTC (`YYYY-MM-DD HH:MM`). |
| **`My Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at your grid. |
| **`DX Az / El`** | Topocentric Moon Azimuth and Elevation (degrees) at the DX grid. |
| **`Dist(km)`** | Geocentric Earth–Moon distance in kilometers. |
| **`DistDeg`** | Two-way path loss degradation relative to perigee (`0.00 dB` to `-2.29 dB`). |
| **`SkyDeg`** | Galactic sky noise SNR degradation at 50.1 MHz relative to `4,500 K` cold sky. |
| **`PolOff`** | Geometric spatial polarization offset ($0^\circ$–$90^\circ$) between horizontal linear antennas. |
| **`PolDeg`** | Theoretical polarization mismatch loss from `PolOff` (capped at `-20.00 dB`). |
| **`PathSky`** | `DistDeg + SkyDeg`. Represents the best-case alignment ceiling when active Faraday rotation sweeps polarization through peaks and nulls. |
| **`Tot+Pol`** | `DistDeg + SkyDeg + PolDeg`. Represents steady-state loss during quiet nighttime low-TEC periods when Faraday rotation stops and fixed geometric alignment dominates. |
| **`Dopp(Hz)`** | Total two-way EME Doppler shift at 50.1 MHz (`+` = approaching, `-` = receding). |
| **`SunSep`** | Angular separation between the Sun and Moon (`SUN!` warning when `< 25.0°`). |

### Best-Window Pass Summary Columns

| Column | Description |
| :--- | :--- |
| **`Pass`** | Sequential pass number within the requested date window. |
| **`Start UTC` / `End UTC`** | First and last mutually visible timestamps in the pass. |
| **`Dur`** | Total duration of mutual visibility (`XhYYm`). |
| **`Peak (Faraday)`** | Minimum `PathSky` loss during active Faraday rotation—occurs when the ionosphere momentarily twists the wave into alignment (`~0 dB` polarization loss). |
| **`Avg Faraday (-3dB)`** | Realistic median loss (`PathSky + 3.0 dB`) expected during random Faraday rotation cycling ($\cos^2(45^\circ) = 0.5$). |
| **`Worst Faraday (-20dB)`** | Worst-case cross-polarized null floor (`PathSky + 20.0 dB`) when Faraday rotation twists the wave 90° out of alignment with a linear Yagi. |
| **`Steady (Low-TEC)`** | Minimum `Tot+Pol` loss during low-TEC conditions (e.g., late night) when Faraday rotation ceases and signal strength is governed solely by fixed geometric `PolOff`. |
| **`Min SunSep`** | Closest Sun–Moon angular separation during the pass (`SUN!` if `< 25.0°`). |

---

## License

Open-source for amateur radio and educational use.
