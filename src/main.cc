// main.cc - the list of samples. Add one line per sample here, then run:
// the browser shows them all.

import std;
import romulan.sample;
import samples.hello_triangle;
import samples.hello_triangle_color;
import samples.hello_triangle_buffer;
import samples.hello_quad;
import samples.hexagon;
import samples.pentagon;
import samples.hello_textured_quad;
import samples.cube_2d;
import samples.textured_cube_2d;
import samples.hello_cube;
import samples.multiple_cubes;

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
    registry.Add<samples::HelloTriangleColor>({
      .id = "hello_triangle_color",
      .title = "Hello Triangle Color",
      .description = "Change the color of the triangle with ImGui",
      .course = "Course 2 - Buffers, Shaders and Quad",
  });
  registry.Add<samples::HelloTriangleBuffer>({
      .id = "hello_triangle_buffer",
      .title = "Hello Triangle Buffer",
      .description = "With vertex buffer.",
      .course = "Course 2 - Buffers, Shaders and Quad",
  });
  registry.Add<samples::HelloQuad>({
    .id = "hello_quad",
    .title = "Hello Quad",
    .description = "Drawing a quad with buffer",
    .course = "Course 2 - Buffers, Shaders and Quad",
});
    registry.Add<samples::Hexagon>({
    .id = "hexagon",
    .title = "Hexagon",
    .description = "Drawing an hexagon with buffer",
    .course = "Course 2 - Shapes 2D",
});
      registry.Add<samples::Pentagon>({
    .id = "pentagon",
    .title = "Pentagon",
    .description = "Drawing an pentagon with buffer",
    .course = "Course 2 - Shapes 2D",
});
  registry.Add<samples::Cube2d>({
.id = "cube_2d",
.title = "Cube in 2D",
.description = "Drawing a Cube with 2d quads",
.course = "Course 2 - Shapes 2D",
});
  registry.Add<samples::HelloTexturedQuad>({
.id = "hello_textured_quad",
.title = "Hello Textured Quad",
.description = "Drawing a quad with a texture",
.course = "Course 2 - Texture",
});
  registry.Add<samples::TexturedCube2D>({
.id = "textured_cube_2d",
.title = "Textured Cube in 2D",
.description = "Drawing a Cube with 2d quads with textures",
.course = "Course 2 - Texture",
});
  registry.Add<samples::HelloCube>({
.id = "hello_cube",
.title = "First Cube in 3D",
.description = "Drawing a Cube in 3D",
.course = "Course 2 - 3D Cube",
});
  registry.Add<samples::MultipleCubes>({
.id = "multiple_cubes",
.title = "Two cubes",
.description = "Drawing two cubes",
.course = "Course 2 - 3D Cube",
});
  return romulan::RunSamples(argc, argv, registry, "Graphics925");
}
