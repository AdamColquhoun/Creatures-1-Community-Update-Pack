// ---- Overview (plain English) ----
// SoundManager: the kit's little DirectSound sound player (the same code as the game's and the other
// kits'). Sounds are named by four letters ("kito" = Sounds\kito.wav). A loaded sound is a Sample (a
// DirectSound buffer) kept in a cache limited to m_cacheSize bytes; when the cache is full the least
// recently used sample that is not playing is thrown out. Up to 32 sounds play at once, each in a
// SoundSlot; a sample that is already playing is duplicated so it can play twice. Play gives the
// caller a handle (looping music), PlayOrQueue plays a one-off sound now or after a delay, and Update,
// meant to run every timer tick, frees finished slots, starts queued sounds and fades. The Injector
// only uses it for its looping background tune.
// Injector.exe (Creatures 1 applet "Object Injector") sound manager (reconstruction; the same source as Score Kit's and Hatchery's, ported from applets/scorekit). Declarations: src/soundmanager.h. Sample: src/sample.cpp,
// SoundSlot: src/soundslot.cpp.
// Compiler-generated, not reconstructed as source: the scalar deleting destructors 0x00406a30 (SoundManager) / 0x004077d0
// (QueuedSound, its implicit destructor inline: ~CObject through 0x00407829), the EH funclets of the constructor (0x004069f9 /
// 0x00406a07 ~CObArray, 0x00406a1f ~CObject), the destructor (0x00406ac8 / 0x00406ad6 ~CObArray, 0x00406aee ~CObject, called
// directly), LoadSample (0x00406f1f operator delete of the new Sample, 0x00406fc2 ~CFile), SampleFileSize (0x004075be ~CFile)
// and PlayOrQueue (0x00407736 ~CObject, 0x0040777e operator delete), the inline QueuedSound constructor in PlayOrQueue, and the
// inline strcmp / strcpy of LoadSample.
#include <windows.h>
#include <string.h>
#include "soundmanager.h"

// RE_CLASS(SoundManager)
// RE_HOOK(SoundManager, 0x00406860)
// RE_HOOK(~SoundManager, 0x00406a50)
// RE_HOOK(SoundPath, 0x00406b00)
// RE_HOOK(LoadSample, 0x00406b20)
// RE_HOOK(StartSlot, 0x00406fd0)
// RE_HOOK(StopAll, 0x004070e0)
// RE_HOOK(ClearQueue, 0x00407110)
// RE_HOOK(UpdateQueue, 0x00407160)
// RE_HOOK(Update, 0x004071c0)
// RE_HOOK(StopSlot, 0x00407260)
// RE_HOOK(DeleteSample, 0x004072c0)
// RE_HOOK(SetCacheSize, 0x00407340)
// RE_HOOK(FlushCache, 0x00407370)
// RE_HOOK(RemoveSample, 0x004073e0)
// RE_HOOK(MakeRoom, 0x00407430)
// RE_HOOK(SampleFileSize, 0x00407530)
// RE_HOOK(GetSample, 0x004075d0)
// RE_HOOK(Preload, 0x00407680)
// RE_HOOK(PlayOrQueue, 0x004076b0)
// RE_HOOK(Play, 0x00407840)
// RE_HOOK(Stop, 0x004078c0)

SoundManager* g_soundManager;                          // 0x0040e294
char SoundManager::s_soundPath[16] = "Sounds\\####.wav";  // 0x0040e428

