# Shared by the Switch build and the desktop audio audit.
sound="FrontEndLib/Sound.cpp"
change(sound,"Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 2048)", "Mix_OpenAudio(48000, AUDIO_S16SYS, 2, 1024)")
change(sound,"SDL_mixer(44100, AUDIO_S16SYS, 2, 2048)", "SDL_mixer(48000, AUDIO_S16SYS, 2, 1024)")
audio="DROD/DrodSound.cpp"
# SDL_mixer keeps an RWops into the DB buffer. Free the decoder before its
# backing memory, including fade completion where StopSong isn't called.
change(sound,"void CSound::UpdateMusic()", """static void nxReleaseMusic(Mix_Music*& track, BYTE*& data) {
    if (track) Mix_FreeMusic(track);
    track = nullptr;
    delete[] data;
    data = nullptr;
}

void CSound::UpdateMusic()""")
change(sound,"//Song ended normally (or faded out), play next song in list",
       "nxReleaseMusic(this->pSongStream, this->allocedMusic);")
change(sound,"""if (this->allocedMusic) {
		delete[] this->allocedMusic;
		this->allocedMusic = NULL;
	}
	if (this->pSongStream) {
		Mix_FreeMusic(this->pSongStream);
		this->pSongStream = NULL;
	}""", """SongInfo.bHasEnded = false;
    nxReleaseMusic(this->pSongStream, this->allocedMusic);""")
change(audio,'ASSERT(!"CDrodSound::LoadSong(): Failed to open stream.");',
       "delete[] pRawData; pRawData = NULL;")
# Converted KDD tracks belong to the imported campaign, not the global data pool.
change(audio,"db.Data.FilterByFormat(musicFormats);","""db.Data.FilterByFormat(musicFormats);
    extern bool isClassic();
    if (isClassic()) db.Data.FilterByHold(10001);""")
