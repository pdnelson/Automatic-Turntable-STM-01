#include <CalibrationValues.h>
#include <EEPROMAddress.h>
#include <EEPROM.h>
#include <StmPolarity.h>
#include <BasePersistence.h>

CalibrationValues::CalibrationValues() : BasePersistence() {
    clearLastAlignment();
}

void CalibrationValues::load() {
    home = readUInt16(EEPROM_HOME_START_ADDR);
    verticalUpperLimit = readUInt16(EEPROM_V_UPPER_LIMIT_START_ADDR);
    verticalLowerLimit = readUInt16(EEPROM_V_LOWER_LIMIT_START_ADDR);
    hStepperPolarity = (StmPolarity)EEPROM.read(EEPROM_POLARITY_H_MOTOR_ADDR);
    polarityH = (StmPolarity)EEPROM.read(EEPROM_POLARITY_H_ADDR);
    polarityV = (StmPolarity)EEPROM.read(EEPROM_POLARITY_V_ADDR);
    azEncoderOffset = readUInt16(EEPROM_AZ_OFFSET);
    in7 = readUInt16(EEPROM_7_IN_START_ADDR);
    in10 = readUInt16(EEPROM_10_IN_START_ADDR);
    in12 = readUInt16(EEPROM_12_IN_START_ADDR);
    scanEndPosition = readUInt16(EEPROM_RECORD_SCAN_END_ADDR);
}

void CalibrationValues::persist() {
    writeTwoByteValueIfChanged(EEPROM_HOME_START_ADDR, home);
    writeTwoByteValueIfChanged(EEPROM_V_UPPER_LIMIT_START_ADDR, verticalUpperLimit);
    writeTwoByteValueIfChanged(EEPROM_V_LOWER_LIMIT_START_ADDR, verticalLowerLimit);
    writeOneByteValueIfChanged(EEPROM_POLARITY_H_MOTOR_ADDR, hStepperPolarity);
    writeOneByteValueIfChanged(EEPROM_POLARITY_H_ADDR, polarityH);
    writeOneByteValueIfChanged(EEPROM_POLARITY_V_ADDR, polarityV);
    writeTwoByteValueIfChanged(EEPROM_AZ_OFFSET, azEncoderOffset);
    writeTwoByteValueIfChanged(EEPROM_7_IN_START_ADDR, in7);
    writeTwoByteValueIfChanged(EEPROM_10_IN_START_ADDR, in10);
    writeTwoByteValueIfChanged(EEPROM_12_IN_START_ADDR, in12);
    writeTwoByteValueIfChanged(EEPROM_RECORD_SCAN_END_ADDR, scanEndPosition);
}

void CalibrationValues::clearLastAlignment() {
    for(int i = 0; i < ALIGNMENT_POINT_COUNT; i++) {
        lastAlignment[i] = 0;
        lastAlignmentPollCount[i] = 0;
    }
    maxAlignmentIntensityEnd = 0;
    maxAlignmentIntensityStart = 0;
}

void CalibrationValues::averageLastAlignment() {
    // yeah I know this is copy-pasted from RecordProfile::averageProfile. Sue me! This was easier than
    // figuring out how to make a static method and pass an array as a parameter. Or maybe that isn't that hard.
    // I don't know, I didn't research it at all, but this works, so it's staying for now (or forever).
    for(uint16_t i = 0; i < ALIGNMENT_POINT_COUNT; i++) {
        if(lastAlignmentPollCount[i] == 0) {
            // Position 0 needs to look ahead to the first collected data point
            if(i == 0) {
                uint16_t lookAheadCounter = 0;
                while(lastAlignmentPollCount[lookAheadCounter] == 0) {
                    lookAheadCounter++;
                }

                lastAlignment[0] = lastAlignment[lookAheadCounter] / lastAlignmentPollCount[lookAheadCounter];
            } else {
                lastAlignment[i] = lastAlignment[i - 1];
            }
        } else {
            lastAlignment[i] = lastAlignment[i] / lastAlignmentPollCount[i];
        }
    }
}

void CalibrationValues::setUpperLimitBasedOnAlignment() {
    uint16_t i = 0;

    while(maxAlignmentIntensityEnd == 0 && i < 1024) {
        if(maxAlignmentIntensityStart == 0 && lastAlignment[i] == 1023) {
            maxAlignmentIntensityStart = i;
        } else if(maxAlignmentIntensityStart != 0 && lastAlignment[i] < 1023) {
            maxAlignmentIntensityEnd = i - 1;
        }

        // If the start and end got set, and they are less than 10 away from each other, zero them out and continue
        if(maxAlignmentIntensityEnd != 0 && maxAlignmentIntensityStart != 0 && (maxAlignmentIntensityEnd - maxAlignmentIntensityStart) < 20) {
            maxAlignmentIntensityStart = 0;
            maxAlignmentIntensityEnd = 0;
        }

        i++;
    }

    if(maxAlignmentIntensityStart > 0 && maxAlignmentIntensityEnd > maxAlignmentIntensityStart) {
        uint16_t maximumIntensityAlignmentHeight = maxAlignmentIntensityEnd - maxAlignmentIntensityStart;
        verticalUpperLimit = maxAlignmentIntensityEnd - (maximumIntensityAlignmentHeight / 2);
    }
}