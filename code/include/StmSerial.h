#include <Arduino.h>
#include <StmShiftPin.h>

#ifndef STMSERIAL_H
#define STMSERIAL_H

// This data contains the following:
// - start key
// - current playlist index
// - profile size
// - playlist size
// - end key
// - current track progress
// - current track progress 
// - current playing track index
// - current playlist progress
// - current playlist progress max
#define PROFILE_PLAYLIST_KNOWN_DATA_SIZE 21

// This data contains the following:
// - start key
// - end key
// - profile size
#define PROFILE_KNOWN_DATA_SIZE 4

class TurntableState;

class StmSerial {
    public:
        StmSerial(TurntableState* state);

        void monitor();

    private:
        TurntableState* state;

        void readSerialData(Stream& stream);

        // Request processing methods
        void processInitKey(Stream& stream);
        void processProtoPlay(Stream& stream);
        void processMoveNStepsV(Stream& stream);
        void processToggleClutch();
        void processStepHorizontally(Stream& stream);
        void processGoToPositionH(Stream& stream);
        void processGoToPositionV(Stream& stream);
        void processAlignRecordSensor();
        void processScanRecord();
        void processSetCustomSpeed(Stream& stream);
        void processSetAzEncoderZero(Stream& stream);
        void processSetOverwriteRecordProfile(Stream& stream);
        void processSetPositionAtProfileIndex(Stream& stream);
        void processSetToggleAutoReturn();
        void processSetCalibrationValues(Stream& stream);
        void toggleShiftPin(StmShiftPin pin);
        void processGetHorizontalEncoderPos(Stream& stream);
        void processGetVerticalEncoderPos(Stream& stream);
        byte processGetCurrentCommand();
        byte processGetCurrentSubCommand();
        byte processGetCommandStatus();
        void processGetUpTime(Stream& stream);
        void processGetSpeedTarget(Stream& stream);
        void processGetAdvancedSuiteData(Stream& stream);
        void processGetCalibrationValues(Stream& stream);
        void processGetProfilePlaylist(Stream& stream);
        void processGetRecordSensorTab(Stream& stream);
        void processGetRecordProfile(Stream& stream);
        void processGetRecordProfileBounds(Stream& stream);
        void processGetLastAlignment(Stream& stream);
        void processGetAlignmentResult(Stream& stream);
        void clearCommand();

        int16_t readInt16(Stream& stream);
};

#endif