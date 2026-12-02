import romulan.heap;

struct VSOutput {
  float4 position : SV_Position;  // clip-space position
  float2 texCoords ;           // interpolated across the triangle
};
struct VSInput {
float2 pos ;
float2 texCoords ;
};

  struct PushData {
    uint32_t image_index = -1;
    uint32_t sampler_index = -1;
    bool anisotropy = false;
  };

  [[vk::push_constant]] ConstantBuffer<PushData> pc;

[shader("vertex")] VSOutput VertexMain(VSInput input) {
  VSOutput output;
  output.position = float4(input.pos, 0.0, 1.0);
  output.texCoords = input.texCoords;
  return output;
}

// SV_Target is colour attachment 0.
[shader("fragment")] float4 FragmentMain(VSOutput input) : SV_Target {
  return HeapTexture2D(pc.image_index).Sample(HeapSampler(pc.sampler_index), input.texCoords);
}