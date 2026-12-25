#pragma once
#include <JuceHeader.h>

class KeyMap
{
public:
    KeyMap() = default;

    void applyTo(juce::MidiKeyboardComponent& keyboard, int baseOctave = 2) const {
        keyboard.clearKeyMappings();
        keyboard.setKeyPressBaseOctave(baseOctave);

        const int baseNote = (baseOctave + 1) * 12;

        for (auto [note, key] : get61KeyMap())
            keyboard.setKeyPressForNote(makeKeyPress(key), note - baseNote);
    }

   
    static const std::vector<std::pair<int, juce::juce_wchar>>& get61KeyMap() {
        static const std::vector<std::pair<int, juce::juce_wchar>> map = {
            // Белые клавиши — цифровой ряд (C2..E3)
            { 36,'1' },{ 38,'2' },{ 40,'3' },{ 41,'4' },{ 43,'5' },
            { 45,'6' },{ 47,'7' },{ 48,'8' },{ 50,'9' },{ 52,'0' },
            // Белые клавиши — верхний ряд (F3..E5)
            { 53,'q' },{ 55,'w' },{ 57,'e' },{ 59,'r' },{ 60,'t' },
            { 62,'y' },{ 64,'u' },{ 65,'i' },{ 67,'o' },{ 69,'p' },
            // Белые клавиши — средний ряд (F4..E6)
            { 71,'a' },{ 72,'s' },{ 74,'d' },{ 76,'f' },{ 77,'g' },
            { 79,'h' },{ 81,'j' },{ 83,'k' },{ 84,'l' },
            // Белые клавиши — нижний ряд (F5..C7)
            { 86,'z' },{ 88,'x' },{ 89,'c' },{ 91,'v' },{ 93,'b' },
            { 95,'n' },{ 96,'m' },

            // Чёрные клавиши — символы (C#2..A#3)
            { 37,'!' },{ 39,'@' },{ 42,'$' },{ 44,'%' },{ 46,'^' },
            { 49,'*' },{ 51,'(' },
            // Чёрные клавиши — заглавные буквы (C#4..A#5)
            { 54,'Q' },{ 56,'W' },{ 58,'E' },{ 61,'T' },{ 63,'Y' },
            { 66,'I' },{ 68,'O' },{ 70,'P' },
            // Чёрные клавиши — заглавные буквы (C#5..A#6)
            { 73,'S' },{ 75,'D' },{ 78,'G' },{ 80,'H' },{ 82,'J' },
            { 85,'L' },{ 87,'Z' },{ 90,'C' },{ 92,'V' },{ 94,'B' },
        };
        return map;
    }

private:
   
    static juce::KeyPress makeKeyPress(juce::juce_wchar key) {
        if (key >= 'A' && key <= 'Z')
            return juce::KeyPress(static_cast<juce::juce_wchar>(key - 'A' + 'a'),
                juce::ModifierKeys::shiftModifier, 0);

        // Символы -> Shift + соответствующая цифра
        switch (key)
        {
        case '!': return juce::KeyPress('1', juce::ModifierKeys::shiftModifier, 0);
        case '@': return juce::KeyPress('2', juce::ModifierKeys::shiftModifier, 0);
        case '$': return juce::KeyPress('4', juce::ModifierKeys::shiftModifier, 0);
        case '%': return juce::KeyPress('5', juce::ModifierKeys::shiftModifier, 0);
        case '^': return juce::KeyPress('6', juce::ModifierKeys::shiftModifier, 0);
        case '*': return juce::KeyPress('8', juce::ModifierKeys::shiftModifier, 0);
        case '(': return juce::KeyPress('9', juce::ModifierKeys::shiftModifier, 0);
        default:  return juce::KeyPress(key);
        }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyMap)
};