#include <SubCmdScanRecord.h>
#include <BaseHorizontalMovementSubCommand.h>
#include <CommandResult.h>
#include <TurntableState.h>
#include <SubCommandId.h>
#include <AzimuthDirection.h>
#include <CommandResult.h>

SubCmdScanRecord::SubCmdScanRecord(TurntableState* state, float speed) : BaseHorizontalMovementSubCommand(state, speed) {
}

void SubCmdScanRecord::doInitialize() {
    state->horizontalStepper.setDirection(AzimuthDirection::Clockwise);
    state->horizontalStepper.setSpeed(speed);
    state->outputShift.setValue(StmShiftPin::LedHeadshellIR, true);
}

CommandResult SubCmdScanRecord::doExecute() {
    if(state->horizontalStepper.stepBlind(state->clockMicros) && checkStall(AzimuthDirection::Clockwise)) {
        return stallResult(AzimuthDirection::Clockwise);
    }

    if(state->clockMicros - lastDataPointCollectedMicros > DATA_POINT_COLLECT_INTERVAL_MICROS) {
        state->recordProfile.collectRawDataPoint();
        lastDataPointCollectedMicros = state->clockMicros;
    }

    if(state->azEncoder.getNormalizedPosition() >= state->calibration.scanEndPosition) {
        return CommandResult::Success;
    } else {
        return CommandResult::Running; 
    }
}

void SubCmdScanRecord::doUninitialize() {
    baseUninitialize();
    state->recordProfile.averageProfile();
    //state->recordProfile.findLargestVariance();
    state->recordProfile.filterNoisePeaks();
    state->outputShift.setValue(StmShiftPin::LedHeadshellIR, false);
}

SubCommandId SubCmdScanRecord::getSubCommandId() {
    return SubCommandId::SubScanRecord;
}