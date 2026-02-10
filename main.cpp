#include <webgpu/webgpu.hpp>
#include <GLFW/glfw3.h>
#include <glfw3webgpu.h>

#include <iostream>
#include <vector>

void OnDeviceError(WGPUErrorType type, const char* message, void* userdata) {
    std::cerr << "Device Error: (" << type << ") " << (message ? message : "Unknown") << std::endl;
}

void OnQueueWorkDone(WGPUQueueWorkDoneStatus status, void* userdata) {
    std::cout << "Queue work done" << std::endl;
}

int main() {
    // 1. Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = glfwCreateWindow(640, 480, "WebGPU Dawn Triangle", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window" << std::endl;
        glfwTerminate();
        return 1;
    }

    // 2. Create WebGPU Instance
    wgpu::InstanceDescriptor instanceDesc = {};
    instanceDesc.features.timedWaitAnyEnable = true;
    wgpu::Instance instance = wgpu::CreateInstance(&instanceDesc);
    if (!instance) {
        std::cerr << "Failed to create WGPU Instance" << std::endl;
        return 1;
    }

    // 3. Get Surface
    wgpu::Surface surface = wgpu::Surface::Acquire(glfwGetWGPUSurface(instance.Get(), window));

    // 4. Request Adapter
    wgpu::RequestAdapterOptions adapterOpts = {};
    adapterOpts.compatibleSurface = surface;
    
    wgpu::Adapter adapter;
    instance.RequestAdapter(
        &adapterOpts,
        [](wgpu::RequestAdapterStatus status, wgpu::Adapter cAdapter, const char* message, void* userdata) {
            if (status != wgpu::RequestAdapterStatus::Success) {
                std::cerr << "Failed to get adapter: " << (message ? message : "Unknown") << std::endl;
                return;
            }
            *static_cast<wgpu::Adapter*>(userdata) = cAdapter;
        },
        &adapter
    );
    
    if (!adapter) {
        std::cerr << "Adapter request failed (async issue?)" << std::endl;
        return 1;
    }

    // 5. Request Device
    wgpu::DeviceDescriptor deviceDesc = {};
    deviceDesc.deviceLostCallback = [](wgpu::DeviceLostReason reason, char const* message, void* userdata) {
        std::cerr << "Device lost: " << message << std::endl;
    };
    deviceDesc.label = "My Device";
    
    wgpu::Device device;
    adapter.RequestDevice(
        &deviceDesc,
        [](wgpu::RequestDeviceStatus status, wgpu::Device cDevice, const char* message, void* userdata) {
             if (status != wgpu::RequestDeviceStatus::Success) {
                 std::cerr << "Failed to get device: " << (message ? message : "Unknown") << std::endl;
                 return;
             }
             *static_cast<wgpu::Device*>(userdata) = cDevice;
        },
        &device
    );

    if (!device) {
        std::cerr << "Device request failed" << std::endl;
        return 1;
    }

    device.SetUncapturedErrorCallback(OnDeviceError, nullptr);
    wgpu::Queue queue = device.GetQueue();

    // 6. Configure Surface
    wgpu::SurfaceConfiguration config = {};
    config.width = 640;
    config.height = 480;
    config.usage = wgpu::TextureUsage::RenderAttachment;
    
    // Select format (preferred)
    // wgpu::TextureFormat format = surface.GetPreferredFormat(adapter); // Deprecated in some versions?
    // Using standard
    wgpu::TextureFormat format = wgpu::TextureFormat::BGRA8Unorm; // Common on Windows
    // Better: use capabilities
    wgpu::SurfaceCapabilities capabilities;
    surface.GetCapabilities(adapter, &capabilities);
    if (capabilities.formatCount > 0) {
        format = capabilities.formats[0];
    }

    config.format = format;
    config.presentMode = wgpu::PresentMode::Fifo;
    config.alphaMode = wgpu::CompositeAlphaMode::Auto;
    config.device = device;
    
    surface.Configure(config);

    // 7. Pipeline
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
            return vec4f(1.0, 0.5, 0.2, 1.0);
        }
    )";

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
    
    wgpu::RenderPipeline pipeline = device.CreateRenderPipeline(&pipelineDesc);

    // 8. Loop
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        wgpu::SurfaceTexture surfaceTexture;
        surface.GetCurrentTexture(&surfaceTexture);
        
        if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::Success) {
            std::cerr << "Failed to get texture" << std::endl;
            continue; // Or handle resize/reconfig
        }

        wgpu::TextureView view = surfaceTexture.texture.CreateView();

        wgpu::RenderPassColorAttachment attachment = {};
        attachment.view = view;
        attachment.loadOp = wgpu::LoadOp::Clear;
        attachment.storeOp = wgpu::StoreOp::Store;
        attachment.clearValue = {0.0, 0.0, 0.0, 1.0}; // Black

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

        surface.Present();
        
        // surfaceTexture.texture.Release(); // C++ wrapper might handle this? 
        // In modern api Present() handles the texture release implicitly often, or scoping.
        // Actually wgpu::SurfaceTexture holds the texture, which will be destroyed at end of scope.
    }

    // Cleanup
    glfwDestroyWindow(window);
    glfwTerminate();
    
    return 0;
}
