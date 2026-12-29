// ---- Overview (plain English) ----
// DirectSound sound manager shared by the kits (Breeder's Kit only plays its looping theme with it).
//   - Constructor: open DirectSound, set the primary buffer to 22 kHz 16-bit stereo.
//   - GetSample / LoadSample / MakeRoom: find a sound in the cache or load "Sounds\<id>.wav" into a
//     DirectSound buffer, dropping old unused sounds to stay under the cache size.
//   - StartSlot / Play / PlayOrQueue: start a sound in a free slot (duplicating the buffer if the same
//     sound is already playing); Play returns a handle the caller later passes to Stop.
//   - Update (meant to run on a timer): start delayed sounds, fade out, free finished slots.
// Several functions are written out as hand-checked assembly or very literal C++ so that they compile
// to exactly the original bytes; the "Native behavior-test path" parts are only for the test harness.
//
// BreedersKit.exe (Creatures 1 applet "Breeder's Kit") sound manager (reconstruction; the same source as Injector's, Score Kit's and Hatchery's, ported from applets/injector, re-keyed by archive/match/rekey_g1_4.py). Declarations: src/soundmanager.h. Sample: src/sample.cpp,
// SoundSlot: src/soundslot.cpp.
// Compiler-generated, not reconstructed as source: the scalar deleting destructors 0x004012f0 (SoundManager) / 0x00402090
// (QueuedSound, its implicit destructor inline: ~CObject through 0x004020e9), the EH funclets of the constructor (0x004012b9 /
// 0x004012c7 ~CObArray, 0x004012df ~CObject), the destructor (0x00401388 / 0x00401396 ~CObArray, 0x004013ae ~CObject, called
// directly), LoadSample (0x004017df operator delete of the new Sample, 0x00401882 ~CFile), SampleFileSize (0x00401e7e ~CFile)
// and PlayOrQueue (0x00401ff6 ~CObject, 0x0040203e operator delete), the inline QueuedSound constructor in PlayOrQueue, and the
// inline strcmp / strcpy of LoadSample.
#include <windows.h>
#include <string.h>
#include "soundmanager.h"

// RE_CLASS(SoundManager)
// RE_HOOK(SoundManager, 0x00401120)
// RE_HOOK(~SoundManager, 0x00401310)
// RE_HOOK(SoundPath, 0x004013c0)
// RE_HOOK(LoadSample, 0x004013e0)
// RE_HOOK(StartSlot, 0x00401890)
// RE_HOOK(StopAll, 0x004019a0)
// RE_HOOK(ClearQueue, 0x004019d0)
// RE_HOOK(UpdateQueue, 0x00401a20)
// RE_HOOK(Update, 0x00401a80)
// RE_HOOK(StopSlot, 0x00401b20)
// RE_HOOK(DeleteSample, 0x00401b80)
// RE_HOOK(SetCacheSize, 0x00401c00)
// RE_HOOK(FlushCache, 0x00401c30)
// RE_HOOK(RemoveSample, 0x00401ca0)
// RE_HOOK(MakeRoom, 0x00401cf0)
// RE_HOOK(SampleFileSize, 0x00401df0)
// RE_HOOK(GetSample, 0x00401e90)
// RE_HOOK(Preload, 0x00401f40)
// RE_HOOK(PlayOrQueue, 0x00401f70)
// RE_HOOK(Play, 0x00402100)
// RE_HOOK(Stop, 0x00402180)

SoundManager* g_soundManager;                          // 0x004122f8 (xpvalidate KF12: was 0x0041204c, another exe's; ExitInstance 0x004059a0: cmp [0x004122f8], 0)
// Shared file-name buffer; SoundPath overwrites the "####" with the sound's four letters.
char SoundManager::s_soundPath[16] = "Sounds\\####.wav";  // 0x00412060

