#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DEG2RAD(d) ((d) * M_PI / 180.0)
#define RAD2DEG(r) ((r) * 180.0 / M_PI)

// 6m (50.1 MHz) EME Constants
#define FREQ_MHZ            50.1
#define SPEED_OF_LIGHT      299792.458 // km/s
#define WAVELENGTH_FT       (983.571056 / FREQ_MHZ) // ~19.632 ft at 50.1 MHz
#define EARTH_RADIUS_KM     6378.14
#define PERIGEE_KM          356500.0
#define T_SKY_COLD          4500.0     // Cold galactic pole sky temp at 50.1 MHz (Kelvin)
#define T_RX_6M             75.0       // Typical 6m LNA/receiver noise temp (~1.0 dB NF)
#define SUN_WARN_DEG        25.0       // Sun-Moon separation warning threshold
#define NIGHT_SUN_EL_DEG    -12.0      // Nautical twilight threshold for low-TEC stability
#define MAX_POL_LOSS_DB     20.0       // Realistic Yagi cross-pol isolation cap (dB)
#define MIN_GND_GAIN_DB     -8.0       // Realistic terrain null floor (dB per station)
#define MIN_GRAZING_EL_DEG  0.25       // Effective grazing elevation for slightly negative horizon angles
#define FARADAY_AVG_LOSS_DB 3.0        // Median polarization loss during random Faraday rotation (dB)
#define MAX_PASSES          256
#define MAX_PASS_STEPS      2048

typedef struct {
    double az;           // Topocentric Azimuth in degrees (0-360)
    double el;           // Topocentric Elevation in degrees (-90 to 90)
    double dist_km;      // Geocentric distance in km
    double topo_dist_km; // Topocentric distance from observer to Moon in km
    double ra_deg;       // Topocentric Right Ascension in degrees (0-360)
    double dec_deg;      // Topocentric Declination in degrees (-90 to 90)
    double parallactic;  // Topocentric Parallactic angle in degrees (-180 to 180)
} MoonPos;

typedef struct {
    double ra_deg;
    double dec_deg;
} EqPos;

typedef struct {
    char time_str[20];
    double my_az;
    double my_el;
    double dx_az;
    double dx_el;
    double dist_deg;
    double sky_deg;
    double gnd_gain;
    double pol_off;
    double pol_deg;
    double path_sky;
    double tot_pol;
    double dopp_hz;
    const char *tec_regime;
    double sun_sep;
    const char *sun_flag;
} StepRow;

typedef struct {
    time_t start_t;
    time_t end_t;
    time_t best_pathsky_t;
    double min_pathsky_deg;
    time_t best_totpol_t;
    double min_totpol_deg;
    double min_sun_sep;
    int total_steps;
    int night_steps;
    int has_above_horizon;
} PassSummary;

double norm360(double deg) {
    deg = fmod(deg, 360.0);
    if (deg < 0.0) deg += 360.0;
    return deg;
}

int grid_to_latlon(const char *grid, double *lat, double *lon) {
    size_t len = strlen(grid);
    if (len != 4 && len != 6) return 0;

    char f1 = toupper((unsigned char)grid[0]);
    char f2 = toupper((unsigned char)grid[1]);
    char s1 = grid[2];
    char s2 = grid[3];

    if (f1 < 'A' || f1 > 'R' || f2 < 'A' || f2 > 'R' || !isdigit((unsigned char)s1) || !isdigit((unsigned char)s2)) {
        return 0;
    }

    double base_lon = (f1 - 'A') * 20.0 - 180.0 + (s1 - '0') * 2.0;
    double base_lat = (f2 - 'A') * 10.0 - 90.0  + (s2 - '0') * 1.0;

    if (len == 4) {
        *lon = base_lon + 1.0;
        *lat = base_lat + 0.5;
        return 1;
    }

    char sub1 = toupper((unsigned char)grid[4]);
    char sub2 = toupper((unsigned char)grid[5]);
    if (sub1 < 'A' || sub1 > 'X' || sub2 < 'A' || sub2 > 'X') {
        return 0;
    }

    *lon = base_lon + (sub1 - 'A') * (2.0 / 24.0) + (1.0 / 24.0);
    *lat = base_lat + (sub2 - 'A') * (1.0 / 24.0) + (1.0 / 48.0);
    return 1;
}

int parse_utc_date(const char *date_str, int end_of_day, int step_min, time_t *out_time) {
    int y, m, d;
    if (sscanf(date_str, "%d-%d-%d", &y, &m, &d) != 3) return 0;
    if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31) return 0;

    int yr = y - (m <= 2);
    const int era = (yr >= 0 ? yr : yr - 399) / 400;
    const unsigned yoe = (unsigned)(yr - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long long days = (long long)era * 146097 + (long long)doe - 719468;

    long long sec = days * 86400LL;
    if (end_of_day) {
        sec += 86400LL - (long long)step_min * 60LL;
    }
    *out_time = (time_t)sec;
    return 1;
}

