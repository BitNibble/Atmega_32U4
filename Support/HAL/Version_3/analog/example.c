#include "mega32u4.h"
#include "atmega32u4_analog.h"

int main(void)
{
    // Sample 3 channels continuously in the background: ADC0 (PF0), ADC4 (PF4), ADC8 (PD4)
    analog_enable(1, 128, 3, 0, 4, 8);

    while (1)
    {
        int ch0 = analog()->read(0); // Latest oversampled ADC0
        int ch4 = analog()->read(1); // Latest oversampled ADC4
        int ch8 = analog()->read(2); // Latest oversampled ADC8
        (void)ch0; (void)ch4; (void)ch8;
    }
}