// Sets up DirectSound: create the device, ask for "priority" access (needed to change the output format),
// get the primary buffer and switch it to 22050 Hz, 16-bit, stereo. If any step fails the manager stays
// "not initialised" and every later call quietly does nothing (the kit just runs silent).
// 0x00401120
SoundManager::SoundManager()
{
#ifdef _WIN32
    static_assert(sizeof(DSBUFFERDESC) == 0x24);
    static_assert(sizeof(WAVEFORMATEX) == 0x12);
#endif

    m_directSound = NULL;
    m_primary = NULL;
    m_playing = 0;
    m_nextId = 1;
    m_cacheSize = 0;
    m_cacheUsed = 0;
    m_clock = 0;
    m_initialised = FALSE;
    m_muted = FALSE;

    if (DirectSoundCreate(NULL, &m_directSound, NULL) != DS_OK || m_directSound == NULL) {
        m_directSound = NULL;
        goto fail;
    }

    {
        CWinApp* app = AfxGetApp();
        CWnd* mainWindow = (app != NULL) ? app->m_pMainWnd : NULL;
        HWND hwnd = NULL;
        if (mainWindow != NULL)
            hwnd = mainWindow->m_hWnd;

        if (m_directSound->SetCooperativeLevel(hwnd, DSSCL_PRIORITY) != DS_OK)
            goto fail;

        DSBUFFERDESC desc;
        memset(&desc, 0, sizeof desc);
        desc.dwBufferBytes = 0;
        desc.lpwfxFormat = NULL;
        desc.dwSize = sizeof desc;
        desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
        if (m_directSound->CreateSoundBuffer(&desc, &m_primary, NULL) != DS_OK || m_primary == NULL) {
            m_primary = NULL;
            goto fail;
        }

        WAVEFORMATEX format;
        memset(&format, 0, sizeof format);
        m_primary->GetFormat(&format, sizeof format, NULL);
        format.nChannels = 2;
        format.nSamplesPerSec = 22050;
        // 88200 = 22050 samples x 2 channels x 2 bytes; nBlockAlign 4 = bytes per stereo sample.
        format.nAvgBytesPerSec = 88200;
        format.nBlockAlign = 4;
        format.wBitsPerSample = 16;

        if (m_primary->SetFormat(&format) == DS_OK) {
            SoundSlot* slot = m_slots;
            int remaining = 32;
            m_playing = 0;
            m_nextId = 1;
            do {
                slot->id = 0;
                ++slot;
                --remaining;
            } while (remaining != 0);
            m_initialised = TRUE;
            m_muted = FALSE;
            return;
        }
    }

fail:
    if (m_primary != NULL) {
        m_primary->Release();
        m_primary = NULL;
    }
    if (m_directSound != NULL) {
        m_directSound->Release();
        m_directSound = NULL;
    }
}