double unix_to_jd(time_t t) {
    return (double)t / 86400.0 + 2440587.5;
}

double angular_separation(double ra1_deg, double dec1_deg, double ra2_deg, double dec2_deg) {
    double ra1 = DEG2RAD(ra1_deg);
    double dec1 = DEG2RAD(dec1_deg);
    double ra2 = DEG2RAD(ra2_deg);
    double dec2 = DEG2RAD(dec2_deg);

    double cos_sep = sin(dec1) * sin(dec2) + cos(dec1) * cos(dec2) * cos(ra1 - ra2);
    if (cos_sep > 1.0) cos_sep = 1.0;
    if (cos_sep < -1.0) cos_sep = -1.0;
    return RAD2DEG(acos(cos_sep));
}

EqPos calc_sun(double jd) {
    double d = jd - 2451543.5;

    double w = norm360(282.9404 + 4.70935E-5 * d);
    double e = 0.016709 - 1.151E-9 * d;
    double M = norm360(356.0470 + 0.9856002585 * d);

    double M_rad = DEG2RAD(M);
    double E = M_rad + e * sin(M_rad) * (1.0 + e * cos(M_rad));

    double xv = cos(E) - e;
    double yv = sqrt(1.0 - e * e) * sin(E);

    double v = RAD2DEG(atan2(yv, xv));
    double lonsun = norm360(v + w);
    double lonsun_rad = DEG2RAD(lonsun);

    double oblecl = DEG2RAD(23.4393 - 3.563E-7 * d);

    double xeq = cos(lonsun_rad);
    double yeq = sin(lonsun_rad) * cos(oblecl);
    double zeq = sin(lonsun_rad) * sin(oblecl);

    EqPos sun;
    sun.ra_deg = norm360(RAD2DEG(atan2(yeq, xeq)));
    sun.dec_deg = RAD2DEG(atan2(zeq, sqrt(xeq * xeq + yeq * yeq)));
    return sun;
}

double calc_sun_el(double jd, EqPos sun, double lat_deg, double lon_deg) {
    double gmst = norm360(280.46061837 + 360.98564736629 * (jd - 2451545.0));
    double lst = norm360(gmst + lon_deg);
    double lha = DEG2RAD(norm360(lst - sun.ra_deg));

    double lat_rad = DEG2RAD(lat_deg);
    double dec_rad = DEG2RAD(sun.dec_deg);

    double sin_el = sin(lat_rad) * sin(dec_rad) + cos(lat_rad) * cos(dec_rad) * cos(lha);
    if (sin_el > 1.0) sin_el = 1.0;
    if (sin_el < -1.0) sin_el = -1.0;
    return RAD2DEG(asin(sin_el));
}

void eq_to_galactic(double ra_deg, double dec_deg, double *l_deg, double *b_deg) {
    double ra = DEG2RAD(ra_deg);
    double dec = DEG2RAD(dec_deg);

    double ra_gp = DEG2RAD(192.85948);
    double dec_gp = DEG2RAD(27.12825);
    double l_ncp = DEG2RAD(122.93192);

    double sin_b = sin(dec) * sin(dec_gp) + cos(dec) * cos(dec_gp) * cos(ra - ra_gp);
    if (sin_b > 1.0) sin_b = 1.0;
    if (sin_b < -1.0) sin_b = -1.0;
    double b = asin(sin_b);

    double y = cos(dec) * sin(ra - ra_gp);
    double x = sin(dec) * cos(dec_gp) - cos(dec) * sin(dec_gp) * cos(ra - ra_gp);
    double l = l_ncp - atan2(y, x);

    *l_deg = norm360(RAD2DEG(l));
    *b_deg = RAD2DEG(b);
}

