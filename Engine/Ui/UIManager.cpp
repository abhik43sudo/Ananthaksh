#include "stdafx.h"
#include "UIManager.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include "Engine.h"
#include "render_states.h"



bool UIManager::Initialize(HWND hwnd, Engine *engine)
{
    this->engine = engine;

    IMGUI_CHECKVERSION();

    ImGui::CreateContext();

    ImGui::StyleColorsDark();

    if (!ImGui_ImplWin32_Init(hwnd))
    {
        return false;
    }

    if (!ImGui_ImplDX11_Init(Device, DeviceContext))
    {
        return false;
    }

    return true;
}

void UIManager::BeginFrame()
{
    ImGui_ImplDX11_NewFrame();

    ImGui_ImplWin32_NewFrame();

    ImGui::NewFrame();
}

void UIManager::Render()
{
    ImGui::SetNextWindowSize(ImVec2(340.0f, 500.0f), ImGuiCond_Always);

    ImGui::Begin("Engine Settings");

    // Scene Selection

    const char* scenes[] =
    {
        "Scene 1",
        "Scene 2"
    };

    ImGui::Separator();

    ImGui::Text("Select Scene");

    if (ImGui::Combo("##SelectScene", &selectedScene, scenes, IM_ARRAYSIZE(scenes)))
    {
        std::cout << "Selected scene " << selectedScene << std::endl;

        if (!engine->SetActiveScene(selectedScene))
        {
            std::cout << "Failed to activate scene " << selectedScene << std::endl;
        }
    }


    // Visualization

    ImGui::Separator();

    ImGui::Text("Visualization");

    if (ImGui::RadioButton("Default", engine->GetRenderMode() == RENDER_MODE_ILLUMINATED))
    {
        engine->SetRenderMode(RENDER_MODE_ILLUMINATED);
    }

    if (ImGui::RadioButton("GBuffer - Albedo", engine->GetRenderMode() == RENDER_MODE_GBUFFER_ALBEDO))
    {
        engine->SetRenderMode(RENDER_MODE_GBUFFER_ALBEDO);
    }

    if (ImGui::RadioButton("GBuffer - Normal Map", engine->GetRenderMode() == RENDER_MODE_GBUFFER_NORMAL_MAP))
    {
        engine->SetRenderMode(RENDER_MODE_GBUFFER_NORMAL_MAP);
    }

    if (ImGui::RadioButton("Voxel", engine->GetRenderMode() == RENDER_MODE_VOXEL))
    {
        engine->SetRenderMode(RENDER_MODE_VOXEL);
    }

    if (ImGui::RadioButton("Wireframe", engine->GetRenderMode() == RENDER_MODE_WIREFRAME))
    {
        engine->SetRenderMode(RENDER_MODE_WIREFRAME);
    }

    if (ImGui::RadioButton("Effect", engine->GetRenderMode() == RENDER_MODE_EFFECT))
    {
        engine->SetRenderMode(RENDER_MODE_EFFECT);
    }

    if (ImGui::RadioButton("Lamp", engine->GetRenderMode() == RENDER_MODE_LAMP_LIGHT))
    {
        engine->SetRenderMode(RENDER_MODE_LAMP_LIGHT);
    }


    // Lighting Mode

    ImGui::Separator();

    ImGui::Text("Lighting Mode");

    if (ImGui::RadioButton("Illuminated", engine->GetLightingMode() == LIGHTING_MODE_ILLUMINATED))
    {
        engine->SetLightingMode(LIGHTING_MODE_ILLUMINATED);
    }

    if (ImGui::RadioButton("Point Light Only", engine->GetLightingMode() == LIGHTING_MODE_POINT_LIGHT_ONLY))
    {
        engine->SetLightingMode(LIGHTING_MODE_POINT_LIGHT_ONLY);
    }

    if (ImGui::RadioButton("Direct Light Only", engine->GetLightingMode() == LIGHTING_MODE_DIRECT_LIGHT_ONLY))
    {
        engine->SetLightingMode(LIGHTING_MODE_DIRECT_LIGHT_ONLY);
    }

    if (ImGui::RadioButton("Indirect Light Only", engine->GetLightingMode() == LIGHTING_MODE_INDIRECT_LIGHT_ONLY))
    {
        engine->SetLightingMode(LIGHTING_MODE_INDIRECT_LIGHT_ONLY);
    }


    // Physics

    ImGui::Separator();

    ImGui::Text("Physics");

    Scene* activeScene = engine->GetSceneManager()->GetActiveScene();

    if (activeScene)
    {
        Physics* physics = activeScene->GetPhysics();

        if (physics)
        {
            bool physicsEnabled = physics->IsPhysicsEnabled();

            if (ImGui::RadioButton("Physics ON", physicsEnabled))
            {
                physics->SetPhysicsEnabled(true);
            }

            ImGui::SameLine();

            if (ImGui::RadioButton("Physics OFF", !physicsEnabled))
            {
                physics->SetPhysicsEnabled(false);
            }
        }
    }


    // Camera Controls

    ImGui::Separator();
    ImGui::Text("Camera Controls");

    ImGui::BulletText("F1 - Toggle Camera Input ON / OFF");
    ImGui::BulletText("W / A / S / D - Camera Movement");
    ImGui::BulletText("Mouse - Camera Look");


    ImGui::End();

    ImGui::Render();

    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void UIManager::Shutdown()
{
    ImGui_ImplDX11_Shutdown();

    ImGui_ImplWin32_Shutdown();

    ImGui::DestroyContext();
}