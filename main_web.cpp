#include <webgpu/webgpu.hpp>
#include <GLFW/glfw3.h>
#include <glfw3webgpu.h>
#include <emscripten.h>
#include <iostream>

// Global State
wgpu::Instance instance;
wgpu::Surface surface;
wgpu::Adapter globalAdapter; // RENAMED
wgpu::Device device;
wgpu::Queue queue;
wgpu::RenderPipeline pipeline;
GLFWwindow* window;

const char* shaderSource = R"(
    @vertex
    fn vs_main(@builtin(vertex_index) in_vertex_index: u32) -> @builtin(position) vec4f {
        var p = vec2f(0.0, 0.0);
        if (in_vertex_index == 0u) {
            p = vec2f(-0.5, -0.5);
        } else if (in_vertex_index == 1u) {
            p = vec2f(0.5, -0.5);
        } else {
            p = vec2f(0.0, 0.5);
        }
        return vec4f(p, 0.0, 1.0);
    }

    @fragment
    fn fs_main() -> @location(0) vec4f {
        return vec4f(0.0, 0.8, 0.3, 1.0); // Simple Greenish
    }
)";

void MainLoop() {
    if (!device || !pipeline) return;

    wgpu::SurfaceTexture surfaceTexture;
    surface.GetCurrentTexture(&surfaceTexture);
    
    if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::Success) {
        return;
    }

    wgpu::TextureView view = surfaceTexture.texture.CreateView();

    wgpu::RenderPassColorAttachment attachment = {};
    attachment.view = view;
    attachment.loadOp = wgpu::LoadOp::Clear;
    attachment.storeOp = wgpu::StoreOp::Store;
    attachment.clearValue = {0.0, 0.0, 0.0, 1.0};

    wgpu::RenderPassDescriptor renderPassDesc = {};
    renderPassDesc.colorAttachmentCount = 1;
    renderPassDesc.colorAttachments = &attachment;

    wgpu::CommandEncoder encoder = device.CreateCommandEncoder();
    wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&renderPassDesc);
    pass.SetPipeline(pipeline);
    pass.Draw(3);
    pass.End();

    wgpu::CommandBuffer commands = encoder.Finish();
    queue.Submit(1, &commands);

    // In Web, explicit Present() is sometimes managed by the browser compositor after the rAF returns,
    // but for WebGPU API consistency, the C++ wrapper might simply do nothing or the underlying call exists.
    // surface.Present(); // Note: Emscripten's WebGPU implementation might not strictly require Present() or it might be a no-op?
    // Actually, wgpu::Surface::Present is not always available in older emscripten bindings or maps to nothing.
    // But let's keep it if it compiles.
    // Newer Emscripten WebGPU setup doesn't strictly need Present(), frame is committed at end of event loop.
}

void InitPipeline(wgpu::TextureFormat format) {
    wgpu::ShaderModuleWGSLDescriptor wgslDesc;
    wgslDesc.code = shaderSource;
    wgpu::ShaderModuleDescriptor shaderDesc;
    shaderDesc.nextInChain = &wgslDesc;
    wgpu::ShaderModule shaderModule = device.CreateShaderModule(&shaderDesc);

    wgpu::ColorTargetState colorTarget = {};
    colorTarget.format = format;

    wgpu::FragmentState fragment = {};
    fragment.module = shaderModule;
    fragment.entryPoint = "fs_main";
    fragment.targetCount = 1;
    fragment.targets = &colorTarget;

    wgpu::RenderPipelineDescriptor pipelineDesc = {};
    pipelineDesc.vertex.module = shaderModule;
    pipelineDesc.vertex.entryPoint = "vs_main";
    pipelineDesc.fragment = &fragment;
    pipelineDesc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    
    pipeline = device.CreateRenderPipeline(&pipelineDesc);

    // Start Loop
    emscripten_set_main_loop(MainLoop, 0, false);
}

int main() {
    if (!glfwInit()) {
        std::cerr << "GLFW Init Failed" << std::endl;
        return 1;
    }
    
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window = glfwCreateWindow(640, 480, "WebGPU Web", nullptr, nullptr);

    instance = wgpu::CreateInstance();
    surface = wgpu::Surface::Acquire(glfwGetWGPUSurface(instance, window));

    wgpu::RequestAdapterOptions adapterOpts = {};
    adapterOpts.compatibleSurface = surface;

    instance.RequestAdapter(
        &adapterOpts,
        [](wgpu::RequestAdapterStatus status, wgpu::Adapter cAdapter, const char* message, void*) {
            if (status != wgpu::RequestAdapterStatus::Success) {
                std::cerr << "RequestAdapter failed: " << (message ? message : "") << std::endl;
                return;
            }
            globalAdapter = wgpu::Adapter::Acquire(cAdapter);

            wgpu::DeviceDescriptor deviceDesc = {};
            deviceDesc.deviceLostCallback = [](wgpu::DeviceLostReason, char const* msg, void*) {
                std::cout << "Device Lost: " << msg << std::endl;
            };

            globalAdapter.RequestDevice(
                &deviceDesc,
                [](wgpu::RequestDeviceStatus status, wgpu::Device cDevice, const char* message, void*) {
                    if (status != wgpu::RequestDeviceStatus::Success) {
                        std::cerr << "RequestDevice failed: " << (message ? message : "") << std::endl;
                        return;
                    }
                    device = wgpu::Device::Acquire(cDevice);
                    queue = device.GetQueue();
                    
                    // Config Surface
                    wgpu::SurfaceCapabilities caps;
                    // Use globalAdapter
                    surface.GetCapabilities(globalAdapter, &caps);
                    wgpu::TextureFormat format = caps.formats[0];

                    wgpu::SurfaceConfiguration config = {};
                    config.width = 640;
                    config.height = 480;
                    config.usage = wgpu::TextureUsage::RenderAttachment;
                    config.format = format;
                    config.device = device;
                    surface.Configure(config);

                    InitPipeline(format);
                },
                nullptr
            );
        },
        nullptr
    );

    return 0;
}
