#ifndef LAMP_LIGHT_H
#define LAMP_LIGHT_H

#include <d3d11.h>
#include "Vector3D.h"

struct RenderTarget;
struct Texture;

// Single LampLight data: 64 bytes.
struct alignas(16) LAMP_LIGHT_DATA
{
    Vector3D ambientLight;
    float constantAtt;
    Vector3D diffuseLight;
    float linearAtt;
    Vector3D specularLight;
    float quadraticAtt;
    Vector3D lightPosition;
    float padding;
};

// Single LampLight constant buffer: 80 bytes.
struct alignas(16) LAMP_LIGHT_CBUFFER
{
    int lampLightCount;
    float padding[3];

    LAMP_LIGHT_DATA lampLight;
};

static_assert(sizeof(LAMP_LIGHT_DATA) == 64,
    "LampLight data size mismatch");
static_assert(sizeof(LAMP_LIGHT_CBUFFER) == 80,
    "LampLight constant buffer size mismatch");

class Renderer;
class Scene;

class LampLight
{
    private:
        Renderer* renderer = nullptr;

        ID3D11Buffer* constantBuffer = nullptr;
        RenderTarget* lampLightRenderTarget = nullptr;

        Vector3D ambientLight = Vector3D(0.2f, 0.2f, 0.2f);
        Vector3D diffuseLight = Vector3D(1.0f, 1.0f, 1.0f);
        Vector3D specularLight = Vector3D(1.0f, 1.0f, 1.0f);
        Vector3D lightPosition = Vector3D(0.0f, 3.0f, 0.0f);

        float constantAtt = 1.0f;
        float linearAtt = 0.09f;
        float quadraticAtt = 0.032f;

        void DeallocateRenderTarget(RenderTarget*& renderTarget);
        
        void RenderSceneObjects(Scene* scene);

    public:


        bool PrepareLampLight(
            const Vector3D& position,
            const Vector3D& ambient,
            const Vector3D& diffuse,
            const Vector3D& specular,
            float constant,
            float linear,
            float quadratic);

        // Creates the HDR render target used for the separate LampLight pass.
        bool PreparePipeline(int width, int height);
        void Resize(int width, int height);

        void SetLampLightPosition(const Vector3D& position);
        Vector3D* GetLampLightPosition();

        const Vector3D& GetAmbientLight() const;
        const Vector3D& GetDiffuseLight() const;
        const Vector3D& GetSpecularLight() const;

        float GetConstantAttenuation() const;
        float GetLinearAttenuation() const;
        float GetQuadraticAttenuation() const;

        void UpdateLampLightConstantBuffer();
        ID3D11Buffer* GetConstantBuffer() const;

        // Texture to be sampled by the later additive-composite pass.
        Texture* GetLampLightTexture();
        RenderTarget* GetLampLightRenderTarget() const;

        
        bool SetRenderer(Renderer* renderer);

        void RenderLampLight();

        void Deallocate();
};

#endif
