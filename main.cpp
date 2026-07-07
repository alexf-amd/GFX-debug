// ****************************************************************************
// Load an 8 bit and a 16 bit PNG from disk and render side by side
// ****************************************************************************

#include "gfx_window.h"
#include "gfx_scene.h"

static char const *g_vertex_shader =
    "void main(in uint id : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TexCoord)\n"
    "{\n"
    "    uv  = float2((id << 1) & 2, id & 2);\n"
    "    pos = float4(uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);\n"
    "}\n";

static char const *g_pixel_shader =
    "Texture2D    ImageTexture;\n"
    "SamplerState ImageSampler;\n"
    "float4 main(in float4 pos : SV_Position, in float2 uv : TexCoord) : SV_Target\n"
    "{\n"
    "    return ImageTexture.Sample(ImageSampler, uv);\n"
    "}\n";

static GfxTexture LoadTexture(GfxContext gfx, GfxScene scene, char const *image_file)
{
    if(gfxSceneImport(scene, image_file) != kGfxResult_NoError)
    {
        GFX_PRINTLN("Failed to load image: %s", image_file);
        return {};
    }
    GfxImage const &image = *gfxSceneGetImageHandle(scene, gfxSceneGetImageCount(scene) - 1);

    uint32_t const mip_count = gfxCalculateMipCount(image.width, image.height);
    GfxTexture texture = gfxCreateTexture2D(gfx, image.width, image.height, image.format, mip_count);

    GfxBuffer upload_buffer = gfxCreateBuffer(
        gfx,
        (uint64_t)image.width * image.height * image.channel_count * image.bytes_per_channel,
        image.data.data(),
        kGfxCpuAccess_Write);
    gfxCommandCopyBufferToTexture(gfx, texture, upload_buffer);
    gfxCommandGenerateMips(gfx, texture);
    gfxDestroyBuffer(gfx, upload_buffer);

    return texture;
}

int main(int argc, char **argv)
{
    char const *image_file_8bit  = (argc > 1) ? argv[1] : "./pencil_normal_8bit.png";
    char const *image_file_16bit = (argc > 2) ? argv[2] : "./pencil_normal_16bit.png";

    auto window = gfxCreateWindow(1280, 720, "texture viewer");
    auto gfx    = gfxCreateContext(window,
        kGfxCreateContextFlag_EnableDebugLayer | kGfxCreateContextFlag_EnableShaderDebugging);

    // Load both PNGs from disk into GPU textures with mip chains
    GfxScene   scene         = gfxCreateScene();
    GfxTexture texture_8bit  = LoadTexture(gfx, scene, image_file_8bit);
    GfxTexture texture_16bit = LoadTexture(gfx, scene, image_file_16bit);

    // Build graphics kernel
    GfxProgramDesc program_desc = {};
    program_desc.vs = g_vertex_shader;
    program_desc.ps = g_pixel_shader;
    GfxProgram program = gfxCreateProgram(gfx, program_desc, "image");

    GfxDrawState draw_state = {};
    gfxDrawStateSetCullMode(draw_state, D3D12_CULL_MODE_NONE);
    GfxKernel kernel = gfxCreateGraphicsKernel(gfx, program, draw_state);

    GfxSamplerState sampler = gfxCreateSamplerState(gfx, D3D12_FILTER_MIN_MAG_MIP_LINEAR);
    gfxProgramSetParameter(gfx, program, "ImageSampler", sampler);

    // Display 8 bit texture on the left, 16 bit texture on the right
    while(!gfxWindowIsCloseRequested(window))
    {
        gfxWindowPumpEvents(window);

        uint32_t const window_width  = gfxGetBackBufferWidth(gfx);
        uint32_t const window_height = gfxGetBackBufferHeight(gfx);
        float const    half_width    = window_width * 0.5f;

        gfxCommandBindKernel(gfx, kernel);

        gfxCommandSetViewport(gfx, 0.0f, 0.0f, half_width, (float)window_height);
        gfxProgramSetParameter(gfx, program, "ImageTexture", texture_8bit);
        gfxCommandDraw(gfx, 3);

        gfxCommandSetViewport(gfx, half_width, 0.0f, half_width, (float)window_height);
        gfxProgramSetParameter(gfx, program, "ImageTexture", texture_16bit);
        gfxCommandDraw(gfx, 3);

        gfxFrame(gfx);
    }

    gfxDestroySamplerState(gfx, sampler);
    gfxDestroyKernel(gfx, kernel);
    gfxDestroyProgram(gfx, program);
    gfxDestroyTexture(gfx, texture_8bit);
    gfxDestroyTexture(gfx, texture_16bit);
    gfxDestroyScene(scene);
    gfxDestroyContext(gfx);
    gfxDestroyWindow(window);

    return 0;
}
