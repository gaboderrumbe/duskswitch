/* Sun position (NOAA algorithm). All times in UTC. */
#ifndef SUN_H
#define SUN_H

#include <windows.h>
#include <math.h>

#define DEG (3.14159265358979323846 / 180.0)

/* Solar elevation in degrees at a UTC instant, latitude N+ and longitude E+. */
static double solar_elevation(const SYSTEMTIME *utc, double lat, double lon)
{
    FILETIME ft;
    SystemTimeToFileTime(utc, &ft);
    ULONGLONG t100 = ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    double jd = t100 / 864000000000.0 + 2305813.5;
    double T = (jd - 2451545.0) / 36525.0;

    double L0 = fmod(280.46646 + T * (36000.76983 + T * 0.0003032), 360.0);
    double M = (357.52911 + T * (35999.05029 - 0.0001537 * T)) * DEG;
    double e = 0.016708634 - T * (0.000042037 + 0.0000001267 * T);
    double C = sin(M) * (1.914602 - T * (0.004817 + 0.000014 * T))
             + sin(2 * M) * (0.019993 - 0.000101 * T)
             + sin(3 * M) * 0.000289;
    double om = (125.04 - 1934.136 * T) * DEG;
    double lambda = (L0 + C - 0.00569 - 0.00478 * sin(om)) * DEG;
    double eps = (23 + (26 + (21.448 - T * (46.815 + T * (0.00059 - T * 0.001813))) / 60) / 60
                  + 0.00256 * cos(om)) * DEG;
    double decl = asin(sin(eps) * sin(lambda));

    double y = tan(eps / 2) * tan(eps / 2);
    double l = L0 * DEG;
    double eot = 4 / DEG * (y * sin(2 * l) - 2 * e * sin(M) + 4 * e * y * sin(M) * cos(2 * l)
                            - 0.5 * y * y * sin(4 * l) - 1.25 * e * e * sin(2 * M));

    double min = utc->wHour * 60 + utc->wMinute + utc->wSecond / 60.0;
    double tst = fmod(min + eot + 4 * lon + 2880.0, 1440.0);
    double ha = (tst / 4 - 180) * DEG;

    return asin(sin(lat * DEG) * sin(decl) + cos(lat * DEG) * cos(decl) * cos(ha)) / DEG;
}

/* -0.833: refraction plus the radius of the solar disc. */
static int is_daytime(const SYSTEMTIME *utc, double lat, double lon)
{
    return solar_elevation(utc, lat, lon) > -0.833;
}

/* Sunrise and sunset on the local date, in minutes after midnight; -1 if it does not happen. */
static void sun_times(const SYSTEMTIME *local, double lat, double lon, int *sunrise, int *sunset)
{
    int before = -1;
    *sunrise = *sunset = -1;
    for (int m = 0; m < 1440; m++) {
        SYSTEMTIME l = *local, u;
        l.wHour = m / 60;
        l.wMinute = m % 60;
        l.wSecond = l.wMilliseconds = 0;
        if (!TzSpecificLocalTimeToSystemTime(NULL, &l, &u))
            continue;
        int day = is_daytime(&u, lat, lon);
        if (before == 0 && day)
            *sunrise = m;
        if (before == 1 && !day)
            *sunset = m;
        before = day;
    }
}

#endif
