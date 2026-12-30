# Port a behavior, then style it

Both examples draw a list of audio channels in an existing frame. The caller retains the channels across frames. Each key is unique and stable across reorders. A true return means at least one edit this frame. Keep submitting later widgets when an earlier one changes. With short-circuit OR, putting the accumulated flag first would skip controls.

## C++ with Dear ImGui 1.91.9b

```cpp
#include "imgui.h"
#include <vector>

struct Channel {
    int key;
    const char* name; // Valid UTF-8 for the duration of the call
    bool muted = false;
    float gainDb = 0.0f;
};

bool DrawMixer(std::vector<Channel>& channels) {
    bool changed = false;
    if (ImGui::Begin("Mixer###session_mixer")) {
        for (auto& ch : channels) {
            ImGui::PushID(ch.key);
            ImGui::TextUnformatted(ch.name);
            changed |= ImGui::Checkbox("Mute", &ch.muted);
            ImGui::TextUnformatted("Gain");
            ImGui::SetNextItemWidth(-1.0f);
            changed |= ImGui::SliderFloat("##gain", &ch.gainDb,
                                          -60.0f, 12.0f, "%.1f dB");
            ImGui::PopID();
        }
    }
    ImGui::End();
    return changed;
}
```

## Java with SpaiR imgui-java 1.86.11

```java
import imgui.ImGui;
import imgui.type.ImBoolean;

final class Mixer {
    static final class Channel {
        final int key;
        final String name;
        final ImBoolean muted = new ImBoolean(false);
        final float[] gainDb = {0.0f};

        Channel(int key, String name) {
            this.key = key;
            this.name = name;
        }
    }

    static boolean draw(Channel[] channels) {
        boolean changed = false;
        boolean visible = ImGui.begin("Mixer###session_mixer");
        try {
            if (!visible) return false;
            for (Channel ch : channels) {
                ImGui.pushID(ch.key);
                try {
                    ImGui.textUnformatted(ch.name);
                    changed |= ImGui.checkbox("Mute", ch.muted);
                    ImGui.textUnformatted("Gain");
                    ImGui.setNextItemWidth(-1.0f);
                    changed |= ImGui.sliderFloat("##gain", ch.gainDb,
                                                 -60.0f, 12.0f, "%.1f dB");
                } finally {
                    ImGui.popID();
                }
            }
            return changed;
        } finally {
            ImGui.end();
        }
    }
}
```

Use the mutable checkbox overload. A primitive boolean cannot receive an in-place mutation. Reuse the array and wrapper for each channel. Keep the Java binding and native library compatible. See the [tagged binding declarations](https://github.com/SpaiR/imgui-java/blob/v1.86.11/imgui-binding/src/main/java/imgui/ImGui.java) and [C++ declarations](https://github.com/ocornut/imgui/blob/v1.91.9b/imgui.h).

These snippets demonstrate state and scope with simple stacked layouts. Test dragging and typed input separately. In a port preserve their respective ranges and commit behavior. A track spanning −12…12 may allow a typed 18. Check the source before adding a clamp. Validate hard domain limits before applying values to the model or hardware.

## Adapt to another language

Read the exact declaration and a local call site for each pattern.

| Question | Correct adaptation |
| --- | --- |
| Does the widget return a changed flag, a new value, a tuple or a response object? | Separate event from value. For a tuple assign both. Never store the changed flag as the new setting. |
| Who closes the scope? | Dear ImGui Begin and BeginChild require matching ends even if false. BeginTable, BeginCombo and BeginPopup end only on success. A closure, context manager or RAII token may already close it. |
| Where does identity come from? | Map stable keys to the toolkit's ID scope. Check for automatic positional IDs in loops. |
| What memory survives the call? | Check string encoding, buffer capacity, borrow duration, native handle ownership and whether a mutable wrapper is copied. |
| What if a feature is missing? | Use a supported primitive with equivalent behavior. For example, use a selectable list plus a details pane when docking is absent. Document any lost behavior. |

For a different toolkit such as egui, follow its own response, layout, repaint and lifetime rules. Do not invent C++-style Begin/End calls.
