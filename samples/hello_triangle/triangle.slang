// triangle.slang - hello_triangle's shaders: one hard-coded triangle, no vertex
// buffer.
//
// Entry points (each is compiled to its own .spv, see romulan_add_samples in
// RomulanLib/cmake/data.cmake):
//   VertexMain   -> triangle.VertexMain.spv
//   FragmentMain -> triangle.FragmentMain.spv

// The triangle's corners, in clip space, and one colour per corner.
// `static const` is Slang's (and HLSL's) way to write a constant array that
// lives in the shader itself.
static const float2 kPositions[3] = {float2(0.0, -0.5), float2(0.5, 0.5),
                                     float2(-0.5, 0.5)};

static const float3 kColors[3] = {float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0),
                                  float3(0.0, 0.0, 1.0)};

// VSOutput keeps the HLSL/Slang spelling of a stage-output struct (VS = vertex
// shader), a documented exception to the "acronyms are words" rule.
// What the vertex shader hands to the rasterizer, and what the fragment shader
// receives after interpolation. One struct for both sides keeps them in step.
struct VSOutput {
  float4 position : SV_Position;  // clip-space position
  float3 color : COLOR;           // interpolated across the triangle
};

// SV_VulkanVertexID is the Vulkan vertex index: 0, 1, 2 for the three vertices.
// (Plain SV_VertexID would subtract the draw's firstVertex, HLSL-style, and
// needs a device feature the engine does not enable.)
[shader("vertex")] VSOutput VertexMain(uint vertex_index : SV_VulkanVertexID) {
  VSOutput output;
  output.position = float4(kPositions[vertex_index], 0.0, 1.0);
  output.color = kColors[vertex_index];
  return output;
}

// SV_Target is colour attachment 0.
[shader("fragment")] float4 FragmentMain(VSOutput input) : SV_Target {
  return float4(input.color, 1.0);
}
