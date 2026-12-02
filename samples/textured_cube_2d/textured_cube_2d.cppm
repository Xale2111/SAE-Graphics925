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

export module samples.textured_cube_2d;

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
class TexturedCube2D final : public romulan::Sample {
 public:
  void Begin() override;
  void Draw(vk::CommandBuffer cmd) override;
  void OnGui() override;

 private:
  struct PushData {
    std::uint32_t image_index = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t sampler_index = std::numeric_limits<std::uint32_t>::max();
    bool anisotropy = false;
  };

  static void SetTexture(romulan::Texture& texture, const std::string_view texPath) {
    texture = romulan::LoadTexture(romulan::GetVmaAllocator(),texPath,romulan::ColorSpace::kSrgb);

  }
  static void SetPushData(PushData& push_data, romulan::Texture& texture) {
    auto& heap = romulan::GetDescriptorHeap();
    push_data.image_index =
        heap.RegisterSampledImage(texture.image.get(), texture.format);
    push_data.sampler_index = heap.RegisterSampler(
        {.magFilter = vk::Filter::eLinear,
         .minFilter = vk::Filter::eLinear,
         .mipmapMode = vk::SamplerMipmapMode::eLinear,
         .addressModeU = vk::SamplerAddressMode::eClampToEdge,
         .addressModeV = vk::SamplerAddressMode::eClampToEdge,
         .addressModeW = vk::SamplerAddressMode::eClampToEdge,
         .mipLodBias = 0.0f,
         .anisotropyEnable = push_data.anisotropy ? vk::True : vk::False,
         .maxAnisotropy = 1.0f,
         .compareEnable = vk::False,
         .compareOp = vk::CompareOp::eAlways,
         .minLod = 0.0f,
         .maxLod = vk::LodClampNone,
         .borderColor = vk::BorderColor::eIntOpaqueBlack,
         .unnormalizedCoordinates = vk::False});
  }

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
  romulan::AllocatedBuffer index_buffer_{};

  romulan::Texture texture_dark_;
  romulan::Texture texture_medium_;
  romulan::Texture texture_light_;
  PushData push_data_dark_;
  PushData push_data_medium_;
  PushData push_data_light_;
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


struct Vertex {
  glm::vec2 pos{};
  glm::vec2 text_coords;
};

constexpr size_t kVertexCount = 18;

constexpr std::array<Vertex, 12> kVertices =
{
{
  //light face
  {{0, -0.5},{1.0, 0.0}},    //P0
  {{-0.4, -0.7},{0.0, 0.0}}, //P1
  {{0.0, -0.9},{0.0, 1.0}},  //P2
  {{0.4, -0.7},{1.0, 1.0}},  //P3

  //dark face
{{-0.4, -0.7},{0.0, 1.0}},  //P1
{{0, -0.5},{1.0, 1.0}},     //P0
{{0.0, 0.5},{1.0, 0.0}},    //P5
{{-0.4, 0.3},{0.0, 0.0}},   //P6

  //medium face
{{0, -0.5},{0.0, 1.0}},     //P0
{{0.4, -0.7},{1.0, 1.0}},   //P3
{{0.4, 0.3},{1.0, 0.0}},    //P4
{{0.0, 0.5},{0.0, 0.0}},    //P5
}};

constexpr std::array<std::uint16_t, kVertexCount> kIndices{
  0,1,3,  1,2,3,
  4,6,7,  4,5,6,
  8,9,11, 9,10,11
};




}  // namespace

void TexturedCube2D::Begin() {
  vertex_shader_ =
    CreateShader("textured_cube_2d.VertexMain.spv", vk::ShaderStageFlagBits::eVertex,
                 vk::ShaderStageFlagBits::eFragment);
  fragment_shader_ = CreateShader("textured_cube_2d.FragmentMain.spv",
                                  vk::ShaderStageFlagBits::eFragment, {});
  vertex_buffer_ = romulan::CreateAllocatedBuffer(
    romulan::GetVmaAllocator(), sizeof(kVertices),
    vk::BufferUsageFlagBits::eVertexBuffer,
    vma::MemoryUsage::eCpuToGpu);
  std::memcpy(vertex_buffer_.mapped, kVertices.data(), sizeof(kVertices));

  index_buffer_ = romulan::CreateAllocatedBuffer(
  romulan::GetVmaAllocator(), sizeof(kIndices),
  vk::BufferUsageFlagBits::eIndexBuffer,
  vma::MemoryUsage::eCpuToGpu);
  std::memcpy(index_buffer_.mapped, kIndices.data(), sizeof(kIndices));

  SetTexture(texture_dark_, "data/DarkBrogle.jpg");
  SetTexture(texture_medium_, "data/MediumBrogle.jpg");
  SetTexture(texture_light_, "data/LightBrogle.jpg");

  SetPushData(push_data_dark_, texture_dark_);
  SetPushData(push_data_medium_, texture_medium_);
  SetPushData(push_data_light_, texture_light_);


}

