#include <StmSerial.h>
#include <Arduino.h>
#include <TurntableState.h>
#include <Constants.h>
#include <ExternalCommand.h>
#include <CmdError.h>
#include <CmdPause.h>
#include <CmdProtoPlay.h>
#include <Pin.h>
#include <memory>
#include <BaseTurntableCommand.h>
#include <CommandId.h>
#include <SubCommandId.h>
#include <CmdStepHorizontally.h>
#include <CmdGoToPositionH.h>
#include <StmShiftPin.h>
#include <CmdGoToPositionV.h>
#include <CmdMoveNStepsV.h>
#include <EncoderPollSpeed.h>
#include <SubCommandId.h>
#include <CmdScanRecord.h>
#include <CmdAlignRecordSensor.h>
#include <LaserStatus.h>

StmSerial::StmSerial(TurntableState* state) {
    this->state = state;
    STM_SERIAL_USB.begin(SERIAL_SPEED);
    STM_SERIAL_1.begin(SERIAL_SPEED);
    STM_SERIAL_2.begin(SERIAL_SPEED);
    STM_SERIAL_3.begin(SERIAL_SPEED);
    STM_SERIAL_4.begin(SERIAL_SPEED);
    STM_SERIAL_5.begin(SERIAL_SPEED);
}

void StmSerial::monitor() {
    readSerialData(STM_SERIAL_USB);
    readSerialData(STM_SERIAL_1);
    readSerialData(STM_SERIAL_2);
    readSerialData(STM_SERIAL_3);
    readSerialData(STM_SERIAL_4);
    readSerialData(STM_SERIAL_5);
}