// Constructor: opens DirectSound (priority level, tied to the main window) and sets the primary
// buffer's format to 22,050 Hz, 16-bit stereo. If any step fails the manager stays "uninitialised" and
// every later call does nothing.
// 0x00406860
SoundManager::SoundManager()
{
    m_cacheSize = 0;
    m_cacheUsed = 0;
    m_clock = 0;
    m_playing = 0;
    m_nextId = 1;
    m_directSound = NULL;
    m_primary = NULL;
    m_initialised = FALSE;
    // R-INJ-31: always initialise m_muted before any early return.
    m_muted = FALSE;
    for (int i = 0; i < 32; i++) {
        m_slots[i].id = 0;
        m_slots[i].buffer = NULL;
        m_slots[i].sample = NULL;
        m_slots[i].controlled = FALSE;
        m_slots[i].fadeStep = 0;
    }

    if (DirectSoundCreate(NULL, &m_directSound, NULL) != DS_OK) {
        m_directSound = NULL;
        return;
    }

    HWND hWnd = NULL;
    CWinApp* pApp = AfxGetApp();
    if (pApp != NULL && pApp->m_pMainWnd != NULL)
        hWnd = pApp->m_pMainWnd->m_hWnd;

    if (m_directSound->SetCooperativeLevel(hWnd, DSSCL_PRIORITY) != DS_OK) {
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
    // 22050 samples x 4 bytes (2 channels x 16 bits)
    format.nAvgBytesPerSec = 88200;
    format.nBlockAlign = 4;
    format.wBitsPerSample = 16;

    if (m_primary->SetFormat(&format) == DS_OK) {
        m_initialised = TRUE;
    } else {
        m_primary->Release();
        m_primary = NULL;
        m_directSound->Release();
        m_directSound = NULL;
    }
}

// Destructor: stops everything, empties the cache and closes DirectSound.
// 0x00406a50
SoundManager::~SoundManager()
{
    if (m_initialised) {
        StopAll();
        FlushCache();
        if (m_primary != NULL) {
            m_primary->Release();
            m_primary = NULL;
        }
        if (m_directSound != NULL) {
            m_directSound->Release();
            m_directSound = NULL;
        }
    }
}

// Builds the file name "Sounds\<id>.wav" by writing the id's four bytes over "####" (a static buffer).
// 0x00406b00
char* SoundManager::SoundPath(DWORD id)
{
    // this is unused. The 4 bytes of id (memory order, little-endian) overwrite
    // the "####" placeholder at s_soundPath + 7 ("Sounds\####.wav").
    int i = 0;
    do {
        s_soundPath[i + 7] = ((const char*)&id)[i];
        i++;
    } while (i < 4);
    return s_soundPath;
}

// Loads Sounds\<id>.wav into a new static DirectSound buffer. Understands only the simple layout
// RIFF / WAVE / "fmt " / optional "fact" / "data"; returns NULL on anything else.
// 0x00406b20
Sample* SoundManager::LoadSample(DWORD id)
{
    if (!m_initialised || m_directSound == NULL) {
        return NULL;
    }

    CFile file;
    // R-INJ-30: open read-only with shareDenyWrite (not shareExclusive|shareDenyWrite == shareDenyRead).
    if (!file.Open(SoundPath(id), CFile::modeRead | CFile::shareDenyWrite, NULL)) {
        return NULL;
    }

    char tag[5] = "xxxx";
    if (file.Read(tag, 4) != 4 || strcmp(tag, "RIFF") != 0) {
        file.Close();
        return NULL;
    }
    DWORD riffSize = 0;
    if (file.Read(&riffSize, 4) != 4) {
        file.Close();
        return NULL;
    }
    if (file.Read(tag, 4) != 4 || strcmp(tag, "WAVE") != 0) {
        file.Close();
        return NULL;
    }

    PCMWAVEFORMAT format;
    memset(&format, 0, sizeof format);
    BOOL haveFmt = FALSE;
    BOOL haveData = FALSE;
    DWORD dataSize = 0;
    DWORD dataPos = 0;

    DWORD fileLen = file.GetLength();
    LONG curPos = file.Seek(0, CFile::current);
    while (curPos >= 0 && (DWORD)curPos + 8 <= fileLen) {
        DWORD chunkSize = 0;
        if (file.Read(tag, 4) != 4 || file.Read(&chunkSize, 4) != 4) {
            break;
        }
        tag[4] = '\0';
        LONG chunkStartPos = file.Seek(0, CFile::current);
        if (chunkStartPos < 0) {
            break;
        }
        DWORD chunkStart = (DWORD)chunkStartPos;
        if (strcmp(tag, "fmt ") == 0 && chunkSize >= 16) {
            if (file.Read(&format.wf.wFormatTag, 2) != 2 ||
                file.Read(&format.wf.nChannels, 2) != 2 ||
                file.Read(&format.wf.nSamplesPerSec, 4) != 4 ||
                file.Read(&format.wf.nAvgBytesPerSec, 4) != 4 ||
                file.Read(&format.wf.nBlockAlign, 2) != 2 ||
                file.Read(&format.wBitsPerSample, 2) != 2) {
                file.Close();
                return NULL;
            }
            haveFmt = TRUE;
        } else if (strcmp(tag, "data") == 0) {
            dataSize = chunkSize;
            dataPos = chunkStart;
            haveData = TRUE;
            if (haveFmt) {
                break;
            }
        }
        // Advance past this chunk (RIFF chunks are 2-byte aligned).
        DWORD skip = chunkSize + (chunkSize & 1);
        if (chunkStart + skip < chunkStart || chunkStart + skip > fileLen) {
            break;
        }
        curPos = file.Seek((LONG)(chunkStart + skip), CFile::begin);
    }

    if (!haveFmt || !haveData || dataSize == 0 || dataPos + dataSize < dataPos || dataPos + dataSize > fileLen) {
        file.Close();
        return NULL;
    }

    file.Seek((LONG)dataPos, CFile::begin);

    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC;
    desc.dwBufferBytes = dataSize;
    desc.lpwfxFormat = (LPWAVEFORMATEX)&format;

    IDirectSoundBuffer* buffer = NULL;
    if (m_directSound->CreateSoundBuffer(&desc, &buffer, NULL) != DS_OK || buffer == NULL) {
        file.Close();
        return NULL;
    }

    void* part1 = NULL;
    DWORD size1 = 0;
    void* part2 = NULL;
    DWORD size2 = 0;
    HRESULT result = buffer->Lock(0, dataSize, &part1, &size1, &part2, &size2, 0);
    if (result == DSERR_BUFFERLOST) {
        buffer->Restore();
        result = buffer->Lock(0, dataSize, &part1, &size1, &part2, &size2, 0);
    }
    if (result != DS_OK) {
        // R-INJ-29: release buffer if Lock fails so DirectSound memory does not leak.
        buffer->Release();
        file.Close();
        return NULL;
    }

    BOOL readOk = TRUE;
    if (part1 != NULL && size1 > 0 && file.Read(part1, size1) != size1) {
        readOk = FALSE;
    }
    if (readOk && part2 != NULL && size2 > 0 && file.Read(part2, size2) != size2) {
        readOk = FALSE;
    }
    buffer->Unlock(part1, size1, part2, size2);
    file.Close();

    if (!readOk) {
        buffer->Release();
        return NULL;
    }

    Sample* sample = new Sample;
    if (sample == NULL) {
        buffer->Release();
        return NULL;
    }
    sample->m_id = id;
    sample->m_lastUsed = m_clock;
    m_clock++;
    sample->m_size = (int)dataSize;
    sample->m_useCount = 0;
    sample->m_buffer = buffer;
    return sample;
}

// Starts a sample in the first free slot (a duplicate of its buffer if the buffer is already playing),
// with the given volume and pan. Returns the slot number, or -1 when nothing can play.
// 0x00406fd0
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

    IDirectSoundBuffer* buffer = sample->m_buffer;
    SoundSlot* slot = &m_slots[i];
    DWORD status = 0;
    HRESULT result = DS_OK;

    buffer->GetStatus(&status);
    if (status & DSBSTATUS_PLAYING) {
        IDirectSoundBuffer* dup = NULL;
        result = m_directSound->DuplicateSoundBuffer(buffer, &dup);
        // R-INJ-28: only assign slot->sample and increment use count if DuplicateSoundBuffer succeeded.
        if (result != DS_OK || dup == NULL) {
            slot->buffer = NULL;
            slot->sample = NULL;
            return -1;
        }
        slot->buffer = dup;
        slot->sample = sample;
        sample->m_useCount++;
    } else {
        slot->buffer = buffer;
        slot->sample = NULL;
    }

    DWORD flags = loop ? DSBPLAY_LOOPING : 0;
    slot->buffer->SetVolume(volume);
    slot->buffer->SetPan(pan);
    if (slot->buffer->Play(0, 0, flags) != DS_OK) {
        // R-INJ-28: clean up duplicate and return -1 on Play failure.
        if (slot->sample != NULL) {
            slot->buffer->Release();
            slot->sample->m_useCount--;
        }
        slot->buffer = NULL;
        slot->sample = NULL;
        return -1;
    }

    slot->id = ++m_nextId;
    m_playing++;
    slot->controlled = FALSE;
    slot->fadeStep = 0;
    return i;
}

