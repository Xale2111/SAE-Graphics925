// main.cpp - the list of samples. Add one line per sample here, then run:
// the browser shows them all.

import std;
import romulan.sample;
import samples.hello_triangle;

int main(int argc, char** argv) {
  romulan::SampleRegistry registry;

  // .id must be the sample's folder name under samples/: the folder's shaders
  // are compiled to data/shaders/<id>/, where romulan::ShaderPath() looks.
  registry.Add<samples::HelloTriangle>({
      .id = "hello_triangle",
      .title = "Hello Triangle",
      .description = "Shader objects in the swapchain pass, no vertex buffer.",
      .course = "Course 1 - The render loop",
  });

  return romulan::RunSamples(argc, argv, registry, "Graphics925");
}