void StmSerial::readSerialData(Stream& stream) {
    if(stream.available() > 0) {
        uint8_t key = stream.read();

        // If the key is the init key, send back model and version info
        if(key == SERIAL_COMMAND_INIT_KEY) {
            processInitKey(stream);
        }

        // If the key is for this model turntable, execute the command
        else if(key == SERIAL_COMMAND_MODEL_KEY) {
            ExternalCommand incomingCommand = (ExternalCommand)stream.read();

            // If a command is already running, and an action command comes through, then throw it out.
            if(state->currentCommand != nullptr && incomingCommand < 31 && incomingCommand > 0) {
                return;
            }

            switch(incomingCommand) {
                // Misc.
                case ExternalCommand::ConnectionTest:               stream.write(SERIAL_COMMAND_CONNECTION_SUCCESS);        break;
                
                // Action Commands
                case ExternalCommand::ActionPauseUnPause:           state->pauseOrUnPause();                                break;
                case ExternalCommand::ActionMoveNStepsH:            processProtoPlay(stream);                               break;
                case ExternalCommand::ActionToggleClutch:           processToggleClutch();                                  break;
                case ExternalCommand::ActionStepHorizontally:       processStepHorizontally(stream);                        break;
                case ExternalCommand::ActionGoToPositionH:          processGoToPositionH(stream);                           break;
                case ExternalCommand::ActionPlayOrReturn:           state->playOrReturn();                                  break;
                case ExternalCommand::ActionCalibrateFirst:         state->beginFirstCalibrationRoutine();                  break;
                case ExternalCommand::ActionGoToPositionV:          processGoToPositionV(stream);                           break;
                case ExternalCommand::ActionMoveNStepsV:            processMoveNStepsV(stream);                             break;
                case ExternalCommand::ActionHomeClutch:             state->homeHorizontalClutch();                          break;
                case ExternalCommand::ActionSkipForward:            state->recordProfile.skipForward();                     break;
                case ExternalCommand::ActionSkipBackward:           state->recordProfile.skipBackward();                    break;
                case ExternalCommand::ActionPlayAtTrackIndex:       state->recordProfile.playAtTrackIndex(stream.read());   break;
                case ExternalCommand::ActionCalibrationMaint:       state->beginMaintCalibrationRoutine();                  break;
                case ExternalCommand::ActionScanRecord:             processScanRecord();                                    break;
                case ExternalCommand::ActionAlignRecordSensor:      processAlignRecordSensor();                             break;
                
                // Set Commands
                case ExternalCommand::SetSpeed:                     state->updateSpeed((TurntableSpeed)stream.read());      break;
                case ExternalCommand::SetRotateSpeed:               state->rotateSpeed();                                   break;
                case ExternalCommand::SetCustomSpeed:               processSetCustomSpeed(stream);                          break;
                case ExternalCommand::SetSize:                      state->updateSize((RecordSize)stream.read());           break;
                case ExternalCommand::SetRotateSize:                state->rotateSize();                                    break;
                case ExternalCommand::SetClearActionCommand:        clearCommand();                                         break;
                case ExternalCommand::SetSaveSettings:              state->saveSettings();                                  break;
                case ExternalCommand::SetClearPlaylist:             state->recordProfile.clearPlaylist();                   break;
                case ExternalCommand::SetClearProfile:              state->recordProfile.clearProfile();                    break;
                case ExternalCommand::SetAddTrackAtPosition:        state->recordProfile.addProfileTrackAtPosition();       break;
                case ExternalCommand::SetAddProfileToPlaylist:      state->recordProfile.addProfileToPlaylist();            break;
                case ExternalCommand::SetOverwriteRecordProfile:    processSetOverwriteRecordProfile(stream);               break;
                case ExternalCommand::SetAddToPlaylist:             state->recordProfile.addToPlaylist(stream.read());      break;
                case ExternalCommand::SetRemovePlaylistTrack:       state->recordProfile.removePlaylistTrack(stream.read());break;
                case ExternalCommand::SetPositionAtProfileIndex:    processSetPositionAtProfileIndex(stream);               break;
                case ExternalCommand::SetToggleAutoReturn:          processSetToggleAutoReturn();                           break;
                case ExternalCommand::SetCalibrationValues:         processSetCalibrationValues(stream);                    break;
                case ExternalCommand::SetToggleLaser:               toggleShiftPin(StmShiftPin::LedHeadshellLaser);         break;
                case ExternalCommand::SetToggleSensorSensitivity:   toggleShiftPin(StmShiftPin::SensorSensitivity);         break;

                // Get Commands
                case ExternalCommand::GetHorizontalEncoderPos:      processGetHorizontalEncoderPos(stream);                 break;
                case ExternalCommand::GetVerticalEncoderPos:        processGetVerticalEncoderPos(stream);                   break;
                case ExternalCommand::GetLiftStatus:                stream.write(state->getLiftStatus());                   break;
                case ExternalCommand::GetHomeStatus:                stream.write(state->getHomeStatus());                   break;
                case ExternalCommand::GetCurrentCommand:            stream.write(processGetCurrentCommand());               break;
                case ExternalCommand::GetCurrentSubCommand:         stream.write(processGetCurrentSubCommand());            break;
                case ExternalCommand::GetCommandStatus:             stream.write(processGetCommandStatus());                break;
                case ExternalCommand::GetUpTime:                    processGetUpTime(stream);                               break;
                case ExternalCommand::GetSpeedSetting:              stream.write(state->selectedSpeed);                     break;
                case ExternalCommand::GetSpeedTarget:               processGetSpeedTarget(stream);                          break;
                case ExternalCommand::GetSizeSetting:               stream.write(state->settings.size);                     break;
                case ExternalCommand::GetAdvancedSuiteData:         processGetAdvancedSuiteData(stream);                    break;
                case ExternalCommand::GetCalibrationValues:         processGetCalibrationValues(stream);                    break;
                case ExternalCommand::GetProfilePlaylist:           processGetProfilePlaylist(stream);                      break;
                case ExternalCommand::GetRecordSensorTab:           processGetRecordSensorTab(stream);                      break;
                case ExternalCommand::GetRecordProfile:             processGetRecordProfile(stream);                        break;
                case ExternalCommand::GetRecordProfileBounds:       processGetRecordProfileBounds(stream);                  break;
                case ExternalCommand::GetLastAlignment:             processGetLastAlignment(stream);                        break;
                case ExternalCommand::GetAlignmentResult:           processGetAlignmentResult(stream);                      break;
            }
        }
    }
}

