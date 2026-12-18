#ifndef NTC10KF3950_H
#define NTC10KF3950_H

#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#define NTC_TEMP_MIN_C       (-40)
#define NTC_TEMP_MAX_C       125
#define NTC_TABLE_SIZE       166u
#define NTC_ADC_MAX          4095u

static const uint32_t NTC_ResistanceOhms[NTC_TABLE_SIZE] = {
    345275u, 322791u, 301925u, 282549u, 264549u, /* -40 to -36 C */
    247816u, 232254u, 217774u, 204292u, 191735u, /* -35 to -31 C */
    180032u, 169120u, 158941u, 149441u, 140571u, /* -30 to -26 C */
    132284u, 124522u, 117266u, 110480u, 104130u, /* -25 to -21 C */
    98185u, 92618u, 87402u, 82513u, 77927u, /* -20 to -16 C */
    73626u, 69588u, 65797u, 62237u, 58890u, /* -15 to -11 C */
    55744u, 52786u, 50002u, 47382u, 44916u, /* -10 to -6 C */
    42592u, 40400u, 38333u, 36385u, 34548u, /* -5 to -1 C */
    32814u, 31179u, 29636u, 28178u, 26800u, /* 0 to 4 C */
    25497u, 24263u, 23096u, 21992u, 20947u, /* 5 to 9 C */
    19958u, 19022u, 18135u, 17294u, 16498u, /* 10 to 14 C */
    15742u, 15025u, 14345u, 13699u, 13086u, /* 15 to 19 C */
    12504u, 11951u, 11426u, 10926u, 10452u, /* 20 to 24 C */
    10000u, 9570u, 9162u, 8773u, 8402u, /* 25 to 29 C */
    8049u, 7713u, 7393u, 7088u, 6797u, /* 30 to 34 C */
    6520u, 6255u, 6003u, 5762u, 5532u, /* 35 to 39 C */
    5313u, 5103u, 4903u, 4711u, 4529u, /* 40 to 44 C */
    4354u, 4187u, 4027u, 3874u, 3728u, /* 45 to 49 C */
    3588u, 3454u, 3326u, 3203u, 3086u, /* 50 to 54 C */
    2973u, 2865u, 2761u, 2662u, 2567u, /* 55 to 59 C */
    2476u, 2388u, 2304u, 2224u, 2146u, /* 60 to 64 C */
    2072u, 2001u, 1932u, 1866u, 1803u, /* 65 to 69 C */
    1742u, 1684u, 1628u, 1574u, 1522u, /* 70 to 74 C */
    1472u, 1424u, 1378u, 1333u, 1290u, /* 75 to 79 C */
    1249u, 1209u, 1171u, 1134u, 1099u, /* 80 to 84 C */
    1065u, 1032u, 1000u, 969u, 940u, /* 85 to 89 C */
    911u, 884u, 857u, 831u, 807u, /* 90 to 94 C */
    783u, 760u, 738u, 716u, 695u, /* 95 to 99 C */
    675u, 656u, 637u, 619u, 602u, /* 100 to 104 C */
    585u, 569u, 553u, 538u, 523u, /* 105 to 109 C */
    508u, 495u, 481u, 468u, 456u, /* 110 to 114 C */
    443u, 432u, 420u, 409u, 399u, /* 115 to 119 C */
    388u, 378u, 368u, 359u, 350u, /* 120 to 124 C */
    341u, /* 125 C */
};

/*
 * Convert thermistor resistance (Ohm) to temperature (degrees Celsius).
 * Binary search followed by linear interpolation between adjacent points.
 * Returns NAN if resistance is outside the nominal table or not finite.
 */
static inline float ntc_temp_from_resistance(float resistance_ohms)
{
    if (!(resistance_ohms <= (float)NTC_ResistanceOhms[0] &&
          resistance_ohms >= (float)NTC_ResistanceOhms[NTC_TABLE_SIZE - 1u]))
    {
        return NAN;
    }

    uint32_t lo = 0u;
    uint32_t hi = NTC_TABLE_SIZE - 1u;

    /* Resistance decreases as temperature increases. */
    while (hi - lo > 1u)
    {
        uint32_t mid = lo + (hi - lo) / 2u;

        if (resistance_ohms > (float)NTC_ResistanceOhms[mid])
            hi = mid;
        else
            lo = mid;
    }

    const float r_lo = (float)NTC_ResistanceOhms[lo];
    const float r_hi = (float)NTC_ResistanceOhms[hi];
    const float fraction = (r_lo - resistance_ohms) / (r_lo - r_hi);

    return (float)NTC_TEMP_MIN_C + (float)lo + fraction;
}


static inline float ntc_temp_from_adc(uint16_t adc, float fixed_resistor_ohms)
{
    if (adc == 0u || adc >= NTC_ADC_MAX ||
        !isfinite(fixed_resistor_ohms) || fixed_resistor_ohms <= 0.0f)
    {
        return NAN;
    }

    const float counts = (float)adc;
    const float remaining = (float)NTC_ADC_MAX - counts;

    const float resistance_ohms = fixed_resistor_ohms * counts / remaining;

    return ntc_temp_from_resistance(resistance_ohms);
}

#endif 