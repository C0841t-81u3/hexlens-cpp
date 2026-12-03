// hexlens-gui — Dear ImGui hex editor, annotator, struct overlay & side-by-side differ

#include "hexlens/core.hpp"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct AppState {
    char pathA[512] = "";
    char pathB[512] = "";
    std::vector<uint8_t> dataA;
    std::vector<uint8_t> dataB;
    std::vector<hexlens::Annotation> annotations;
    hexlens::DiffResult diffRes;
    bool hasDiff = false;
    std::string status = "Load a binary file to inspect.";

    size_t selStart = 0;
    size_t selLen = 0;
    char newLabel[128] = "header";
    int presetIdx = 0;
    bool bigEndian = false;
};

const char* kPresets[] = {"elf64_ehdr", "pe_dos_hdr", "ipv4_hdr", "pcap_hdr"};

void loadPrimary(AppState& st, const std::string& p) {
    try {
        st.dataA = hexlens::readFile(p);
        st.annotations = hexlens::loadAnnotations(hexlens::sidecarPathFor(p));
        st.selStart = 0;
        st.selLen = st.dataA.empty() ? 0 : 1;
        st.status = "Loaded " + p + " (" + std::to_string(st.dataA.size()) + " bytes)";
    } catch (const std::exception& e) {
        st.status = std::string("Error: ") + e.what();
    }
}

void loadDiffB(AppState& st, const std::string& p) {
    try {
        st.dataB = hexlens::readFile(p);
        st.diffRes = hexlens::diffBuffers(st.dataA, st.dataB);
        st.hasDiff = true;
        st.status = "Diff ready: " + std::to_string(st.diffRes.diffs.size()) + " differing byte(s)";
    } catch (const std::exception& e) {
        st.status = std::string("Diff error: ") + e.what();
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1360, 820, "hexlens-cpp — Hex Viewer & Differ", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    AppState st;
    if (argc > 1) {
        std::strncpy(st.pathA, argv[1], sizeof(st.pathA) - 1);
        loadPrimary(st, argv[1]);
    }
    if (argc > 2) {
        std::strncpy(st.pathB, argv[2], sizeof(st.pathB) - 1);
        loadDiffB(st, argv[2]);
    }

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("hexlens", nullptr,
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoTitleBar);

        ImGui::InputText("File A", st.pathA, sizeof(st.pathA));
        ImGui::SameLine();
        if (ImGui::Button("Open A")) loadPrimary(st, st.pathA);
        ImGui::Text("%s", st.status.c_str());
        ImGui::Separator();

        if (ImGui::BeginTabBar("HexTabs")) {
            if (ImGui::BeginTabItem("Hex & Annotations")) {
                ImGui::BeginChild("HexPane", ImVec2(ImGui::GetContentRegionAvail().x * 0.65f, 0), true);
                size_t rows = (st.dataA.size() + 15) / 16;
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(rows));
                while (clipper.Step()) {
                    for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
                        size_t rowOff = static_cast<size_t>(r) * 16;
                        ImGui::Text("%08zX: ", rowOff);
                        for (size_t c = 0; c < 16 && rowOff + c < st.dataA.size(); ++c) {
                            size_t idx = rowOff + c;
                            ImGui::SameLine(0.0f, (c == 8) ? 10.0f : 4.0f);
                            bool selected = (idx >= st.selStart && idx < st.selStart + st.selLen);
                            char label[16];
                            std::snprintf(label, sizeof(label), "%02X##%zu", st.dataA[idx], idx);
                            if (selected) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.2f, 1.0f));
                            if (ImGui::Selectable(label, selected, 0, ImVec2(20, 0))) {
                                st.selStart = idx;
                                st.selLen = 1;
                            }
                            if (selected) ImGui::PopStyleColor();
                        }
                    }
                }
                ImGui::EndChild();

                ImGui::SameLine();
                ImGui::BeginChild("SidePane", ImVec2(0, 0), true);
                ImGui::Text("Selection: 0x%zX (len %zu)", st.selStart, st.selLen);
                int lenTmp = static_cast<int>(st.selLen);
                if (ImGui::InputInt("Length", &lenTmp)) st.selLen = static_cast<size_t>(std::max(1, lenTmp));
                ImGui::InputText("Label", st.newLabel, sizeof(st.newLabel));
                if (ImGui::Button("Add Annotation") && !st.dataA.empty()) {
                    hexlens::Annotation ann{st.selStart, st.selLen, st.newLabel};
                    st.annotations.push_back(ann);
                    hexlens::saveAnnotations(hexlens::sidecarPathFor(st.pathA), st.annotations);
                }
                ImGui::Separator();
                ImGui::Text("Annotations (%zu):", st.annotations.size());
                for (size_t i = 0; i < st.annotations.size(); ++i) {
                    const auto& a = st.annotations[i];
                    if (ImGui::Selectable((a.label + " @ 0x" + std::to_string(a.offset) + "##a" + std::to_string(i)).c_str())) {
                        st.selStart = a.offset;
                        st.selLen = a.length;
                    }
                }
                ImGui::Separator();
                ImGui::Text("Struct Overlay:");
                ImGui::Combo("Preset", &st.presetIdx, kPresets, 4);
                ImGui::Checkbox("Big Endian", &st.bigEndian);
                if (!st.dataA.empty()) {
                    auto fields = hexlens::getPresetStruct(kPresets[st.presetIdx]);
                    auto decoded = hexlens::applyStructOverlay(st.dataA, st.selStart, fields, st.bigEndian);
                    for (const auto& df : decoded) {
                        ImGui::Text("%s (%s): %s", df.name.c_str(), df.type.c_str(), df.value.c_str());
                    }
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Side-by-Side Diff")) {
                ImGui::InputText("File B", st.pathB, sizeof(st.pathB));
                ImGui::SameLine();
                if (ImGui::Button("Compare")) loadDiffB(st, st.pathB);
                if (st.hasDiff) {
                    ImGui::Text("Size A: %zu  |  Size B: %zu  |  Diffs: %zu",
                                st.diffRes.sizeA, st.diffRes.sizeB, st.diffRes.diffs.size());
                    if (ImGui::BeginTable("DiffTbl", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
                        ImGui::TableSetupColumn("Offset");
                        ImGui::TableSetupColumn("File A");
                        ImGui::TableSetupColumn("File B");
                        ImGui::TableHeadersRow();
                        for (const auto& d : st.diffRes.diffs) {
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn(); ImGui::Text("0x%08zX", d.offset);
                            ImGui::TableNextColumn(); ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "%02X", d.byteA);
                            ImGui::TableNextColumn(); ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "%02X", d.byteB);
                        }
                        ImGui::EndTable();
                    }
                }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        ImGui::End();
        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.09f, 0.10f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
