#include "global.h"
#include "m4a.h"
#include "test/test.h"

extern struct WaveData DirectSoundWaveData_sc88pro_organ2;
extern struct WaveData Cry_Pikachu;

enum
{
    WAIT_96 = 0xB0,
    END_TRACK = 0xB1,
    SET_VOICE = 0xBD,
    SET_VOLUME = 0xBE,
    NOTE_96 = 0xFF,
};

static const struct ToneData sTones[] = {
    { .wav = &DirectSoundWaveData_sc88pro_organ2, .attack = 255, .sustain = 255 },
    { .wav = &Cry_Pikachu, .attack = 255, .sustain = 255 },
};

static const u8 sInstrumentTrack[] = { SET_VOICE, 0, SET_VOLUME, 32, NOTE_96, 60, 127, WAIT_96, END_TRACK };
static const u8 sCryTrack[] = { SET_VOICE, 1, SET_VOLUME, 32, NOTE_96, 60, 127, WAIT_96, END_TRACK };
static const u8 sSilentTrack[] = { WAIT_96, END_TRACK };

static const struct
{
    struct SongHeader header;
    const u8 *additionalTracks[15];
} sFullTrackSong = {
    .header = {
        .trackCount = 16,
        .reverb = SOUND_MODE_REVERB_SET | 32,
        .tone = (struct ToneData *)sTones,
        .part = { (u8 *)sCryTrack },
    },
    .additionalTracks = {
        [0 ... 13] = sInstrumentTrack,
        [14] = sSilentTrack,
    },
};

TEST("HQ mixer plays 15 PCM voices across a 16-track song")
{
    u32 frame, channel, sample;
    u32 activeTracks;
    u32 activeVoices = 0;
    u8 previousReverb = gSoundInfo.reverb;
    bool32 cryAdvanced = FALSE;
    s8 mixedSample = 0;

    MPlayStart(&gMPlayInfo_BGM, (struct SongHeader *)&sFullTrackSong);
    for (frame = 0; frame < 6; frame++)
        VBlankIntrWait();

    for (channel = 0; channel < ARRAY_COUNT(gSoundInfo.chans); channel++)
    {
        const struct SoundChannel *voice = &gSoundInfo.chans[channel];
        if (voice->statusFlags & SOUND_CHANNEL_SF_ENV)
        {
            activeVoices++;
            if (voice->wav == &Cry_Pikachu && voice->count < Cry_Pikachu.size)
                cryAdvanced = TRUE;
        }
    }

    for (sample = 0; sample < ARRAY_COUNT(gSoundInfo.pcmBuffer); sample++)
        mixedSample |= gSoundInfo.pcmBuffer[sample];

    activeTracks = gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK;
    m4aMPlayStop(&gMPlayInfo_BGM);
    m4aSoundMode(SOUND_MODE_REVERB_SET | previousReverb);

    EXPECT_EQ(activeTracks, TRACKS_ALL);
    EXPECT_EQ(activeVoices, 15);
    EXPECT(cryAdvanced);
    EXPECT_NE(mixedSample, 0);
}