double calc_sky_temp_50mhz(double ra_deg, double dec_deg) {
    double l, b;
    eq_to_galactic(ra_deg, dec_deg, &l, &b);

    double l_wrap = (l > 180.0) ? (l - 360.0) : l;

    double t_408 = 21.0;
    double lon_factor = 0.55 + 0.45 * cos(DEG2RAD(l_wrap));
    double disk = 42.0 * lon_factor * exp(-(b * b) / (2.0 * 9.0 * 9.0));

    double gc_dist2 = (l_wrap / 16.0) * (l_wrap / 16.0) + (b / 7.5) * (b / 7.5);
    double gc = 310.0 * exp(-0.5 * gc_dist2);

    double dl_cyg = l_wrap - 80.0;
    double db_cyg = b - 2.0;
    double cyg = 65.0 * exp(-0.5 * ((dl_cyg / 12.0) * (dl_cyg / 12.0) + (db_cyg / 8.0) * (db_cyg / 8.0)));

    double dl_nps = l_wrap - 30.0;
    double db_nps = b - 20.0;
    double nps = 28.0 * exp(-0.5 * ((dl_nps / 18.0) * (dl_nps / 18.0) + (db_nps / 15.0) * (db_nps / 15.0)));

    t_408 += disk + gc + cyg + nps;

    double scale_factor = pow(408.0 / 50.1, 2.55);
    return t_408 * scale_factor;
}

MoonPos calc_moon(double jd, double lat_deg, double lon_deg) {
    double d = jd - 2451543.5;

    double N = norm360(125.1228 - 0.0529538083 * d);
    double i = 5.1454;
    double w = norm360(318.0634 + 0.1643573223 * d);
    double a = 60.2666;
    double e = 0.054900;
    double M = norm360(115.3654 + 13.0649929509 * d);

    double M_rad = DEG2RAD(M);
    double E = M_rad + e * sin(M_rad) * (1.0 + e * cos(M_rad));
    for (int iter = 0; iter < 5; iter++) {
        E = E - (E - e * sin(E) - M_rad) / (1.0 - e * cos(E));
    }

    double xv = a * (cos(E) - e);
    double yv = a * (sqrt(1.0 - e * e) * sin(E));
    double v = RAD2DEG(atan2(yv, xv));
    double r = sqrt(xv * xv + yv * yv);

    double N_rad = DEG2RAD(N);
    double vw_rad = DEG2RAD(v + w);
    double i_rad = DEG2RAD(i);

    double xh = r * (cos(N_rad) * cos(vw_rad) - sin(N_rad) * sin(vw_rad) * cos(i_rad));
    double yh = r * (sin(N_rad) * cos(vw_rad) + cos(N_rad) * sin(vw_rad) * cos(i_rad));
    double zh = r * (sin(vw_rad) * sin(i_rad));

    double lon_ecl = norm360(RAD2DEG(atan2(yh, xh)));
    double lat_ecl = RAD2DEG(atan2(zh, sqrt(xh * xh + yh * yh)));

    double Ms = norm360(356.0470 + 0.9856002585 * d);
    double ws = norm360(282.9404 + 4.70935E-5 * d);
    double Ls = norm360(Ms + ws);
    double Lm = norm360(N + w + M);
    double D  = norm360(Lm - Ls);
    double F  = norm360(Lm - N);

    lon_ecl += -1.274 * sin(DEG2RAD(M - 2.0 * D))
               +0.658 * sin(DEG2RAD(2.0 * D))
               -0.186 * sin(DEG2RAD(Ms))
               -0.059 * sin(DEG2RAD(2.0 * M - 2.0 * D))
               -0.057 * sin(DEG2RAD(M - 2.0 * D + Ms))
               +0.053 * sin(DEG2RAD(M + 2.0 * D))
               +0.046 * sin(DEG2RAD(2.0 * D - Ms))
               +0.041 * sin(DEG2RAD(M - Ms))
               -0.035 * sin(DEG2RAD(D))
               -0.031 * sin(DEG2RAD(M + Ms));

    lat_ecl += -0.173 * sin(DEG2RAD(F - 2.0 * D))
               -0.055 * sin(DEG2RAD(M - F - 2.0 * D))
               -0.046 * sin(DEG2RAD(M + F - 2.0 * D))
               +0.033 * sin(DEG2RAD(F + 2.0 * D));

    r += -0.58 * cos(DEG2RAD(M - 2.0 * D))
         -0.46 * cos(DEG2RAD(2.0 * D));

    double oblecl = DEG2RAD(23.4393 - 3.563E-7 * d);
    double lon_ecl_rad = DEG2RAD(lon_ecl);
    double lat_ecl_rad = DEG2RAD(lat_ecl);

    double xe = cos(lon_ecl_rad) * cos(lat_ecl_rad);
    double ye = sin(lon_ecl_rad) * cos(lat_ecl_rad);
    double ze = sin(lat_ecl_rad);

    double xeq = xe;
    double yeq = ye * cos(oblecl) - ze * sin(oblecl);
    double zeq = ye * sin(oblecl) + ze * cos(oblecl);

    double ra_geoc = norm360(RAD2DEG(atan2(yeq, xeq)));
    double dec_geoc = RAD2DEG(atan2(zeq, sqrt(xeq * xeq + yeq * yeq)));

    // Convert to Topocentric Equatorial Coordinates (accounting for diurnal parallax)
    double gmst = norm360(280.46061837 + 360.98564736629 * (jd - 2451545.0));
    double lst = norm360(gmst + lon_deg);
    double lst_rad = DEG2RAD(lst);
    double lat_rad = DEG2RAD(lat_deg);

    // Geocentric Moon position vector in Earth radii
    double xm = r * xeq;
    double ym = r * yeq;
    double zm = r * zeq;

    // Observer geocentric position vector in Earth radii (oblate Earth approximation)
    double f_earth = 1.0 / 298.257223563;
    double e2 = 2.0 * f_earth - f_earth * f_earth;
    double sin_lat = sin(lat_rad);
    double cos_lat = cos(lat_rad);
    double C = 1.0 / sqrt(1.0 - e2 * sin_lat * sin_lat);
    double S = C * (1.0 - e2);

    double xo = C * cos_lat * cos(lst_rad);
    double yo = C * cos_lat * sin(lst_rad);
    double zo = S * sin_lat;

    // Topocentric vector from observer to Moon (in Earth radii)
    double dx = xm - xo;
    double dy = ym - yo;
    double dz = zm - zo;
    double topo_r = sqrt(dx * dx + dy * dy + dz * dz);

    double ra_topo = norm360(RAD2DEG(atan2(dy, dx)));
    double dec_topo = RAD2DEG(asin(dz / topo_r));
    double dec_topo_rad = DEG2RAD(dec_topo);
    double lha_topo = DEG2RAD(norm360(lst - ra_topo));

    // Topocentric Azimuth, Elevation, and Parallactic Angle (q)
    double sin_el = sin(lat_rad) * sin(dec_topo_rad) + cos(lat_rad) * cos(dec_topo_rad) * cos(lha_topo);
    if (sin_el > 1.0) sin_el = 1.0;
    if (sin_el < -1.0) sin_el = -1.0;
    double el_topo = asin(sin_el);

    double y_az = -sin(lha_topo);
    double x_az = cos(lat_rad) * tan(dec_topo_rad) - sin(lat_rad) * cos(lha_topo);
    double az = norm360(RAD2DEG(atan2(y_az, x_az)));

    double y_q = sin(lha_topo);
    double x_q = tan(lat_rad) * cos(dec_topo_rad) - sin(dec_topo_rad) * cos(lha_topo);
    double q_deg = RAD2DEG(atan2(y_q, x_q));

    MoonPos pos;
    pos.az = az;
    pos.el = RAD2DEG(el_topo);
    pos.dist_km = r * EARTH_RADIUS_KM;
    pos.topo_dist_km = topo_r * EARTH_RADIUS_KM;
    pos.ra_deg = ra_topo;
    pos.dec_deg = dec_topo;
    pos.parallactic = q_deg;
    return pos;
}