void StmSerial::processInitKey(Stream& stream) {
    byte data[4];
    data[0] = SERIAL_COMMAND_MODEL_KEY;
    data[1] = VERSION_MAJOR;
    data[2] = VERSION_MINOR;
    data[3] = VERSION_PATCH;

    stream.write(data, 4);
}

void StmSerial::processProtoPlay(Stream& stream) {
    int16_t stepCount = readInt16(stream);
    uint8_t speed = stream.read();

    state->currentCommand = std::make_unique<CmdProtoPlay>(state, stepCount, speed);
}

void StmSerial::processToggleClutch() {
    ClutchStatus newStatus = ClutchStatus::Disengaged;

    if(state->clutchStatus == newStatus) {
        newStatus = ClutchStatus::Engaged;
    }

    state->setClutch(newStatus);
}

void StmSerial::processStepHorizontally(Stream& stream) {
    int16_t stepCount = readInt16(stream);
    uint8_t speed = stream.read();

    state->currentCommand = std::make_unique<CmdStepHorizontally>(state, stepCount, speed);
}

void StmSerial::processGoToPositionH(Stream& stream) {
    int16_t position = readInt16(stream);
    uint8_t tolerance = stream.read();
    uint8_t speed = stream.read();
    
    state->currentCommand = std::make_unique<CmdGoToPositionH>(state, position, tolerance, speed);
}

void StmSerial::processGoToPositionV(Stream& stream) {
    int16_t position = readInt16(stream);
    uint8_t speed = stream.read();
    
    state->currentCommand = std::make_unique<CmdGoToPositionV>(state, position, speed);
}

void StmSerial::processScanRecord() {
    state->currentCommand = std::make_unique<CmdScanRecord>(state);
}

void StmSerial::processAlignRecordSensor() {
    state->currentCommand = std::make_unique<CmdAlignRecordSensor>(state);
}

void StmSerial::processMoveNStepsV(Stream& stream) {
    int16_t stepCount = readInt16(stream);
    uint8_t speed = stream.read();
    bool releaseCurrentAfterMovement = stream.read();

    state->currentCommand = std::make_unique<CmdMoveNStepsV>(state, stepCount, speed, releaseCurrentAfterMovement);
}

void StmSerial::processSetCustomSpeed(Stream& stream) {
    uint32_t data1 = stream.read() & 0x000000FF;
    uint32_t data2 = stream.read() << 8 & 0x0000FF00;
    uint32_t data3 = stream.read() << 16 & 0x00FF0000;
    uint32_t data4 = stream.read() << 24 & 0xFF000000;

    uint32_t dataCombined = data1 | data2 | data3 | data4;
    float* finalSpeed = reinterpret_cast<float*>((void*) &dataCombined);

    state->updateCustomSpeed(*finalSpeed);
}

void StmSerial::processSetAzEncoderZero(Stream& stream) {
    uint16_t data1 = stream.read() & 0x00FF;
    uint16_t data2 = (stream.read() << 8) & 0xFF00;

    state->azEncoder.setZero(data1 | data2);
}

void StmSerial::processSetOverwriteRecordProfile(Stream& stream) {
    state->recordProfile.clearProfile();

    uint8_t dataSize = stream.read();

    // Must be greater than 2 so there is a start and end position
    if(dataSize > 2) {
        uint8_t dataIndex = 1;

        while(dataIndex < dataSize - 1) {
            state->recordProfile.addProfileTrack(readInt16(stream));
            dataIndex += 2;
        }
    }
}

void StmSerial::processSetPositionAtProfileIndex(Stream& stream) {
    uint8_t index = stream.read();
    uint16_t newPosition = readInt16(stream);

    state->recordProfile.setProfilePosition(index, newPosition);
}

void StmSerial::processSetToggleAutoReturn() {
    state->recordProfile.autoReturn = !state->recordProfile.autoReturn;
}

