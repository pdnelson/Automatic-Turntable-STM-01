#include <CmdGoToPositionV.h>
#include <CommandId.h>
#include <BaseTurntableCommand.h>
#include <SubCmdGoToPositionV.h>
#include <TurntableState.h>

CmdGoToPositionV::CmdGoToPositionV(TurntableState* state, uint16_t position, uint8_t speed) : BaseTurntableCommand(state) {
    this->state = state;
    subCommands = std::make_shared<SubCmdGoToPositionV>(state, position, speed, true);
}

CommandId CmdGoToPositionV::getCommandId() {
    return CommandId::GoToPositionV;
}

void CmdGoToPositionV::doInitialize() {
    // do nothing
}

void CmdGoToPositionV::doUninitialize() {
    // do nothing
}