// ---- Overview (plain English) ----
// The Hatchery's sound player, a copy of the game's DirectSound code. Sounds are named by 4-character ids
// and loaded from Sounds\<id>.wav into DirectSound buffers, cached (128 KB for the Hatchery) and dropped
// least-recently-used first when space is needed. Up to 32 sounds play at once, each in a "slot"; a
// sound that is already playing is played again through a duplicate buffer. Play returns a slot handle
// for looping sounds (fan "hfan", scanner "hdsk", egg "hmle" / "hfml") that are stopped with Stop;
// PlayOrQueue fires and forgets ("hlgt", "hegg", "hslt"). Update, called on every view timer tick, frees
// finished slots, runs the delay queue and moves fading sounds towards silence.
// Hatchery.exe (Creatures 1 applet) sound manager (reconstruction). Declarations: src/soundmanager.h. Sample: src/sample.cpp,
// SoundSlot: src/soundslot.cpp.
// Compiler-generated, not reconstructed as source: the scalar deleting destructors 0x004062b0 (SoundManager) / 0x00407050
// (QueuedSound, its implicit destructor inline: ~CObject through 0x004070a9), the EH funclets of the constructor (0x00406279 /
// 0x00406287 ~CObArray, 0x0040629f ~CObject), the destructor (0x00406348 / 0x00406356 ~CObArray, 0x0040636e ~CObject, called
// directly), LoadSample (0x0040679f operator delete of the new Sample, 0x00406842 ~CFile), SampleFileSize (0x00406e3e ~CFile)
// and PlayOrQueue (0x00406fb6 ~CObject, 0x00406ffe operator delete), the inline QueuedSound constructor in PlayOrQueue, and the
// inline strcmp / strcpy of LoadSample.
#include <windows.h>
#include <string.h>
#include "soundmanager.h"

// RE_CLASS(SoundManager)
// RE_HOOK(SoundManager, 0x004060e0)
// RE_HOOK(~SoundManager, 0x004062d0)
// RE_HOOK(SoundPath, 0x00406380)
// RE_HOOK(LoadSample, 0x004063a0)
// RE_HOOK(StartSlot, 0x00406850)
// RE_HOOK(StopAll, 0x00406960)
// RE_HOOK(ClearQueue, 0x00406990)
// RE_HOOK(UpdateQueue, 0x004069e0)
// RE_HOOK(Update, 0x00406a40)
// RE_HOOK(StopSlot, 0x00406ae0)
// RE_HOOK(DeleteSample, 0x00406b40)
// RE_HOOK(SetCacheSize, 0x00406bc0)
// RE_HOOK(FlushCache, 0x00406bf0)
// RE_HOOK(RemoveSample, 0x00406c60)
// RE_HOOK(MakeRoom, 0x00406cb0)
// RE_HOOK(SampleFileSize, 0x00406db0)
// RE_HOOK(GetSample, 0x00406e50)
// RE_HOOK(Preload, 0x00406f00)
// RE_HOOK(PlayOrQueue, 0x00406f30)
// RE_HOOK(Play, 0x004070c0)
// RE_HOOK(Stop, 0x00407140)

SoundManager* g_soundManager;                          // 0x0040a040
char SoundManager::s_soundPath[16] = "Sounds\\####.wav";  // 0x0040a640