void StmSerial::processSetCalibrationValues(Stream& stream) {
    state->calibration.hStepperPolarity = (StmPolarity)stream.read();
    state->calibration.polarityH = (StmPolarity)stream.read();
    state->calibration.polarityV = (StmPolarity)stream.read();
    state->calibration.home = readInt16(stream);
    state->calibration.verticalUpperLimit = readInt16(stream);
    state->calibration.verticalLowerLimit = readInt16(stream);
    state->calibration.in7 = readInt16(stream);
    state->calibration.in10 = readInt16(stream);
    state->calibration.in12 = readInt16(stream);
    state->calibration.scanEndPosition = readInt16(stream);
    state->calibration.azEncoderOffset = readInt16(stream);
    state->azEncoder.zeroOutEncoder(state->calibration.azEncoderOffset);
    state->calibration.persist();
}

void StmSerial::toggleShiftPin(StmShiftPin pin) {
    state->outputShift.setValue(pin, !state->outputShift.getValue(pin));
}

void StmSerial::processGetHorizontalEncoderPos(Stream& stream) {
    uint16_t horizontalPosition = state->azEncoder.getNormalizedPosition();

    byte data[2];
    data[0] = horizontalPosition & 0x00FF;
    data[1] = (horizontalPosition >> 8) & 0x00FF;

    stream.write(data, 2);
}

void StmSerial::processGetVerticalEncoderPos(Stream& stream) {
    uint16_t verticalPosition = state->getVerticalEncoderPos();

    byte data[2];
    data[0] = verticalPosition & 0x00FF;
    data[1] = (verticalPosition >> 8) & 0x00FF;

    stream.write(data, 2);
}

byte StmSerial::processGetCurrentCommand() {
    CommandId current = CommandId::NoCommand;
          
    if(state->currentCommand != nullptr) {
        current = state->currentCommand->getCommandId();
    }
          
    return current;
}

byte StmSerial::processGetCurrentSubCommand() {
    SubCommandId current = SubCommandId::NoSubCommand;

    if(state->currentCommand != nullptr) {
        current = state->currentCommand->currentSubCommandId();
    }

    return current;
}

byte StmSerial::processGetCommandStatus() {
    if(state->currentCommand != nullptr && state->currentCommand->getCommandId() == CommandId::Error) {
        BaseTurntableCommand* base = state->currentCommand.get();
        CmdError* errorCommand = static_cast<CmdError*>(base);
        return errorCommand->error;
    } else {
        return CommandResult::Running;
    }
}

void StmSerial::processGetUpTime(Stream& stream) {
    byte data[4];
    data[0] = state->upTimeSeconds & 0x000000FF;
    data[1] = (state->upTimeSeconds >> 8) & 0x000000FF;
    data[2] = (state->upTimeSeconds >> 16) & 0x000000FF;
    data[3] = (state->upTimeSeconds >> 24) & 0x000000FF;

    stream.write(data, 4);
}

void StmSerial::processGetSpeedTarget(Stream& stream) {
    float speed = state->getTargetSpeed();
          
    byte const* data = reinterpret_cast<byte const*>(&speed);

    stream.write(data, sizeof(float));
}

