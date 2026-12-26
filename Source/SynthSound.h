/*
  ==============================================================================

    SynthSound.h
    Created: 21 Dec 2026 7:47:32pm
    Author:  ilyas

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/
class SynthSound  : public juce::SynthesiserSound
{
public:
    SynthSound()
    {
        // In your constructor, you should add any child components, and
        // initialise any special settings that your component needs.

    }

    ~SynthSound() override
    {
    }
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
   

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthSound)
};
