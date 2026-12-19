import romulan.heap;

struct VSOutput {
  float4 position : SV_Position;  // clip-space position
  float2 texCoords ;           // interpolated across the triangle
};
struct VSInput {
float3 pos ;
float2 texCoords ;
};
struct CameraData {
  float4x4 view;
  float4x4 projection;
};

struct CubePushData {
  float4x4 model;
  CameraData* camera_buffer;
  uint image_index;
  uint sampler_index;
};

[[vk::push_constant]] ConstantBuffer<CubePushData> pc;

[shader("vertex")] VSOutput VertexMain(VSInput input) {
  VSOutput output;
  output.texCoords = input.texCoords;
  float4x4 view_projection =
      mul(pc.camera_buffer.projection, pc.camera_buffer.view);
  output.position = mul(mul(view_projection, pc.model), float4(input.pos, 1.0));
  return output;
}

// SV_Target is colour attachment 0.
[shader("fragment")] float4 FragmentMain(VSOutput input) : SV_Target {
  return HeapTexture2D(pc.image_index).Sample(HeapSampler(pc.sampler_index), input.texCoords);
}