void StmSerial::processGetAdvancedSuiteData(Stream& stream) {
    uint8_t dataSize = 28;
    byte data[dataSize];

    data[0] = SERIAL_ADVANCED_START_KEY;

    // Vertical position
    uint16_t verticalPosition = state->getVerticalEncoderPos();
    data[1] = verticalPosition & 0x00FF;
    data[2] = (verticalPosition >> 8) & 0x00FF;

    // Horizontal position (normalized)
    uint16_t horizontalPosition = state->azEncoder.getNormalizedPosition();
    data[3] = horizontalPosition & 0x00FF;
    data[4] = (horizontalPosition >> 8) & 0x00FF;

    // Lift status
    data[5] = state->getLiftStatus();

    // Home status
    data[6] = state->getHomeStatus();

    // Current command
    data[7] = processGetCurrentCommand();

    // Current subcommand
    data[8] = processGetCurrentSubCommand();

    // Command status
    data[9] = processGetCommandStatus();

    // Up time
    data[10] = state->upTimeSeconds & 0x000000FF;
    data[11] = (state->upTimeSeconds >> 8) & 0x000000FF;
    data[12] = (state->upTimeSeconds >> 16) & 0x000000FF;
    data[13] = (state->upTimeSeconds >> 24) & 0x000000FF;

    // Speed Setting
    data[14] = state->selectedSpeed;

    // Speed Target
    float targetSpeed = state->getTargetSpeed();
    byte const* targetSpeedBytes = reinterpret_cast<byte const*>(&targetSpeed);
    data[15] = targetSpeedBytes[0];
    data[16] = targetSpeedBytes[1];
    data[17] = targetSpeedBytes[2];
    data[18] = targetSpeedBytes[3];

    // Size Setting
    data[19] = state->settings.size;

    // Clutch status
    data[20] = state->clutchStatus;

    // Horizontal position (actual)
    uint16_t actualHorizontalPosition = state->azEncoder.getPosition();
    data[21] = actualHorizontalPosition & 0x00FF;
    data[22] = (actualHorizontalPosition >> 8) & 0x00FF;

    // Headshell photodiode value
    uint16_t photoDiodeValue = state->getRecordSensorValue();
    data[23] = photoDiodeValue & 0x00FF;
    data[24] = (photoDiodeValue >> 8) & 0x00FF;

    // Headshell LED status
    data[25] = state->outputShift.getValue(StmShiftPin::LedHeadshellLaser);

    data[26] = state->outputShift.getValue(StmShiftPin::SensorSensitivity);

    data[27] = SERIAL_ADVANCED_END_KEY;

    stream.write(data, dataSize);
}

void StmSerial::processGetCalibrationValues(Stream& stream) {
    uint8_t dataSize = 21;
    byte data[dataSize];

    data[0] = SERIAL_ADVANCED_START_KEY;

    // polarity
    data[1] = state->calibration.hStepperPolarity;
    data[2] = state->calibration.polarityH;
    data[3] = state->calibration.polarityV;

    // home position
    data[4] = state->calibration.home & 0x00FF;
    data[5] = (state->calibration.home >> 8) & 0x00FF;

    // upper limit
    data[6] = state->calibration.verticalUpperLimit & 0x00FF;
    data[7] = (state->calibration.verticalUpperLimit >> 8) & 0x00FF;

    // lower limit
    data[8] = state->calibration.verticalLowerLimit & 0x00FF;
    data[9] = (state->calibration.verticalLowerLimit >> 8) & 0x00FF;

    // 7in position
    data[10] = state->calibration.in7 & 0x00FF;
    data[11] = (state->calibration.in7 >> 8) & 0x00FF;

    // 10in position
    data[12] = state->calibration.in10 & 0x00FF;
    data[13] = (state->calibration.in10 >> 8) & 0x00FF;

    // 12in position
    data[14] = state->calibration.in12 & 0x00FF;
    data[15] = (state->calibration.in12 >> 8) & 0x00FF;

    // record scan end position
    data[16] = state->calibration.scanEndPosition & 0x00FF;
    data[17] = (state->calibration.scanEndPosition >> 8) & 0x00FF;

    // h-encoder offset
    data[18] = state->calibration.azEncoderOffset & 0x00FF;
    data[19] = (state->calibration.azEncoderOffset >> 8) & 0x00FF;

    data[dataSize - 1] = SERIAL_ADVANCED_END_KEY;

    stream.write(data, dataSize);
}

int16_t StmSerial::readInt16(Stream& stream) {
    int16_t data1 = stream.read() & 0x00FF;
    int16_t data2 = stream.read() << 8 & 0xFF00;
    return data1 | data2;
}

