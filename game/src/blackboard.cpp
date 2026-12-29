// ---- Overview (plain English) ----
// The Blackboard is the teaching board: a compound object holding 16 words, each with the id of the
// vocabulary word it stands for. OBV0 chooses which word is shown. When it "tells" creatures, those who see
// (or hear) it get message 7 and can learn the shown word. The player can also type a new word into it:
// while editing, the keyboard's text goes to the board instead of the hand. The word is drawn straight into
// part 0's own (private, locked) picture.
//
// Creatures.exe (Creatures 1) blackboard (reconstruction). Class declaration: src/blackboard.h.
// Expanded from IMPLEMENT_SERIAL(Blackboard, CompoundObject, 1) (MFC 4.0, _AFXDLL); the linker dropped its unused
// operator>>.
// Compiler-generated, not reconstructed as source: 0x004107c0 scalar deleting destructor (the implicit destructor),
// the AFX_CLASSINIT initializer (static object below), EH unwind funclets 0x004107ac / 0x0041081a / 0x004108cb.
#include <windows.h>
#include <string.h>
#include "blackboard.h"
#include "entity.h"
#include "gallery.h"
#include "display.h"

// RE_CLASS(Blackboard)
// RE_HOOK(CreateObject, 0x0040ae50)
// RE_HOOK(GetRuntimeClass, 0x0040aef0)
// RE_HOOK(Serialize, 0x0040bc70)
// RE_HOOK(Init, 0x00410700)
// RE_HOOK(Blackboard, 0x00410750)
// RE_HOOK(Blackboard, 0x00410830)
// RE_HOOK(Draw, 0x004108e0)
// RE_HOOK(TellCreatures, 0x00410a30)
// RE_HOOK(GetWordId, 0x00410a90)
// RE_HOOK(SetEditing, 0x00410aa0)
// RE_HOOK(SetText, 0x00410b00)
// RE_HOOK(Say, 0x00410b30)
// RE_HOOK(Update, 0x00410b80)

// The text cursor appended to the word while the player is typing.
static char s_cursor[4] = "_";  // 0x004390ec the editing cursor Draw appends

// MFC run-time type plumbing (IMPLEMENT_SERIAL boilerplate).
static CRuntimeClass* __stdcall Blackboard_GetBaseClass()  // 0x0040aec0
{
    return RUNTIME_CLASS(CompoundObject);
}

