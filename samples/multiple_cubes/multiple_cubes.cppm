//
// Created by alexk on 19.12.2026.
//
// hello_triangle.cppm - Course 1, the render loop: one triangle, drawn with
// two shader objects into the swapchain pass RomulanLib has already begun
// (samples.hello_triangle).
//
// What happens every frame (RomulanLib's src/renderer.cppm and
// src/engine.cppm, read them once):
//   1. wait until the GPU has finished with this frame slot (timeline wait)
//   2. acquire the next swapchain image (vkAcquireNextImageKHR)
//   3. begin the command buffer, transition the image, begin rendering
//      (cleared to the clear colour)              <- RomulanLib
//   4. Draw(cmd): bind shaders, set state, draw     <- THIS FILE
//   5. end rendering, draw ImGui, transition the image for presentation,
//      end the command buffer, submit, present      <- RomulanLib
//
// Nothing in steps 1-5 runs on the GPU when the functions are called: they are
// recorded into the command buffer `cmd`, and the GPU executes them after the
// submit in step 5.

module;
#include <cstddef> //offsetof

export module samples.multiple_cubes;

import std;

import imgui;
import vulkan;

import core.file_system; // LoadFile()
import core.logger;      // LogError()

import romulan.common;   // CheckError()
import romulan.engine;   // ShaderPath()
import romulan.pipeline; // SetDefaultDynamicState(), BindGraphicsShaders()
import romulan.renderer; // GetDefaultSwapchainPass()
import romulan.sample;   // romulan::Sample
import romulan.window;   // GetDriver(), GetSwapchain()
import romulan.texture;
import romulan.descriptor_heap;
import vk_mem_alloc;
import glm;
import romulan.buffer;

// ===== Interface =====

export namespace samples {
glm::vec3 shape_srgb_{1.0f};

// Draws one hard-coded triangle (no vertex buffer) with a vertex and a
// fragment shader object, and lets the user pick the clear colour in ImGui.
class MultipleCubes final : public romulan::Sample {
 public:
  void Begin() override;
  void Draw(vk::CommandBuffer cmd) override;
  void OnGui() override;

 private:
  // A shader object (VK_EXT_shader_object) is one compiled shader stage. Most
  // tutorials bake all the stages and the fixed-function state into one
  // VkPipeline instead; with shader objects every piece of state is set at
  // draw time (see Draw()), so there is no pipeline to create.
  //
  // vk::raii:: types destroy their Vulkan object in their destructor, so these
  // two are released when the sample is destroyed. Null until Begin().
  vk::raii::ShaderEXT vertex_shader_{nullptr};
  vk::raii::ShaderEXT fragment_shader_{nullptr};
  romulan::AllocatedBuffer vertex_buffer_{};

  romulan::Texture texture_;

  struct CameraData {
    glm::mat4 view;
    glm::mat4 projection;
  };


  struct PushData {
    glm::mat4 model{1.0f};
    vk::DeviceAddress camera_addr;
    std::uint32_t image_index = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t sampler_index = std::numeric_limits<std::uint32_t>::max();
  };

  CameraData camera_data_;
  PushData push_data_;
  bool depth_enabled_ = true;
  float rotation_speed_ = 1.0f;
  float scale_speed_ = 1.0f;
  const float _maxScalePulse = 5.f;
  const float _minScalePulse = .5f;
  bool _isShrinking = true;

  float _scalePulse = 5.f;
  std::vector<romulan::UniformBuffer> camera_buffers_;
};

}  // namespace samples

// ===== Implementation =====

module :private;

