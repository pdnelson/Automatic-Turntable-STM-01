#include <Arduino.h>
#include <StmPolarity.h>
#include <BasePersistence.h>

#ifndef CalibrationValues_h
#define CalibrationValues_h

#define ALIGNMENT_POINT_COUNT 1024

class CalibrationValues : public BasePersistence {
    public:
        CalibrationValues();

        void load() override;

        void persist() override;

        void clearLastAlignment();

        void averageLastAlignment();

        void setUpperLimitBasedOnAlignment();

        // Basic tonearm setup
        uint16_t home = 0;
        uint16_t verticalUpperLimit = 0;
        uint16_t verticalLowerLimit = 0;
        StmPolarity hStepperPolarity = StmPolarity::Normal;
        StmPolarity polarityH = StmPolarity::Normal;
        StmPolarity polarityV = StmPolarity::Normal;
        uint16_t azEncoderOffset = 0;

        // Record sizes
        uint16_t in7 = 0;
        uint16_t in10 = 0;
        uint16_t in12 = 0;

        // Record sensor
        uint16_t scanEndPosition = 0;

        // The last time the tonearm's record sensor was aligned, it is stored in here.
        uint8_t lastAlignmentPollCount[ALIGNMENT_POINT_COUNT];
        uint32_t lastAlignment[ALIGNMENT_POINT_COUNT];

        // The height of the tonearm's travel distance where the sensor is at maximum intensity
        uint16_t maxAlignmentIntensityStart = 0;
        uint16_t maxAlignmentIntensityEnd = 0;
};

#endif