void TexturedCube2D::Draw(vk::CommandBuffer cmd) {
  if (*vertex_shader_ == nullptr || *fragment_shader_ == nullptr) {
    return;  // Begin() failed and logged why
  }

  // Rendering is already open: RomulanLib called vkCmdBeginRendering on the
  // swapchain image before Draw(), and ends it after. Everything below is
  // recorded inside that pass.
  const vk::Extent2D extent = romulan::GetSwapchain().extent;

  // 1. The shaders: vertex + fragment.
  romulan::BindGraphicsShaders(cmd, *vertex_shader_, *fragment_shader_);

  // 2. The fixed-function state. A VkPipeline would hold all of this; with
  // shader objects each value is set on the command buffer before the draw,
  // and a draw with one missing is a validation error naming it.
  // SetDefaultDynamicState sets the ones that rarely change: the viewport and
  // scissor (the whole window), fill mode, one sample per pixel, no depth bias
  // and no stencil. The rest is up to each draw:
  romulan::SetDefaultDynamicState(cmd, extent);
  cmd.setPrimitiveTopology(vk::PrimitiveTopology::eTriangleList);
  cmd.setCullMode(vk::CullModeFlagBits::eNone);  // draw both faces
  cmd.setFrontFace(vk::FrontFace::eCounterClockwise);
  cmd.setDepthTestEnable(vk::False);  // one triangle: nothing to sort
  cmd.setDepthWriteEnable(vk::False);
  const vk::Bool32 blend_enable = vk::False;  // overwrite, no transparency
  cmd.setColorBlendEnableEXT(/*firstAttachment=*/0, /*attachmentCount=*/1,
                             &blend_enable);
  const vk::ColorComponentFlags write_mask =
      vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
      vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
  cmd.setColorWriteMaskEXT(/*firstAttachment=*/0, /*attachmentCount=*/1,
                           &write_mask);
  const vk::VertexInputBindingDescription2EXT binding{
    .binding = 0, .stride = sizeof(Vertex),
    .inputRate = vk::VertexInputRate::eVertex, .divisor = 1,
};
  constexpr std::array<vk::VertexInputAttributeDescription2EXT, 2> kAttributes{
    {
      {
        .location = 0, .binding = 0,
        .format = vk::Format::eR32G32Sfloat,
        .offset = 0//offsetof(Vertex, pos),
      },
    {
      .location = 1, .binding = 0,
        .format = vk::Format::eR32G32Sfloat,
        .offset = sizeof(glm::vec2)//offsetof(Vertex, color),
    }
    }
  };
  cmd.setVertexInputEXT(1, &binding, 2, kAttributes.data());
  romulan::BindVertexBuffers(cmd, 0, {vertex_buffer_.Range()});
  romulan::BindIndexBuffer(cmd, index_buffer_.Range(),
                         vk::IndexType::eUint16);

  romulan::GetDescriptorHeap().BindHeaps(cmd);
  romulan::GetDescriptorHeap().BindHeaps(cmd);

  romulan::PushData(cmd, push_data_light_);
  cmd.drawIndexed(/*indexCount=*/6, 1, /*firstIndex=*/0, 0, 0);

  romulan::PushData(cmd, push_data_dark_);
  cmd.drawIndexed(6, 1, /*firstIndex=*/6, 0, 0);

  romulan::PushData(cmd, push_data_medium_);
  cmd.drawIndexed(6, 1, /*firstIndex=*/12, 0, 0);
}

void TexturedCube2D::OnGui() {
  ImGui::Begin("Hello Triangle Buffer");
  // The clear colour is the loadOp CLEAR value of the pass RomulanLib begins.
  // Change it here and the next frame clears to it.
  ImGui::ColorEdit3("Clear colour",
                    romulan::GetDefaultSwapchainPass().clear_color.data());
  ImGui::End();
}

}  // namespace samples