// Constructor: opens DirectSound, sets "priority" cooperation with the main window and switches the
// primary buffer to 22050 Hz, 16-bit stereo. If a step fails m_initialised stays FALSE and every other
// call quietly does nothing.
// 0x004060e0
SoundManager::SoundManager()
{
    m_directSound = NULL;
    m_primary = NULL;
    m_playing = 0;
    m_nextId = 1;
    m_cacheSize = 0;
    m_cacheUsed = 0;
    m_clock = 0;
    m_initialised = FALSE;
    m_muted = FALSE;

    if (DirectSoundCreate(NULL, &m_directSound, NULL) != DS_OK) {
        m_directSound = NULL;
        return;
    }

    CWinApp* app = AfxGetApp();
    HWND hwnd = (app != NULL && app->m_pMainWnd != NULL) ? app->m_pMainWnd->GetSafeHwnd() : NULL;
    if (hwnd == NULL || m_directSound->SetCooperativeLevel(hwnd, DSSCL_PRIORITY) != DS_OK) {
        m_directSound->Release();
        m_directSound = NULL;
        return;
    }

    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER;

    if (m_directSound->CreateSoundBuffer(&desc, &m_primary, NULL) != DS_OK) {
        m_primary = NULL;
        m_directSound->Release();
        m_directSound = NULL;
        return;
    }

    WAVEFORMATEX format;
    memset(&format, 0, sizeof format);
    m_primary->GetFormat(&format, sizeof format, NULL);
    format.nChannels = 2;
    format.nSamplesPerSec = 22050;
    format.nAvgBytesPerSec = 88200;
    format.nBlockAlign = 4;
    format.wBitsPerSample = 16;

    if (m_primary->SetFormat(&format) == DS_OK) {
        m_playing = 0;
        m_nextId = 1;
        for (int i = 0; i < 32; i++) {
            m_slots[i].id = 0;
        }
        m_initialised = TRUE;
        m_muted = FALSE;
    } else {
        m_primary->Release();
        m_primary = NULL;
        m_directSound->Release();
        m_directSound = NULL;
    }
}

// Destructor: stops everything, empties the cache and releases primary buffer and DirectSound.
// Fixed R-HAT-25: release m_primary and any partially-initialised m_directSound.
// 0x004062d0
SoundManager::~SoundManager()
{
    if (m_initialised) {
        StopAll();
        FlushCache();
        m_initialised = FALSE;
    }
    if (m_primary != NULL) {
        m_primary->Release();
        m_primary = NULL;
    }
    if (m_directSound != NULL) {
        m_directSound->Release();
        m_directSound = NULL;
    }
}

// Returns "Sounds\<id>.wav": the id's 4 bytes are written over the "####" of one shared static buffer.
// 0x00406380
char* SoundManager::SoundPath(DWORD id)
{
    int i = 0;
    do {
        s_soundPath[i + 7] = ((const char*)&id)[i];
        i++;
    } while (i < 4);
    return s_soundPath;
}

