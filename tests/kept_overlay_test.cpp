// The pictures' thread's copy of the overlay's draw lists (port/platform/kept_overlay.hpp): given out only within the
// ImGui frame it was made in. After the font atlas grows, ImGui destroys and then deletes its old texture a few frames
// on; a copy kept from before (the game's thread drawing ImGui itself meanwhile: the player menu, the full map) named
// it still, and the crash of 2026-12-03 bound its freed descriptor set. A backend of the test's own stands in for
// imgui_impl_vulkan's texture handling (destroyed once unused for 2 frames, as with 2 swapchain images).
#include "kept_overlay.hpp"

#include "imgui.h"
#include "imgui_internal.h"

#include <cstdint>
#include <cstdio>

namespace {

int failures = 0;

#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

ImTextureID next_id = 0x1000;

// imgui_impl_vulkan's ImGui_ImplVulkan_UpdateTexture, its ids made up
void backend_textures(ImDrawData *draw) {
    for (ImTextureData *tex : *draw->Textures) {
        if (tex->Status == ImTextureStatus_WantCreate) {
            tex->SetTexID(next_id++);
            tex->SetStatus(ImTextureStatus_OK);
        } else if (tex->Status == ImTextureStatus_WantUpdates) {
            tex->SetStatus(ImTextureStatus_OK);
        }
        if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames >= 2) {
            tex->SetTexID(ImTextureID_Invalid);
            tex->SetStatus(ImTextureStatus_Destroyed);
        }
    }
}

// One ImGui frame with some text, its textures made by the backend; grow: the atlas grown during it
ImDrawData *frame(bool grow = false) {
    ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::GetForegroundDrawList()->AddText(ImVec2(10, 10), IM_COL32_WHITE, "King's Field");
    if (grow) {
        ImFontAtlasTextureGrow(ImGui::GetIO().Fonts);
    }
    ImGui::GetForegroundDrawList()->AddText(ImVec2(10, 30), IM_COL32_WHITE, "The Ancient City");
    ImGui::Render();
    ImDrawData *draw = ImGui::GetDrawData();
    backend_textures(draw);
    return draw;
}

bool atlas_has(const ImTextureData *tex) {
    for (const ImTextureData *t : ImGui::GetIO().Fonts->TexList) {
        if (t == tex) {
            return true;
        }
    }
    return false;
}

// Every command of the copy names a texture ImGui still has, made by the backend
bool names_live_textures(ImDrawData *draw) {
    for (const ImDrawList *list : draw->CmdLists) {
        for (const ImDrawCmd &cmd : list->CmdBuffer) {
            if (cmd.ElemCount == 0) {
                continue;
            }
            if (!atlas_has(cmd.TexRef._TexData) || cmd.GetTexID() == ImTextureID_Invalid) {
                return false;
            }
        }
    }
    return true;
}

// The copy kept each frame (the pictures' thread's case): always good
void kept_each_frame() {
    KeptOverlay kept;
    for (int i = 0; i < 8; i++) {
        kept.keep(frame(i == 2));
        ImDrawData *draw = kept.data();
        CHECK(draw != nullptr);
        CHECK(draw != nullptr && names_live_textures(draw));
        CHECK(kept.data() == draw); // (asked again in the same frame: the same)
    }
}

// The copy not kept again while ImGui's frames go on (the player menu open) and the atlas grows: given out no more,
// where it would have named the deleted texture
void stale_copy_left_out() {
    KeptOverlay kept;
    kept.keep(frame());
    CHECK(kept.data() != nullptr);
    const ImTextureData *old_tex = ImGui::GetIO().Fonts->TexData;
    CHECK(kept.data() != nullptr && kept.data()->CmdLists[0]->CmdBuffer[0].TexRef._TexData == old_tex);
    frame(true); // (the old texture asked to be destroyed next frame)
    for (int i = 0; i < 4; i++) {
        frame();
    }
    CHECK(!atlas_has(old_tex)); // (what the copy's commands pointed at is deleted: ImGui's own behaviour)
    CHECK(kept.data() == nullptr);
    CHECK(kept.data() == nullptr);
    // kept again: good again
    kept.keep(frame());
    CHECK(kept.data() != nullptr && names_live_textures(kept.data()));
}

// Nothing drawn (the overlay hidden): none
void nothing_kept() {
    KeptOverlay kept;
    kept.keep(nullptr);
    CHECK(kept.data() == nullptr);
    kept.keep(frame());
    kept.forget();
    CHECK(kept.data() == nullptr);
}

} // namespace

int main() {
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1280, 720);
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.IniFilename = nullptr;
    io.Fonts->AddFontDefault();

    kept_each_frame();
    stale_copy_left_out();
    nothing_kept();

    ImGui::DestroyContext();
    if (failures == 0) {
        std::printf("kept_overlay: all passed\n");
    }
    return failures == 0 ? 0 : 1;
}
