#include <SubCmdScanRecord.h>
#include <BaseHorizontalMovementSubCommand.h>
#include <CommandResult.h>
#include <TurntableState.h>
#include <SubCommandId.h>
#include <AzimuthDirection.h>
#include <CommandResult.h>
#include <LaserStatus.h>
#include <SensorSensitivitySetting.h>

SubCmdScanRecord::SubCmdScanRecord(TurntableState* state, float speed, bool alternateSensitivityFirstRun) : BaseHorizontalMovementSubCommand(state, speed) {
    this->alternateSensitivityFirstRun = alternateSensitivityFirstRun;
}

void SubCmdScanRecord::doInitialize() {
    // If we need to do a second run with different intensity, set up to do that
    if(!alternateSensitivityFirstRun || (alternateSensitivityFirstRun && state->recordProfile.needsScannedWithLowerSensitivity)) {
        // If the tonearm is within 50 encoder ticks from home, then scan to the center
        bool scanToCenter = (state->azEncoder.getNormalizedPosition() - 50) < state->calibration.home;

        direction = scanToCenter ? AzimuthDirection::Clockwise : AzimuthDirection::CounterClockwise;
        state->horizontalStepper.setDirection(direction);
        state->horizontalStepper.setSpeed(speed);
        destinationPosition = scanToCenter ? state->calibration.scanEndPosition : state->calibration.home;

        state->outputShift.setValue(StmShiftPin::LedHeadshellLaser, LaserStatus::LaserOn);
        state->outputShift.setValue(StmShiftPin::SensorSensitivity, state->recordProfile.needsScannedWithLowerSensitivity ? SensorSensitivitySetting::SensitivityLow : SensorSensitivitySetting::SensitivityNormal);
    } 
    
    // Otherwise, no-op
    else {
        skippedScan = true;
        result = CommandResult::Success;
    }
}

CommandResult SubCmdScanRecord::doExecute() {
    if(state->horizontalStepper.stepBlind(state->clockMicros) && checkStall(AzimuthDirection::Clockwise)) {
        return stallResult(AzimuthDirection::Clockwise);
    }

    if(state->clockMicros - lastDataPointCollectedMicros > DATA_POINT_COLLECT_INTERVAL_MICROS) {
        state->recordProfile.collectRawDataPoint();
        lastDataPointCollectedMicros = state->clockMicros;
    }

    if(
        (direction == AzimuthDirection::Clockwise && state->azEncoder.getNormalizedPosition() >= destinationPosition) ||
        (direction == AzimuthDirection::CounterClockwise && state->azEncoder.getNormalizedPosition() <= destinationPosition)
    ) {
        return CommandResult::Success;
    } else {
        return CommandResult::Running; 
    }
}

void SubCmdScanRecord::doUninitialize() {
    baseUninitialize();
    if(!skippedScan) {
        state->recordProfile.averageProfile();
        state->recordProfile.calculateIfNeedsScannedWithLowerIntensity();

        // Only shut the laser off if we're done scanning. If we need to scan at a lower intensity, leave it on so it doesn't flash
        if(!state->recordProfile.needsScannedWithLowerSensitivity || alternateSensitivityFirstRun) {
            state->outputShift.setValue(StmShiftPin::LedHeadshellLaser, LaserStatus::LaserOff);
        } else {
            state->recordProfile.clearProfile();
        }
    }
}

SubCommandId SubCmdScanRecord::getSubCommandId() {
    return SubCommandId::SubScanRecord;
}