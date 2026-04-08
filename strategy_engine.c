#include <stdio.h>
#include <math.h>

typedef struct {
    float min_temp;
    float max_temp;
    float diff;
    float avg;
} TempRange;

typedef struct {
    int need_layering;
    int need_windproof;
    int cold_risk;
    int heat_risk;
    int stable_mode;
    int adjustment_mode;
    int light_clothing;
} Strategy;

typedef struct {
    int bridge;
    int breezy_spot;
    int high_place;
    int shaded;
    int sunny;
    int mostly_indoors;
    int walk;
    int bicycle;
    int mostly_static;
    int cold_morning;
    int hot_noon;
    int cold_evening;
} BehaviorInput;

static float wind_correction(float wind_ms) {
    if (wind_ms >= 8.0f) return 4.0f;
    if (wind_ms >= 5.0f) return 2.0f;
    if (wind_ms >= 3.0f) return 1.0f;
    return 0.0f;
}

static float place_correction(const BehaviorInput* in) {
    float c = 0.0f;
    if (in->bridge) c += 1.5f;
    if (in->high_place) c += 1.0f;
    if (in->breezy_spot) c += 1.0f;
    if (in->shaded) c += 0.5f;
    if (in->sunny) c -= 1.0f;
    return c;
}

static float activity_correction(const BehaviorInput* in) {
    if (in->walk) return -1.0f;
    if (in->bicycle) return -0.5f;
    return 0.0f;
}

static float time_bias(const BehaviorInput* in, int phase) {
    // 0: morning, 1: noon, 2: evening
    if (phase == 0 && in->cold_morning) return 1.5f;
    if (phase == 1 && in->hot_noon) return -1.5f;
    if (phase == 2 && in->cold_evening) return 1.5f;
    return 0.0f;
}

float perceived_temp(float base_temp, float wind_ms, const BehaviorInput* in, int phase) {
    float value = base_temp;
    value -= wind_correction(wind_ms);
    value -= place_correction(in);
    value -= time_bias(in, phase);
    value -= activity_correction(in);
    return value;
}

TempRange calc_distribution(float base_temp, float wind_ms, const BehaviorInput* in) {
    float points[4];
    // indoor is warmer/less windy than outside by assumption
    float indoor_wind = fmaxf(0.0f, wind_ms - 2.0f);
    points[0] = perceived_temp(base_temp + 1.5f, indoor_wind, in, 1);
    points[1] = perceived_temp(base_temp, wind_ms, in, 0);
    points[2] = perceived_temp(base_temp + 0.5f, wind_ms, in, 1);
    points[3] = perceived_temp(base_temp - 0.5f, wind_ms, in, 2);

    TempRange out = { points[0], points[0], 0.0f, 0.0f };
    float sum = 0.0f;
    for (int i = 0; i < 4; i++) {
        if (points[i] < out.min_temp) out.min_temp = points[i];
        if (points[i] > out.max_temp) out.max_temp = points[i];
        sum += points[i];
    }

    out.diff = out.max_temp - out.min_temp;
    out.avg = sum / 4.0f;
    return out;
}

Strategy evaluate_strategy(const TempRange* range, const BehaviorInput* in, float wind_ms) {
    Strategy s = {0};

    s.stable_mode = (range->diff < 3.0f);
    s.adjustment_mode = (range->diff >= 6.0f);
    s.need_windproof = (wind_ms >= 5.0f) || in->bridge || in->breezy_spot;
    s.cold_risk = (range->min_temp < 13.0f);
    s.heat_risk = (range->max_temp > 24.0f);
    s.light_clothing = (in->walk || in->bicycle) && !s.cold_risk;

    s.need_layering = s.adjustment_mode || s.cold_risk || (s.cold_risk && s.heat_risk);

    return s;
}

static const char* yesno(int v) {
    return v ? "YES" : "NO";
}

int main(void) {
    float base_temp = 18.0f;
    float wind_ms = 6.0f;

    BehaviorInput in = {
        .bridge = 1,
        .breezy_spot = 1,
        .high_place = 0,
        .shaded = 1,
        .sunny = 0,
        .mostly_indoors = 0,
        .walk = 1,
        .bicycle = 0,
        .mostly_static = 0,
        .cold_morning = 1,
        .hot_noon = 0,
        .cold_evening = 1,
    };

    TempRange range = calc_distribution(base_temp, wind_ms, &in);
    Strategy strategy = evaluate_strategy(&range, &in, wind_ms);

    printf("Wear Strategy Sample\n");
    printf("- min: %.1fC\n", range.min_temp);
    printf("- max: %.1fC\n", range.max_temp);
    printf("- diff: %.1fC\n", range.diff);
    printf("- avg: %.1fC\n", range.avg);
    printf("\n");
    printf("Main strategy\n");
    printf("- stable mode: %s\n", yesno(strategy.stable_mode));
    printf("- adjustment mode: %s\n", yesno(strategy.adjustment_mode));
    printf("\n");
    printf("Sub strategy\n");
    printf("- layering: %s\n", yesno(strategy.need_layering));
    printf("- windproof: %s\n", yesno(strategy.need_windproof));
    printf("- cold risk: %s\n", yesno(strategy.cold_risk));
    printf("- heat risk: %s\n", yesno(strategy.heat_risk));
    printf("- light clothing: %s\n", yesno(strategy.light_clothing));

    return 0;
}