// Loads Sounds\<id>.wav into a new static DirectSound buffer and wraps it in a Sample (see the chunk list
// below). The file read results are not checked.
// 0x004063a0
Sample* SoundManager::LoadSample(DWORD id)
{
    if (!m_initialised)
        return NULL;
    CFile file;
    if (!file.Open(SoundPath(id), CFile::shareExclusive | CFile::shareDenyWrite))
        return NULL;
    // Sounds\<id>.wav: RIFF, WAVE, "fmt " (PCMWAVEFORMAT, longer chunks skipped), an optional "fact", then "data"
    char tag[5] = "xxxx";
    DWORD riffSize = 0;
    PCMWAVEFORMAT format;
    DWORD formatSize = 0;
    memset(&format, 0, sizeof format);
    if (file.Read(tag, 4) != 4)
        return NULL;
    tag[4] = '\0';
    if (strcmp(tag, "RIFF") != 0)
        return NULL;
    if (file.Read(&riffSize, 4) != 4)
        return NULL;
    if (file.Read(tag, 4) != 4)
        return NULL;
    tag[4] = '\0';
    if (strcmp(tag, "WAVE") != 0)
        return NULL;
    if (file.Read(tag, 4) != 4)
        return NULL;
    tag[4] = '\0';
    if (strcmp(tag, "fmt ") != 0)
        return NULL;
    if (file.Read(&formatSize, 4) != 4 || formatSize < 16)
        return NULL;
    if (file.Read(&format.wf.wFormatTag, 2) != 2 ||
        file.Read(&format.wf.nChannels, 2) != 2 ||
        file.Read(&format.wf.nSamplesPerSec, 4) != 4 ||
        file.Read(&format.wf.nAvgBytesPerSec, 4) != 4 ||
        file.Read(&format.wf.nBlockAlign, 2) != 2 ||
        file.Read(&format.wBitsPerSample, 2) != 2)
        return NULL;
    if (formatSize > 16)
        file.Seek(formatSize - 16, CFile::current);
    if (file.Read(tag, 4) != 4)
        return NULL;
    tag[4] = '\0';
    if (strcmp(tag, "fact") == 0) {
        file.Seek(8, CFile::current);
        if (file.Read(tag, 4) != 4)
            return NULL;
        tag[4] = '\0';
    }
    if (strcmp(tag, "data") != 0)
        return NULL;
    DWORD dataSize = 0;
    if (file.Read(&dataSize, 4) != 4 || dataSize == 0)
        return NULL;
    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC;
    desc.dwBufferBytes = dataSize;
    desc.lpwfxFormat = (LPWAVEFORMATEX)&format;
    IDirectSoundBuffer* buffer = NULL;
    HRESULT result = m_directSound->CreateSoundBuffer(&desc, &buffer, NULL);
    if (result != DS_OK || buffer == NULL) {
        return NULL;
    }
    void* part1 = NULL;
    DWORD size1 = 0;
    void* part2 = NULL;
    DWORD size2 = 0;
    result = buffer->Lock(0, dataSize, &part1, &size1, &part2, &size2, 0);
    if (result == DSERR_BUFFERLOST) {
        buffer->Restore();
        result = buffer->Lock(0, dataSize, &part1, &size1, &part2, &size2, 0);
    }
    if (result != DS_OK || part1 == NULL) {
        buffer->Release();
        return NULL;
    }
    if (size1 > 0)
        file.Read(part1, size1);
    if (part2 != NULL && size2 > 0)
        file.Read(part2, size2);
    buffer->Unlock(part1, size1, part2, size2);
    Sample* sample = new Sample;
    if (sample == NULL) {
        buffer->Release();
        return NULL;
    }
    sample->m_id = id;
    sample->m_lastUsed = m_clock++;
    sample->m_size = (int)dataSize;
    sample->m_useCount = 0;
    sample->m_buffer = buffer;
    return sample;
}

// Starts a sample in the first free slot with the given volume (-10000 silent .. 0 full) and pan; loop
// makes it repeat. If the sample's own buffer is already playing, a duplicate buffer is used and the
// sample's use count goes up. Returns the slot number, or -1 if DirectSound is off, all 32 are busy,
// or DuplicateSoundBuffer / Play fails.
// 0x00406850
int SoundManager::StartSlot(Sample* sample, int volume, int pan, BOOL loop)
{
    if (!m_initialised || sample == NULL || sample->m_buffer == NULL || m_playing >= 32) {
        return -1;
    }

    int i = 0;
    while (i < 32 && m_slots[i].id != 0) {
        i++;
    }
    if (i >= 32) {
        return -1;
    }

    SoundSlot* slot = &m_slots[i];
    IDirectSoundBuffer* buffer = sample->m_buffer;
    IDirectSoundBuffer* playBuffer = buffer;
    BOOL duplicated = FALSE;
    DWORD status = 0;

    if (buffer->GetStatus(&status) != DS_OK) {
        return -1;
    }

    // Fixed R-HAT-26: only increment use count / claim slot if DuplicateSoundBuffer and Play succeed.
    if (status & DSBSTATUS_PLAYING) {
        if (m_directSound->DuplicateSoundBuffer(buffer, &playBuffer) != DS_OK || playBuffer == NULL) {
            return -1;
        }
        duplicated = TRUE;
    }

    DWORD flags = loop ? DSBPLAY_LOOPING : 0;
    playBuffer->SetVolume(volume);
    playBuffer->SetPan(pan);
    if (playBuffer->Play(0, 0, flags) != DS_OK) {
        if (duplicated) {
            playBuffer->Release();
        }
        return -1;
    }

    slot->buffer = playBuffer;
    slot->sample = duplicated ? sample : NULL;
    if (duplicated) {
        sample->m_useCount++;
    }
    if (++m_nextId == 0) {
        m_nextId = 1;
    }
    slot->id = m_nextId;
    slot->controlled = FALSE;
    slot->fadeStep = 0;
    m_playing++;
    return i;
}