namespace samples {
namespace {

// Reads a compiled shader (.spv, SPIR-V) and creates a shader object from it.
//
// spv_file: the build compiles each [shader("...")] function of
// triangle.slang to its own file, <file>.<function>.spv, under
// <build>/data/shaders/hello_triangle/. ShaderPath() gives the full path.
// next_stage: the stage that comes after this one (fragment after vertex), or
// none for the last one.
vk::raii::ShaderEXT CreateShader(std::string_view spv_file,
                                 vk::ShaderStageFlagBits stage,
                                 vk::ShaderStageFlags next_stage) {
  const std::string path = romulan::ShaderPath(spv_file);
  const core::BufferFile code = core::LoadFile(path);
  if (code.data() == nullptr) {
    core::LogError(std::format("Cannot read shader {}", path));
    return vk::raii::ShaderEXT{nullptr};
  }

  const vk::ShaderCreateInfoEXT create_info{
    // RomulanLib gives shaders their textures and buffers through a
    // descriptor heap (VK_EXT_descriptor_heap); every shader says so, even
    // one like this that uses none.
    .flags = vk::ShaderCreateFlagBitsEXT::eDescriptorHeap,
    .stage = stage,
    .nextStage = next_stage,
    .codeType = vk::ShaderCodeTypeEXT::eSpirv,
    .codeSize = code.length(),
    .pCode = code.data(),
    // slangc names every SPIR-V entry point "main", whatever the Slang
    // function is called.
    .pName = "main",
};
  // The device (vk::raii::Device) creates Vulkan objects. Built with
  // VULKAN_HPP_NO_EXCEPTIONS, a call returns its vk::Result and the value
  // together.
  auto result = romulan::GetDriver().device.createShadersEXT(create_info);
  if (romulan::CheckError(result.result)) {
    core::LogError(std::format("Cannot create the shader object for {}", path));
    return vk::raii::ShaderEXT{nullptr};
  }
  return std::move(result.value.front());
}


struct CubeVertex {
  glm::vec3 position;
  glm::vec2 tex_coord;
};

constexpr std::array<CubeVertex, 36> kVertices = {{
  // Back face
  {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}},
  {{0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},
  {{0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}},
  {{0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},
  {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}},
  {{-0.5f, 0.5f, -0.5f}, {0.0f, 1.0f}},
  // Front face
  {{-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}},
  {{0.5f, -0.5f, 0.5f}, {1.0f, 0.0f}},
  {{0.5f, 0.5f, 0.5f}, {1.0f, 1.0f}},
  {{0.5f, 0.5f, 0.5f}, {1.0f, 1.0f}},
  {{-0.5f, 0.5f, 0.5f}, {0.0f, 1.0f}},
  {{-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}},
  // Left face
  {{-0.5f, 0.5f, 0.5f}, {1.0f, 0.0f}},
  {{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},
  {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
  {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
  {{-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}},
  {{-0.5f, 0.5f, 0.5f}, {1.0f, 0.0f}},
  // Right face
  {{0.5f, 0.5f, 0.5f}, {1.0f, 0.0f}},
  {{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
  {{0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},
  {{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
  {{0.5f, 0.5f, 0.5f}, {1.0f, 0.0f}},
  {{0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}},
  // Bottom face
  {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
  {{0.5f, -0.5f, -0.5f}, {1.0f, 1.0f}},
  {{0.5f, -0.5f, 0.5f}, {1.0f, 0.0f}},
  {{0.5f, -0.5f, 0.5f}, {1.0f, 0.0f}},
  {{-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f}},
  {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
  // Top face
  {{-0.5f, 0.5f, -0.5f}, {0.0f, 1.0f}},
  {{0.5f, 0.5f, 0.5f}, {1.0f, 0.0f}},
  {{0.5f, 0.5f, -0.5f}, {1.0f, 1.0f}},
  {{0.5f, 0.5f, 0.5f}, {1.0f, 0.0f}},
  {{-0.5f, 0.5f, -0.5f}, {0.0f, 1.0f}},
  {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f}},
}};

}  // namespace

void MultipleCubes::Begin() {
  vertex_shader_ =
    CreateShader("cubes.VertexMain.spv", vk::ShaderStageFlagBits::eVertex,
                 vk::ShaderStageFlagBits::eFragment);
  fragment_shader_ = CreateShader("cubes.FragmentMain.spv",
                                  vk::ShaderStageFlagBits::eFragment, {});
  vertex_buffer_ = romulan::CreateAllocatedBuffer(
    romulan::GetVmaAllocator(), sizeof(kVertices),
    vk::BufferUsageFlagBits::eVertexBuffer,
    vma::MemoryUsage::eCpuToGpu);
  std::memcpy(vertex_buffer_.mapped, kVertices.data(), sizeof(kVertices));

  texture_ = romulan::LoadTexture(romulan::GetVmaAllocator(),"data/dolphin.jpg",romulan::ColorSpace::kSrgb);

  auto& heap = romulan::GetDescriptorHeap();
  push_data_.image_index =
      heap.RegisterSampledImage(texture_.image.get(), texture_.format);
  push_data_.sampler_index = heap.RegisterSampler(
      {.magFilter = vk::Filter::eLinear,
       .minFilter = vk::Filter::eLinear,
       .mipmapMode = vk::SamplerMipmapMode::eLinear,
       .addressModeU = vk::SamplerAddressMode::eClampToEdge,
       .addressModeV = vk::SamplerAddressMode::eClampToEdge,
       .addressModeW = vk::SamplerAddressMode::eClampToEdge,
       .mipLodBias = 0.0f,
       .anisotropyEnable = vk::False,
       .maxAnisotropy = 1.0f,
       .compareEnable = vk::False,
       .compareOp = vk::CompareOp::eAlways,
       .minLod = 0.0f,
       .maxLod = vk::LodClampNone,
       .borderColor = vk::BorderColor::eIntOpaqueBlack,
       .unnormalizedCoordinates = vk::False});
}

void MultipleCubes::Draw(vk::CommandBuffer cmd) {
  if (*vertex_shader_ == nullptr || *fragment_shader_ == nullptr) {
    return;  // Begin() failed and logged why
  }

  const auto& swapchain = romulan::GetSwapchain();
  const vk::Extent2D extent = swapchain.extent;
  if (extent.width == 0 || extent.height == 0) return;

  if (camera_buffers_.size() != swapchain.image_count) {
    camera_buffers_.clear();
    for (std::uint32_t i = 0; i < swapchain.image_count; ++i)
      camera_buffers_.push_back(romulan::CreateUniformBuffer(sizeof(CameraData)));
  }
  auto& buffer = camera_buffers_[romulan::GetCurrentImageIndex()];
  if (!buffer.mapped || !buffer.device_address) return;

  camera_data_.view = glm::lookAt(glm::vec3{0.0f, 0.8f, 2.5f},
                                  glm::vec3{0.0f, 0.0f, -0.5f},
                                  glm::vec3{0.0f, 1.0f, 0.0f});

  const float aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
  camera_data_.projection =
      glm::perspectiveRH_ZO(glm::radians(60.0f), aspect, 0.1f, 100.0f);

  camera_data_.projection[1][1] *= -1.0f;

  std::memcpy(buffer.mapped, &camera_data_, sizeof(CameraData));

  romulan::BindGraphicsShaders(cmd, *vertex_shader_, *fragment_shader_);
  romulan::SetDefaultDynamicState(cmd, extent);
  cmd.setPrimitiveTopology(vk::PrimitiveTopology::eTriangleList);
  cmd.setCullMode(vk::CullModeFlagBits::eBack);
  cmd.setFrontFace(vk::FrontFace::eCounterClockwise);
  cmd.setDepthTestEnable(depth_enabled_);
  cmd.setDepthWriteEnable(depth_enabled_);
  cmd.setDepthCompareOp(vk::CompareOp::eLess);
  const vk::Bool32 blend_enable = vk::False;
  cmd.setColorBlendEnableEXT(0, 1, &blend_enable);
  const vk::ColorComponentFlags write_mask =
      vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
      vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
  cmd.setColorWriteMaskEXT(0, 1, &write_mask);

  const vk::VertexInputBindingDescription2EXT binding{
    .binding = 0, .stride = sizeof(CubeVertex),
    .inputRate = vk::VertexInputRate::eVertex, .divisor = 1,
};
  const std::array<vk::VertexInputAttributeDescription2EXT, 2> attributes{{
    {.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat,
     .offset = offsetof(CubeVertex, position)},
    {.location = 1, .binding = 0, .format = vk::Format::eR32G32Sfloat,
     .offset = offsetof(CubeVertex, tex_coord)},   // 12, pas 8
}};
  cmd.setVertexInputEXT(1, &binding, 2, attributes.data());
  romulan::BindVertexBuffers(cmd, 0, {vertex_buffer_.Range()});

  static const auto start = std::chrono::steady_clock::now();
  const float t = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();



  if (_isShrinking) {
    _scalePulse -= romulan::kDefaultFixedDeltaTime * scale_speed_;
    if (_scalePulse <= _minScalePulse) {
      _isShrinking = false;
    }
  }
  else {
    _scalePulse += romulan::kDefaultFixedDeltaTime * scale_speed_;
    if (_scalePulse >= _maxScalePulse) {
      _isShrinking = true;
    }
  }

  glm::mat4 model{1.0f};
  model = glm::rotate(model, t*rotation_speed_,glm::vec3{0.f,0.f,.5f});
  model = glm::rotate(model, t*rotation_speed_,glm::vec3{0.f,1.f,0.f});

  glm::mat4 model2{1.0f};
  model2 = glm::translate(model2, glm::vec3{2.0f, 1.0f, -5.0f});               //first translate
  model2 = glm::rotate(model2, t*rotation_speed_,glm::vec3{0.f,1.f,0.f});   //second rotate
  model2 = glm::scale(model2, glm::vec3{_scalePulse});                                 //third scale


  auto t1 = glm::translate(model2, glm::vec3{2.0f, 1.0f, -5.0f});

  romulan::GetDescriptorHeap().BindHeaps(cmd);
  romulan::PushData(cmd, PushData{
      .model = model,
      .camera_addr = buffer.device_address,
      .image_index = push_data_.image_index,
      .sampler_index = push_data_.sampler_index,
  });
  cmd.draw(/*vertexCount=*/36, 1, 0, 0);

  romulan::PushData(cmd, PushData{
      .model = model2,
      .camera_addr = buffer.device_address,
      .image_index = push_data_.image_index,
      .sampler_index = push_data_.sampler_index,
  });
  cmd.draw(/*vertexCount=*/36, 1, 0, 0);
}


void MultipleCubes::OnGui() {
  ImGui::Begin("Hello Cube");
  ImGui::Checkbox("Depth test and write", &depth_enabled_);
  ImGui::SliderFloat("Rotation speed", &rotation_speed_, 0.0f, 5.0f);
  ImGui::SliderFloat("Scale speed", &scale_speed_, 0.0f, 5.0f);
  ImGui::End();
}

}// namespace samples
