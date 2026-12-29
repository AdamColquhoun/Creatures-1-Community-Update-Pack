// ---- Overview (plain English) ----
// One word a creature knows. A norn has 80 word slots (verbs, nouns for object categories, drives, ...). For each it
// remembers the real word (as the player taught it) and its own, possibly baby-talk, pronunciation, plus how well it
// knows the word.
// Creatures.exe (Creatures 1) vocabulary word (reconstruction): a word of a creature's vocabulary (Creature +0xab6
// [80]). Declaration: src/creature.h. Its members sit in Creature's unit (0x00421350 / 0x00421360).
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "creature.h"

// RE_CLASS(VocabWord)
// RE_HOOK(VocabWord, 0x00421350)
// RE_HOOK(Set, 0x00421360)

// An empty, unknown word.
// 0x00421350
VocabWord::VocabWord()
{
    m_word[0] = 0;
    m_spoken[0] = 0;
    m_strength = 0;
}


// Sets both the word and its pronunciation to the text (bounded to 24 chars + NUL), and gives it a starting
// strength of 30..50.
// FIXED (R-GA-15): bound copies to m_word / m_spoken size (25 bytes) using lstrcpynA.
// 0x00421360
void VocabWord::Set(const char* text)
{
    // Layout (pack 1, size 0x36): m_word +0x00 [25], m_spoken +0x19 [25], m_strength +0x32.
    if (text == NULL) {
        m_word[0] = '\0';
        m_spoken[0] = '\0';
    } else {
        lstrcpynA(m_word, text, (int)sizeof(m_word));
        lstrcpynA(m_spoken, text, (int)sizeof(m_spoken));
    }

    // Ghidra's "return iVar2 / 0x15" is leftover EAX from the idiv; the function is void.
    m_strength = rand() % 21 + 30;
}