// Stops every slot and empties the delay queue.
// 0x00406960
void SoundManager::StopAll()
{
    if (m_initialised) {
        ClearQueue();
        if (m_playing != 0) {
            for (int i = 0; i < 32; i++)
                StopSlot(i);
        }
    }
}

// Deletes every delayed sound waiting in the queue.
// 0x00406990
void SoundManager::ClearQueue()
{
    int i = 0;
    if (0 < m_queue.GetSize()) {
        do {
            QueuedSound* p = (QueuedSound*)m_queue.GetAt(i);
            if (p != NULL) {
                delete p;
            }
            i++;
        } while (i < m_queue.GetSize());
    }
    m_queue.SetSize(0, -1);
}

// Counts down the delayed sounds (walking the queue from the end) and starts those whose delay has run
// out, removing them from the queue.
// 0x004069e0
void SoundManager::UpdateQueue()
{
    QueuedSound* q;
    int i = m_queue.GetSize();
    do {
        i--;
        if (i < 0) {
            return;
        }
        while (true) {
            q = (QueuedSound*)m_queue.GetAt(i);
            if (q != NULL && 0 < q->m_delay) {
                break;
            }
            if (q != NULL) {
                PlayOrQueue(q->m_id, 0, q->m_volume, q->m_pan);
                delete q;
            }
            m_queue.RemoveAt(i, 1);
            i--;
            if (i < 0) {
                return;
            }
        }
        q->m_delay = q->m_delay - 1;
    } while (true);
}

// Housekeeping on every timer tick: plays due queued sounds, frees slots whose sound has finished (unless
// the caller still holds the handle) and moves fading sounds towards silence, stopping them below -9999.
// 0x00406a40
void SoundManager::Update()
{
    if (m_initialised) {
        UpdateQueue();
        if (m_playing != 0) {
            int i = 0;
            do {
                SoundSlot* slot = &m_slots[i];
                if (slot->id != 0) {
                    if (slot->buffer == NULL) {
                        StopSlot(i);
                    } else {
                        DWORD status = 0;
                        if (slot->buffer->GetStatus(&status) != DS_OK || !(status & DSBSTATUS_PLAYING)) {
                            if (!slot->controlled) {
                                StopSlot(i);
                            }
                        } else if (slot->fadeStep != 0) {
                            long volume = -10000;
                            if (slot->buffer->GetVolume(&volume) != DS_OK) {
                                StopSlot(i);
                            } else {
                                volume += slot->fadeStep;
                                if (volume < -9999) {
                                    StopSlot(i);
                                } else {
                                    slot->buffer->SetVolume(volume);
                                }
                            }
                        }
                    }
                }
                i++;
            } while (i < 32);
        }
    }
}

// Stops the sound in one slot and frees the slot; a duplicate buffer is released and the sample's use
// count lowered.
// 0x00406ae0
void SoundManager::StopSlot(int slot)
{
    if (slot < 0 || slot >= 32) {
        return;
    }
    if (m_playing != 0 && m_initialised != 0) {
        SoundSlot* s = &m_slots[slot];
        if (s->id != 0) {
            s->id = 0;
            s->controlled = FALSE;
            s->fadeStep = 0;
            IDirectSoundBuffer* buf = s->buffer;
            Sample* sample = s->sample;
            s->buffer = NULL;
            s->sample = NULL;
            if (buf != NULL) {
                buf->Stop();
                if (sample != NULL) {
                    buf->Release();
                    sample->m_useCount--;
                }
            }
            m_playing--;
        }
    }
}