double calc_doppler_hz(double jd, double my_lat, double my_lon, double dx_lat, double dx_lon) {
    double dt_sec = 30.0;
    double dt_days = dt_sec / 86400.0;
    MoonPos my_minus = calc_moon(jd - dt_days, my_lat, my_lon);
    MoonPos my_plus  = calc_moon(jd + dt_days, my_lat, my_lon);
    double v_my = (my_plus.topo_dist_km - my_minus.topo_dist_km) / (2.0 * dt_sec);
    MoonPos dx_minus = calc_moon(jd - dt_days, dx_lat, dx_lon);
    MoonPos dx_plus  = calc_moon(jd + dt_days, dx_lat, dx_lon);
    double v_dx = (dx_plus.topo_dist_km - dx_minus.topo_dist_km) / (2.0 * dt_sec);
    return -(FREQ_MHZ * 1e6 / SPEED_OF_LIGHT) * (v_my + v_dx);
}

double calc_ground_gain_db(double height_ft, double el_deg) {
    if (height_ft <= 0.0) return 0.0;
    double eff_el = (el_deg < MIN_GRAZING_EL_DEG) ? MIN_GRAZING_EL_DEG : el_deg;
    double phase = (2.0 * M_PI * height_ft / WAVELENGTH_FT) * sin(DEG2RAD(eff_el));
    double factor = 2.0 * fabs(sin(phase));
    if (factor <= 1e-4) return MIN_GND_GAIN_DB;
    double gain = 20.0 * log10(factor);
    return (gain < MIN_GND_GAIN_DB) ? MIN_GND_GAIN_DB : gain;
}