void StmSerial::processGetProfilePlaylist(Stream& stream) {
    uint8_t profileSize = state->recordProfile.normalizedProfileSize << 1;
    uint8_t dataSize = PROFILE_PLAYLIST_KNOWN_DATA_SIZE + profileSize + state->recordProfile.playlistSize;

    byte data[dataSize];

    data[0] = SERIAL_ADVANCED_START_KEY;

    // Write the known data
    data[1] = state->recordProfile.currentPlaylistIndex;
    data[2] = profileSize;
    data[3] = state->recordProfile.playlistSize;

    // horizontal position
    uint16_t horizontalPosition = state->azEncoder.getNormalizedPosition();
    data[4] = horizontalPosition & 0x00FF;
    data[5] = (horizontalPosition >> 8) & 0x00FF;

    // current track progress
    uint16_t currTrackProgress = state->recordProfile.getCurrentTrackProgress();
    data[6] = currTrackProgress & 0x00FF;
    data[7] = (currTrackProgress >> 8) & 0x00FF;

    // current track progress max
    uint16_t currTrackProgressMax = state->recordProfile.getCurrentTrackProgressMax();
    data[8] = currTrackProgressMax & 0x00FF;
    data[9] = (currTrackProgressMax >> 8) & 0x00FF;

    // current playing track index
    data[10] = state->recordProfile.getCurrentPlayingTrackIndex();

    // playlist progress
    uint32_t playlistProgress = state->recordProfile.getPlaylistProgress();
    data[11] = playlistProgress & 0x00FF;
    data[12] = (playlistProgress >> 8) & 0x00FF;
    data[13] = (playlistProgress >> 16) & 0x00FF;
    data[14] = (playlistProgress >> 24) & 0x00FF;

    // playlist progress max
    uint32_t playlistProgressMax = state->recordProfile.getPlaylistProgressMax();
    data[15] = playlistProgressMax & 0x00FF;
    data[16] = (playlistProgressMax >> 8) & 0x00FF;
    data[17] = (playlistProgressMax >> 16) & 0x00FF;
    data[18] = (playlistProgressMax >> 24) & 0x00FF;

    data[19] = state->recordProfile.autoReturn;

    // Write the normalized profile data
    uint8_t dataIndex = PROFILE_PLAYLIST_KNOWN_DATA_SIZE - 1;
    uint8_t profileIndex = 0;

    while(state->recordProfile.normalizedProfileSize > profileIndex) {
        data[dataIndex] = state->recordProfile.normalizedProfile[profileIndex] & 0x00FF;
        data[dataIndex + 1] = (state->recordProfile.normalizedProfile[profileIndex] >> 8) & 0x00FF;

        profileIndex++;
        dataIndex += 2;
    }

    // Write the playlist data
    uint8_t playlistStart = (PROFILE_PLAYLIST_KNOWN_DATA_SIZE - 1) + profileSize;

    for(uint8_t i = playlistStart; i < playlistStart + state->recordProfile.playlistSize; i++) {
        data[i] = state->recordProfile.playlist[i - playlistStart];
    }

    data[dataSize - 1] = SERIAL_ADVANCED_END_KEY;

    stream.write(data, dataSize);
}

void StmSerial::processGetRecordSensorTab(Stream& stream) {
    uint8_t dataSize = 8;
    byte data[dataSize];

    data[0] = SERIAL_ADVANCED_START_KEY;

    // Headshell photodiode value
    uint16_t photoDiodeValue = state->getRecordSensorValue();
    data[1] = photoDiodeValue & 0x00FF;
    data[2] = (photoDiodeValue >> 8) & 0x00FF;

    // Headshell LED status
    data[3] = state->outputShift.getValue(StmShiftPin::LedHeadshellLaser);

    // Current H Position
    uint16_t horizontalPosition = state->azEncoder.getNormalizedPosition();
    data[4] = horizontalPosition & 0x00FF;
    data[5] = (horizontalPosition >> 8) & 0x00FF;

    data[6] = state->outputShift.getValue(StmShiftPin::SensorSensitivity);

    data[dataSize - 1] = SERIAL_ADVANCED_END_KEY;

    stream.write(data, dataSize);
}


