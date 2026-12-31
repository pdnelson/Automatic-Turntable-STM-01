#ifndef EXTERNALCOMMAND_H
#define EXTERNALCOMMAND_H

enum ExternalCommand {
    ConnectionTest = 0,

    // Action commands (1-30)
    ActionPauseUnPause = 1,
    ActionMoveNStepsH = 2,
    ActionToggleClutch = 3,
    ActionStepHorizontally = 4,
    ActionGoToPositionH = 5,
    ActionPlayOrReturn = 6,
    ActionCalibrateFirst = 7,
    ActionGoToPositionV = 8,
    ActionMoveNStepsV = 9,
    ActionHomeClutch = 10,
    ActionSkipForward = 11,
    ActionSkipBackward = 12,
    ActionPlayAtTrackIndex = 13,
    ActionCalibrationMaint = 14,
    ActionScanRecord = 15,
    ActionAlignRecordSensor = 16,

    // Data/setting set commands (31-100)
    SetSpeed = 31,
    SetSize = 32,
    SetCustomSpeed = 33,
    SetRotateSpeed = 34,
    SetClearActionCommand = 35,
    SetRotateSize = 36,
    SetSaveSettings = 38,
    SetClearProfile = 39,
    SetClearPlaylist = 40,
    SetAddTrackAtPosition = 41,
    SetAddProfileToPlaylist = 42,
    SetOverwriteRecordProfile = 43,
    SetAddToPlaylist = 44,
    SetRemovePlaylistTrack = 45,
    SetPositionAtProfileIndex = 46,
    SetToggleAutoReturn = 47,
    SetCalibrationValues = 48,
    SetToggleLaser = 49,
    SetToggleSensorSensitivity = 50,

    // Data retrieval commands (100+)
    GetVerticalEncoderPos = 100,
    GetHorizontalEncoderPos = 101,
    GetLiftStatus = 102,
    GetHomeStatus = 103,
    GetCurrentCommand = 104,
    GetCommandStatus = 105,
    GetUpTime = 106,
    GetSpeedSetting = 107,
    GetSpeedTarget = 108,
    GetSizeSetting = 109,
    GetCurrentSubCommand = 110,
    GetAdvancedSuiteData = 111,
    GetCalibrationValues = 112,
    GetProfilePlaylist = 113,
    GetRecordSensorTab = 114,
    GetRecordProfile = 115,
    GetRecordProfileBounds = 116,
    GetLastAlignment = 117,
    GetAlignmentResult = 118
};

#endif