#include <CmdAlignRecordSensor.h>
#include <SubCmdGoToPositionV.h>
#include <SubCmdGoToPositionH.h>
#include <SubCmdAlignRecordSensor.h>
#include <SubCmdSetAzClutch.h>
#include <Constants.h>
#include <TurntableState.h>
#include <ClutchStatus.h>
#include <memory>

CmdAlignRecordSensor::CmdAlignRecordSensor(TurntableState* state) : BaseTurntableCommand(state) {
    subCommands = std::make_shared<SubCmdGoToPositionV>(state, state->calibration.verticalUpperLimit, LIFT_UP_SPEED, false)
        ->next(std::make_shared<SubCmdSetAzClutch>(state, ClutchStatus::Engaged))
        ->next(std::make_shared<SubCmdGoToPositionH>(state, state->calibration.in12, 0, SPEED_AUTOMATIC))
        ->next(std::make_shared<SubCmdGoToPositionV>(state, state->calibration.verticalLowerLimit, SET_DOWN_SLOWLY, false))
        ->next(std::make_shared<SubCmdAlignRecordSensor>(state))
        ->next(std::make_shared<SubCmdGoToPositionV>(state, state->calibration.verticalUpperLimit, SET_DOWN_SLOWLY, false))
        ->next(std::make_shared<SubCmdGoToPositionH>(state, state->calibration.home, 10, SPEED_AUTOMATIC))
        ->next(std::make_shared<SubCmdGoToPositionV>(state, state->calibration.verticalLowerLimit, SET_DOWN_SLOWLY, false))
        ->next(std::make_shared<SubCmdSetAzClutch>(state, ClutchStatus::Disengaged));
}

CommandId CmdAlignRecordSensor::getCommandId() {
    return CommandId::AlignRecordSensor;
}

void CmdAlignRecordSensor::doInitialize() {
    // do nothing
}

void CmdAlignRecordSensor::doUninitialize() {
    // do nothing
}