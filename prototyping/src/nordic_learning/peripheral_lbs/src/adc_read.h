#ifndef ADC_READ_H_
#define ADC_READ_H_

#define EMG_HI_RAW                      380
#define EMG_LO_RAW                      300
#define ALPHA                           0.1f
#define MINIMUM_EMG_BASELINE_SAMPLES    10

#include <stdint.h>

struct adc_result
{
    int16_t raw;
    int32_t mv;
    bool emg_hi;
};

int app_adc_init(void);
int app_adc_read(struct adc_result *result);
int get_enveloped_value(struct adc_result *result, int32_t baseline, int32_t baseline_samples);

#endif