void print_lobe_peaks(const char *call, double height_ft) {
    printf("%s Lobe Peaks (%.0fft): ", call, height_ft);
    if (height_ft <= 0.0) {
        printf("Free-space (0.00 dB)\n");
        return;
    }
    int count = 0;
    for (int n = 0; n < 20; n++) {
        double sin_el = ((2.0 * n + 1.0) * WAVELENGTH_FT) / (4.0 * height_ft);
        if (sin_el > 1.0) break;
        if (count > 0) printf(", ");
        if (count >= 6) {
            printf("...");
            break;
        }
        printf("%.1f°", RAD2DEG(asin(sin_el)));
        count++;
    }
    if (count == 0) {
        printf("None (antenna height < 0.25 wavelengths / %.1f ft)\n", WAVELENGTH_FT * 0.25);
    } else {
        printf(" (+6.02 dB each)\n");
    }
}

double calc_spatial_pol_offset(double q_my, double q_dx) {
    double diff = fabs(fmod(q_my - q_dx, 180.0));
    if (diff > 90.0) diff = 180.0 - diff;
    return diff;
}

double calc_pol_degradation(double pol_offset_deg) {
    double cos_val = cos(DEG2RAD(pol_offset_deg));
    if (cos_val <= 0.0) return MAX_POL_LOSS_DB;
    double loss = -20.0 * log10(cos_val);
    return (loss > MAX_POL_LOSS_DB) ? MAX_POL_LOSS_DB : loss;
}

double calc_dist_degradation(double dist_km) {
    if (dist_km <= PERIGEE_KM) return 0.0;
    return 40.0 * log10(dist_km / PERIGEE_KM);
}

double calc_sky_degradation(double t_sky) {
    if (t_sky <= T_SKY_COLD) return 0.0;
    return 10.0 * log10((t_sky + T_RX_6M) / (T_SKY_COLD + T_RX_6M));
}

void to_upper_str(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}

void format_utc(time_t t, char *buf, size_t len) {
    struct tm *utc = gmtime(&t);
    strftime(buf, len, "%Y-%m-%d %H:%M", utc);
}

void format_signed_db(double loss_db, char *buf, size_t len) {
    double net = -loss_db;
    if (fabs(net) < 0.005) net = 0.0;
    snprintf(buf, len, "%+6.2fdB", net);
}

void print_step_rows(const StepRow *rows, int count) {
    for (int i = 0; i < count; i++) {
        char my_pos[20], dx_pos[20], ps_str[12], tp_str[12];
        snprintf(my_pos, sizeof(my_pos), "%5.1f / %4.1f", rows[i].my_az, rows[i].my_el);
        snprintf(dx_pos, sizeof(dx_pos), "%5.1f / %4.1f", rows[i].dx_az, rows[i].dx_el);
        format_signed_db(rows[i].path_sky, ps_str, sizeof(ps_str));
        format_signed_db(rows[i].tot_pol, tp_str, sizeof(tp_str));

        printf("%-16s | %-13s | %-13s | -%4.2fdB | -%4.2fdB | %+5.2fdB | %5.1f° | -%5.2fdB | %-8s | %-8s | %+5.0fHz | %-5s | %5.1f° %-4s\n",
               rows[i].time_str, my_pos, dx_pos, rows[i].dist_deg, rows[i].sky_deg,
               rows[i].gnd_gain, rows[i].pol_off, rows[i].pol_deg, ps_str, tp_str,
               rows[i].dopp_hz, rows[i].tec_regime, rows[i].sun_sep, rows[i].sun_flag);
    }
}

