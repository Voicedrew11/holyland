// (a stopgap until ImGui is retired, docs/port/PLAYER_UI.md) The overlay's draw lists as the game's thread made them at
// its last vblank, copied, for the pictures' thread's presents above 60 a second (present_vk.cpp's
// port_vk_overlay_keep). Under video.c's present lock, as every use of ImGui's draw lists and textures there is:
// Textures is ImGui's own list, which the backend updates as it draws.
//
// The copy is good for its own ImGui frame only. Its draw commands point at the font atlas's textures (ImTextureData),
// and a frame after the atlas grows or is repacked (new glyphs: a new size of the full map's labels, a message, the UI
// scale) ImGui asks for the old texture to be destroyed; the backend frees its descriptor set some frames later and
// the frame after that ImGui deletes the ImTextureData itself. While the game's thread draws ImGui's frames itself
// (port_overlay_each_picture: the player menu, a test picture, the full map) the copy is not made again; drawn after,
// before the game's thread kept the next one, its commands read a deleted texture's id and bound a freed descriptor
// set (v0.3.1, 2026-12-03: nvoglv64.dll reading FFFFFFFFFFFFFFFF in vkCmdBindDescriptorSets). So the copy notes
// ImGui's frame and is given out only within that frame.
#pragma once

#include "imgui.h"

class KeptOverlay {
public:
    KeptOverlay() = default;
    KeptOverlay(const KeptOverlay &) = delete;
    KeptOverlay &operator=(const KeptOverlay &) = delete;
    ~KeptOverlay() {
        forget();
    }

    // (just after ImGui::Render) this frame's draw lists copied; nullptr or not valid: none
    void keep(const ImDrawData *from) {
        forget();
        if (from == nullptr || !from->Valid) {
            return;
        }
        for (const ImDrawList *list : from->CmdLists) {
            data_.AddDrawList(list->CloneOutput());
        }
        data_.DisplayPos = from->DisplayPos;
        data_.DisplaySize = from->DisplaySize;
        data_.FramebufferScale = from->FramebufferScale;
        data_.OwnerViewport = from->OwnerViewport;
        data_.Textures = from->Textures;
        data_.Valid = true;
        frame_ = ImGui::GetFrameCount();
    }

    void forget() {
        for (ImDrawList *list : data_.CmdLists) {
            IM_DELETE(list);
        }
        data_.Clear();
    }

    // The kept draw lists, or nullptr: none, or ImGui has begun a frame since (they may name textures it destroyed)
    ImDrawData *data() {
        if (!data_.Valid) {
            return nullptr;
        }
        if (ImGui::GetCurrentContext() == nullptr || ImGui::GetFrameCount() != frame_) {
            forget();
            return nullptr;
        }
        return &data_;
    }

private:
    ImDrawData data_;
    int frame_ = -1;
};
