#include <SubCmdAlignRecordSensor.h>
#include <BaseLiftSubCommand.h>
#include <TurntableState.h>
#include <SubCommandId.h>
#include <CalibrationValues.h>

SubCmdAlignRecordSensor::SubCmdAlignRecordSensor(TurntableState* state) : BaseLiftSubCommand(state, 0, 2, false) {
}

SubCommandId SubCmdAlignRecordSensor::getSubCommandId() {
    return SubCommandId::SubAlignRecordSensor;
}

void SubCmdAlignRecordSensor::doInitialize() {
    baseInitialize();
    state->verticalStepper.setDirection(VerticalDirection::Up);
    state->calibration.clearLastAlignment();
}

CommandResult SubCmdAlignRecordSensor::doExecute() {
    uint16_t encoderPosition = state->getVerticalEncoderPos();

    if(encoderPosition >= (ALIGNMENT_POINT_COUNT - 1)) {
        return CommandResult::Success;
    } else {
        if(state->verticalStepper.step(state->clockMicros)) {
            bool stalled = checkVerticalStall(VerticalDirection::Up, state->getVerticalEncoderPos());

            if(stalled) {
                return CommandResult::LiftStalledMovingUp;
            } else {
                state->calibration.lastAlignmentPollCount[encoderPosition]++;
                state->calibration.lastAlignment[encoderPosition] += state->getRecordSensorValue();
            }
        }

        return CommandResult::Running;
    }
}

void SubCmdAlignRecordSensor::doUninitialize() {
    state->calibration.averageLastAlignment();
    state->calibration.setUpperLimitBasedOnAlignment();
    state->calibration.persist();
}