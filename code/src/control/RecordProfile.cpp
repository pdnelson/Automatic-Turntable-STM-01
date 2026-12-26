#include <RecordProfile.h>
#include <TurntableState.h>
#include <CmdGoToPositionH.h>
#include <Constants.h>

RecordProfile::RecordProfile(TurntableState* state) {
    this->state = state;
    clearProfile();
}

void RecordProfile::clearPlaylist() {
    for(uint8_t i = 0; i < PLAYLIST_MAX_SIZE; i++) {
        playlist[i] = -1;
    }
    playlistSize = 0;
    currentPlaylistIndex = -1;
}

void RecordProfile::clearProfile() {
    for(uint16_t i = 0; i < PROFILE_MAX_SIZE; i++) {
        profile[i] = 0;
        profilePollCount[i] = 0;
    }
    
    for(uint8_t i = 0; i < NORMALIZED_PROFILE_MAX_SIZE; i++) {
        normalizedProfile[i] = 0;
    }
    normalizedProfileSize = 0;

    largestVariance = 0;

    clearPlaylist();
}

bool RecordProfile::playlistEmpty() {
    return playlist[0] == -1;
}

void RecordProfile::addProfileTrackAtPosition() {
    addProfileTrack(state->azEncoder.getNormalizedPosition());
}

void RecordProfile::addProfileToPlaylist() {
    // Do nothing if there are not at least two entries in the profile. This indicates
    // the profile is not yet complete.
    if(normalizedProfileSize < 2) {
        return;
    }

    for(uint8_t i = 0; i < normalizedProfileSize - 1; i++) {
        addToPlaylist(i);
    }
}

void RecordProfile::addProfileTrack(uint16_t position) {
    // You can only add a profile track if it's larger than the last one
    if((normalizedProfileSize == 0 || position > normalizedProfile[normalizedProfileSize - 1]) && normalizedProfileSize < NORMALIZED_PROFILE_MAX_SIZE) {
        normalizedProfile[normalizedProfileSize] = position;
        normalizedProfileSize++;
    }
}

void RecordProfile::addToPlaylist(uint8_t profileIndex) {
    // Exclude the profile's pickup position. Who would want to add that to their playlist?!
    if(profileIndex < normalizedProfileSize - 1 && playlistSize < PLAYLIST_MAX_SIZE) {
        playlist[playlistSize] = profileIndex;
        playlistSize++;
    }
}

void RecordProfile::removePlaylistTrack(uint8_t playlistIndex) {
    // Don't let them delete the current index
    if(playlistIndex != currentPlaylistIndex && playlistIndex < playlistSize) {
        if(playlistIndex < currentPlaylistIndex) {
            currentPlaylistIndex--;
        }

        playlistSize--;

        for(uint8_t i = playlistIndex; i < playlistSize; i++) {
            playlist[i] = playlist[i + 1];
        }

        if(playlistSize < PLAYLIST_MAX_SIZE) {
            playlist[playlistSize] = -1;
        }
    }
}

void RecordProfile::setProfilePosition(uint8_t profileIndex, uint16_t position) {
    if(normalizedProfile[profileIndex] != 0) {
        normalizedProfile[profileIndex] = position;
    }
}

bool RecordProfile::customProfile() {
    return true; // to do: implement this for real when calculated profiles become available
}

void RecordProfile::monitorAutoReturn() {

    if(autoReturn) {
        if(currentPlaylistIndex > -1) {
            bool onOrPastThreshold = state->azEncoder.getNormalizedPosition() >= nextLocation() + AUTO_PICKUP_THRESHOLD;

            // If we've reached the next location for AUTO_PICKUP_TIME_THRESHOLD_MICROS microseconds, advance the playlist index.
            if(onOrPastThreshold && state->clockMicros - lastTimeNotInThreshold > AUTO_PICKUP_TIME_THRESHOLD_MICROS) {
                advancePlaylistIndex();
            } else if(!onOrPastThreshold) {
                lastTimeNotInThreshold = state->clockMicros;
            }
        } else if(normalizedProfileSize > 1) {
            bool onOrPastThreshold = state->azEncoder.getNormalizedPosition() > normalizedProfile[normalizedProfileSize - 1] + AUTO_PICKUP_THRESHOLD;

            if(onOrPastThreshold && state->clockMicros - lastTimeNotInThreshold > AUTO_PICKUP_TIME_THRESHOLD_MICROS) {
                advancePlaylistIndex();
            } else if(!onOrPastThreshold) {
                lastTimeNotInThreshold = state->clockMicros;
            }
        }
    }
}