void StmSerial::processGetRecordProfile(Stream& stream) {
    uint16_t profileSize = state->recordProfile.getProfileDataPointMaxCount() << 1;
    uint16_t dataSize = PROFILE_KNOWN_DATA_SIZE + profileSize;
    byte data[dataSize];

    data[0] = SERIAL_ADVANCED_START_KEY;

    // profile size
    data[1] = profileSize & 0x00FF;
    data[2] = (profileSize >> 8) & 0x00FF;

    uint16_t dataIndex = PROFILE_KNOWN_DATA_SIZE - 1;
    uint16_t profileIndex = 0;

    while(state->recordProfile.getProfileDataPointMaxCount() > profileIndex) {
        data[dataIndex] = state->recordProfile.profile[profileIndex] & 0x00FF;
        data[dataIndex + 1] = (state->recordProfile.profile[profileIndex] >> 8) & 0x00FF;

        profileIndex++;
        dataIndex += 2;
    }
    
    data[dataSize - 1] = SERIAL_ADVANCED_END_KEY;

    stream.write(data, dataSize);
}

void StmSerial::processGetRecordProfileBounds(Stream& stream) {
    uint8_t dataSize = 4;
    byte data[dataSize];

    // Home position
    uint16_t home = state->calibration.home;
    data[0] = home & 0x00FF;
    data[1] = (home >> 8) & 0x00FF;

    // Scan end position
    uint16_t scanEnd = state->calibration.scanEndPosition;
    data[2] = scanEnd & 0x00FF;
    data[3] = (scanEnd >> 8) & 0x00FF;
    
    stream.write(data, dataSize);
}

void StmSerial::processGetLastAlignment(Stream& stream) {
    uint16_t dataSize = (ALIGNMENT_POINT_COUNT * 2) + 2;
    byte data[dataSize];

    data[0] = SERIAL_ADVANCED_START_KEY;

    uint16_t dataIndex = 1;
    uint16_t alignmentIndex = 0;

    while(ALIGNMENT_POINT_COUNT > alignmentIndex) {
        data[dataIndex] = state->calibration.lastAlignment[alignmentIndex] & 0x00FF;
        data[dataIndex + 1] = (state->calibration.lastAlignment[alignmentIndex] >> 8) & 0x00FF;

       alignmentIndex++;
        dataIndex += 2;
    }

    data[dataSize - 1] = SERIAL_ADVANCED_END_KEY;

    stream.write(data, dataSize);
}

void StmSerial::processGetAlignmentResult(Stream& stream) {
    uint16_t dataSize = 6;
    byte data[dataSize];

    data[0] = state->calibration.maxAlignmentIntensityStart & 0x00FF;
    data[1] = (state->calibration.maxAlignmentIntensityStart >> 8) & 0x00FF;

    data[2] = state->calibration.maxAlignmentIntensityEnd & 0x00FF;
    data[3] = (state->calibration.maxAlignmentIntensityEnd >> 8) & 0x00FF;

    data[4] = state->calibration.verticalUpperLimit & 0x00FF;
    data[5] = (state->calibration.verticalUpperLimit >> 8) & 0x00FF;

    stream.write(data, dataSize);
}

void StmSerial::clearCommand() {
    state->updateSize(state->settings.size);
    state->updateSpeed(state->selectedSpeed);
    state->outputShift.setValue(StmShiftPin::LedPower, true);
    state->outputShift.setValue(StmShiftPin::LedPauseStatus, false);
    state->outputShift.setValue(StmShiftPin::LedPlayStatus, false);
    state->outputShift.setValue(StmShiftPin::LedPlayStatus, false);
    state->outputShift.setValue(StmShiftPin::AudioCutOff, true);
    state->outputShift.setValue(StmShiftPin::LedHeadshellLaser, LaserStatus::LaserOff);
    state->verticalStepper.releaseMotorCurrent();
    state->horizontalStepper.sleep();
    state->azEncoder.setPollSpeed(EncoderPollSpeed::PollHErrorCorrect);

    // If the current command is a clutch one, just replace the current command with re-homing the clutch. 
    if(state->currentCommand != nullptr && state->currentCommand->currentSubCommandId() == SubCommandId::SetAzClutch) {
        state->homeHorizontalClutch();
    } 

    // Otherwise, we're free to clear everything out.
    else {
        state->setClutch(ClutchStatus::Disengaged);
    }
}