const CRuntimeClass Blackboard::classBlackboard = {
    "Blackboard", sizeof(Blackboard), 1, &Blackboard::CreateObject, &Blackboard_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_Blackboard(RUNTIME_CLASS(Blackboard));

// Factory used by MFC when loading a Blackboard from a save file.
// 0x0040ae50
CObject* __stdcall Blackboard::CreateObject()
{
    return new Blackboard;
}

// Returns the MFC run-time type information for Blackboard.
// 0x0040aef0
CRuntimeClass* Blackboard::GetRuntimeClass() const
{
    return (CRuntimeClass*)&classBlackboard;
}

// Saves / loads a blackboard: the CompoundObject part, the colours and text position (5 bytes), then for each
// of the 16 words its id (4) and its 11 bytes of text. The editing flag is not saved.
// 0x0040bc70
void Blackboard::Serialize(CArchive& ar)
{
    CompoundObject::Serialize(ar);

    if (ar.IsStoring())
    {
        if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
            ar.Flush();
        *ar.m_lpBufCur++ = m_background;

        if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
            ar.Flush();
        *ar.m_lpBufCur++ = m_colour1;

        if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
            ar.Flush();
        *ar.m_lpBufCur++ = m_colour2;

        if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
            ar.Flush();
        *ar.m_lpBufCur++ = m_textX;

        if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
            ar.Flush();
        *ar.m_lpBufCur++ = m_textY;

        int i = 0;
        do
        {
            if (ar.m_lpBufCur + 4 > ar.m_lpBufMax)
                ar.Flush();
            *(int*)ar.m_lpBufCur = m_wordIds[i];
            ar.m_lpBufCur += 4;

            int j = 0;
            do
            {
                if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
                    ar.Flush();
                *(char*)ar.m_lpBufCur = m_words[i][j];
                ar.m_lpBufCur++;
                j++;
            } while (j < 11);

            i++;
        } while (i < 16);
        return;
    }

    if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
        ar.FillBuffer(1 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
    m_background = *ar.m_lpBufCur++;

    if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
        ar.FillBuffer(1 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
    m_colour1 = *ar.m_lpBufCur++;

    if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
        ar.FillBuffer(1 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
    m_colour2 = *ar.m_lpBufCur++;

    if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
        ar.FillBuffer(1 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
    m_textX = *ar.m_lpBufCur++;

    if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
        ar.FillBuffer(1 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
    m_textY = *ar.m_lpBufCur++;

    int i = 0;
    do
    {
        if (ar.m_lpBufCur + 4 > ar.m_lpBufMax)
            ar.FillBuffer(4 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
        m_wordIds[i] = *(int*)ar.m_lpBufCur;
        ar.m_lpBufCur += 4;

        int j = 0;
        do
        {
            if (ar.m_lpBufCur + 1 > ar.m_lpBufMax)
                ar.FillBuffer(1 - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
            m_words[i][j] = *(char*)ar.m_lpBufCur;
            ar.m_lpBufCur++;
            j++;
        } while (j < 11);
        m_words[i][10] = '\0';

        i++;
    } while (i < 16);
}

// Default members: every word empty, all colours 0, not editing.
// 0x00410700
void Blackboard::Init()
{
    for (int i = 0; i < 16; i++) {
        m_words[i][0] = 0;
        m_wordIds[i] = 0;
    }
    m_textY = 0;
    m_textX = 0;
    m_colour2 = 0;
    m_colour1 = 0;
    m_background = 0;
    m_editing = 0;
}

// Creates an empty blackboard (used when loading a save file).
// 0x00410750
Blackboard::Blackboard()
{
    Init();
}

// Creates a blackboard (CAOS NEW: BKBD) with its own private copy of the pictures, so text can be drawn on it,
// and the text box colours and position.
// 0x00410830
Blackboard::Blackboard(int fileId, int index, int count, BYTE background, BYTE colour1, BYTE colour2, BYTE textX,
                       BYTE textY)
    : CompoundObject(fileId, index, count, TRUE)
{
    Init();
    m_background = background;
    m_colour1 = colour1;
    m_colour2 = colour2;
    m_textX = textX;
    m_textY = textY;
}

// Redraws the text box: fills a 60 x 12 pixel box at (textX, textY) of part 0's picture with the background
// colour, and, if withText, writes the shown word (plus a "_" cursor while editing) in it. Then repaints.
// 0x004108e0
void Blackboard::Draw(BOOL withText)
{
    Entity* entity = m_parts[0].entity;
    if (entity == NULL || entity->m_gallery == NULL)
        return;
    unsigned int fillLeft = (unsigned int)m_textX;
    unsigned int fillTop = (unsigned int)m_textY;
    unsigned int fillRight = fillLeft + 0x3c;
    unsigned int fillBottom = fillTop + 0xc;

    CImage* image = &entity->m_gallery->m_images[entity->m_pose];
    image->Fill(fillLeft, fillTop, fillRight, fillBottom, m_background);

    if (withText) {
        // FIXED (R-GC-58): range-check OBV0 (0..15) and bound the copy into the 16-byte buffer.
        int idx = m_objectVars[0];
        if (idx >= 0 && idx < 16) {
            // 16-byte buffer: a word of up to 10 characters plus the cursor and the terminator fits.
            char text[16];
            lstrcpynA(text, m_words[idx], (int)sizeof(m_words[idx]));

            if (m_editing != 0) {
                size_t len = strlen(text);
                if (len + 1 < sizeof(text)) {
                    text[len] = s_cursor[0];
                    text[len + 1] = '\0';
                }
            }

            unsigned int drawX = (unsigned int)m_textX;
            image = &entity->m_gallery->m_images[entity->m_pose];
            image->DrawString(drawX, (unsigned int)m_textY, text, m_background, m_colour1, m_colour2);
        }
    }

    Redraw();
}

// EMIT: if the shown word is not empty, sends message 7 ("learn this word") to the creatures. With a bubble:
// to every creature that can see the board, and the word also appears in a speech bubble for 20 ticks;
// without: to the creatures within earshot.
// 0x00410a30
void Blackboard::TellCreatures(BOOL withBubble)
{
    int idx = m_objectVars[0];
    if (idx < 0 || idx >= 16)
        return;
    if (m_words[idx][0] != 0) {
        if (withBubble) {
            PostMessageToCreatures(this, 7, 0, 0, 0);
            ShowBubble(m_words[idx], 20, 0);
            return;
        }
        PostMessageToCreaturesInEarshot(this, 7, 0, 0, 0);
    }
}

// The vocabulary id of the word being shown.
// 0x00410a90
int Blackboard::GetWordId()
{
    int idx = m_objectVars[0];
    if (idx < 0 || idx >= 16)
        return 0;
    return m_wordIds[idx];
}

// EDIT on / off: on takes the keyboard (at most 10 characters), clears the shown word and shows the cursor;
// off gives the keyboard back to the hand. Both redraw the board.
// 0x00410aa0
void Blackboard::SetEditing(BOOL editing)
{
    if (!editing) {
        ResetKeyboardFocus();
        m_editing = 0;
        Draw(TRUE);
        return;
    }
    int idx = m_objectVars[0];
    if (idx < 0 || idx >= 16)
        return;
    SetKeyboardFocus(this, 10, 1);
    m_editing = 1;
    m_words[idx][0] = 0;
    Draw(TRUE);
}

// The player pressed Return: keep the typed word, stop editing and redraw.
// 0x00410b00
void Blackboard::SetText(char* text)
{
    Say(text);
    SetEditing(FALSE);
    Draw(TRUE);
}

// The text typed so far (sent by the keyboard after each key): becomes the shown word.
// 0x00410b30
void Blackboard::Say(char* text)
{
    int idx = m_objectVars[0];
    if (text == NULL || idx < 0 || idx >= 16)
        return;
    // FIXED (R-GC-58): bounded copy into the 11-byte word slot.
    lstrcpynA(m_words[idx], text, (int)sizeof(m_words[idx]));
    Draw(TRUE);
}

// Called every tick: if the board scrolls off screen while the player is typing, editing stops.
// 0x00410b80
void Blackboard::Update()
{
    if (m_editing) {
        if (GetVisibility() == 0) {
            SetEditing(FALSE);
        }
    }
}