void RecordProfile::skipForward() {
    // If the playlist is empty, skip to the next track in the profile
    if(playlistEmpty() && normalizedProfileSize > 1) {
        uint16_t currentPosition = state->azEncoder.getNormalizedPosition();
        uint16_t goToPosition = state->calibration.home;

        // If the current position is before the first profile item, then go there.
        if(currentPosition < normalizedProfile[0]) {
            goToPosition = normalizedProfile[0];
        } 
        
        // Otherwise, find the next track to go to, IF we are not on the last track
        else if(currentPosition < normalizedProfile[normalizedProfileSize - 2]) {
            // Iterate through the list until we get to the position the tonearm is past
            for(uint8_t i = 0; i < normalizedProfileSize; i++) {
                if(currentPosition < normalizedProfile[i]) {
                    goToPosition = normalizedProfile[i];
                    break;
                }
            }
        }

        state->currentCommand = std::make_unique<CmdGoToPositionH>(state, goToPosition, 0, SPEED_AUTOMATIC);

        return;
    }

    // If the current index is the last one, go home
    if(playlist[currentPlaylistIndex + 1] == -1) {
        state->playOrReturn();

        if(!customProfile()) {
            clearProfile();
        } else {
            currentPlaylistIndex = -1;
        }
    }

    // Otherwise, we are free to just increment the playlist and go there
    else {
        currentPlaylistIndex++;
        playAtCurrentIndex();
    }
}

void RecordProfile::skipBackward() {
    // If the playlist is empty, skip to the previous track in the profile
    if(playlistEmpty() && normalizedProfileSize > 1) {
        uint16_t currentPosition = state->azEncoder.getNormalizedPosition();

        // Search for a track with a previous track, if we are at least at the first track, then there
        // will be a previous track (previous from first track being home)
        if(currentPosition >= normalizedProfile[0]) {
            uint16_t goToPosition = state->calibration.home;

            // If we are past the last track, go back to the last track
            if(currentPosition >= normalizedProfile[normalizedProfileSize - 1]) {
                goToPosition = normalizedProfile[normalizedProfileSize - 2];
            } 
            
            // Only go back to a previous track if we aren't on the first track. If on the first track, we should go home.
            else if(currentPosition > normalizedProfile[1]) {
                // Iterate through the list until we get to the position the tonearm is past
                for(uint8_t i = 2; i < normalizedProfileSize; i++) {
                    if(currentPosition < normalizedProfile[i]) {
                        goToPosition = normalizedProfile[i - 2];
                        break;
                    }
                }
            }

            state->currentCommand = std::make_unique<CmdGoToPositionH>(state, goToPosition, 0, SPEED_AUTOMATIC);
        }

        return;
    }

    // If the current index is the first one, go home
    if(currentPlaylistIndex == 0) {
        state->playOrReturn();

        if(!customProfile()) {
            clearProfile();
        } else {
            currentPlaylistIndex = -1;
        }
    }

    // Otherwise, we are free to just decrement the playlist and go there
    else if(currentPlaylistIndex > 0) {
        currentPlaylistIndex--;
        playAtCurrentIndex();
    }
}

uint16_t RecordProfile::getProfileDataPointMaxCount() {
    return state->calibration.scanEndPosition - state->calibration.home;
}


void RecordProfile::collectRawDataPoint() {
    uint16_t offset = state->calibration.home;
    uint16_t currPosition = state->azEncoder.getNormalizedPosition();

    // Only allow data collection within the valid bounds
    if(currPosition >= offset && currPosition <= state->calibration.scanEndPosition && profilePollCount[currPosition - offset] < MAX_PROFILE_POLL) {
        profilePollCount[currPosition - offset]++;
        profile[currPosition - offset] += state->getRecordSensorValue();
    }
}

void RecordProfile::averageProfile() {
    uint16_t profileRange = state->calibration.scanEndPosition - state->calibration.home;
    for(uint16_t i = 0; i < profileRange; i++) {
        if(profilePollCount[i] == 0) {
            // Position 0 needs to look ahead to the first collected data point
            if(i == 0) {
                uint16_t lookAheadCounter = 0;
                while(profilePollCount[lookAheadCounter] == 0) {
                    lookAheadCounter++;
                }

                profile[0] = profile[lookAheadCounter] / profilePollCount[lookAheadCounter];
            } else {
                profile[i] = profile[i - 1];
            }
        } else {
            profile[i] = profile[i] / profilePollCount[i];
        }
    }
}

void RecordProfile::findLargestVariance() {
    uint16_t firstVariance = 0;

    uint16_t profileRange = state->calibration.scanEndPosition - state->calibration.home;
    for(uint16_t i = 0; i < (profileRange - 1); i++) {
        if(profile[i + 1] > profile[i]) {
            uint16_t difference = profile[i + 1] - profile[i];
            if(difference > firstVariance) {
                firstVariance = difference;
            }
        }
    }

    for(uint16_t i = 0; i < (profileRange - 1); i++) {
        if(profile[i + 1] > profile[i]) {
            uint16_t difference = profile[i + 1] - profile[i];
            if(difference > largestVariance && difference < firstVariance) {
                largestVariance = difference;
            }
        }
    }
}

