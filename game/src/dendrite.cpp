// ---- Overview (plain English) ----
// A dendrite is one input connection of a neuron: it links the neuron to a "source" neuron in another lobe (or the
// same lobe). It carries a short-term weight (STW, what is learnt right now), a long-term weight (LTW, what the STW
// slowly relaxes back to), a "strength" (how alive the connection is: 0 means dead and ready to be reconnected) and
// a "susceptibility" (how ready it is to be reinforced by reward/punishment). This file only holds the set-up code;
// the per-tick learning maths is in Lobe::Update (lobe.cpp).
// Creatures.exe (Creatures 1) brain: dendrites (reconstruction). Declaration: src/brain.h.
#include <windows.h>
#include "brain.h"

// RE_CLASS(Dendrite)
// RE_HOOK(Dendrite, 0x00427d10)
// RE_HOOK(Init, 0x00427d20)

// Starts a dendrite cleanly zero-initialised before Init / the save-file loader fills it in.
// FIXED (R-GB-01): initialise m_susceptibility (and the rest of the fields) so a newly built brain never starts
// with heap garbage in dendrite susceptibility or weights.
// 0x00427d10
Dendrite::Dendrite()
{
    m_source = NULL;
    m_x = 0;
    m_y = 0;
    m_susceptibility = 0;
    m_STW = 0;
    m_LTW = 0;
    m_strength = 0;
}

// (Re)connects this dendrite to the neuron `source` and gives it fresh random weights: STW = LTW = a random value
// in the gene's LTW range, strength = a random value in the gene's strength range. Used when the brain is first
// wired and when a dead dendrite is re-grown or a neuron is rewired.
// FIXED (R-GB-01, R-GB-02): clear m_susceptibility and update m_x / m_y from the new source neuron.
// 0x00427d20
void Dendrite::Init(Neuron* source, Lobe* sourceLobe, Lobe* lobe, int type)
{
    m_source = source;
    if (source != NULL) {
        m_x = source->m_x;
        m_y = source->m_y;
    }
    m_susceptibility = 0;
    // rand() % (max - min + 1) picks uniformly in min..max (the gene reader guarantees max >= min)
    BYTE w = lobe->m_dendriteGenes[type].m_minLTW + rand() % (lobe->m_dendriteGenes[type].m_maxLTW - lobe->m_dendriteGenes[type].m_minLTW + 1);
    m_LTW = w;
    m_STW = w;
    m_strength = lobe->m_dendriteGenes[type].m_minStrength + rand() % (lobe->m_dendriteGenes[type].m_maxStrength - lobe->m_dendriteGenes[type].m_minStrength + 1);
}
