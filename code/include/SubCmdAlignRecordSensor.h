#include <CommandResult.h>
#include <BaseLiftSubCommand.h>
#include <SubCommandId.h>

#ifndef SubCmdAlignRecordSensor_h
#define SubCmdAlignRecordSensor_h
class TurntableState;

class SubCmdAlignRecordSensor : public BaseLiftSubCommand {
    public:
        SubCmdAlignRecordSensor(TurntableState* state);
        SubCommandId getSubCommandId() override;

    private:
        void doInitialize() override;
        CommandResult doExecute() override;
        void doUninitialize() override;
};

#endif