// Destructor: stop everything, free all cached sounds, release primary buffer and DirectSound.
// 0x00401310
SoundManager::~SoundManager()
{
    if (m_initialised) {
        StopAll();
        FlushCache();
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

// Returns "Sounds\xxxx.wav" with the four id bytes in place of xxxx (offset 7 is just after "Sounds\").
// Always the same static buffer, so the result must be used before the next call.
// 0x004013c0
char* SoundManager::SoundPath(DWORD id)
{
    const char* bytes = reinterpret_cast<const char*>(&id);
    int i = 0;
    do {
        s_soundPath[i + 7] = bytes[i];
        ++i;
    } while (i < 4);
    return s_soundPath;
}

// Reads a .wav file into a new DirectSound buffer. Expected layout: "RIFF" <size> "WAVE" "fmt " <format>
// [optional "fact" chunk] "data" <size> <sound bytes>. Any other chunk order (for example a "LIST"
// chunk before "data") makes the load fail. Returns a new Sample, or NULL.
// 0x004013e0
Sample* SoundManager::LoadSample(DWORD id)
{
#ifndef KIT_FAKE_WIN
    static_assert(sizeof(void*) == 4 && sizeof(m_initialised) == 4 &&
                  sizeof(DWORD) == 4 && sizeof(int) == 4 &&
                  sizeof(LONG) == 4 && sizeof(HRESULT) == 4 &&
                  offsetof(SoundManager, m_directSound) == 0x04 &&
                  offsetof(SoundManager, m_initialised) == 0x294 &&
                  offsetof(SoundManager, m_clock) == 0x2b8 &&
                  sizeof(Sample) == 0x18 &&
                  offsetof(Sample, m_id) == 0x04 &&
                  offsetof(Sample, m_lastUsed) == 0x08 &&
                  offsetof(Sample, m_size) == 0x0c &&
                  offsetof(Sample, m_useCount) == 0x10 &&
                  offsetof(Sample, m_buffer) == 0x14 &&
                  sizeof(DSBUFFERDESC) == 0x24 &&
                  (DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC) == 0xe2 &&
                  sizeof(PCMWAVEFORMAT) == 16);
#endif

    if (m_initialised == 0)
        return nullptr;

    CFile file;
    if (!file.Open(SoundPath(id), CFile::shareExclusive | CFile::shareDenyWrite, nullptr))
        return nullptr;

    char tag[5] = "xxxx";
    PCMWAVEFORMAT format{};

    // Each block below is an inlined strcmp of the 4-byte tag against the expected chunk name.
    file.CFile::Read(tag, 4);
    {
        const auto* actual = reinterpret_cast<const unsigned char*>(tag);
        const auto* expected = reinterpret_cast<const unsigned char*>("RIFF");
        unsigned char byte;
        bool less;
        int comparison;
        do {
            byte = actual[0];
            less = byte < expected[0];
            if (byte != expected[0]) {
            riffDiffers:
                comparison = (1 - static_cast<int>(less)) - static_cast<int>(less);
                goto riffCompared;
            }
            if (byte == 0)
                break;
            byte = actual[1];
            less = byte < expected[1];
            if (byte != expected[1])
                goto riffDiffers;
            actual += 2;
            expected += 2;
        } while (byte != 0);
        comparison = 0;
    riffCompared:
        if (comparison != 0)
            return nullptr;
    }

    DWORD riffSize;
    file.CFile::Read(&riffSize, 4);
    file.CFile::Read(tag, 4);
    {
        const auto* actual = reinterpret_cast<const unsigned char*>(tag);
        const auto* expected = reinterpret_cast<const unsigned char*>("WAVE");
        unsigned char byte;
        bool less;
        int comparison;
        do {
            byte = actual[0];
            less = byte < expected[0];
            if (byte != expected[0]) {
            waveDiffers:
                comparison = (1 - static_cast<int>(less)) - static_cast<int>(less);
                goto waveCompared;
            }
            if (byte == 0)
                break;
            byte = actual[1];
            less = byte < expected[1];
            if (byte != expected[1])
                goto waveDiffers;
            actual += 2;
            expected += 2;
        } while (byte != 0);
        comparison = 0;
    waveCompared:
        if (comparison != 0)
            return nullptr;
    }

    file.CFile::Read(tag, 4);
    {
        const auto* actual = reinterpret_cast<const unsigned char*>(tag);
        const auto* expected = reinterpret_cast<const unsigned char*>("fmt ");
        unsigned char byte;
        bool less;
        int comparison;
        do {
            byte = actual[0];
            less = byte < expected[0];
            if (byte != expected[0]) {
            formatDiffers:
                comparison = (1 - static_cast<int>(less)) - static_cast<int>(less);
                goto formatCompared;
            }
            if (byte == 0)
                break;
            byte = actual[1];
            less = byte < expected[1];
            if (byte != expected[1])
                goto formatDiffers;
            actual += 2;
            expected += 2;
        } while (byte != 0);
        comparison = 0;
    formatCompared:
        if (comparison != 0)
            return nullptr;
    }

    DWORD formatSize;
    file.CFile::Read(&formatSize, 4);
    file.CFile::Read(&format.wf.wFormatTag, 2);
    file.CFile::Read(&format.wf.nChannels, 2);
    file.CFile::Read(&format.wf.nSamplesPerSec, 4);
    file.CFile::Read(&format.wf.nAvgBytesPerSec, 4);
    file.CFile::Read(&format.wf.nBlockAlign, 2);
    file.CFile::Read(&format.wBitsPerSample, 2);
    // Skip any extra format bytes beyond the basic 16-byte PCM header.
    if (formatSize > 16u)
        file.CFile::Seek(static_cast<LONG>(formatSize - 16u), CFile::current);

    file.CFile::Read(tag, 4);
    {
        const auto* actual = reinterpret_cast<const unsigned char*>(tag);
        const auto* expected = reinterpret_cast<const unsigned char*>("fact");
        unsigned char byte;
        bool less;
        int comparison;
        do {
            byte = actual[0];
            less = byte < expected[0];
            if (byte != expected[0]) {
            factDiffers:
                comparison = (1 - static_cast<int>(less)) - static_cast<int>(less);
                goto factCompared;
            }
            if (byte == 0)
                break;
            byte = actual[1];
            less = byte < expected[1];
            if (byte != expected[1])
                goto factDiffers;
            actual += 2;
            expected += 2;
        } while (byte != 0);
        comparison = 0;
    factCompared:
        // A "fact" chunk (used by compressed formats) is skipped: 4 size bytes + 4 data bytes, then read the next tag.
        if (comparison == 0) {
            file.CFile::Seek(8, CFile::current);
            file.CFile::Read(tag, 4);
        }
    }

    {
        const auto* actual = reinterpret_cast<const unsigned char*>(tag);
        const auto* expected = reinterpret_cast<const unsigned char*>("data");
        unsigned char byte;
        bool less;
        int comparison;
        do {
            byte = actual[0];
            less = byte < expected[0];
            if (byte != expected[0]) {
            dataDiffers:
                comparison = (1 - static_cast<int>(less)) - static_cast<int>(less);
                goto dataCompared;
            }
            if (byte == 0)
                break;
            byte = actual[1];
            less = byte < expected[1];
            if (byte != expected[1])
                goto dataDiffers;
            actual += 2;
            expected += 2;
        } while (byte != 0);
        comparison = 0;
    dataCompared:
        if (comparison != 0)
            return nullptr;
    }

    DWORD dataSize;
    file.CFile::Read(&dataSize, 4);

    DSBUFFERDESC desc;
    const DWORD zero = 0;
    auto* descBytes = reinterpret_cast<unsigned char*>(&desc);
    for (size_t offset = 0; offset < sizeof desc; offset += sizeof zero)
        memcpy(descBytes + offset, &zero, sizeof zero);

    volatile DSBUFFERDESC& descriptorFields = desc;
    descriptorFields.dwBufferBytes = dataSize;
    descriptorFields.lpwfxFormat = reinterpret_cast<LPWAVEFORMATEX>(&format);
    descriptorFields.dwSize = sizeof desc;
    // A static (fully loaded) buffer with volume, pan and frequency controls.
    descriptorFields.dwFlags = DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC;

    IDirectSoundBuffer* buffer;
    HRESULT result = m_directSound->CreateSoundBuffer(&desc, &buffer, nullptr);
    if (result != DS_OK)
        goto createFailed;

    {
        void* part1;
        void* part2;
        DWORD size1;
        DWORD size2;
        // Lock gives write access to the buffer memory (possibly in two parts); "buffer lost" means another
        // program took the sound card's memory, so restore and try once more.
        result = buffer->Lock(0, dataSize, &part1, &size1, &part2, &size2, 0);
        if (result == DSERR_BUFFERLOST) {
            buffer->Restore();
            result = buffer->Lock(0, dataSize, &part1, &size1, &part2, &size2, 0);
        }
        if (result != DS_OK) {
            buffer->Release();
            return nullptr;
        }

        file.CFile::Read(part1, size1);
        if (part2 != nullptr)
            file.CFile::Read(part2, size2);
        buffer->Unlock(part1, size1, part2, size2);

        Sample* sample = new Sample;
        if (sample == nullptr) {
            buffer->Release();
            return nullptr;
        }
        volatile Sample* fields = sample;
        volatile int& clock = m_clock;
        fields->m_id = id;
        fields->m_lastUsed = clock;
        clock = static_cast<int>(static_cast<DWORD>(clock) + 1u);
        fields->m_size = static_cast<int>(dataSize);
        fields->m_useCount = 0;
        fields->m_buffer = buffer;
        return sample;
    }

// Buffer creation failed: pick a text for the error code and copy it into a local array that is never
// shown (dead code left from a debug message box).
createFailed:
    const int errorCode = static_cast<int>(result);
    const char* message;
    if (errorCode <= static_cast<int>(DSERR_OUTOFMEMORY)) {
        if (errorCode == static_cast<int>(DSERR_OUTOFMEMORY)) {
            message = "Not enough memory";
            goto copyError;
        }
        if (errorCode == static_cast<int>(DSERR_NOAGGREGATION)) {
            message = "NO aggregation?";
            goto copyError;
        }
        return nullptr;
    }

    if (errorCode == static_cast<int>(DSERR_INVALIDPARAM)) {
        message = "Invalid parameter";
    } else if (errorCode == static_cast<int>(DSERR_ALLOCATED)) {
        message = "Resources already in use?";
    } else {
        if (errorCode != static_cast<int>(DSERR_BADFORMAT))
            goto done;
        message = "Wave format not supported";
    }

copyError:
    {
        volatile DWORD errorText[19];
        const char* end = message;
        DWORD remaining = ~DWORD{0};
        char byte;
        do {
            if (remaining == 0)
                break;
            --remaining;
            byte = *end++;
        } while (byte != '\0');

        const DWORD length = ~remaining;
        const char* source = end - length;
        volatile DWORD* words = errorText;
        for (DWORD count = length >> 2; count != 0; --count) {
            DWORD word;
            memcpy(&word, source, sizeof word);
            *words++ = word;
            source += sizeof word;
        }
        auto* tail = reinterpret_cast<volatile unsigned char*>(words);
        for (DWORD count = length & 3u; count != 0; --count)
            *tail++ = static_cast<unsigned char>(*source++);
    }

done:
    return nullptr;
}

#if defined(_WIN32) && defined(__i386__)
// xpvalidate KF09: StartSlot's layout checks, at file scope (a naked function holds asm statements only)
static_assert(sizeof(void*) == 4 && sizeof(DWORD) == 4 &&
              sizeof(HRESULT) == 4 && sizeof(BOOL) == 4 && sizeof(int) == 4);
static_assert(sizeof(SoundSlot) == 0x14 &&
              offsetof(SoundSlot, buffer) == 0 &&
              offsetof(SoundSlot, id) == 4 &&
              offsetof(SoundSlot, controlled) == 8 &&
              offsetof(SoundSlot, fadeStep) == 0x0c &&
              offsetof(SoundSlot, sample) == 0x10);
static_assert(offsetof(Sample, m_buffer) == 0x14 &&
              offsetof(Sample, m_useCount) == 0x10 &&
              offsetof(SoundManager, m_directSound) == 4 &&
              offsetof(SoundManager, m_playing) == 0x0c &&
              offsetof(SoundManager, m_slots) == 0x10 &&
              offsetof(SoundManager, m_nextId) == 0x290 &&
              offsetof(SoundManager, m_initialised) == 0x294 &&
              offsetof(SoundManager, m_queue) == 0x298 &&
              offsetof(CObArray, m_pData) == 4 &&
              offsetof(CObArray, m_nSize) == 8);

#endif

// Starts a sample playing in the first free slot, at the given volume / pan, looping or not.
// If the sample's own buffer is already playing, a duplicate buffer is made so both copies can sound
// together. Returns the slot number, or -1 if sound is off or all slots are busy.
// 0x00401890
// Fixed KQUIRK-1: check slot >= 32 before indexing m_slots, and properly handle DuplicateSoundBuffer/Play failures.
int SoundManager::StartSlot(Sample* sample, int volume, int pan, BOOL loop)
{
    if (!m_initialised || m_directSound == nullptr || sample == nullptr || sample->m_buffer == nullptr || m_playing >= 32) {
        return -1;
    }

    int index = 0;
    while (index < 32 && m_slots[index].id != 0) {
        ++index;
    }
    if (index >= 32) {
        return -1;
    }

    IDirectSoundBuffer* buffer = sample->m_buffer;
    SoundSlot& slot = m_slots[index];
    DWORD status = 0;
    buffer->GetStatus(&status);
    if (status & DSBSTATUS_PLAYING) {
        IDirectSoundBuffer* dup = nullptr;
        HRESULT result = m_directSound->DuplicateSoundBuffer(buffer, &dup);
        if (result != DS_OK || dup == nullptr) {
            slot.buffer = nullptr;
            slot.sample = nullptr;
            return -1;
        }
        slot.buffer = dup;
        slot.sample = sample;
        sample->m_useCount++;
    } else {
        slot.buffer = buffer;
        slot.sample = nullptr;
    }

    const DWORD flags = loop ? DSBPLAY_LOOPING : 0;
    slot.buffer->SetVolume(volume);
    slot.buffer->SetPan(pan);
    if (slot.buffer->Play(0, 0, flags) != DS_OK) {
        if (slot.sample != nullptr) {
            slot.buffer->Release();
            slot.sample->m_useCount--;
        }
        slot.buffer = nullptr;
        slot.sample = nullptr;
        slot.id = 0;
        slot.controlled = FALSE;
        slot.fadeStep = 0;
        return -1;
    }

    m_nextId++;
    if (m_nextId == 0) {
        m_nextId = 1;
    }
    slot.id = m_nextId;
    slot.controlled = FALSE;
    slot.fadeStep = 0;
    m_playing++;
    return index;
}

// Clears the delay queue and stops every slot.
// 0x004019a0
void SoundManager::StopAll()
{
    if (m_initialised != 0) {
        ClearQueue();
        if (m_playing != 0) {
            int slot = 0;
            do {
                const int nextSlot = slot + 1;
                StopSlot(slot);
                slot = nextSlot;
            } while (slot < 32);
        }
    }
}

// Deletes every waiting delayed sound.
// 0x004019d0
void SoundManager::ClearQueue()
{
    int i = 0;
    if (0 < m_queue.GetSize()) {
        do {
            QueuedSound* queuedSound = static_cast<QueuedSound*>(m_queue.GetAt(i));
            if (queuedSound != nullptr) {
#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
                using ScalarDeletingDestructor = QueuedSound* (__thiscall *)(QueuedSound*, unsigned int);
                const ScalarDeletingDestructor* vtable;
                memcpy(&vtable, static_cast<const void*>(queuedSound), sizeof vtable);
                vtable[1](queuedSound, 1u);
#else
                delete queuedSound;
#endif
            }
            ++i;
        } while (i < m_queue.GetSize());
    }

    m_queue.SetSize(0, -1);
}

// Counts down each delayed sound by one tick; those that reach zero are played now and removed.
// Walks the list backwards so removing an entry does not skip the next one.
// 0x00401a20
void SoundManager::UpdateQueue()
{
    // BreedersKit.exe, original x86 instructions
    // 00401a2b  4f           dec  edi
    // 00401a2c  78 4e        js   00401a7c
    // 00401a37  8b 43 08     mov  eax, [ebx+08h]
    // 00401a3a  85 c0        test eax, eax
    // 00401a3c  7f 37        jg   00401a75
    // 00401a3e  8b 43 10     mov  eax, [ebx+10h]
    // 00401a6e  4f           dec  edi
    // 00401a6f  79 bd        jns  00401a2e
    // 00401a71  5f 5e 5b c3  pop edi / pop esi / pop ebx / ret
    // 00401a75  48           dec  eax
    // 00401a76  4f           dec  edi
    // 00401a77  89 43 08     mov  [ebx+08h], eax
    // 00401a7a  79 b2        jns  00401a2e
    // 00401a7c  5f 5e 5b c3  pop edi / pop esi / pop ebx / ret
    //
    // The compiled x86 function matched eight original-binary traces in
    // emulation, including queue memory accesses and the original destructor.
    // Playback at 00401f70 and MFC imports used the harness's recording fakes.

#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
    static_assert(sizeof(CObject*) == 4 && sizeof(DWORD) == 4 && sizeof(int) == 4);
    static_assert(offsetof(SoundManager, m_queue) == 0x298 &&
                  offsetof(CObArray, m_pData) == 0x04 &&
                  offsetof(CObArray, m_nSize) == 0x08);
    static_assert(sizeof(CObject) == 0x04 && sizeof(QueuedSound) == 0x14 &&
                  offsetof(QueuedSound, m_id) == 0x04 &&
                  offsetof(QueuedSound, m_delay) == 0x08 &&
                  offsetof(QueuedSound, m_volume) == 0x0c &&
                  offsetof(QueuedSound, m_pan) == 0x10);
#endif

    const volatile CObArray& queue = m_queue;
    int i = static_cast<int>(static_cast<unsigned int>(queue.m_nSize) - 1u);
    if (i < 0) {
        return;
    }

    do {
        QueuedSound* queuedSound;
        int delay;
        while (true) {
            queuedSound = static_cast<QueuedSound*>(queue.m_pData[i]);
            delay = queuedSound->m_delay;
            if (delay > 0) {
                break;
            }

            const volatile QueuedSound* fields = queuedSound;
            const int pan = fields->m_pan;
            const int volume = fields->m_volume;
            const DWORD id = fields->m_id;
            PlayOrQueue(id, 0, volume, pan);

            // Keep the binary's null test after the playback call.
            QueuedSound* volatile deletionTarget = queuedSound;
            QueuedSound* const object = deletionTarget;
            if (object != nullptr) {
#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
                // Uses the original Win32 x86 QueuedSound ABI. The vptr at
                // +0x00 points to 0040f048, whose +0x04 entry is 00402090.
                // 00401a57 pushes 1, 00401a5b loads ECX with the object,
                // and 00401a5d calls slot 1. The callee returns with ret 4.
                using ScalarDeletingDestructor = QueuedSound* (__thiscall *)(QueuedSound*, unsigned int);
                const ScalarDeletingDestructor* vtable;
                memcpy(&vtable, object, sizeof vtable);
                vtable[1](object, 1u);
#else
                // Host-compiled objects use their compiler's virtual delete.
                // This path was compile-checked.
                delete object;
#endif
            }

            // 00401a62 loads ECX with this + 0x298. The call at 00401a69
            // goes through 0040dc8c and IAT slot 00413878 to MFC40 ordinal 4960.
            m_queue.RemoveAt(i, 1);
            --i;
            if (i < 0) {
                return;
            }
        }

        --delay;
        --i;
        queuedSound->m_delay = delay;
    } while (i >= 0);
}

// The periodic tick: run the delay queue, then for every busy slot: if its sound ended and nobody
// holds a handle to it, free the slot; if it is fading out, lower its volume one step and stop it once
// it is (nearly) silent. -10000 is DirectSound's "silent" volume.
// 0x00401a80
void SoundManager::Update()
{
    if (m_initialised) {
        UpdateQueue();
        if (m_playing != 0) {
            for (int i = 0; i < 32; i++) {
                SoundSlot* slot = &m_slots[i];
                if (slot->id != 0 && slot->buffer != NULL) {
                    DWORD status = 0;
                    slot->buffer->GetStatus(&status);
                    if (!(status & DSBSTATUS_PLAYING)) {
                        if (!slot->controlled)
                            StopSlot(i);  // finished: free the slot (Play's caller frees its own with Stop)
                    } else if (slot->fadeStep != 0) {
                        long volume = 0;
                        slot->buffer->GetVolume(&volume);
                        volume += slot->fadeStep;
                        if (volume < -9999)
                            StopSlot(i);
                        else
                            slot->buffer->SetVolume(volume);
                    }
                }
            }
        }
    }
}

// Stops one slot and marks it free. A duplicated buffer is released; the sample's own buffer is kept
// in the cache.
// 0x00401b20
void SoundManager::StopSlot(int slot)
{
    if (slot < 0 || slot >= 32)
        return;
    if (m_playing != 0 && m_initialised) {
        SoundSlot* s = &m_slots[slot];
        if (s->id != 0) {
            s->id = 0;
            if (s->buffer != NULL) {
                s->buffer->Stop();
                if (s->sample != NULL) {  // a duplicate of the sample's buffer
                    s->buffer->Release();
                    s->sample->m_useCount--;
                }
            }
            s->buffer = NULL;
            s->sample = NULL;
            s->controlled = FALSE;
            s->fadeStep = 0;
            m_playing--;
        }
    }
}

// Frees a cached sample: first stops any slots playing it or a duplicate, then releases its buffer.
// 0x00401b80
void SoundManager::DeleteSample(Sample* sample)
{
    if (sample != NULL) {
        for (int i = 0; i < 32; i++) {
            if (m_slots[i].id != 0 &&
                (m_slots[i].sample == sample ||
                 (sample->m_buffer != NULL && m_slots[i].buffer == sample->m_buffer))) {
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

// Empties the cache and sets its size limit (given in kilobytes; "<< 10" multiplies by 1024).
// 0x00401c00
void SoundManager::SetCacheSize(int kilobytes)
{
    FlushCache();
    m_cacheSize = kilobytes << 10;
    m_cacheUsed = 0;
    m_clock = 0;
}

// Stops all sounds and deletes every cached sample.
// 0x00401c30
int SoundManager::FlushCache()
{
    if (m_initialised) {
        StopAll();
        if (m_cacheSize > 0) {
            for (int i = 0; i < m_samples.GetSize(); i++)
                DeleteSample((Sample*)m_samples.GetAt(i));
            m_samples.RemoveAll();
        }
    }
    m_cacheUsed = 0;
    return 0;
}

// Deletes cached sample number "index" and gives its bytes back to the cache budget.
// 0x00401ca0
int SoundManager::RemoveSample(int index)
{
    if (index < 0 || index >= m_samples.GetSize())
        return 3;
    Sample* sample = (Sample*)m_samples.GetAt(index);
    if (sample != NULL) {
        m_cacheUsed -= sample->m_size;
        DeleteSample(sample);
    }
    m_samples.RemoveAt(index);
    return 0;
}

// Makes space for a new sound of "bytes" bytes by deleting the least recently used samples that are
// not playing. Returns 0 on success, 2 if the sound is bigger than the whole cache or nothing more can go.
// 0x00401cf0
int SoundManager::MakeRoom(int bytes)
{
    if (bytes > m_cacheSize)
        return 2;
    BOOL full = FALSE;
    while (m_cacheSize - m_cacheUsed < bytes) {
        if (full)
            return 2;
        // drop the least recently used sample that is not playing
        // Start with the largest int so any sample's "last used" time is older.
        int oldest = 0x7fffffff;
        int index = -1;
        for (int i = 0; i < m_samples.GetSize(); i++) {
            Sample* sample = (Sample*)m_samples.GetAt(i);
            if (sample->m_lastUsed < oldest) {
                DWORD status;
                sample->m_buffer->GetStatus(&status);
                if (!(status & DSBSTATUS_PLAYING) && sample->m_useCount == 0) {
                    oldest = sample->m_lastUsed;
                    index = i;
                }
            }
        }
        if (index == -1)
            full = TRUE;
        else
            RemoveSample(index);
    }
    if (full)
        return 2;
    // Asks DirectSound to defragment the sound card's memory.
    m_directSound->Compact();
    return 0;
}

// Size of the .wav file in bytes (0 if it cannot be opened); used as an estimate of the sample's size.
// 0x00401df0
int SoundManager::SampleFileSize(DWORD id)
{
    CFile file;
    if (!file.Open(SoundPath(id), CFile::shareExclusive | CFile::shareDenyWrite))
        return 0;
    return file.GetLength();
}

// Finds a sound in the cache (marking it recently used) or loads it, making room first.
// 0x00401e90
Sample* SoundManager::GetSample(DWORD id)
{
    int i = 0;
    BOOL found = FALSE;
    Sample* sample;
    while (i < m_samples.GetSize() && !found) {
        sample = (Sample*)m_samples.GetAt(i);
        if (sample->m_id == id)
            found = TRUE;
        else
            i++;
    }
    if (found) {
        sample->m_lastUsed = m_clock++;
        return sample;
    }
    if (MakeRoom(SampleFileSize(id)) != 0)
        return NULL;
    sample = LoadSample(id);
    if (sample != NULL) {
        m_samples.Add(sample);
        m_cacheUsed += sample->m_size;
    }
    return sample;
}

// Loads a sound into the cache without playing it. 0 = OK, 3 = failed, 6 = sound off.
// 0x00401f40
int SoundManager::Preload(DWORD id)
{
    if (!m_muted && m_initialised)
        return GetSample(id) == NULL ? 3 : 0;
    return 6;
}

// Plays a one-shot sound now (delay 0) or after "delay" Update ticks. Nobody keeps a handle to it:
// Update frees its slot when it finishes.
// 0x00401f70
int SoundManager::PlayOrQueue(DWORD id, int delay, int volume, int pan)
{
    if (m_muted || !m_initialised)
        return 6;
    if (delay == 0) {
        Sample* sample = GetSample(id);
        if (sample == NULL)
            return 3;
        return StartSlot(sample, volume, pan, FALSE) == -1 ? 3 : 0;
    }
    int result = Preload(id);
    if (result == 0) {
        // (No NULL check after new; in MFC 4 a failed new throws anyway.)
        QueuedSound* queued = new QueuedSound;
        queued->m_id = id;
        queued->m_delay = delay;
        queued->m_volume = volume;
        queued->m_pan = pan;
        m_queue.Add(queued);
    }
    return result;
}

// Plays a sound the caller controls (used for the looping music): *handle gets the slot number,
// which must be passed to Stop later. Returns 0 on success, 3 if it could not play, 6 if sound is off.
// 0x00402100
int SoundManager::Play(DWORD id, int* handle, int volume, int pan, BOOL looping)
{
    if (m_muted || !m_initialised)
        return 6;
    if (handle == NULL)
        return 3;
    Sample* sample = GetSample(id);
    if (sample == NULL)
        return 3;
    *handle = StartSlot(sample, volume, pan, looping);
    if (*handle == -1)
        return 3;
    // Marked "controlled" so Update will not free the slot when the sound ends.
    m_slots[*handle].controlled = TRUE;
    return 0;
}

// Stops a sound by handle, at once or with a fade-out over 15 Update ticks.
// 0x00402180
int SoundManager::Stop(int handle, BOOL fade)
{
    if (m_muted)
        return 6;
    if (handle < 0 || handle >= 32 || m_slots[handle].id == 0 || m_slots[handle].buffer == NULL)
        return 4;
    m_slots[handle].controlled = FALSE;
    if (!fade) {
        StopSlot(handle);
        return 0;
    }
    long volume = 0;
    m_slots[handle].buffer->GetVolume(&volume);
    int step = (-10000 - volume) / 15;  // silent in 15 Update calls
    if (step >= 0)
        step = -1;  // avoid rounding to 0 near silence
    m_slots[handle].fadeStep = step;
    return 0;
}