// Removes a sample from memory: stops any slot using a duplicate of it, then releases its
// DirectSound buffer and deletes it.
// 0x00406b40
void SoundManager::DeleteSample(Sample* sample)
{
    if (sample != NULL) {
        // Fixed R-HAT-27: stop all slots referencing this sample (including still-playing duplicates)
        // so StopSlot can never dereference a freed Sample pointer later.
        for (int i = 0; i < 32; i++) {
            if (m_slots[i].id != 0 && (m_slots[i].sample == sample ||
                (m_slots[i].buffer != NULL && m_slots[i].buffer == sample->m_buffer))) {
                StopSlot(i);
            }
        }
        if (sample->m_buffer != NULL) {
            sample->m_buffer->Release();
            sample->m_buffer = NULL;
        }
        delete sample;
    }
}

// Sets the cache size in kilobytes, emptying the cache first.
// 0x00406bc0
void SoundManager::SetCacheSize(int kilobytes)
{
    FlushCache();
    m_cacheSize = kilobytes << 10;
    m_cacheUsed = 0;
    m_clock = 0;
}

// Stops all sounds and deletes every cached sample.
// 0x00406bf0
int SoundManager::FlushCache()
{
    int i = 0;
    if (m_initialised) {
        StopAll();
        if (0 < m_cacheSize) {
            if (0 < m_samples.GetSize()) {
                do {
                    DeleteSample((Sample*)m_samples.GetAt(i));
                    i++;
                } while (i < m_samples.GetSize());
            }
            m_samples.SetSize(0, -1);
        }
    }
    m_cacheUsed = 0;
    return 0;
}

// Removes cache entry `index`, giving its bytes back to the cache.
// 0x00406c60
int SoundManager::RemoveSample(int index)
{
    // Fixed R-HAT-28: reject negative indices and index == size.
    if (index < 0 || index >= m_samples.GetSize()) {
        return 3;
    }
    Sample* sample = (Sample*)m_samples.GetAt(index);
    if (sample != NULL) {
        m_cacheUsed -= sample->m_size;
        DeleteSample(sample);
    }
    m_samples.RemoveAt(index, 1);
    return 0;
}

// Makes room for `bytes` more in the cache by dropping the least recently used samples that are not
// playing. Returns 0 on success, 2 if the sound is bigger than the whole cache or nothing more can go.
// 0x00406cb0
int SoundManager::MakeRoom(int bytes)
{
    if (m_cacheSize < bytes) {
        return 2;
    }
    BOOL full = FALSE;
    while (m_cacheSize - m_cacheUsed < bytes) {
        if (full) {
            return 2;
        }
        int oldest = 0x7fffffff;
        int index = -1;
        for (int i = 0; i < m_samples.GetSize(); i++) {
            Sample* s = (Sample*)m_samples.GetAt(i);
            if (s != NULL && s->m_buffer != NULL && s->m_lastUsed < oldest) {
                DWORD status = 0;
                s->m_buffer->GetStatus(&status);
                if (!(status & DSBSTATUS_PLAYING) && s->m_useCount == 0) {
                    oldest = s->m_lastUsed;
                    index = i;
                }
            }
        }
        if (index == -1) {
            full = TRUE;
        } else {
            RemoveSample(index);
        }
    }
    if (full) {
        return 2;
    }
    m_directSound->Compact();
    return 0;
}

// Size of Sounds\<id>.wav in bytes (0 if missing): the cache cost charged before loading.
// 0x00406db0
int SoundManager::SampleFileSize(DWORD id)
{
    CFile file;
    if (!file.Open(SoundPath(id), CFile::shareExclusive | CFile::shareDenyWrite, NULL)) {
        return 0;
    }
    return file.GetLength();
}

