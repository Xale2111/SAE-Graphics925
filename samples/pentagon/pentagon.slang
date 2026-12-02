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


// VSOutput keeps the HLSL/Slang spelling of a stage-output struct (VS = vertex
// shader), a documented exception to the "acronyms are words" rule.
// What the vertex shader hands to the rasterizer, and what the fragment shader
// receives after interpolation. One struct for both sides keeps them in step.
struct VSOutput {
  float4 position : SV_Position;  // clip-space position
  float3 color : COLOR;           // interpolated across the triangle
};

struct VSInput {
float2 pos ;
float3 color ;
};

// SV_VulkanVertexID is the Vulkan vertex index: 0, 1, 2 for the three vertices.
// (Plain SV_VertexID would subtract the draw's firstVertex, HLSL-style, and
// needs a device feature the engine does not enable.)
[shader("vertex")] VSOutput VertexMain(VSInput input) {
  VSOutput output;
  output.position = float4(input.pos, 0.0, 1.0);
  output.color = input.color;
  return output;
}

// SV_Target is colour attachment 0.
[shader("fragment")] float4 FragmentMain(VSOutput input) : SV_Target {
  return float4(input.color, 1.0);
}