int main() {
    char my_call[16], my_grid[8];
    char dx_call[16], dx_grid[8];
    char start_date_str[16], end_date_str[16];
    double my_lat, my_lon, dx_lat, dx_lon;
    double my_min_el = 0.0, my_max_el = 90.0, my_ant_ft = 0.0;
    double dx_min_el = 0.0, dx_max_el = 90.0, dx_ant_ft = 0.0;
    int step_min = 15;
    time_t start_t, end_t;

    printf("Enter Your Call Sign: ");
    if (scanf("%15s", my_call) != 1) return 1;
    printf("Enter Your 4- or 6-char Grid (e.g., EM46 or EM46ab): ");
    if (scanf("%7s", my_grid) != 1) return 1;
    printf("Your Minimum Moon Elevation (deg): ");
    if (scanf("%lf", &my_min_el) != 1) my_min_el = 0.0;
    printf("Your Maximum Moon Elevation (deg): ");
    if (scanf("%lf", &my_max_el) != 1) my_max_el = 90.0;
    printf("Your Antenna Height Above Ground in ft (0 for free-space): ");
    if (scanf("%lf", &my_ant_ft) != 1 || my_ant_ft < 0.0) my_ant_ft = 0.0;

    printf("Enter DX Call Sign: ");
    if (scanf("%15s", dx_call) != 1) return 1;
    printf("Enter DX 4- or 6-char Grid (e.g., JO62 or JO62cd): ");
    if (scanf("%7s", dx_grid) != 1) return 1;
    printf("DX Minimum Moon Elevation (deg): ");
    if (scanf("%lf", &dx_min_el) != 1) dx_min_el = 0.0;
    printf("DX Maximum Moon Elevation (deg): ");
    if (scanf("%lf", &dx_max_el) != 1) dx_max_el = 90.0;
    printf("DX Antenna Height Above Ground in ft (0 for free-space): ");
    if (scanf("%lf", &dx_ant_ft) != 1 || dx_ant_ft < 0.0) dx_ant_ft = 0.0;

    printf("Enter Start Date UTC (YYYY-MM-DD): ");
    if (scanf("%15s", start_date_str) != 1) return 1;
    printf("Enter End Date UTC   (YYYY-MM-DD): ");
    if (scanf("%15s", end_date_str) != 1) return 1;
    printf("Enter Step Interval in minutes (e.g., 5, 10, 15): ");
    if (scanf("%d", &step_min) != 1 || step_min < 1 || step_min > 1440) {
        fprintf(stderr, "Error: Step interval must be between 1 and 1440 minutes.\n");
        return 1;
    }

    to_upper_str(my_call);
    to_upper_str(my_grid);
    to_upper_str(dx_call);
    to_upper_str(dx_grid);

    if (!grid_to_latlon(my_grid, &my_lat, &my_lon) || !grid_to_latlon(dx_grid, &dx_lat, &dx_lon)) {
        fprintf(stderr, "Error: Invalid 4- or 6-character Maidenhead grid format (e.g., EM46 or EM46ab).\n");
        return 1;
    }
    if (!parse_utc_date(start_date_str, 0, step_min, &start_t) ||
        !parse_utc_date(end_date_str, 1, step_min, &end_t)) {
        fprintf(stderr, "Error: Invalid date format. Use YYYY-MM-DD (year >= 1970).\n");
        return 1;
    }
    if (end_t < start_t) {
        fprintf(stderr, "Error: End date must be on or after start date.\n");
        return 1;
    }
    if (my_max_el < my_min_el || dx_max_el < dx_min_el) {
        fprintf(stderr, "Error: Maximum elevation must be >= minimum elevation.\n");
        return 1;
    }

    int step_sec = step_min * 60;
    char end_label[20];
    format_utc(end_t, end_label, sizeof(end_label));

    printf("\n=== 6m (%.1f MHz) EME Planner: %s (%s) <-> %s (%s) ===\n",
           FREQ_MHZ, my_call, my_grid, dx_call, dx_grid);
    printf("Window: %s 00:00 UTC to %s UTC (Step: %d min)\n", start_date_str, end_label, step_min);
    printf("%s: El %.1f-%.1f°, Ant %.0fft | %s: El %.1f-%.1f°, Ant %.0fft | Night SunEl <= %.0f°\n",
           my_call, my_min_el, my_max_el, my_ant_ft, dx_call, dx_min_el, dx_max_el, dx_ant_ft, NIGHT_SUN_EL_DEG);
    print_lobe_peaks(my_call, my_ant_ft);
    print_lobe_peaks(dx_call, dx_ant_ft);
    printf("\n");

    printf("%-16s | %-13s | %-13s | %-7s | %-7s | %-8s | %-6s | %-8s | %-8s | %-8s | %-7s | %-5s | %-11s\n",
           "UTC Time", "My Az / El", "DX Az / El", "DistDeg", "SkyDeg", "GndGain", "PolOff", "PolDeg", "PathSky", "Tot+Pol", "DoppHz", "TEC", "SunSep");
    printf("-----------------------------------------------------------------------------------------------------------------------------------------------------------\n");

    PassSummary passes[MAX_PASSES];
    StepRow pass_rows[MAX_PASS_STEPS];
    int pass_row_count = 0;
    int pass_count = 0;
    int in_pass = 0;
    int found = 0;

    for (time_t curr_t = start_t; curr_t <= end_t; curr_t += step_sec) {
        double jd = unix_to_jd(curr_t);
        MoonPos my_moon = calc_moon(jd, my_lat, my_lon);
        MoonPos dx_moon = calc_moon(jd, dx_lat, dx_lon);

        int my_ok = (my_moon.el >= my_min_el && my_moon.el <= my_max_el);
        int dx_ok = (dx_moon.el >= dx_min_el && dx_moon.el <= dx_max_el);

        if (my_ok && dx_ok) {
            double dist_deg = calc_dist_degradation(my_moon.dist_km);
            double t_sky    = calc_sky_temp_50mhz(my_moon.ra_deg, my_moon.dec_deg);
            double sky_deg  = calc_sky_degradation(t_sky);
            double gnd_gain = calc_ground_gain_db(my_ant_ft, my_moon.el) + calc_ground_gain_db(dx_ant_ft, dx_moon.el);
            double pol_off  = calc_spatial_pol_offset(my_moon.parallactic, dx_moon.parallactic);
            double pol_deg  = calc_pol_degradation(pol_off);

            double path_sky = dist_deg + sky_deg - gnd_gain;
            double tot_pol  = path_sky + pol_deg;
            double dopp_hz  = calc_doppler_hz(jd, my_lat, my_lon, dx_lat, dx_lon);

            EqPos sun = calc_sun(jd);
            double sun_sep = angular_separation(my_moon.ra_deg, my_moon.dec_deg, sun.ra_deg, sun.dec_deg);
            const char *sun_flag = (sun_sep < SUN_WARN_DEG) ? "SUN!" : "";

            double my_sun_el = calc_sun_el(jd, sun, my_lat, my_lon);
            double dx_sun_el = calc_sun_el(jd, sun, dx_lat, dx_lon);
            int is_night = (my_sun_el <= NIGHT_SUN_EL_DEG && dx_sun_el <= NIGHT_SUN_EL_DEG);
            const char *tec_regime = is_night ? "Night" : ((my_sun_el <= 0.0 && dx_sun_el <= 0.0) ? "Twil" : "Day");
            int both_above_horizon = (my_moon.el > 0.0 && dx_moon.el > 0.0);

            if (!in_pass && pass_count < MAX_PASSES) {
                in_pass = 1;
                pass_row_count = 0;
                passes[pass_count].start_t = curr_t;
                passes[pass_count].end_t = curr_t;
                passes[pass_count].best_pathsky_t = curr_t;
                passes[pass_count].min_pathsky_deg = path_sky;
                passes[pass_count].best_totpol_t = curr_t;
                passes[pass_count].min_totpol_deg = tot_pol;
                passes[pass_count].min_sun_sep = sun_sep;
                passes[pass_count].total_steps = 1;
                passes[pass_count].night_steps = is_night ? 1 : 0;
                passes[pass_count].has_above_horizon = both_above_horizon;
            } else if (in_pass) {
                passes[pass_count].end_t = curr_t;
                passes[pass_count].total_steps++;
                if (is_night) passes[pass_count].night_steps++;
                if (both_above_horizon) passes[pass_count].has_above_horizon = 1;
                if (path_sky < passes[pass_count].min_pathsky_deg) {
                    passes[pass_count].min_pathsky_deg = path_sky;
                    passes[pass_count].best_pathsky_t = curr_t;
                }
                if (tot_pol < passes[pass_count].min_totpol_deg) {
                    passes[pass_count].min_totpol_deg = tot_pol;
                    passes[pass_count].best_totpol_t = curr_t;
                }
                if (sun_sep < passes[pass_count].min_sun_sep) {
                    passes[pass_count].min_sun_sep = sun_sep;
                }
            }

            if (in_pass && pass_row_count < MAX_PASS_STEPS) {
                format_utc(curr_t, pass_rows[pass_row_count].time_str, sizeof(pass_rows[pass_row_count].time_str));
                pass_rows[pass_row_count].my_az = my_moon.az;
                pass_rows[pass_row_count].my_el = my_moon.el;
                pass_rows[pass_row_count].dx_az = dx_moon.az;
                pass_rows[pass_row_count].dx_el = dx_moon.el;
                pass_rows[pass_row_count].dist_deg = dist_deg;
                pass_rows[pass_row_count].sky_deg = sky_deg;
                pass_rows[pass_row_count].gnd_gain = gnd_gain;
                pass_rows[pass_row_count].pol_off = pol_off;
                pass_rows[pass_row_count].pol_deg = pol_deg;
                pass_rows[pass_row_count].path_sky = path_sky;
                pass_rows[pass_row_count].tot_pol = tot_pol;
                pass_rows[pass_row_count].dopp_hz = dopp_hz;
                pass_rows[pass_row_count].tec_regime = tec_regime;
                pass_rows[pass_row_count].sun_sep = sun_sep;
                pass_rows[pass_row_count].sun_flag = sun_flag;
                pass_row_count++;
            }
        } else {
            if (in_pass) {
                if (passes[pass_count].has_above_horizon) {
                    print_step_rows(pass_rows, pass_row_count);
                    found += pass_row_count;
                    pass_count++;
                }
                pass_row_count = 0;
                in_pass = 0;
            }
        }
    }
    if (in_pass) {
        if (passes[pass_count].has_above_horizon) {
            print_step_rows(pass_rows, pass_row_count);
            found += pass_row_count;
            pass_count++;
        }
    }

    if (found == 0 || pass_count == 0) {
        printf("No mutual above-horizon moon visibility found matching both elevation windows.\n");
        return 0;
    }

    printf("\n=== Best-Window Pass Summary (%d Pass%s Found) ===\n",
           pass_count, (pass_count == 1) ? "" : "es");
    printf("%-4s | %-16s | %-16s | %-6s | %-6s | %-20s | %-20s | %-21s | %-22s | %-11s\n",
           "Pass", "Start UTC", "End UTC", "Dur", "Night%", "Peak (Faraday)", "Avg Faraday (-3dB)", "Worst Faraday (-20dB)", "Steady (Low-TEC)", "Min SunSep");
    printf("-----------------------------------------------------------------------------------------------------------------------------------------------------------------------\n");

    int overall_best_idx = 0;
    for (int p = 0; p < pass_count; p++) {
        if (passes[p].min_pathsky_deg < passes[overall_best_idx].min_pathsky_deg) {
            overall_best_idx = p;
        }
        char s_buf[20], e_buf[20], bps_buf[20], btp_buf[20];
        char peak_col[32], avg_col[32], worst_col[32], steady_col[32], dur_col[32];
        char ps_val[12], avg_val[12], worst_val[12], steady_val[12];

        format_utc(passes[p].start_t, s_buf, sizeof(s_buf));
        format_utc(passes[p].end_t, e_buf, sizeof(e_buf));
        format_utc(passes[p].best_pathsky_t, bps_buf, sizeof(bps_buf));
        format_utc(passes[p].best_totpol_t, btp_buf, sizeof(btp_buf));

        int dur_min = (int)((passes[p].end_t - passes[p].start_t) / 60) + step_min;
        int night_pct = (passes[p].total_steps > 0)
                        ? (int)round(100.0 * passes[p].night_steps / passes[p].total_steps)
                        : 0;

        format_signed_db(passes[p].min_pathsky_deg, ps_val, sizeof(ps_val));
        format_signed_db(passes[p].min_pathsky_deg + FARADAY_AVG_LOSS_DB, avg_val, sizeof(avg_val));
        format_signed_db(passes[p].min_pathsky_deg + MAX_POL_LOSS_DB, worst_val, sizeof(worst_val));
        format_signed_db(passes[p].min_totpol_deg, steady_val, sizeof(steady_val));

        snprintf(dur_col, sizeof(dur_col), "%dh%02dm", dur_min / 60, dur_min % 60);
        snprintf(peak_col, sizeof(peak_col), "%s (%s)", bps_buf + 11, ps_val);
        snprintf(avg_col, sizeof(avg_col), "%s (%s)", bps_buf + 11, avg_val);
        snprintf(worst_col, sizeof(worst_col), "%s (%s)", bps_buf + 11, worst_val);
        snprintf(steady_col, sizeof(steady_col), "%s (%s)", btp_buf + 11, steady_val);

        const char *sun_warn = (passes[p].min_sun_sep < SUN_WARN_DEG) ? "SUN!" : "";
        printf("#%-3d | %-16s | %-16s | %-6s | %5d%% | %-20s | %-20s | %-21s | %-22s | %5.1f° %-4s\n",
               p + 1, s_buf, e_buf, dur_col, night_pct, peak_col, avg_col, worst_col, steady_col, passes[p].min_sun_sep, sun_warn);
    }

    char top_time[20], p_str[12], a_str[12], w_str[12], s_str[12];
    format_utc(passes[overall_best_idx].best_pathsky_t, top_time, sizeof(top_time));
    format_signed_db(passes[overall_best_idx].min_pathsky_deg, p_str, sizeof(p_str));
    format_signed_db(passes[overall_best_idx].min_pathsky_deg + FARADAY_AVG_LOSS_DB, a_str, sizeof(a_str));
    format_signed_db(passes[overall_best_idx].min_pathsky_deg + MAX_POL_LOSS_DB, w_str, sizeof(w_str));
    format_signed_db(passes[overall_best_idx].min_totpol_deg, s_str, sizeof(s_str));

    int best_night_pct = (passes[overall_best_idx].total_steps > 0)
                         ? (int)round(100.0 * passes[overall_best_idx].night_steps / passes[overall_best_idx].total_steps)
                         : 0;

    printf("\n-> Prime Window Overall: Pass #%d at %s UTC (%d%% Night | Peak Faraday: %s, Avg Faraday: %s, Worst Faraday: %s, Steady Low-TEC: %s)\n",
           overall_best_idx + 1, top_time, best_night_pct, p_str, a_str, w_str, s_str);

    return 0;
}
