#include <CommandResult.h>
#include <SubCommandId.h>
#include <BaseHorizontalMovementSubCommand.h>
#include <AzimuthDirection.h>

#ifndef SubCmdScanRecord_h
#define SubCmdScanRecord_h
#define DATA_POINT_COLLECT_INTERVAL_MICROS 1000
class TurntableState;

class SubCmdScanRecord : public BaseHorizontalMovementSubCommand {
    public:
        SubCmdScanRecord(TurntableState* state, float speed, bool alternateSensitivityFirstRun);
        SubCommandId getSubCommandId() override;

    private:
        void doInitialize() override;
        CommandResult doExecute() override;
        void doUninitialize() override;

        unsigned long lastDataPointCollectedMicros = 0;
        bool alternateSensitivityFirstRun = false;
        uint16_t destinationPosition = 0;
        AzimuthDirection direction = AzimuthDirection::Clockwise;
        bool skippedScan = false;
};

#endif