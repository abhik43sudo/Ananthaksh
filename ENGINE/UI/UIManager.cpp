#include "stdafx.h"
#include "UIManager.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include "Engine.h"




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
    ImGui::SetNextWindowSize(ImVec2(320.0f, 380.0f), ImGuiCond_Always);

    ImGui::Begin("Engine Settings");
    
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
            return;
        }
    }

    
    ImGui::Separator();
    ImGui::Text("Visualization");


    static int selectedMode = RENDER_MODE_ILLUMINATED;

    if (ImGui::RadioButton("Illuminated", selectedMode == RENDER_MODE_ILLUMINATED))
    {
        selectedMode = RENDER_MODE_ILLUMINATED;

        engine->SetRenderMode(RENDER_MODE_ILLUMINATED);
    }

    if (ImGui::RadioButton("GBuffer - Albedo", selectedMode == RENDER_MODE_GBUFFER_ALBEDO))
    {
        selectedMode = RENDER_MODE_GBUFFER_ALBEDO;
        
        engine->SetRenderMode(RENDER_MODE_GBUFFER_ALBEDO);
    }

    if (ImGui::RadioButton("GBuffer - Normal Map", selectedMode == RENDER_MODE_GBUFFER_NORMAL_MAP))
    {
        selectedMode = RENDER_MODE_GBUFFER_NORMAL_MAP;
        
        engine->SetRenderMode(RENDER_MODE_GBUFFER_NORMAL_MAP);
    }

    if (ImGui::RadioButton("Voxel", selectedMode == RENDER_MODE_VOXEL))
    {
        selectedMode = RENDER_MODE_VOXEL;

        engine->SetRenderMode(RENDER_MODE_VOXEL);
    }

    if (ImGui::RadioButton("Wireframe", selectedMode == RENDER_MODE_WIREFRAME))
    {
        selectedMode = RENDER_MODE_WIREFRAME;

        engine->SetRenderMode(RENDER_MODE_WIREFRAME);
    }


    if (ImGui::RadioButton("Effect", selectedMode == RENDER_MODE_EFFECT))
    {
        selectedMode = RENDER_MODE_EFFECT;

        engine->SetRenderMode(RENDER_MODE_EFFECT);
    }


    if (ImGui::RadioButton("Lamp", selectedMode == RENDER_MODE_LAMP_LIGHT))
    {
        selectedMode = RENDER_MODE_LAMP_LIGHT;

        engine->SetRenderMode(RENDER_MODE_LAMP_LIGHT);
    }



    // ImGui::Checkbox("Lamp Light", &lampEnabled);

    
    // if (lampEnabled)
    // {
    //     selectedMode = RENDER_MODE_LAMP_LIGHT;

    //     engine->SetRenderMode(RENDER_MODE_LAMP_LIGHT);
    // }
    // else
    // {
    //     selectedMode = RENDER_MODE_ILLUMINATED;

    //     engine->SetRenderMode(RENDER_MODE_ILLUMINATED);
    // }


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

    ImGui::Separator();

    ImGui::Text("Camera Controls");
    ImGui::BulletText("F1 - Toggle Camera Input ON / OFF");
    ImGui::BulletText("W / A / S / D - Camera Movement");
    ImGui::BulletText("Mouse - Camera Look");

    ImGui::Separator();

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