// Returns the cached sample for `id` (marking it as just used), or makes room and loads it.
// 0x00406e50
Sample* SoundManager::GetSample(DWORD id)
{
    int i = 0;
    BOOL found = FALSE;
    Sample* sample;
    do {
        if (m_samples.GetSize() <= i) {
            break;
        }
        sample = (Sample*)m_samples.GetAt(i);
        if (sample->m_id == id) {
            found = TRUE;
        } else {
            i = i + 1;
        }
    } while (!found);
    if (found) {
        sample->m_lastUsed = m_clock;
        m_clock = m_clock + 1;
        return sample;
    }
    int size = SampleFileSize(id);
    if (MakeRoom(size) != 0) {
        return NULL;
    }
    Sample* loaded = LoadSample(id);
    if (loaded != NULL) {
        m_samples.Add(loaded);
        m_cacheUsed = m_cacheUsed + loaded->m_size;
    }
    return loaded;
}

// Loads a sound into the cache without playing it. 0 = ok, 3 = could not load, 6 = sound off.
// 0x00406f00
int SoundManager::Preload(DWORD id)
{
    if (!m_muted && m_initialised) {
        return GetSample(id) == NULL ? 3 : 0;
    }
    return 6;
}

// Plays a sound once without giving out a handle: now if delay is 0, otherwise after `delay` Update calls.
// 0 = ok / queued, 3 = could not play, 6 = sound off.
// 0x00406f30
int SoundManager::PlayOrQueue(DWORD id, int delay, int volume, int pan)
{
    if (m_muted || !m_initialised) {
        return 6;
    }

    if (delay == 0) {
        Sample* sample = GetSample(id);
        if (sample == NULL) {
            return 3;
        }
        return StartSlot(sample, volume, pan, FALSE) == -1 ? 3 : 0;
    }

    int result = Preload(id);
    if (result == 0) {
        QueuedSound* q = new QueuedSound;
        if (q == NULL) {
            return 3;
        }
        q->m_id = id;
        q->m_delay = delay;
        q->m_volume = volume;
        q->m_pan = pan;
        m_queue.Add(q);
    }
    return result;
}

// Plays a sound and gives the caller its slot handle (looping if asked), so it can be stopped later.
// 0 = playing, 3 = could not play, 6 = sound off.
// 0x004070c0
int SoundManager::Play(DWORD id, int* handle, int volume, int pan, BOOL looping)
{
    if (m_muted != 0 || m_initialised == 0) {
        return 6;
    }
    if (handle == NULL) {
        return 3;
    }
    Sample* sample = GetSample(id);
    if (sample == NULL) {
        return 3;
    }
    int slot = StartSlot(sample, volume, pan, looping);
    *handle = slot;
    if (slot < 0 || slot >= 32) {
        return 3;
    }
    m_slots[slot].controlled = TRUE;
    return 0;
}

// Stops the sound in slot `handle`, either at once or by fading it out over about 15 Update calls.
// Fixed R-HAT-29: validate slot state/buffer and ensure fadeStep is always strictly negative (or stop
// immediately if already near silence).
// 0x00407140
int SoundManager::Stop(int handle, BOOL fade)
{
    if (m_muted || !m_initialised) {
        return 6;
    }
    if (handle < 0 || handle >= 32) {
        return 4;
    }
    if (m_slots[handle].id == 0 || m_slots[handle].buffer == NULL) {
        return 4;
    }
    m_slots[handle].controlled = FALSE;
    if (!fade) {
        StopSlot(handle);
        return 0;
    }
    long volume = -10000;
    if (m_slots[handle].buffer->GetVolume(&volume) != DS_OK || volume <= -9999) {
        StopSlot(handle);
        return 0;
    }
    int step = (-10000 - volume) / 15;
    if (step >= 0) {
        step = -1;
    }
    m_slots[handle].fadeStep = step;
    return 0;
}
