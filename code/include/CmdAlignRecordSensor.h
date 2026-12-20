#include <CommandId.h>
#include <BaseTurntableCommand.h>

#ifndef CmdAlignRecordSensor_h
#define CmdAlignRecordSensor_h
class TurntableState;

class CmdAlignRecordSensor : public BaseTurntableCommand {
    public:
        CmdAlignRecordSensor(TurntableState* state);

        CommandId getCommandId() override;
        void doInitialize() override;
        void doUninitialize() override;
};

#endif