void RecordProfile::filterNoisePeaks() {
    uint16_t profileRange = state->calibration.scanEndPosition - state->calibration.home;

    // peaks that are 1 tick width
    for(uint16_t i = 1; i < (profileRange - 1); i++) {
        if(profile[i] > profile[i - 1] && profile[i] > profile[i + 1]) {
            uint16_t lowerDifference = profile[i] - profile[i - 1];
            uint16_t upperDifference = profile[i] - profile[i + 1];

            if(lowerDifference >= 1 && upperDifference >= 1) {
                profile[i] = profile[i] - (lowerDifference / 1.6);
            }
        } else if(profile[i] < profile[i - 1] && profile[i] < profile[i + 1]) {
            uint16_t lowerDifference = profile[i - 1] - profile[i];
            uint16_t upperDifference = profile[i + 1] - profile[i];

            if(lowerDifference >= 5 && upperDifference >= 5) {
                profile[i] = profile[i] + (lowerDifference / 1.6);
            }
        }
    }
}

void RecordProfile::playAtCurrentIndex() {
    playAtTrackIndex(playlist[currentPlaylistIndex]);
}

void RecordProfile::advancePlaylistIndex() {
    // If the next playlist index's value is +1 from the current one, then do not skip the track,
    // just quietly advance the playlist. This implies that the next playlist item is actually the
    // next track on the record.
    if(state->currentCommand == nullptr) {
        if(playlist[currentPlaylistIndex] + 1 == playlist[currentPlaylistIndex + 1]) {
            currentPlaylistIndex++;
        }

        // Otherwise, skip forward
        else {
            skipForward();
        }
    }
}

uint16_t RecordProfile::nextLocation() {
    // The next location is the start of the track after the current one, on the record profile.
    return normalizedProfile[playlist[currentPlaylistIndex] + 1];
}

uint16_t RecordProfile::getCurrentTrackProgress() {
    int8_t trackIndex = getCurrentPlayingTrackIndex();

    if(trackIndex < 0) {
        return 0;
    } else {
        return state->azEncoder.getNormalizedPosition() - normalizedProfile[trackIndex];
    }
}

uint16_t RecordProfile::getCurrentTrackProgressMax() {
    int8_t trackIndex = getCurrentPlayingTrackIndex();

    if(trackIndex < 0) {
        return 0;
    } else {
        return trackRangeByIndex(trackIndex);
    }
}

int8_t RecordProfile::getCurrentPlayingTrackIndex() {
    uint16_t currPos = state->azEncoder.getNormalizedPosition();

    // If before the first track, or after the last track, return -1
    if(normalizedProfileSize < 2 ||  currPos < normalizedProfile[0] || currPos >= normalizedProfile[normalizedProfileSize - 1] || state->currentCommand != nullptr) {
        return -1;
    }

    for(uint8_t i = 0; i < normalizedProfileSize; i++) {

        if(currPos >= normalizedProfile[i] && currPos < normalizedProfile[i + 1]) {
            return i;
        }
    }

    return -1;
}

uint32_t RecordProfile::getPlaylistProgress() {
    if(playlistSize == 0) {
        return 0;
    }

    uint32_t progress = 0;

    if(currentPlaylistIndex > -1) {

        // Add up progress of completed tracks
        for(uint8_t i = 0; i < currentPlaylistIndex; i++) {
            progress += trackRangeByIndex(playlist[i]);
        }

        // Only add current track's progress if there is not a command running
        if(state->currentCommand == nullptr) {
            uint8_t trackIndex = playlist[currentPlaylistIndex];
            int32_t currentTrackProgress = state->azEncoder.getNormalizedPosition() - normalizedProfile[trackIndex];

            if(currentTrackProgress < 0) {
                currentTrackProgress = 0;
            } else {
                uint16_t trackRange = trackRangeByIndex(trackIndex);

                if(currentTrackProgress > trackRange) {
                    currentTrackProgress = trackRange;
                }
            }
            
            progress += currentTrackProgress;
        }
    }

    return progress;
}

uint32_t RecordProfile::getPlaylistProgressMax() {
    uint32_t max = 0;

    if(playlistSize > 0) {
        for(uint8_t i = 0; i < playlistSize; i++) {
            max += trackRangeByIndex(playlist[i]);
        }   
    }

    return max;
}

void RecordProfile::playAtTrackIndex(uint8_t index) {
    state->currentCommand = std::make_unique<CmdGoToPositionH>(state, normalizedProfile[index], 0, SPEED_AUTOMATIC);
}

uint16_t RecordProfile::trackRangeByIndex(uint8_t index) {
    return normalizedProfile[index + 1] - normalizedProfile[index];
}