// Forgets every queued sound and stops all 32 slots.
// 0x004070e0
void SoundManager::StopAll()
{
    if (m_initialised != 0) {
        ClearQueue();
        if (m_playing != 0) {
            int slot = 0;
            int next;
            do {
                next = slot + 1;
                StopSlot(slot);
                slot = next;
            } while (next < 32);
        }
    }
}

// Deletes every queued (delayed) sound.
// 0x00407110
void SoundManager::ClearQueue()
{
    int i = 0;
    if (0 < m_queue.GetSize()) {
        do {
            QueuedSound* queued = (QueuedSound*)m_queue.GetAt(i);
            if (queued != NULL) {
                delete queued;
            }
            i++;
        } while (i < m_queue.GetSize());
    }
    m_queue.RemoveAll();
}

// Counts down the delays of the queued sounds (walking the queue backwards) and plays those whose
// delay has run out.
// 0x00407160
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
            if (0 < q->m_delay) {
                break;
            }
            PlayOrQueue(q->m_id, 0, q->m_volume, q->m_pan);
            if (q != NULL) {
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

// Per-tick work: queued sounds, then for each busy slot: a finished one-off sound is freed, a fading
// sound gets quieter and is stopped below -99.99 dB. (In the Injector this never runs: R-INJ-01.)
// 0x004071c0
void SoundManager::Update()
{
    if (m_initialised != 0) {
        UpdateQueue();
        if (m_playing != 0) {
            int i = 0;
            do {
                SoundSlot* slot = &m_slots[i];
                if (slot->id != 0) {
                    IDirectSoundBuffer* buffer = slot->buffer;
                    DWORD status;
                    buffer->GetStatus(&status);
                    if ((status & DSBSTATUS_PLAYING) == 0) {
                        if (slot->controlled == 0) {
                            StopSlot(i);
                        }
                    } else if (slot->fadeStep != 0) {
                        long volume;
                        buffer->GetVolume(&volume);
                        volume = volume + slot->fadeStep;
                        if (volume < -9999) {
                            StopSlot(i);
                        } else {
                            buffer->SetVolume(volume);
                        }
                    }
                }
                i++;
            } while (i < 32);
        }
    }
}

// Stops one slot and frees it; a duplicated buffer is released and its sample's use count lowered.
// 0x00407260
void SoundManager::StopSlot(int slot)
{
    if (slot < 0 || slot >= 32) {
        return;
    }
    if (m_playing != 0 && m_initialised) {
        SoundSlot* s = &m_slots[slot];
        if (s->id != 0) {
            s->id = 0;
            if (s->buffer != NULL) {
                s->buffer->Stop();
                if (s->sample != NULL) {
                    s->buffer->Release();
                    s->sample->m_useCount--;
                }
            }
            s->buffer = NULL;
            s->sample = NULL;
            m_playing--;
        }
    }
}

// Frees a sample: stops the slots playing duplicates of it that have finished, releases its buffer.
// 0x004072c0
void SoundManager::DeleteSample(Sample* sample)
{
    if (sample != NULL) {
        if (0 < sample->m_useCount) {
            for (int i = 0; i < 32; i++) {
                if (m_slots[i].id != 0 && m_slots[i].sample == sample) {
                    DWORD status;
                    m_slots[i].buffer->GetStatus(&status);
                    if ((status & DSBSTATUS_PLAYING) == 0) {
                        StopSlot(i);
                    }
                }
            }
        }
        if (sample->m_buffer != NULL) {
            sample->m_buffer->Release();
            sample->m_buffer = NULL;
        }
        if (sample != NULL) {
            delete sample;
        }
    }
}

// Empties the cache and sets its size limit (kilobytes x 1024).
// 0x00407340
void SoundManager::SetCacheSize(int kilobytes)
{
    FlushCache();
    m_cacheSize = kilobytes << 10;
    m_cacheUsed = 0;
    m_clock = 0;
}

// Stops everything and deletes every cached sample.
// 0x00407370
int SoundManager::FlushCache()
{
    if (m_initialised) {
        StopAll();
        if (0 < m_cacheSize) {
            if (0 < m_samples.GetSize()) {
                int i = 0;
                do {
                    DeleteSample((Sample*)m_samples.GetAt(i));
                    i++;
                } while (i < m_samples.GetSize());
            }
            m_samples.RemoveAll();
        }
    }
    m_cacheUsed = 0;
    return 0;
}

// Deletes cached sample number index; 3 if the index is out of range.
// 0x004073e0
int SoundManager::RemoveSample(int index)
{
    if (index < 0 || index >= m_samples.GetSize()) {
        return 3;
    }
    Sample* sample = (Sample*)m_samples.GetAt(index);
    if (sample != NULL) {
        m_cacheUsed = m_cacheUsed - sample->m_size;
        DeleteSample(sample);
    }
    m_samples.RemoveAt(index, 1);
    return 0;
}

// Makes room for a sample of bytes bytes by evicting the least recently used samples that are not
// playing. Returns 0 when there is room, 2 when the sound can never fit or nothing more can be evicted.
// 0x00407430
int SoundManager::MakeRoom(int bytes)
{
    if (m_cacheSize < bytes) {
        return 2;
    }
    BOOL full = FALSE;
    int available = m_cacheSize - m_cacheUsed;
    while (available < bytes) {
        if (full) {
            return 2;
        }
        int oldest = 0x7fffffff;
        int i = 0;
        int index = -1;
        if (0 < m_samples.GetSize()) {
            do {
                Sample* sample = (Sample*)m_samples.GetAt(i);
                if (sample->m_lastUsed < oldest) {
                    DWORD status;
                    sample->m_buffer->GetStatus(&status);
                    if ((status & DSBSTATUS_PLAYING) == 0 && sample->m_useCount == 0) {
                        oldest = sample->m_lastUsed;
                        index = i;
                    }
                }
                i++;
            } while (i < m_samples.GetSize());
        }
        if (index == -1) {
            full = TRUE;
        } else {
            RemoveSample(index);
        }
        available = m_cacheSize - m_cacheUsed;
    }
    if (full) {
        return 2;
    }
    // asks DirectSound to defragment the sound card memory after the evictions
    m_directSound->Compact();
    return 0;
}

// The size of Sounds\<id>.wav in bytes (0 if missing): a slight overestimate of the sample's size.
// 0x00407530
int SoundManager::SampleFileSize(DWORD id)
{
    CFile file;
    if (!file.Open(SoundPath(id), CFile::modeRead | CFile::shareDenyWrite, NULL)) {
        return 0;
    }
    return (int)file.GetLength();
}

// Finds a sample in the cache (marking it recently used), or loads it after making room.
// 0x004075d0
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
            i++;
        }
    } while (!found);
    if (found) {
        sample->m_lastUsed = m_clock;
        m_clock = m_clock + 1;
        return sample;
    }
    int size = SampleFileSize(id);
    int result = MakeRoom(size);
    if (result != 0) {
        return NULL;
    }
    sample = LoadSample(id);
    if (sample != NULL) {
        m_samples.SetAtGrow(m_samples.GetSize(), sample);
        m_cacheUsed = m_cacheUsed + sample->m_size;
    }
    return sample;
}

// Loads a sample into the cache without playing it. 0 = ok, 3 = failed, 6 = sound off.
// 0x00407680
int SoundManager::Preload(DWORD id)
{
    if (!m_muted && m_initialised) {
        return GetSample(id) == NULL ? 3 : 0;
    }
    return 6;
}

// Plays a one-off sound now (delay 0) or queues it to play after delay Update calls.
// 0x004076b0
int SoundManager::PlayOrQueue(DWORD id, int delay, int volume, int pan)
{
    int result;

    if (m_muted == 0 && m_initialised != 0) {
        if (delay == 0) {
            Sample* sample = GetSample(id);
            if (sample == NULL) {
                result = 3;
            } else {
                result = (StartSlot(sample, volume, pan, FALSE) == -1) ? 3 : 0;
            }
        } else {
            result = Preload(id);
            if (result == 0) {
                QueuedSound* queued = new QueuedSound;
                queued->m_id = id;
                queued->m_delay = delay;
                queued->m_volume = volume;
                queued->m_pan = pan;
                m_queue.Add(queued);
            }
        }
    } else {
        result = 6;
    }
    return result;
}

// Plays a sound the caller controls (*handle = its slot); used for the looping background music.
// 0x00407840
int SoundManager::Play(DWORD id, int* handle, int volume, int pan, BOOL looping)
{
    if (m_muted != 0 || m_initialised == 0) {
        return 6;
    }
    Sample* sample = GetSample(id);
    if (sample == NULL) {
        return 3;
    }
    int slot = StartSlot(sample, volume, pan, looping);
    *handle = slot;
    if (slot == -1) {
        return 3;
    }
    m_slots[slot].controlled = TRUE;
    return 0;
}

// Stops a controlled sound at once, or fades it out over about 15 Update calls.
// 0x004078c0
int SoundManager::Stop(int handle, BOOL fade)
{
    if (m_muted != 0) {
        return 6;
    }
    if (handle < 0 || handle > 31) {
        return 4;
    }
    if (m_slots[handle].id == 0 || m_slots[handle].buffer == NULL) {
        return 4;
    }
    m_slots[handle].controlled = FALSE;
    if (fade == 0) {
        StopSlot(handle);
        return 0;
    }
    long volume;
    m_slots[handle].buffer->GetVolume(&volume);
    // volume step per Update to reach silence (-10000 = -100 dB) in 15 steps
    m_slots[handle].fadeStep = (-10000 - volume) / 15;
    return 0;
}
